#!/usr/bin/env python3
"""Independently verify generated convolution data and all static exports.

Uses only Python's standard library. Does not call the generator/VectorPacker,
compile code, execute SQL or execute the viewer's JavaScript.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
import re
import struct
import sys


class VerificationError(Exception):
    pass


def require(condition: bool, message: str) -> None:
    if not condition:
        raise VerificationError(message)


def f32(value: float) -> float:
    return struct.unpack("<f", struct.pack("<f", float(value)))[0]


def f32_bytes(value: float) -> bytes:
    return struct.pack("<f", float(value))


def float_array(values, expected_count: int, label: str) -> list[float]:
    require(isinstance(values, list) and len(values) == expected_count,
            f"{label}: expected {expected_count} values")
    require(all(isinstance(v, (int, float)) and not isinstance(v, bool)
                and math.isfinite(v) for v in values), f"{label}: nonfinite/non-numeric value")
    return [f32(v) for v in values]


def same_floats(actual, expected, label: str) -> None:
    require(len(actual) == len(expected), f"{label}: length mismatch")
    for i, (left, right) in enumerate(zip(actual, expected)):
        require(f32_bytes(left) == f32_bytes(right),
                f"{label}[{i}]: float32 mismatch ({left!r} != {right!r})")


def close_number(actual, expected: float, label: str) -> None:
    require(isinstance(actual, (int, float)) and math.isfinite(actual)
            and math.isclose(actual, expected, rel_tol=1e-13, abs_tol=2e-14),
            f"{label}: {actual!r} != {expected!r}")


def verify_encoding(payload, values: list[float], bits: int, label: str) -> dict:
    count = len(values)
    byte_count = (count * bits + 7) // 8
    padding = byte_count * 8 - count * bits
    for key, expected in {"count": count, "bits_per_value": bits,
                          "byte_count": byte_count, "padding_bits": padding}.items():
        require(payload.get(key) == expected, f"{label}.{key}: expected {expected}")
    low, high = min(values), max(values)
    for key, value in (("min", low), ("max", high)):
        require(f32_bytes(payload[key]) == f32_bytes(value), f"{label}.{key}: wrong input extrema")
    text = payload.get("hex")
    require(isinstance(text, str) and re.fullmatch(r"[0-9a-f]+", text) is not None,
            f"{label}: expected lowercase hexadecimal bytes")
    actual_bytes = bytes.fromhex(text)
    require(len(actual_bytes) == byte_count, f"{label}: hex length mismatch")
    if padding:
        require(actual_bytes[-1] >> (8 - padding) == 0, f"{label}: nonzero padding")

    # Separate quantizer plus one-bit-at-a-time oracle; no fits/tail branches.
    max_code = (1 << bits) - 1
    codes = [0 if low == high else int(((value - low) / (high - low)) * max_code)
             for value in values]
    require(all(0 <= code <= max_code for code in codes), f"{label}: out-of-range code")
    oracle = bytearray(byte_count)
    for index, code in enumerate(codes):
        for bit in range(bits):
            position = index * bits + bit
            oracle[position // 8] |= ((code >> bit) & 1) << (position % 8)
    require(actual_bytes == bytes(oracle), f"{label}: packed bytes differ from independent oracle")

    # Read independently from the exported bytes, then reproduce float decoder
    # arithmetic: max-min is float32, arithmetic with position is double.
    decoded = []
    float_range = f32(high - low)
    for index in range(count):
        code = 0
        for bit in range(bits):
            position = index * bits + bit
            code |= ((actual_bytes[position // 8] >> (position % 8)) & 1) << bit
        value = low if low == high else f32((code / max_code) * float_range + low)
        decoded.append(max(low, min(high, value)))
    exported = float_array(payload["decoded"], count, label + ".decoded")
    same_floats(exported, decoded, label + ".decoded")
    errors = [restored - original for restored, original in zip(decoded, values)]
    maximum = max(map(abs, errors))
    rmse = math.sqrt(sum(error * error for error in errors) / count)
    step = (high - low) / max_code
    for key, expected in (("quantization_step", step), ("max_abs_error", maximum), ("rmse", rmse)):
        close_number(payload[key], expected, label + "." + key)
    scale = max(abs(low), abs(high), 1.0)
    float_ulp = 2.0 ** (math.floor(math.log2(scale)) - 23)
    require(maximum <= step + 4 * float_ulp, f"{label}: quantization error exceeds one step plus float roundoff")
    return {"values": count, "bytes": byte_count}


NUMBER = r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"


def number_list(text: str, label: str) -> list[float]:
    parts = text.split(",")
    if parts and not parts[-1].strip():
        parts.pop()
    result = []
    for part in parts:
        token = part.strip()
        require(re.fullmatch(NUMBER + r"[fF]?", token) is not None,
                f"{label}: invalid numeric literal {token!r}")
        result.append(f32(float(re.sub(r"[fF]$", "", token))))
    return result


def bytea_expression(text: str, label: str) -> str:
    found = re.fullmatch(r"\s*DECODE\s*\(\s*'([0-9a-fA-F]+)'\s*,\s*'hex'\s*\)\s*;?\s*",
                         text, re.IGNORECASE)
    require(found is not None, f"{label}: expected DECODE('hex-string', 'hex')")
    return found.group(1).lower()


def verify_header(path: Path, cases: list) -> None:
    text = path.read_text(encoding="utf-8")
    boundaries = list(re.finditer(r"\bnamespace\s+(case_\d{2})\s*\{", text))
    require([m.group(1) for m in boundaries] == [f"case_{i:02}" for i in range(1, 26)],
            "C++: expected namespaces case_01..case_25 in order")
    for index, (boundary, case) in enumerate(zip(boundaries, cases)):
        block = text[boundary.end():boundaries[index + 1].start() if index + 1 < len(boundaries) else len(text)]
        for name, values in (("unpackedConv", case["unpacked"]),
                             ("sparklineUnpackedConv", case["sparkline"]["input"])):
            match = re.search(r"\binline\s+const\s+std::vector\s*<\s*float\s*>\s+" + name
                              + r"\s*=\s*\{([^}]*)\}\s*;", block, re.DOTALL)
            require(match is not None, f"C++ {case['id']}: missing {name} vector")
            same_floats(number_list(match.group(1), name), values, "C++ " + case["id"] + "." + name)
        for prefix, payload in (("normal", case["normal"]), ("sparkline", case["sparkline"])):
            metadata = re.search(r"\b" + prefix + r"Metadata\s*\{([^}]*)\}\s*;", block)
            require(metadata is not None, f"C++ {case['id']}: missing {prefix}Metadata")
            parts = [part.strip() for part in metadata.group(1).split(",")]
            require(len(parts) == 7, f"C++ {case['id']}: invalid {prefix}Metadata")
            for position, key in enumerate(("count", "bits_per_value", "byte_count", "padding_bits")):
                require(parts[position] == str(payload[key]), f"C++ {case['id']}: metadata {key} differs")
            for position, key in ((4, "min"), (5, "max")):
                require(re.fullmatch(NUMBER + r"[fF]", parts[position]) is not None,
                        f"C++ {case['id']}: invalid float metadata {key}")
                require(f32_bytes(float(parts[position][:-1])) == f32_bytes(payload[key]),
                        f"C++ {case['id']}: metadata {key} differs")
            require(re.fullmatch(NUMBER, parts[6]) is not None, "C++: invalid quantization step")
            close_number(float(parts[6]), payload["quantization_step"], "C++ quantization step")
            name = prefix + "Hex"
            match = re.search(r"\b" + name + r"\s*=\s*\"([0-9a-fA-F]+)\"\s*;", block)
            require(match is not None and match.group(1).lower() == payload["hex"],
                    f"C++ {case['id']}: {name} differs")
            name = prefix + "PostgresBytea"
            match = re.search(r"\b" + name + r'\s*=\s*R"(?P<tag>[A-Za-z0-9_]*)\((?P<body>.*?)\)(?P=tag)"\s*;',
                              block, re.DOTALL)
            require(match is not None, f"C++ {case['id']}: missing raw SQL string {name}")
            require(bytea_expression(match.group("body"), name) == payload["hex"],
                    f"C++ {case['id']}: {name} differs")


def split_sql_fields(text: str) -> list[str]:
    """Split a VALUES row at commas outside strings, arrays and calls."""
    fields, start, nesting, quote, i = [], 0, 0, False, 0
    while i < len(text):
        ch = text[i]
        if quote:
            if ch == "'":
                if i + 1 < len(text) and text[i + 1] == "'":
                    i += 2
                    continue
                quote = False
        elif ch == "'":
            quote = True
        elif ch in "([":
            nesting += 1
        elif ch in ")]":
            nesting -= 1
        elif ch == "," and nesting == 0:
            fields.append(text[start:i].strip())
            start = i + 1
        require(nesting >= 0, "SQL: unbalanced brackets")
        i += 1
    require(not quote and nesting == 0, "SQL: unbalanced field syntax")
    fields.append(text[start:].strip())
    return fields


def sql_string(text: str) -> str:
    require(re.fullmatch(r"'(?:[^']|'')*'", text, re.DOTALL) is not None,
            f"SQL: invalid text literal {text[:50]!r}")
    return text[1:-1].replace("''", "'")


def sql_array(text: str, label: str) -> list[float]:
    match = re.fullmatch(r"ARRAY\s*\[(.*)\]\s*::\s*real\s*\[\s*\]", text, re.DOTALL | re.IGNORECASE)
    require(match is not None, f"{label}: expected ARRAY[...]::real[]")
    return number_list(match.group(1), label)


def verify_sql(path: Path, cases: list) -> None:
    text = path.read_text(encoding="utf-8")
    # Export comments use -- at the beginning of a line; preserve strings intact.
    text = re.sub(r"(?m)^\s*--[^\n]*", "", text)
    header = re.search(r"\bWITH\s+[A-Za-z_]\w*\s*\((.*?)\)\s+AS\s*\(\s*VALUES\s*", text,
                       re.DOTALL | re.IGNORECASE)
    require(header is not None, "SQL: missing named VALUES CTE")
    fields = [part.strip() for part in header.group(1).split(",")]
    expected_fields = ["case_id", "name", "unpacked_conv", "normal_data", "normal_count", "normal_bits",
                       "normal_min", "normal_max", "sparkline_unpacked_conv", "sparkline_data",
                       "sparkline_count", "sparkline_bits", "sparkline_min", "sparkline_max"]
    require(fields == expected_fields, "SQL: CTE fields differ from the documented export schema")
    remaining = text[header.end():]
    # Extract outer row parentheses, preserving all nested function calls.
    rows, pos = [], 0
    while True:
        while pos < len(remaining) and remaining[pos].isspace():
            pos += 1
        require(pos < len(remaining), "SQL: unterminated CTE")
        if remaining[pos] == ")":
            break
        require(remaining[pos] == "(", "SQL: expected VALUES row")
        start, depth, quote, pos = pos + 1, 1, False, pos + 1
        while pos < len(remaining) and depth:
            ch = remaining[pos]
            if quote:
                if ch == "'":
                    if pos + 1 < len(remaining) and remaining[pos + 1] == "'":
                        pos += 2
                        continue
                    quote = False
            elif ch == "'":
                quote = True
            elif ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
            pos += 1
        require(depth == 0 and not quote, "SQL: unterminated VALUES row")
        rows.append(split_sql_fields(remaining[start:pos - 1]))
        while pos < len(remaining) and remaining[pos].isspace():
            pos += 1
        if pos < len(remaining) and remaining[pos] == ",":
            pos += 1
        else:
            require(pos < len(remaining) and remaining[pos] == ")", "SQL: expected CTE closing parenthesis")
            break
    require(len(rows) == len(cases), "SQL: expected 25 rows")
    for row, case in zip(rows, cases):
        require(len(row) == len(fields), f"SQL {case['id']}: wrong column count")
        record = dict(zip(fields, row))
        require(sql_string(record["case_id"]) == case["id"], "SQL: wrong case ID/order")
        require(sql_string(record["name"]) == case["name"], f"SQL {case['id']}: name differs")
        same_floats(sql_array(record["unpacked_conv"], "SQL unpacked_conv"), case["unpacked"],
                    "SQL " + case["id"] + ".unpacked_conv")
        same_floats(sql_array(record["sparkline_unpacked_conv"], "SQL sparkline_unpacked_conv"),
                    case["sparkline"]["input"], "SQL " + case["id"] + ".sparkline_unpacked_conv")
        for prefix, payload in (("normal", case["normal"]), ("sparkline", case["sparkline"])):
            require(bytea_expression(record[prefix + "_data"], "SQL " + prefix) == payload["hex"],
                    f"SQL {case['id']}: {prefix} bytes differ")
            for key, expected in (("count", payload["count"]), ("bits", payload["bits_per_value"])):
                token = re.sub(r"::\s*smallint\s*$", "", record[prefix + "_" + key], flags=re.IGNORECASE).strip()
                require(token == str(expected),
                        f"SQL {case['id']}: {prefix}_{key} differs")
            for key in ("min", "max"):
                token = re.sub(r"::\s*real\s*$", "", record[prefix + "_" + key], flags=re.IGNORECASE).strip()
                require(re.fullmatch(NUMBER, token) is not None, f"SQL: invalid {prefix}_{key}")
                require(f32_bytes(float(token)) == f32_bytes(payload[key]),
                        f"SQL {case['id']}: {prefix}_{key} differs")


def verify(directory: Path, checks: list[str]) -> dict:
    document = json.loads((directory / "data.json").read_text(encoding="utf-8"))
    require(document.get("format_version") == "vectorpacker-u8-lsb-v1", "wrong format version")
    expected_constants = {"angle_start_deg": 0, "angle_end_deg": 360, "angle_step_deg": 1,
                          "source_count": 361, "source_closed": True, "value_min_allowed": 0,
                          "value_max_allowed": 100, "sparkline_count": 100, "sparkline_closed": False,
                          "word_type": "uint8_t", "bit_order": "LSB-first",
                          "normalization": "per-input factual min/max; truncation toward zero"}
    for key, expected in expected_constants.items():
        require(document["constants"].get(key) == expected, f"constants.{key}: unexpected value")
    cases = document.get("cases")
    require(isinstance(cases, list) and len(cases) == 25, "expected exactly 25 cases")
    require(len({case["id"] for case in cases}) == 25, "case IDs are not unique")
    require(len({case["name"] for case in cases}) == 25, "case names are not unique")
    require([case["id"][:2] for case in cases] == [f"{i:02}" for i in range(1, 26)], "case IDs/order differ")
    checks.append("schema_constants_and_25_unique_cases")
    signatures = set()
    total_values = total_bytes = 0
    for case in cases:
        label = case["id"]
        source = float_array(case["unpacked"], 361, label + ".unpacked")
        require(all(0 <= v <= 100 for v in source), label + ": source outside 0..100")
        require(f32_bytes(source[0]) == f32_bytes(source[-1]), label + ": source is not closed")
        require(min(source) < max(source), label + ": constant source")
        signatures.add(b"".join(map(f32_bytes, source)))
        pooled, peaks, angles = [], [], []
        for i in range(100):
            begin, end = i * 360 // 100, (i + 1) * 360 // 100
            peak = max(range(begin, end), key=source.__getitem__)
            pooled.append(source[peak])
            peaks.append(peak)
            angles.append((begin + end - 1) / 2)
            expected_bin = {"start_index": begin, "end_index_exclusive": end,
                            "start_deg": begin, "end_deg": end, "peak_index": peak}
            require(case["sparkline"]["bins"][i] == expected_bin, f"{label}: pooling bin {i} differs")
        require(len(case["sparkline"]["bins"]) == 100, label + ": expected 100 pooling bins")
        require(case["sparkline"].get("closed") is False, label + ": sparkline closure flag differs")
        same_floats(float_array(case["sparkline"]["input"], 100, label + ".sparkline.input"), pooled,
                    label + ".sparkline.input")
        require(case["sparkline"]["angles_deg"] == angles, label + ": pooling positions differ")
        for kind, values, bits in (("normal", source, 8), ("sparkline", pooled, 5)):
            counts = verify_encoding(case[kind], values, bits, label + "." + kind)
            total_values += counts["values"]
            total_bytes += counts["bytes"]
        require(f32_bytes(case["normal"]["decoded"][0]) == f32_bytes(case["normal"]["decoded"][-1]),
                label + ": normal decoded source is not closed")
    require(len(signatures) == 25, "source shapes are not all distinct")
    checks.extend(["float32_sources_bounds_closure_and_distinctness", "independent_maxPool100_bins_peaks_and_angles",
                   "independent_quantization_and_bitwise_hex_oracle", "byte_counts_and_zero_padding",
                   "independent_float32_decode_and_error_metrics"])
    verify_header(directory / "convolutions.hpp", cases)
    checks.append("cpp_export_25_namespaces_vectors_metadata_hex_and_decode_strings")
    verify_sql(directory / "convolutions.sql", cases)
    checks.append("sql_export_25_ordered_rows_real_arrays_bytea_and_metadata")
    viewer = (directory / "viewer.html").read_text(encoding="utf-8")
    require("__DATASET_JSON__" not in viewer, "viewer: unreplaced data marker")
    matches = re.findall(r'<script\b[^>]*\bid=[\"\']dataset[\"\'][^>]*>(.*?)</script\s*>', viewer,
                         re.DOTALL | re.IGNORECASE)
    require(len(matches) == 1, "viewer: expected one embedded dataset")
    require(json.loads(matches[0]) == document, "viewer: embedded JSON differs from data.json")
    checks.append("viewer_static_embedded_payload_equals_all_25_cases")
    return {"status": "passed", "cases": len(cases), "encodings": len(cases) * 2,
            "encoded_values_checked": total_values, "packed_bytes_checked": total_bytes,
            "checks": checks, "scope": "stdlib static verification; no SQL execution, compilation, or browser execution"}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    checks = []
    try:
        result = verify(args.directory.resolve(), checks)
    except (VerificationError, OSError, ValueError, KeyError, IndexError, TypeError, OverflowError) as exc:
        print(json.dumps({"status": "failed", "error": str(exc), "checks_completed": checks}, ensure_ascii=False))
        return 1
    print(json.dumps(result, ensure_ascii=False, separators=(",", ":")))
    return 0


if __name__ == "__main__":
    sys.exit(main())
