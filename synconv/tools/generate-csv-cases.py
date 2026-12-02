"""Сборка и проверка примеров CSV из настоящего вывода synconv."""

from __future__ import annotations

import argparse
import hashlib
import math
import re
import shlex
import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEPTHS = (2, 3, 4, 5, 6, 7, 8, 16, 32)
STEPS = (1, 0.5, 0.25, 0.1)
EXAMPLE_CONFIG = """bounds=[120,240,-45,45]
steps=[1,1]
bits=8
peak=["triangle",150,-20,70,8]
noise=[]
"""


@dataclass
class Case:
    name: str
    title: str
    args: str
    setup: str | None = None
    overrides: str = ""


def corpus():
    groups = []

    local = "--bounds 162 192 -12 12"
    base = f"{local} -p gauss 176 2 44 3 -n normal 3 1 --seed 42"
    groups.append(("TOML и командная строка", [
        Case("config-user-peak", "Команда с --peak заменяет треугольный пик из config.toml гауссовым.",
             "--bounds 120 240 -45 45 --peak gauss 180 0 20 20",
             "example", "--peak gauss 180 0 20 20"),
        Case("config-no-edits", "Пик и шум целиком заданы через create-config.", base, base),
        Case("config-bits", "У конфига переопределена только разрядность.", base + " --bits 3", base, "--bits 3"),
        Case("config-noise", "Равномерный шум из командной строки заменяет нормальный из TOML.",
             f"{local} -p gauss 176 2 44 3 -n uniform -4 4 --seed 42", base, "--noise uniform -4 4"),
        Case("config-seed", "Нулевой seed задан в командной строке поверх seed=42.",
             f"{local} -p gauss 176 2 44 3 -n normal 3 1 --seed 0", base, "--seed 0"),
        Case("config-bounds", "Границы из CLI обрезают окно вокруг пика из TOML.",
             "--bounds 174 181 0 7 -p gauss 176 2 44 3 -n normal 3 1 --seed 42",
             base, "--bounds 174 181 0 7"),
        Case("config-steps", "Разные шаги по азимуту и углу места поверх настроек TOML.",
             base + " --steps 0.5 0.25", base, "--steps 0.5 0.25"),
        Case("config-two-peaks", "Два пика в CLI заменяют список пиков из TOML.",
             f"{local} -p triangle 171 4 31 4.3 -p rectangle 183 -6 19 3.2 -n normal 3 1 --seed 42",
             base, "-p triangle 171 4 31 4.3 -p rectangle 183 -6 19 3.2"),
        Case("config-empty", "Конфиг с пустыми пиками и шумом даёт нулевое поле.",
             local, local),
        Case("config-many", "Из TOML читаются два пика, два шума и верхняя граница seed.",
             f"{local} -p gauss 171 5 20 3 -p triangle 181 -3 35 4.7 -n uniform 1 2 -n normal 1 0.5 --seed 4294967295",
             f"{local} -p gauss 171 5 20 3 -p triangle 181 -3 35 4.7 -n uniform 1 2 -n normal 1 0.5 --seed 4294967295"),
    ]))

    field = "--bounds 110 126 -4 4 -p triangle 115 1 82 6.3 -p gauss 122 -2 28 2.3"
    groups.append(("Разрядность и упаковка", [
        Case(f"packing-{bits}bit", f"Одинаковые два пика, {bits} бит на отсчёт, сетка 17 × 9.",
             f"{field} --bits {bits}") for bits in DEPTHS
    ] + [Case("packing-word-exact", "Ровно 32 отсчёта по 5 бит занимают пять полных слов.",
              "--bounds 0 31 0 0 -p gauss 17 0 72 5.25 --bits 5")]))

    groups.append(("Все сочетания шагов по двум осям", [
        Case(f"grid-h{h:g}-v{v:g}", f"Шаг по азимуту {h:g}°, по углу места {v:g}°. Центр между узлами.",
             f"--bounds 81 87 12 16 --steps {h:g} {v:g} -p gauss 84.15 14.35 58 0.65 --bits 7")
        for h in STEPS for v in STEPS
    ]))

    groups.append(("Точки, срезы и края карты", [
        Case("one-point-lit", "Одна точка точно в центре пика.", "--bounds 270 270 -8 -8 -p gauss 270 -8 16 1"),
        Case("one-point-dark", "Одна точка за пределами треугольного пика.", "--bounds 91 91 -2 -2 -p triangle 100 8 16 1"),
        Case("one-row-equator", "Весь экватор с пиком, пересекающим азимут 0°.", "--bounds 0 360 0 0 -p gauss 356 0 51 12"),
        Case("one-row-fine", "3601 отсчёт одного кольца при шаге 0,1°.", "--bounds 0 360 23 23 --steps 0.1 1 -p triangle 48 23 44 3.2 --bits 5"),
        Case("one-column-meridian", "Меридиан от южного до северного полюса.", "--bounds 18 18 -90 90 -p gauss 18 45 56 21"),
        Case("one-column-fine", "1801 отсчёт от полюса до полюса.", "--bounds 230 230 -90 90 --steps 1 0.1 -p gauss 229.5 -21 95 7 --bits 4"),
        Case("two-by-two", "Четыре угла ячейки с тремя разными значениями.", "--bounds 81 82 -1 0 -p triangle 81 -1 80 3.4"),
        Case("north-pole-row", "На северном полюсе шум один и тот же при любом азимуте.", "--bounds 0 360 90 90 -n uniform 1 10 --seed 92"),
        Case("south-pole-row", "На южном полюсе пик виден сразу на всех азимутах.", "--bounds 10 82 -90 -90 --steps 0.25 1 -p rectangle 189 -90 22 0.15"),
        Case("cropped-half", "Центр гауссова пика лежит на краю окна.", "--bounds 180 205 0 20 -p gauss 180 0 40 4"),
    ]))

    shapes = [("gauss", "Гауссов пик"), ("triangle", "Треугольный пик"), ("rectangle", "Прямоугольный пик")]
    widths = [("subcell", 0.03), ("narrow", 1.2), ("medium", 3.8), ("broad", 22.5), ("hemisphere", 170.5)]
    single_peaks = []
    for (shape, label), amplitude in zip(shapes, (65, 63, 61)):
        for tag, width in widths:
            window = "0 360 -2 2" if tag == "hemisphere" else "143 167 -12 12"
            single_peaks.append(Case(f"{shape}-{tag}", f"{label}, ширина {width:g}°.",
                                     f"--bounds {window} -p {shape} 155 0 {amplitude} {width:g} --bits 16"))
    groups.append(("Форма и ширина одиночного пика", single_peaks))

    def scenarios(group, rows):
        groups.append((group, [Case(*row) for row in rows]))

    scenarios("Наложение и положение пиков", [
        ("two-resolved", "Два раздельных гауссовых пика.", "--bounds 20 76 -15 15 -p gauss 32 7 56 3 -p gauss 64 -6 33 5"),
        ("two-blended", "Соседние гауссовы пики сливаются.", "--bounds 75 105 -14 14 -p gauss 86 0 66 5 -p gauss 92 1 38 4"),
        ("same-center", "Три формы в общей точке, сумма выше 100.", "--bounds 25 55 5 25 -p gauss 40 15 58 3 -p triangle 40 15 49 5.4 -p rectangle 40 15 25 2.3"),
        ("unequal-pair", "Слабый пик рядом с сильным, 16 бит.", "--bounds 30 66 -9 9 -p gauss 38 2 0.7 2 -p gauss 57 -1 98 2 --bits 16"),
        ("flat-with-top", "Гауссов пик выступает из плоской площадки.", "--bounds 34 64 -14 14 -p rectangle 49 0 24 8.4 -p gauss 50 2 42 2"),
        ("four-corners", "Четыре пика на разных углах окна.", "--bounds 20 40 -10 10 -p gauss 20 10 40 3 -p triangle 40 10 29 5.2 -p rectangle 40 -10 19 4.3 -p gauss 20 -10 55 4"),
        ("peak-outside", "В окно попал только склон пика.", "--bounds 300 324 -12 12 -p gauss 332 0 90 9"),
        ("between-nodes", "Узкий гауссов пик находится между четырьмя отсчётами.", "--bounds 33 45 -6 6 -p gauss 39.5 0.5 62 0.55 --bits 7"),
        ("diagonal-ridge", "Цепочка перекрывающихся пиков по диагонали.", "--bounds 150 180 -15 15 " + " ".join(f"-p gauss {155+i*4} {-10+i*4} {32+i*5} 3.5" for i in range(6))),
        ("double-plateau", "Две частично перекрывающиеся площадки.", "--bounds 47 73 6 28 -p rectangle 55 16 27 6.1 -p rectangle 62 19 31 5.1"),
    ])

    noisy_grid = "--bounds 60 100 -15 15 "
    noise = [
        ("normal-positive", "Нормальный шум с положительным средним.", "-n normal 10 2 --seed 41"),
        ("normal-centered", "Нормальный шум вокруг нуля после взятия модуля.", "-n normal 0 4 --seed 42"),
        ("normal-negative", "Нормальный шум с отрицательным средним.", "-n normal -8 3 --seed 43"),
        ("uniform-positive", "Равномерный фон от 2 до 9.", "-n uniform 2 9 --seed 44"),
        ("uniform-negative", "Равномерный фон полностью ниже нуля до взятия модуля.", "-n uniform -12 -2 --seed 45"),
        ("uniform-signed", "Равномерный шум по обе стороны нуля.", "-n uniform -6 12 --seed 46"),
        ("noise-mixture", "Сумма двух различных распределений.", "-n normal 4 2 -n uniform 0 5 --seed 47"),
        ("noise-drowns-peak", "Слабый пик в сильном шуме.", "-n normal 20 8 -p gauss 80 0 4 1.5 --seed 48"),
        ("seed-zero", "Равномерный шум с seed=0.", "-n uniform 1 12 --seed 0"),
        ("seed-largest", "Та же модель с максимальным uint32 seed.", "-n uniform 1 12 --seed 4294967295"),
    ]
    scenarios("Случайный шум и seed", [(name, title, noisy_grid + args) for name, title, args in noise])

    amp_grid = "--bounds 96 124 -8 8 "
    levels = [
        ("flat-positive", "Постоянный нормальный фон с нулевым СКО.", "-n normal 4.75 0"),
        ("flat-negative", "Постоянный отрицательный фон преобразуется в модуль.", "-n uniform -3.5 -3.5"),
        ("flat-scaled", "Фон 250 нормируется до 100 во всех ячейках.", "-n uniform 250 250"),
        ("flat-cancelled", "Два постоянных фона полностью компенсируются.", "-n normal -7 0 -n uniform 7 7 --bits 3"),
        ("below-limit", "Пик чуть ниже порога нормировки.", "-p gauss 110 0 99.99 4 --bits 16"),
        ("at-limit", "Максимум ровно 100.", "-p triangle 110 0 100 4.4 --bits 8"),
        ("above-limit", "Максимум чуть выше 100.", "-p rectangle 110 0 100.1 3.4 --bits 7"),
        ("large-dynamic", "Большой перепад амплитуды при 32 битах.", "-p triangle 111 1 1e8 4.1 -n uniform 1 1 --bits 32"),
        ("fractional", "Дробные амплитуда и фон.", "-p gauss 111 0 0.01875 4.6 -n uniform 0.0025 0.0025 --bits 16"),
        ("abs-valley", "Модуль пика с отрицательным фоном создаёт провал.", "-p gauss 110 0 53 3.1 -n normal -20 0"),
    ]
    scenarios("Диапазон и нормировка амплитуды", [(name, title, amp_grid + args) for name, title, args in levels])

    scenarios("Полюса, шов и обзорные карты", [
        ("north-cap", "Северная полярная шапка с радиальным гауссовым пиком.", "--bounds 0 360 80 90 -p gauss 14 90 67 4"),
        ("south-cap", "Совмещённые полярный и приполярный пики.", "--bounds 0 360 -90 -82 -p triangle 32 -90 18 5.2 -p gauss 225 -86 48 2.5 --bits 6"),
        ("seam-noise", "Шум и два пика по разные стороны шва 0°/360°.", "--bounds 0 360 -4 4 -p triangle 2 0 29 6.2 -p gauss 355 1 55 2.4 -n uniform 1 3 --seed 12 --bits 7"),
        ("seam-west", "Западная часть пика с центром на нулевом меридиане.", "--bounds 344 360 -7 7 -p triangle 0 0 73 9.3 --steps 0.5 1"),
        ("seam-east", "Восточная часть того же пика.", "--bounds 0 16 -7 7 -p triangle 360 0 73 9.3 --steps 0.5 1"),
        ("antipode", "Широкий гауссов пик наблюдается вблизи антипода.", "--bounds 168 192 -8 8 -p gauss 0 0 92 68 --bits 16"),
        ("north-tiny-cap", "Маленькая площадка около северного полюса, шаг 0,1°.", "--bounds 145 149 88 90 --steps 0.1 0.1 -p rectangle 147 89 72 0.43 --bits 4"),
        ("full-sphere-noise", "Полная сфера с нормальным шумом, 2 бита.", "-p gauss 82 -21 40 9 -n normal 4 1 --seed 17 --bits 2"),
        ("full-sphere-mixed", "Три формы и оба полюса на полной сфере.", "-p gauss 358 15 80 9 -p triangle 120 90 56 11.3 -p rectangle 245 -86 33 8.1 --bits 8"),
    ])
    return groups


def command(binary, *args, cwd):
    result = subprocess.run([str(binary), *args], cwd=cwd, capture_output=True, check=False)
    if result.returncode:
        raise ValueError(f"{shlex.join(args)} → {result.returncode}\n{result.stderr.decode(errors='replace')}")
    return result.stdout


def expected_options(args):
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument("--bounds", type=int, nargs=4, default=[0, 360, -90, 90])
    parser.add_argument("--steps", type=float, nargs=2, default=[1, 1])
    parser.add_argument("-b", "--bits", type=int, default=8)
    parser.add_argument("-p", "--peak", nargs=5, action="append", default=[])
    parser.add_argument("-n", "--noise", nargs=3, action="append", default=[])
    parser.add_argument("--seed", type=int)
    return parser.parse_args(shlex.split(args))


def verify(data, options):
    def require(condition, message):
        if not condition:
            raise ValueError(message)

    lines = data.decode("ascii").splitlines()
    require(len(lines) == 1, "Ожидалась ровно одна строка CSV")
    parts = lines[0].split(",")
    require(len(parts) == 12, "Ожидалось 12 полей")
    bounds = options.bounds
    h, v = options.steps
    cols = round((bounds[1] - bounds[0]) / h) + 1
    rows = round((bounds[3] - bounds[2]) / v) + 1
    header = [*bounds, h, v, options.bits, rows, cols]
    require(list(map(float, parts[:9])) == header, "Границы, шаги, разрядность или размер сетки неверны")
    low, high = map(float, parts[9:11])
    require(0 <= low <= high <= 100, "Амплитуда вне диапазона 0…100")
    bits = options.bits
    payload = parts[-1]
    count = rows * cols
    require(len(payload) == 8 * ((count * bits + 31) // 32), "Некорректная длина пакета")
    require(re.fullmatch(r"[0-9A-Fa-f]+", payload), "Некорректный hex")
    # В CSV слова записаны старшей цифрой вперёд. Внутри каждого слова младшие биты идут первыми.
    words = (int(payload[i:i+8], 16) for i in range(0, len(payload), 8))
    buffer = available = 0
    codes = []
    mask = (1 << bits) - 1
    for _ in range(count):
        if available < bits:
            buffer |= next(words) << available
            available += 32
        codes.append(buffer & mask)
        buffer >>= bits
        available -= bits
    require(buffer == 0, "Заполняющие биты после последнего отсчёта ненулевые")
    if low < high:
        require(min(codes) == 0 and max(codes) == mask, "Непостоянное поле не занимает весь диапазон кодов")
    if bounds[0] == 0 and bounds[1] == 360:
        require(all(codes[r*cols] == codes[(r+1)*cols-1] for r in range(rows)), "Шов на азимуте 0°/360°")
    for r in {0, rows-1}:
        if abs(bounds[2] + r*v) == 90:
            require(len(set(codes[r*cols:(r+1)*cols])) == 1, "На полюсе отсчёты расходятся")

    # Для неслучайных полей независимо считаем расстояние по формуле гаверсинусов.
    background = 0
    for kind, first, second in options.noise:
        first, second = float(first), float(second)
        if (kind == "normal" and second != 0) or (kind == "uniform" and first != second):
            require(options.seed is not None, "Для случайного примера нужен seed")
            return
        background += first
    peaks = [(kind, *map(float, params)) for kind, *params in options.peak]
    samples = []
    for r in range(rows):
        lat = math.radians(bounds[2] + r*v)
        for c in range(cols):
            lon = bounds[0] + c*h
            value = background
            for kind, center, elevation, amplitude, width in peaks:
                lat0 = math.radians(elevation)
                a = math.sin((lat - lat0)/2)**2 + math.cos(lat)*math.cos(lat0)*math.sin(math.radians(lon - center)/2)**2
                angle = math.degrees(2 * math.asin(math.sqrt(min(1, max(0, a)))))
                if kind == "gauss":
                    value += amplitude * math.exp(-0.5 * (angle/width)**2)
                elif kind == "triangle":
                    value += amplitude * max(0, 1-angle/width)
                elif angle <= width:
                    value += amplitude
            samples.append(abs(value))
    scale = 100 / max(100, max(samples))
    require(abs(min(samples)*scale - low) <= 0.51e-6 and abs(max(samples)*scale - high) <= 0.51e-6,
            "Экстремумы CSV отличаются от расчётных")
    quantum = (high - low) / mask
    for i, (code, value) in enumerate(zip(codes, samples)):
        if abs(low + code*quantum - value*scale) > quantum + 1.01e-6:
            raise ValueError(f"Отсчёт {i} отличается от модели больше чем на шаг квантования и округление CSV")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path, help="путь к исполняемому файлу synconv")
    parser.add_argument("--output", type=Path, default=ROOT/"examples"/"cases", help="каталог для набора")
    parser.add_argument("--check", action="store_true", help="сгенерировать заново и сверить с файлами, ничего не записывать")
    parser.add_argument("--show", type=int, metavar="N", help="показать команды для примера 1…100")
    args = parser.parse_args()
    binary = args.binary.resolve()
    groups = corpus()
    cases = [case for _, group in groups for case in group]
    if len(cases) != 100 or len({c.name for c in cases}) != 100:
        parser.error("В наборе должно быть ровно 100 разных примеров")
    if args.show is not None:
        if not 1 <= args.show <= len(cases):
            parser.error("Номер примера должен быть от 1 до 100")
        case = cases[args.show-1]
        flags = shlex.split(case.args)
        if case.setup is not None:
            if case.setup == "example":
                config_path = str((args.output / "config.toml").resolve())
            else:
                config_path = f"{args.show:03d}-{case.name}.toml"
                print(shlex.join([str(binary), "create-config", "-o", config_path, *shlex.split(case.setup)]))
            flags = ["-c", config_path, *shlex.split(case.overrides)]
        print(shlex.join([str(binary), "generate", *flags]) + f" > {args.show:03d}-{case.name}.csv")
        return
    if not binary.is_file():
        parser.error(f"Исполняемый файл не найден: {binary}")
    files = {"config.toml": EXAMPLE_CONFIG.encode()}
    hashes = set()
    with tempfile.TemporaryDirectory() as tmp:
        cwd = Path(tmp)
        for number, case in enumerate(cases, 1):
            filename = f"{number:03d}-{case.name}.csv"
            try:
                direct = shlex.split(case.args)
                expected = command(binary, "generate", *direct, cwd=cwd)
                if case.setup:
                    if case.setup == "example":
                        (cwd/"config.toml").write_bytes(files["config.toml"])
                    else:
                        command(binary, "create-config", "-o", "config.toml", *shlex.split(case.setup), cwd=cwd)
                    data = command(binary, "generate", "-c", "config.toml", *shlex.split(case.overrides), cwd=cwd)
                else:
                    data = command(binary, "generate", *direct, cwd=cwd)
                if expected != data:
                    raise ValueError("При повторном запуске или чтении из TOML результат изменился")
                verify(data, expected_options(case.args))
                digest = hashlib.sha256(data).digest()
                if digest in hashes:
                    raise ValueError("CSV совпал с другим примером")
                hashes.add(digest)
                files[filename] = data
            except ValueError as exc:
                raise SystemExit(f"{filename}: {exc}") from exc
    intro = [
        "# 100 примеров CSV для synconv", "",
        "Каждый файл содержит одну свёртку. Открой [визуализатор](../../tools/csv-viewer.html) в браузере и перетащи туда файл.",
        "Начни с [гауссова пика из команды с config.toml](001-config-user-peak.csv). Его центр — азимут 180°, угол места 0°, амплитуда 20.", "",
        "Из корня synconv можно пересобрать весь набор, проверить его или вывести команду для одного примера. Подставь путь к собранному исполняемому файлу.", "",
        "```sh", 'python3 tools/generate-csv-cases.py "$SYNCONV"',
        'python3 tools/generate-csv-cases.py "$SYNCONV" --check',
        'python3 tools/generate-csv-cases.py "$SYNCONV" --show 73', "```", "",
        "Проверка распаковывает каждый CSV, сверяет сетку, шов и полюса. Для полей без случайного шума она сравнивает амплитуду каждого отсчёта с расчётом по угловому расстоянию. У случайного шума зафиксирован seed. Стандартные библиотеки C++ могут по-разному реализовать распределения, поэтому проверяй побайтовое совпадение на той же сборке.", "",
    ]
    n = 0
    for group_title, group in groups:
        intro += ["## " + group_title, ""]
        for case in group:
            n += 1
            intro.append(f"- [{n:03d}-{case.name}.csv]({n:03d}-{case.name}.csv) — {case.title}")
        intro.append("")
    files["README.md"] = "\n".join(intro).encode()
    names = {name for name in files if name.endswith(".csv")}
    extra = {p.name for p in args.output.glob("*.csv")} - names
    if extra:
        raise SystemExit(f"В целевом каталоге есть посторонние CSV: {sorted(extra)}")
    if args.check:
        mismatch = [name for name, data in files.items()
                    if not (args.output/name).is_file() or (args.output/name).read_bytes() != data]
        if mismatch:
            raise SystemExit("Расходятся файлы: " + ", ".join(mismatch))
    else:
        args.output.mkdir(exist_ok=True, parents=True)
        for name, data in files.items():
            (args.output/name).write_bytes(data)
    print(f"Проверено {len(names)} разных CSV, {sum(len(files[name]) for name in names)} байт")


if __name__ == "__main__":
    main()
