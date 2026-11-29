#!/usr/bin/env python3
"""Verify the GDB-derived INSERT, then execute it only in a disposable PostgreSQL.

Standard library only. --static-only never starts PostgreSQL or writes a receipt.
The full check uses a fresh initdb cluster under /private/tmp, Unix sockets only,
and writes gdb-insert-verification.json only after all checks and cleanup succeed.
No existing PostgreSQL service or database is contacted.
"""
from __future__ import annotations

import argparse
import ast
from collections import Counter
from datetime import datetime, timezone
from decimal import Decimal
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shlex
import struct
import subprocess
import sys
import tempfile


class VerificationError(Exception):
    pass


def require(condition, message):
    if not condition:
        raise VerificationError(message)


def f32(value):
    return struct.unpack("<f", struct.pack("<f", float(value)))[0]


def float_bits(value):
    return struct.pack("<f", float(value))


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


# Tokens retain source offsets so comments can be checked without becoming SQL.
TOKEN = re.compile(r"(?P<space>\s+)|(?P<comment>--[^\n]*|/\*.*?\*/)|"
                   r"(?P<string>'(?:''|[^'])*')|(?P<quoted>\"(?:\"\"|[^\"])*\")|"
                   r"(?P<word>[A-Za-z_][A-Za-z_0-9]*)|"
                   r"(?P<number>(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?)|"
                   r"(?P<symbol>::|.)", re.DOTALL)
NUMBER = r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"


def tokens(text):
    return [m for m in TOKEN.finditer(text) if m.lastgroup not in ("space", "comment")]


def canonical(text):
    return tuple(m.group().lower() if m.lastgroup == "word" else m.group()
                 for m in tokens(text))


def plain(text):
    return " ".join(m.group()[1:-1] if m.lastgroup == "quoted" else m.group().lower()
                    for m in tokens(text))


def close_paren(ts, start):
    require(ts[start].group() == "(", "Expected opening parenthesis")
    depth = 0
    for i in range(start, len(ts)):
        if ts[i].group() == "(":
            depth += 1
        elif ts[i].group() == ")":
            depth -= 1
            if depth == 0:
                return i
    raise VerificationError("Unbalanced SQL parentheses")


def split_expressions(text):
    ts, result, start, depth = tokens(text), [], 0, 0
    for t in ts:
        if t.group() == "(":
            depth += 1
        elif t.group() == ")":
            depth -= 1
        elif t.group() == "," and depth == 0:
            result.append(text[start:t.start()].strip())
            start = t.end()
    require(depth == 0, "Unbalanced expression parentheses")
    result.append(text[start:].strip())
    require(all(result), "Empty VALUES/SELECT expression")
    return result


def prepared_rows(text):
    ts = tokens(text)
    index = next((i for i, t in enumerate(ts) if t.group().lower() == "prepared_data"), None)
    require(index is not None, "Missing prepared_data CTE")
    require([t.group().lower() for t in ts[index + 1:index + 4]] == ["as", "(", "values"],
            "prepared_data must be AS (VALUES ...)")
    end, pos, result = close_paren(ts, index + 2), index + 4, []
    while pos < end:
        last = close_paren(ts, pos)
        result.append((split_expressions(text[ts[pos].end():ts[last].start()]),
                       ts[pos].start(), ts[last].end()))
        pos = last + 1
        if pos < end:
            require(ts[pos].group() == ",", "Expected comma between VALUES rows")
            pos += 1
    require(pos == end, "Invalid prepared_data CTE boundary")
    return result


def casts(text):
    clean = " ".join(t.group() for t in tokens(text))
    found = re.findall(r'cast\s*\(\s*column(\d+)\s+as\s+(.+?)\)\s+as\s+"([^"]+)"',
                       clean, re.IGNORECASE)
    return [(int(i), re.sub(r"\s+", "", typ.lower()), name) for i, typ, name in found]


TYPES = ["uuid", "bigint", "bigint", "real", "real", "real", "real", "real",
         "doubleprecision", "doubleprecision", "charactervarying(20)", "bytea",
         "numeric(5,2)", "numeric(5,2)", "numeric(5,2)", "numeric(5,2)",
         "numeric(4,2)", "numeric(4,2)", "smallint", "integer", "integer", "real", "real", "bytea"]
PARENT = ["sys_id", "ses_uid", "utime", "freq", "dirh", "dirv", "std_dev", "pwr", "qual",
          "lat", "lon", "sysname", "sparkline_conv"]
CHILD = ["sys_id", "min_bearing", "max_bearing", "min_angle", "max_angle", "step_h", "step_v",
         "bits_per_value", "conv_rows", "conv_cols", "conv_min", "conv_max", "conv"]
SESSION_ERROR = "public.worksession: нет сессии с заполненным begtime"
SESSION_CHECK = """BEGIN
    IF NOT EXISTS (SELECT 1 FROM public.worksession WHERE "begtime" IS NOT NULL) THEN
        RAISE EXCEPTION 'public.worksession: нет сессии с заполненным begtime';
    END IF;
END;"""
SESSION_PREFIX = """BEGIN ISOLATION LEVEL REPEATABLE READ;
WITH latest_session AS (
    SELECT ws."ses_uid" AS "ses_uid"
    FROM public.worksession AS ws
    WHERE ws."begtime" IS NOT NULL
    ORDER BY ws."begtime" DESC NULLS LAST, ws."ses_uid" DESC
    LIMIT 1
), prepared_data"""


def insert_projection(text, table):
    ts = tokens(text)
    for i in range(len(ts) - 5):
        if [t.group().lower() for t in ts[i:i + 5]] == ["insert", "into", "public", ".", table]:
            end = close_paren(ts, i + 5)
            columns = split_expressions(text[ts[i + 5].end():ts[end].start()])
            require(ts[end + 1].group().lower() == "select", table + ": SELECT missing")
            stop = next(j for j in range(end + 2, len(ts)) if ts[j].group().lower() == "from")
            projections = split_expressions(text[ts[end + 1].end():ts[stop].start()])
            simplify = lambda x: plain(x).split(" . ")[-1]
            return [simplify(x) for x in columns], [simplify(x) for x in projections]
    raise VerificationError("Missing INSERT into " + table)


def decode_bytes(expression):
    m = re.fullmatch(r"\s*decode\s*\(\s*'([0-9a-f]+)'\s*,\s*'hex'\s*\)\s*",
                     expression, re.IGNORECASE)
    require(m is not None, "Expected DECODE('hex', 'hex')")
    return bytes.fromhex(m.group(1))


def literal(text):
    require(re.fullmatch(r"'(?:''|[^'])*'", text) is not None, "Invalid SQL string literal")
    return text[1:-1].replace("''", "'")


def bit_oracle(values, bits):
    low, high, maximum = min(values), max(values), (1 << bits) - 1
    output = bytearray(((len(values) * bits + 15) // 16) * 2)
    for i, value in enumerate(values):
        code = 0 if low == high else int(((value - low) / (high - low)) * maximum)
        require(0 <= code <= maximum, "Quantized code outside range")
        for bit in range(bits):
            position = i * bits + bit
            output[position // 8] |= ((code >> bit) & 1) << (position % 8)
    return bytes(output)


def static_checks(source_path, dataset_path, sql_path, reference_path):
    if source_path.is_file():
        source_text = source_path.read_text(encoding="utf-8")
        wrapper = re.fullmatch(r'\s*\$\d+\s*=\s*0x[0-9a-fA-F]+\s*(".*")\s*', source_text, re.DOTALL)
        require(wrapper is not None, "Expected original GDB pointer/string wrapper")
        source = ast.literal_eval(wrapper.group(1))
        require(isinstance(source, str), "GDB value is not a string")
        template = prepared_rows(source)[0][0]
        require(len(template) == 24, "GDB first row must contain 24 expressions")
        expected_casts = casts(source)
        template_origin = "original GDB source, read in this verification"
    else:
        # The removable drive may be disconnected. This small reference retains
        # fields from SQL whose SHA-256 matched the earlier successful receipt;
        # it is not a copy of, or a fresh verification against, the raw GDB file.
        reference = json.loads(reference_path.read_text(encoding="utf-8"))
        require(str(source_path) == reference["original_gdb_source"]["path"],
                "Offline reference belongs to a different GDB source path")
        template = reference["template_expressions"]
        require(len(template) == 11, "Offline reference must retain template positions 1..11")
        expected_casts = [tuple(item) for item in reference["cast_projection"]]
        template_origin = reference["origin"]
    sql = sql_path.read_text(encoding="utf-8")
    require('\\"' not in sql and not re.search(r"\$\d+\s*=\s*0x", sql), "GDB wrapper/escaping remains")
    checks = list(re.finditer(r"\bDO\s+\$session_check\$(.*?)\$session_check\$\s*;", sql, re.I | re.S))
    require(len(checks) == 1, "Expected one named session-check DO block")
    check = checks[0]
    require(canonical(check.group(1)) == canonical(SESSION_CHECK), "Unexpected session-check body")
    require(canonical(sql[:check.start()]) == canonical("BEGIN ISOLATION LEVEL REPEATABLE READ;"),
            "Session check must immediately follow BEGIN inside the transaction")
    # Only this exact, independently checked PL/pgSQL body may be excluded from
    # the outer SQL token checks; its BEGIN/semicolons are not outer statements.
    outer_sql = sql[:check.start()] + sql[check.end():]
    all_tokens = tokens(outer_sql)
    words = [t.group().lower() for t in all_tokens if t.lastgroup == "word"]
    require(words.count("begin") == 1 and words.count("commit") == 1, "Expected one BEGIN/COMMIT")
    outer_canonical = canonical(outer_sql)
    require(outer_canonical[:len(canonical(SESSION_PREFIX))] == canonical(SESSION_PREFIX),
            "Expected repeatable-read transaction and exact latest-session CTE")
    require(outer_canonical[-2:] == ("commit", ";"),
            "Transaction must surround the complete INSERT")
    require(sum(t.group() == ";" for t in all_tokens) + len(checks) == 4,
            "Expected exactly BEGIN, session-check DO, INSERT and COMMIT statements")
    require(not set(words) & {"create", "alter", "drop", "delete", "truncate", "update", "copy", "call", "do"},
            "Unexpected DDL/destructive/additional command")
    require("materialized" not in words, "MATERIALIZED syntax is not supported by PostgreSQL 9.4")
    require(words.count("insert") == 2, "Expected exactly two INSERT clauses")
    require(re.search(r"nextval\s*\(\s*'df_result_gen'\s*::\s*regclass\s*\)", sql, re.I),
            "Incorrect df_result_gen regclass expression")
    require(words.count("nextval") == 1, "Expected one nextval expression per VALUES row")
    require(len(expected_casts) == 24 and [v[0] for v in expected_casts] == list(range(1, 25)),
            "GDB CAST columns do not match 1..24")
    require([v[1] for v in expected_casts] == TYPES, "Unexpected types in GDB CAST projection")
    require(casts(sql) == expected_casts and words.count("cast") == 24, "24 CAST types/aliases changed")
    for table, names, prefix in (("df_result", PARENT, "r_"), ("df_conv", CHILD, "c_")):
        columns, projections = insert_projection(sql, table)
        require(columns == names, table + ": INSERT column order differs")
        require(projections == ["rc_sys_id"] + [prefix + name for name in names[1:]],
                table + ": SELECT/INSERT projection mismatch")
    flat = plain(sql)
    require(re.search(r"from data_with_ids returning sys_id \) insert into", flat),
            "Parent INSERT must return sys_id")
    require(re.search(r"join insert_result as r on r \. sys_id = d \. rc_sys_id", flat),
            "Child INSERT must join the parent's RETURNING sys_id")
    cases = json.loads(dataset_path.read_text(encoding="utf-8"))["cases"]
    rows = prepared_rows(sql)
    require(len(cases) == len(rows) == 25, "Expected 25 dataset cases and VALUES rows")
    previous = 0
    for case, (row, start, end) in zip(cases, rows):
        label = case["id"]
        require(len(row) == 24, label + ": VALUES row does not contain 24 expressions")
        require(canonical(row[0]) == canonical('(SELECT "ses_uid" FROM latest_session)'),
                label + ": ses_uid must use the selected latest session")
        require([canonical(x) for x in row[1:11]] == [canonical(x) for x in template[1:11]],
                label + ": ten remaining GDB template expressions changed")
        require([Decimal(x) for x in row[12:21]] == list(map(Decimal, (0, 360, 0, 0, 1, 1, 8, 1, 361))),
                label + ": bearing/angle/step/dimension metadata differs")
        values = [f32(v) for v in case["unpacked"]]
        require(len(values) == 361 and float_bits(values[0]) == float_bits(values[-1]), label + ": closure differs")
        require(all(math.isfinite(v) and 0 <= v <= 100 for v in values), label + ": invalid source value")
        pooled = [max(values[i * 360 // 100:(i + 1) * 360 // 100]) for i in range(100)]
        require([float_bits(v) for v in pooled] == [float_bits(v) for v in case["sparkline"]["input"]],
                label + ": maxPool100 mismatch")
        comments = sql[previous:start]
        require(case["id"] in comments and case["name"] in comments, label + ": missing case comment")
        for key, expression, bits, source_values, count, byte_count in (
                ("normal", row[23], 8, values, 361, 362),
                ("sparkline", row[11], 5, pooled, 100, 64)):
            payload, actual = case[key], decode_bytes(expression)
            require(actual == bytes.fromhex(payload["hex"] + "00"), label + ": extra padding is not exactly 00")
            require(len(actual) == byte_count and actual == bit_oracle(source_values, bits),
                    label + ": independently packed bytes differ")
            require(float_bits(min(source_values)) == float_bits(payload["min"])
                    and float_bits(max(source_values)) == float_bits(payload["max"]), label + ": invalid extrema")
            m = re.search(r"--\s*" + key + r":\s*count=(\d+),\s*bits=(\d+),\s*bytes=(\d+),\s*min=(" + NUMBER
                          + r"),\s*max=(" + NUMBER + r")", comments)
            require(m is not None, label + ": missing " + key + " metadata comment")
            require(tuple(map(int, m.group(1, 2, 3))) == (count, bits, byte_count), label + ": wrong comment lengths")
            require(float_bits(m.group(4)) == float_bits(payload["min"])
                    and float_bits(m.group(5)) == float_bits(payload["max"]), label + ": wrong comment extrema")
        require(float_bits(row[21]) == float_bits(case["normal"]["min"])
                and float_bits(row[22]) == float_bits(case["normal"]["max"]), label + ": conv_min/max mismatch")
        previous = end
    return cases, template, {"status": "passed", "values_rows": 25, "expressions_per_row": 24,
                             "unchanged_template_fields": 10, "explicit_casts": 24,
                             "gdb_template_origin": template_origin,
                             "session_selection": "public.worksession: greatest non-null begtime, then greatest ses_uid",
                             "session_check": "clear exception when no non-null begtime exists",
                             "isolation_level": "REPEATABLE READ",
                             "independent_byte_oracle_blobs": 50, "normal_bytes": 362, "sparkline_bytes": 64}


def expected_template(template):
    values = {"utime": int(template[1]), "freq": int(template[2])}
    for i, name in enumerate(PARENT[4:9], 3):
        require(re.fullmatch(NUMBER, template[i]), "Invalid numeric template field")
        values[name] = f32(template[i])
    for i, name in ((8, "lat"), (9, "lon")):
        m = re.fullmatch(r"radians\s*\(\s*(" + NUMBER + r")\s*\)", template[i], re.I)
        require(m is not None, "Expected radians() template coordinate")
        values[name] = math.radians(float(m.group(1)))
    values["sysname"] = literal(template[10])
    return values


def postgres_checks(pg_bin, sql_path, cases, template, require_version):
    for name in ("initdb", "pg_ctl", "psql"):
        require((pg_bin / name).is_file(), "Missing PostgreSQL executable: " + name)
    expected = expected_template(template)
    env = {key: value for key, value in os.environ.items() if not key.startswith("PG")}
    env.update({"LC_ALL": "C", "TZ": "UTC"})
    # Before PostgreSQL 12, float output defaults to fewer significant digits.
    # Read back exact float32/float64 values instead of comparing rounded text.
    env["PGOPTIONS"] = "-c extra_float_digits=3"

    def run(args, *, check=True):
        completed = subprocess.run(list(map(str, args)), text=True, capture_output=True, env=env, timeout=45)
        require(not check or completed.returncode == 0,
                "Command failed: " + str(args[0]) + "\n" + completed.stdout[-3000:] + completed.stderr[-5000:])
        return completed

    with tempfile.TemporaryDirectory(prefix="gdb-dataset-", dir="/private/tmp") as temp:
        directory, attempted = Path(temp), False
        cluster, socket = directory / "cluster", directory / "socket"
        socket.mkdir(mode=0o700)
        psql = [pg_bin / "psql", "-X", "-A", "-t", "-h", socket, "-p", "5432",
                "-U", "gdb_dataset_test", "-d", "postgres", "-v", "ON_ERROR_STOP=1"]

        def query(text):
            return run(psql + ["-c", text]).stdout.strip()

        def fetch():
            return json.loads(query("SELECT coalesce(json_agg(row_to_json(t)), '[]'::json) FROM (SELECT "
                + ", ".join("r." + name for name in PARENT[:-1])
                + ", encode(r.sparkline_conv,'hex') AS sparkline_hex, "
                + ", ".join("c." + name for name in CHILD[1:-1])
                + ", encode(c.conv,'hex') AS conv_hex FROM public.df_result r JOIN public.df_conv c USING(sys_id) ORDER BY r.sys_id) t"))

        lookup = {c["normal"]["hex"] + "00": c for c in cases}
        require(len(lookup) == 25, "Expected distinct normal blobs for unambiguous case mapping")

        def verify_rows(rows, copies, expected_sessions):
            require(len(rows) == 25 * copies, "Wrong number of linked rows")
            require(len({row["sys_id"] for row in rows}) == len(rows), "Duplicate sys_id")
            require(json.loads(query("SELECT json_build_array((SELECT count(*) FROM df_result), (SELECT count(*) FROM df_conv))"))
                    == [25 * copies, 25 * copies], "Parent/child row counts differ")
            counts, mapping = Counter(), {}
            for row in rows:
                case = lookup.get(row["conv_hex"])
                require(case is not None, "Unknown stored convolution")
                counts[case["id"]] += 1
                mapping.setdefault(case["id"], []).append(row["sys_id"])
                require(row["sparkline_hex"] == case["sparkline"]["hex"] + "00", "Wrong linked sparkline")
                require(row["ses_uid"] == expected_sessions.get(row["sys_id"]),
                        "ses_uid: persisted session is not the latest selected session for its batch")
                for name, value in expected.items():
                    if name in ("dirh", "dirv", "std_dev", "pwr", "qual"):
                        require(float_bits(row[name]) == float_bits(value), name + ": persisted real differs")
                    elif name in ("lat", "lon"):
                        require(math.isclose(row[name], value, rel_tol=0, abs_tol=2e-15), name + ": coordinate differs")
                    else:
                        require(row[name] == value, name + ": persisted template differs")
                for name, value in zip(CHILD[1:10], (0, 360, 0, 0, 1, 1, 8, 1, 361)):
                    require(Decimal(str(row[name])) == Decimal(value), name + ": persisted metadata differs")
                for name, key in (("conv_min", "min"), ("conv_max", "max")):
                    require(float_bits(row[name]) == float_bits(case["normal"][key]), name + ": persisted real differs")
            require(counts == Counter({c["id"]: copies for c in cases}), "Case multiplicity differs")
            return mapping

        try:
            run([pg_bin / "initdb", "-D", cluster, "--no-locale", "--encoding=UTF8", "--auth=trust", "--username=gdb_dataset_test"])
            options = shlex.join(["-F", "-c", "listen_addresses=", "-k", str(socket), "-p", "5432"])
            attempted = True
            run([pg_bin / "pg_ctl", "-D", cluster, "-l", directory / "server.log", "-o", options, "-w", "-t", "30", "start"])
            version = query("SHOW server_version")
            require(version.startswith(require_version + "."),
                    "Expected PostgreSQL " + require_version + ", got " + version)
            source_types = ["double precision" if t == "doubleprecision" else "character varying(20)"
                            if t == "charactervarying(20)" else t for t in TYPES]
            parent_def = ["sys_id bigint PRIMARY KEY"] + [name + " " + typ for name, typ in zip(PARENT[1:], source_types[:12])]
            parent_def += ["FOREIGN KEY(ses_uid) REFERENCES public.worksession(ses_uid)", "CHECK(octet_length(sparkline_conv) = 64)"]
            child_def = ["sys_id bigint PRIMARY KEY REFERENCES df_result(sys_id)"] + [name + " " + typ for name, typ in zip(CHILD[1:], source_types[12:])]
            child_def += ["CHECK(octet_length(conv) = 362)"]
            query("CREATE TABLE public.worksession(ses_uid uuid PRIMARY KEY, begtime bigint); "
                  "CREATE SEQUENCE df_result_gen; CREATE TABLE public.df_result(" + ", ".join(parent_def)
                  + "); CREATE TABLE public.df_conv(" + ", ".join(child_def) + ");")

            def verify_missing_session(scenario):
                failed = run(psql + ["-f", sql_path], check=False)
                require(failed.returncode != 0 and SESSION_ERROR in failed.stderr,
                        scenario + ": missing the clear no-session error")
                require(json.loads(query("SELECT json_build_array((SELECT count(*) FROM df_result), "
                                         "(SELECT count(*) FROM df_conv))")) == [0, 0],
                        scenario + ": failed session selection left inserted rows")
                return {"status": "passed", "parent_rows": 0, "child_rows": 0, "error": SESSION_ERROR}

            empty_session_check = verify_missing_session("empty worksession")
            null_session = "ffffffff-ffff-ffff-ffff-ffffffffffff"
            query("INSERT INTO public.worksession VALUES ('" + null_session + "', NULL)")
            null_session_check = verify_missing_session("all begtime values NULL")
            older_session = "10000000-0000-0000-0000-000000000001"
            tied_session = "20000000-0000-0000-0000-000000000001"
            chosen_session = "30000000-0000-0000-0000-000000000001"
            next_session = "00000000-0000-0000-0000-000000000001"
            # Insert out of order: choose by begtime, break its tie by UUID, and
            # ignore the largest UUID because its begtime is NULL.
            query("INSERT INTO public.worksession VALUES ('" + chosen_session + "', 200), ('"
                  + older_session + "', 100), ('" + tied_session + "', 200)")
            run(psql + ["-f", sql_path])
            first_rows = fetch()
            first_sessions = {row["sys_id"]: chosen_session for row in first_rows}
            first_mapping = verify_rows(first_rows, 1, first_sessions)
            query("INSERT INTO public.worksession VALUES ('" + next_session + "', 300)")
            run(psql + ["-f", sql_path])
            repeated_rows = fetch()
            repeated_sessions = {row["sys_id"]: first_sessions.get(row["sys_id"], next_session)
                                 for row in repeated_rows}
            repeated_mapping = verify_rows(repeated_rows, 2, repeated_sessions)
            require(all(set(ids).issubset(repeated_mapping[key]) for key, ids in first_mapping.items()),
                    "Second run changed first-run IDs")
            query("TRUNCATE TABLE df_conv, df_result; ALTER TABLE df_conv ADD CONSTRAINT test_reject_last_conv "
                  "CHECK(conv <> decode('" + cases[-1]["normal"]["hex"] + "00', 'hex'));")
            failed = run(psql + ["-f", sql_path], check=False)
            require(failed.returncode != 0 and "test_reject_last_conv" in failed.stderr,
                    "Expected the injected final-case CHECK violation")
            require(json.loads(query("SELECT json_build_array((SELECT count(*) FROM df_result), (SELECT count(*) FROM df_conv))"))
                    == [0, 0], "Failed transaction left parent or child rows")
            result = {"status": "passed", "server_version": version, "transport": "private Unix socket; TCP disabled",
                      "fixture_only": True, "schema_origin": "24 explicit CAST types from GDB query",
                      "foreign_keys": ["df_result.ses_uid -> public.worksession.ses_uid", "df_conv.sys_id -> df_result.sys_id"],
                      "session_selection": {"status": "passed", "seed_order_unsorted": True,
                                            "tie_broken_by_ses_uid_desc": True, "null_begtime_ignored": True,
                                            "gdb_session_replaced": True, "new_latest_session_selected_on_repeat": True,
                                            "first_session": chosen_session, "repeat_session": next_session,
                                            "empty_worksession": empty_session_check,
                                            "only_null_begtime": null_session_check},
                      "first_execution": {"parent_rows": 25, "child_rows": 25, "ses_uid": chosen_session,
                                          "case_sys_ids": first_mapping},
                      "repeat_execution": {"parent_rows": 50, "child_rows": 50, "new_batch_ses_uid": next_session,
                                           "case_sys_ids": repeated_mapping},
                      "atomic_failure": {"injected_constraint": "test_reject_last_conv", "parent_rows": 0, "child_rows": 0,
                                         "sequence_values_are_not_rolled_back": True},
                      "working_database_checked": False,
                      "limits": "Unknown constraints, custom domains and triggers of the working database are not reproduced."}
        finally:
            if attempted:
                # Also stop a server that started before pg_ctl reported a later error.
                status = run([pg_bin / "pg_ctl", "-D", cluster, "status"], check=False)
                if status.returncode == 0:
                    run([pg_bin / "pg_ctl", "-D", cluster, "-m", "immediate", "-w", "-t", "30", "stop"])
        result["temporary_cluster_stopped_and_removed"] = True
    return result


def main():
    base = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--static-only", action="store_true")
    parser.add_argument("--source", type=Path, default=Path("/Volumes/LE_FLASHKA/Projects/query_from_gdb.txt"))
    parser.add_argument("--reference", type=Path, default=base / "gdb-input-reference.json",
                        help="Historical SQL template reference used only if the original GDB file is unavailable")
    parser.add_argument("--dataset", type=Path, default=base / "data.json")
    parser.add_argument("--sql", type=Path, default=base / "insert-dataset-from-gdb.sql")
    parser.add_argument("--pg-bin", type=Path, required=False,
                        help="Path to the PostgreSQL 9.4 bin directory (required for full verification)")
    parser.add_argument("--require-version", default="9.4",
                        help="Required server version prefix; defaults to the target PostgreSQL 9.4")
    args = parser.parse_args()
    source_path = args.source.resolve()
    paths = {"dataset": args.dataset.resolve(), "sql": args.sql.resolve(), "reference": args.reference.resolve()}
    if source_path.is_file():
        paths["gdb_source"] = source_path
        original_source = {"path": str(source_path), "available": True, "sha256": digest(source_path),
                           "hash_origin": "read in this verification"}
    else:
        reference = json.loads(paths["reference"].read_text(encoding="utf-8"))
        original_source = {**reference["original_gdb_source"], "available": False,
                           "hash_origin": "earlier successful verification; raw GDB file unavailable now"}
    hashes = {key: {"path": str(path), "sha256": digest(path)} for key, path in paths.items()}
    cases, template, static = static_checks(source_path, paths["dataset"], paths["sql"], paths["reference"])
    if args.static_only:
        print(json.dumps({"static_checks": static, "original_gdb_source": original_source,
                          "postgres_checks": "not run", "receipt_written": False}, ensure_ascii=False, indent=2))
        return
    require(args.pg_bin is not None, "Full verification requires --pg-bin pointing to PostgreSQL 9.4 binaries")
    postgres = postgres_checks(args.pg_bin.resolve(), paths["sql"], cases, template, args.require_version)
    require(all(digest(path) == hashes[key]["sha256"] for key, path in paths.items()), "Input changed during verification")
    receipt = {"status": "passed", "verified_at_utc": datetime.now(timezone.utc).isoformat(), "inputs": hashes,
               "original_gdb_source": original_source,
               "static_checks": static, "postgres_checks": postgres}
    destination = base / "gdb-insert-verification.json"
    destination.write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": "passed", "receipt": str(destination), "static_checks": static,
                      "postgres_server": postgres["server_version"], "initial_pairs": 25, "repeated_pairs": 50,
                      "failed_transaction_rows": 0, "temporary_cluster_stopped_and_removed": True}, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    try:
        main()
    except (VerificationError, OSError, ValueError, subprocess.TimeoutExpired) as exc:
        print("VERIFICATION FAILED: " + str(exc), file=sys.stderr)
        sys.exit(1)
