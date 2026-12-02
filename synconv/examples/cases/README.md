# 100 примеров CSV для synconv

Каждый файл содержит одну свёртку. Открой [визуализатор](../../tools/csv-viewer.html) в браузере и перетащи туда файл.
Начни с [гауссова пика из команды с config.toml](001-config-user-peak.csv). Его центр — азимут 180°, угол места 0°, амплитуда 20.

Из корня synconv можно пересобрать весь набор, проверить его или вывести команду для одного примера. Подставь путь к собранному исполняемому файлу.

```sh
python3 tools/generate-csv-cases.py "$SYNCONV"
python3 tools/generate-csv-cases.py "$SYNCONV" --check
python3 tools/generate-csv-cases.py "$SYNCONV" --show 73
```

Проверка распаковывает каждый CSV, сверяет сетку, шов и полюса. Для полей без случайного шума она сравнивает амплитуду каждого отсчёта с расчётом по угловому расстоянию. У случайного шума зафиксирован seed. Стандартные библиотеки C++ могут по-разному реализовать распределения, поэтому проверяй побайтовое совпадение на той же сборке.

## TOML и командная строка

- [001-config-user-peak.csv](001-config-user-peak.csv) — Команда с --peak заменяет треугольный пик из config.toml гауссовым.
- [002-config-no-edits.csv](002-config-no-edits.csv) — Пик и шум целиком заданы через create-config.
- [003-config-bits.csv](003-config-bits.csv) — У конфига переопределена только разрядность.
- [004-config-noise.csv](004-config-noise.csv) — Равномерный шум из командной строки заменяет нормальный из TOML.
- [005-config-seed.csv](005-config-seed.csv) — Нулевой seed задан в командной строке поверх seed=42.
- [006-config-bounds.csv](006-config-bounds.csv) — Границы из CLI обрезают окно вокруг пика из TOML.
- [007-config-steps.csv](007-config-steps.csv) — Разные шаги по азимуту и углу места поверх настроек TOML.
- [008-config-two-peaks.csv](008-config-two-peaks.csv) — Два пика в CLI заменяют список пиков из TOML.
- [009-config-empty.csv](009-config-empty.csv) — Конфиг с пустыми пиками и шумом даёт нулевое поле.
- [010-config-many.csv](010-config-many.csv) — Из TOML читаются два пика, два шума и верхняя граница seed.

## Разрядность и упаковка

- [011-packing-2bit.csv](011-packing-2bit.csv) — Одинаковые два пика, 2 бит на отсчёт, сетка 17 × 9.
- [012-packing-3bit.csv](012-packing-3bit.csv) — Одинаковые два пика, 3 бит на отсчёт, сетка 17 × 9.
- [013-packing-4bit.csv](013-packing-4bit.csv) — Одинаковые два пика, 4 бит на отсчёт, сетка 17 × 9.
- [014-packing-5bit.csv](014-packing-5bit.csv) — Одинаковые два пика, 5 бит на отсчёт, сетка 17 × 9.
- [015-packing-6bit.csv](015-packing-6bit.csv) — Одинаковые два пика, 6 бит на отсчёт, сетка 17 × 9.
- [016-packing-7bit.csv](016-packing-7bit.csv) — Одинаковые два пика, 7 бит на отсчёт, сетка 17 × 9.
- [017-packing-8bit.csv](017-packing-8bit.csv) — Одинаковые два пика, 8 бит на отсчёт, сетка 17 × 9.
- [018-packing-16bit.csv](018-packing-16bit.csv) — Одинаковые два пика, 16 бит на отсчёт, сетка 17 × 9.
- [019-packing-32bit.csv](019-packing-32bit.csv) — Одинаковые два пика, 32 бит на отсчёт, сетка 17 × 9.
- [020-packing-word-exact.csv](020-packing-word-exact.csv) — Ровно 32 отсчёта по 5 бит занимают пять полных слов.

## Все сочетания шагов по двум осям

- [021-grid-h1-v1.csv](021-grid-h1-v1.csv) — Шаг по азимуту 1°, по углу места 1°. Центр между узлами.
- [022-grid-h1-v0.5.csv](022-grid-h1-v0.5.csv) — Шаг по азимуту 1°, по углу места 0.5°. Центр между узлами.
- [023-grid-h1-v0.25.csv](023-grid-h1-v0.25.csv) — Шаг по азимуту 1°, по углу места 0.25°. Центр между узлами.
- [024-grid-h1-v0.1.csv](024-grid-h1-v0.1.csv) — Шаг по азимуту 1°, по углу места 0.1°. Центр между узлами.
- [025-grid-h0.5-v1.csv](025-grid-h0.5-v1.csv) — Шаг по азимуту 0.5°, по углу места 1°. Центр между узлами.
- [026-grid-h0.5-v0.5.csv](026-grid-h0.5-v0.5.csv) — Шаг по азимуту 0.5°, по углу места 0.5°. Центр между узлами.
- [027-grid-h0.5-v0.25.csv](027-grid-h0.5-v0.25.csv) — Шаг по азимуту 0.5°, по углу места 0.25°. Центр между узлами.
- [028-grid-h0.5-v0.1.csv](028-grid-h0.5-v0.1.csv) — Шаг по азимуту 0.5°, по углу места 0.1°. Центр между узлами.
- [029-grid-h0.25-v1.csv](029-grid-h0.25-v1.csv) — Шаг по азимуту 0.25°, по углу места 1°. Центр между узлами.
- [030-grid-h0.25-v0.5.csv](030-grid-h0.25-v0.5.csv) — Шаг по азимуту 0.25°, по углу места 0.5°. Центр между узлами.
- [031-grid-h0.25-v0.25.csv](031-grid-h0.25-v0.25.csv) — Шаг по азимуту 0.25°, по углу места 0.25°. Центр между узлами.
- [032-grid-h0.25-v0.1.csv](032-grid-h0.25-v0.1.csv) — Шаг по азимуту 0.25°, по углу места 0.1°. Центр между узлами.
- [033-grid-h0.1-v1.csv](033-grid-h0.1-v1.csv) — Шаг по азимуту 0.1°, по углу места 1°. Центр между узлами.
- [034-grid-h0.1-v0.5.csv](034-grid-h0.1-v0.5.csv) — Шаг по азимуту 0.1°, по углу места 0.5°. Центр между узлами.
- [035-grid-h0.1-v0.25.csv](035-grid-h0.1-v0.25.csv) — Шаг по азимуту 0.1°, по углу места 0.25°. Центр между узлами.
- [036-grid-h0.1-v0.1.csv](036-grid-h0.1-v0.1.csv) — Шаг по азимуту 0.1°, по углу места 0.1°. Центр между узлами.

## Точки, срезы и края карты

- [037-one-point-lit.csv](037-one-point-lit.csv) — Одна точка точно в центре пика.
- [038-one-point-dark.csv](038-one-point-dark.csv) — Одна точка за пределами треугольного пика.
- [039-one-row-equator.csv](039-one-row-equator.csv) — Весь экватор с пиком, пересекающим азимут 0°.
- [040-one-row-fine.csv](040-one-row-fine.csv) — 3601 отсчёт одного кольца при шаге 0,1°.
- [041-one-column-meridian.csv](041-one-column-meridian.csv) — Меридиан от южного до северного полюса.
- [042-one-column-fine.csv](042-one-column-fine.csv) — 1801 отсчёт от полюса до полюса.
- [043-two-by-two.csv](043-two-by-two.csv) — Четыре угла ячейки с тремя разными значениями.
- [044-north-pole-row.csv](044-north-pole-row.csv) — На северном полюсе шум один и тот же при любом азимуте.
- [045-south-pole-row.csv](045-south-pole-row.csv) — На южном полюсе пик виден сразу на всех азимутах.
- [046-cropped-half.csv](046-cropped-half.csv) — Центр гауссова пика лежит на краю окна.

## Форма и ширина одиночного пика

- [047-gauss-subcell.csv](047-gauss-subcell.csv) — Гауссов пик, ширина 0.03°.
- [048-gauss-narrow.csv](048-gauss-narrow.csv) — Гауссов пик, ширина 1.2°.
- [049-gauss-medium.csv](049-gauss-medium.csv) — Гауссов пик, ширина 3.8°.
- [050-gauss-broad.csv](050-gauss-broad.csv) — Гауссов пик, ширина 22.5°.
- [051-gauss-hemisphere.csv](051-gauss-hemisphere.csv) — Гауссов пик, ширина 170.5°.
- [052-triangle-subcell.csv](052-triangle-subcell.csv) — Треугольный пик, ширина 0.03°.
- [053-triangle-narrow.csv](053-triangle-narrow.csv) — Треугольный пик, ширина 1.2°.
- [054-triangle-medium.csv](054-triangle-medium.csv) — Треугольный пик, ширина 3.8°.
- [055-triangle-broad.csv](055-triangle-broad.csv) — Треугольный пик, ширина 22.5°.
- [056-triangle-hemisphere.csv](056-triangle-hemisphere.csv) — Треугольный пик, ширина 170.5°.
- [057-rectangle-subcell.csv](057-rectangle-subcell.csv) — Прямоугольный пик, ширина 0.03°.
- [058-rectangle-narrow.csv](058-rectangle-narrow.csv) — Прямоугольный пик, ширина 1.2°.
- [059-rectangle-medium.csv](059-rectangle-medium.csv) — Прямоугольный пик, ширина 3.8°.
- [060-rectangle-broad.csv](060-rectangle-broad.csv) — Прямоугольный пик, ширина 22.5°.
- [061-rectangle-hemisphere.csv](061-rectangle-hemisphere.csv) — Прямоугольный пик, ширина 170.5°.

## Наложение и положение пиков

- [062-two-resolved.csv](062-two-resolved.csv) — Два раздельных гауссовых пика.
- [063-two-blended.csv](063-two-blended.csv) — Соседние гауссовы пики сливаются.
- [064-same-center.csv](064-same-center.csv) — Три формы в общей точке, сумма выше 100.
- [065-unequal-pair.csv](065-unequal-pair.csv) — Слабый пик рядом с сильным, 16 бит.
- [066-flat-with-top.csv](066-flat-with-top.csv) — Гауссов пик выступает из плоской площадки.
- [067-four-corners.csv](067-four-corners.csv) — Четыре пика на разных углах окна.
- [068-peak-outside.csv](068-peak-outside.csv) — В окно попал только склон пика.
- [069-between-nodes.csv](069-between-nodes.csv) — Узкий гауссов пик находится между четырьмя отсчётами.
- [070-diagonal-ridge.csv](070-diagonal-ridge.csv) — Цепочка перекрывающихся пиков по диагонали.
- [071-double-plateau.csv](071-double-plateau.csv) — Две частично перекрывающиеся площадки.

## Случайный шум и seed

- [072-normal-positive.csv](072-normal-positive.csv) — Нормальный шум с положительным средним.
- [073-normal-centered.csv](073-normal-centered.csv) — Нормальный шум вокруг нуля после взятия модуля.
- [074-normal-negative.csv](074-normal-negative.csv) — Нормальный шум с отрицательным средним.
- [075-uniform-positive.csv](075-uniform-positive.csv) — Равномерный фон от 2 до 9.
- [076-uniform-negative.csv](076-uniform-negative.csv) — Равномерный фон полностью ниже нуля до взятия модуля.
- [077-uniform-signed.csv](077-uniform-signed.csv) — Равномерный шум по обе стороны нуля.
- [078-noise-mixture.csv](078-noise-mixture.csv) — Сумма двух различных распределений.
- [079-noise-drowns-peak.csv](079-noise-drowns-peak.csv) — Слабый пик в сильном шуме.
- [080-seed-zero.csv](080-seed-zero.csv) — Равномерный шум с seed=0.
- [081-seed-largest.csv](081-seed-largest.csv) — Та же модель с максимальным uint32 seed.

## Диапазон и нормировка амплитуды

- [082-flat-positive.csv](082-flat-positive.csv) — Постоянный нормальный фон с нулевым СКО.
- [083-flat-negative.csv](083-flat-negative.csv) — Постоянный отрицательный фон преобразуется в модуль.
- [084-flat-scaled.csv](084-flat-scaled.csv) — Фон 250 нормируется до 100 во всех ячейках.
- [085-flat-cancelled.csv](085-flat-cancelled.csv) — Два постоянных фона полностью компенсируются.
- [086-below-limit.csv](086-below-limit.csv) — Пик чуть ниже порога нормировки.
- [087-at-limit.csv](087-at-limit.csv) — Максимум ровно 100.
- [088-above-limit.csv](088-above-limit.csv) — Максимум чуть выше 100.
- [089-large-dynamic.csv](089-large-dynamic.csv) — Большой перепад амплитуды при 32 битах.
- [090-fractional.csv](090-fractional.csv) — Дробные амплитуда и фон.
- [091-abs-valley.csv](091-abs-valley.csv) — Модуль пика с отрицательным фоном создаёт провал.

## Полюса, шов и обзорные карты

- [092-north-cap.csv](092-north-cap.csv) — Северная полярная шапка с радиальным гауссовым пиком.
- [093-south-cap.csv](093-south-cap.csv) — Совмещённые полярный и приполярный пики.
- [094-seam-noise.csv](094-seam-noise.csv) — Шум и два пика по разные стороны шва 0°/360°.
- [095-seam-west.csv](095-seam-west.csv) — Западная часть пика с центром на нулевом меридиане.
- [096-seam-east.csv](096-seam-east.csv) — Восточная часть того же пика.
- [097-antipode.csv](097-antipode.csv) — Широкий гауссов пик наблюдается вблизи антипода.
- [098-north-tiny-cap.csv](098-north-tiny-cap.csv) — Маленькая площадка около северного полюса, шаг 0,1°.
- [099-full-sphere-noise.csv](099-full-sphere-noise.csv) — Полная сфера с нормальным шумом, 2 бита.
- [100-full-sphere-mixed.csv](100-full-sphere-mixed.csv) — Три формы и оба полюса на полной сфере.
