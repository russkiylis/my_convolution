# Проверка VectorPacker: учебный разбор и запуск

Проверяем процесс `числа → нормировка в n бит → uint16_t-слова → распаковка → восстановленные числа` для `n = 2,3,4,5,6,7,8,16`.

**Текущее состояние на 8 сентября 2026:** после уточнения контракта и пользовательских исправлений все **310 из 310** случаев прошли и в Debug, и с ASan/UBSan. Входные типы — `float`, `double`, `int`, `unsigned int`; используются обычные значения. Экстремальные диапазоны и входные 64-битные/8-битные целые из набора убраны.

Исходник класса при изменении тестов не редактировался. SHA-256 снимка последнего полного запуска `src/VectorPacker.h`: `85d4a9ad5b98087f4a4c14175e39c72a4b9e9739fc1c0e14c25bea6900a0b62f`. Последующая чистка комментариев и локальных имён отдельно сопоставлена с измеренным кодом; подробности и граница снимков в AFTER_OPTIMIZATION.md.

## Что читать

| Документ | Содержание |
|---|---|
| [TYPE_CONTRACT.md](TYPE_CONTRACT.md) | Как разрешить только четыре типа через static_assert, что убрано из тестов и результаты текущего запуска |
| [TEST_GUIDE.md](TEST_GUIDE.md) | Объяснение каждого из 50 оставшихся определений теста: вход, ожидание и проверяемый этап |
| [performance/AFTER_OPTIMIZATION.md](performance/AFTER_OPTIMIZATION.md) | Последняя проверка изменений: сравнение старой/новой скорости, эффект ручного поиска min/max и измеренный вариант с таблицей |
| [CLEANUP_GUIDE.md](CLEANUP_GUIDE.md) | Что удалить из комментариев и как упростить текущие конструкции |
| [performance/OPTIMIZATION_REVIEW.md](performance/OPTIMIZATION_REVIEW.md) | Предыдущие замеры и гипотезы; их проверка на последних изменениях находится в AFTER_OPTIMIZATION |
| [performance/README.md](performance/README.md) | Методика и запуск проверки скорости и больших векторов; инструмент прошёл новый прогон; подробности в AFTER_OPTIMIZATION |

В [test_packer_pipeline.cpp](test_packer_pipeline.cpp) есть явный пример на 4 бита: исходные float, ожидаемые коды, конкретные слова и восстановленные значения. Он входит в прошедшие проверки.

Ограничение типов через static_assert уже добавлено пользователем в класс. TYPE_CONTRACT.md содержит объяснение этого приёма и историю уточнения тестового контракта.

## Файлы тестов

| Файл | Случаев после параметризации |
|---|---:|
| [test_packer_constructor.cpp](test_packer_constructor.cpp) | 18 |
| [test_packed_array.cpp](test_packed_array.cpp) | 86 |
| [test_packer_properties.cpp](test_packer_properties.cpp) | 68 |
| [test_packer_unpack.cpp](test_packer_unpack.cpp) | 117 |
| [test_packer_pipeline.cpp](test_packer_pipeline.cpp) | 17 |
| [test_packer_reference.cpp](test_packer_reference.cpp) | 4 |
| **Всего** | **310** |

[packer_test_reference.h](packer_test_reference.h) содержит независимый побитовый эталон. Его четыре проверки входят в общее число; остальные 306 случаев проверяют настоящий VectorPacker. Внутренние циклы теста не считаются отдельными регистрациями GoogleTest.

Нагрузочная программа [vector_packer_load.cpp](performance/vector_packer_load.cpp) имеет собственную цель `packer_load_tests` и запускается отдельно от GoogleTest.

## Обычная сборка и запуск

Из корня проекта:

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --target unit_tests -j 4
ctest --test-dir build/debug --output-on-failure
```

Для точечной проверки:

```sh
build/debug/tests/unit_tests --gtest_filter='PipelineExample.*'
build/debug/tests/unit_tests --gtest_filter='*PipelineWidths*'
build/debug/tests/unit_tests --gtest_filter='UnpackUnsignedValues.*'
```

Исходные имена доступны через `unit_tests --gtest_list_tests`. ASSERT может остановить текущую проверку до следующих этапов; успешность оценивается по реально выполненным утверждениям.

## Санитайзеры

```sh
cmake -S . -B build/asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-O1 -Wall -Wextra -Wpedantic -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined,float-cast-overflow"
cmake --build build/asan --target unit_tests -j 4
ctest --test-dir build/asan --output-on-failure
```

Каждый случай CTest запускается отдельным процессом. Свежие результаты сохранены также во временных XML `/private/tmp/packedarray-latest-debug.xml` и `/private/tmp/packedarray-latest-asan.xml`.

## Скорость и большие векторы

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target packer_load_tests -j 4
build/release/tests/packer_load_tests --mib 100 --repeats 3
```

Это 24 измеряемых вектора: по три для каждой ширины, плюс восемь малых прогревов. Каждый вход содержит обычные float в [-1,1]. Большой объём данных не означает экстремальных числовых значений. Проверяется каждый элемент; генерация и проверка не входят в таймеры pack/unpack.

## Границы текущего покрытия

- Постоянный вход кодируется нулями; при распаковке равные min/max восстанавливают исходную константу.
- Для квантования принято усечение. Произвольные float не восстанавливаются без потерь после сведения к 2ⁿ уровням; проверяется допустимая погрешность, а коды должны сохраняться точно.
- Проверки всех 65536 кодов для ширины 16 бит сохранены. Это диапазон uint16_t-кода, а не требование поддержки входных uint64_t.
- У нынешнего unpack нет исходного count. Полный цикл проверяется на полных блоках слов; произвольная исходная длина требует решения в интерфейсе/формате.
- Машинные пределы разрешённых типов, NaN/Infinity, неверные min/max и другие входные типы текущим набором не проверяются.

## История предыдущих проверок

Эти документы сохранены как учебная история. Они относятся к **прежним версиям исходника и прежнему набору требований**, поэтому их списки ошибок и число тестов не являются текущими:

- [TEST_RESULTS.md](TEST_RESULTS.md) — первый полный прогон.
- [CASE_RESULTS.md](CASE_RESULTS.md) — все случаи прежнего набора.
- [CODE_REVIEW.md](CODE_REVIEW.md) — первый разбор реализации, включая теперь исключённые типы и диапазоны.
- [RECHECK_RESULTS.md](RECHECK_RESULTS.md) — повторная проверка до последних пользовательских исправлений.
- [performance/RESULTS.md](performance/RESULTS.md) — замеры предыдущей версии.

Документы не обновляются автоматически при изменении класса. Сопоставляй результаты с указанным хешем исходника.
