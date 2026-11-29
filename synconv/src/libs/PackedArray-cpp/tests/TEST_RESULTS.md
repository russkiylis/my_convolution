# Результаты тестирования — 8 сентября 2026

**Код компилируется. Полный процесс пока работает неверно:** в Debug прошли 109 из 354 случаев; в сборке с ASan/UBSan — 95 из 354. Большие входы обработаны до конца, но все 24 измеряемых результата оказались неверными.

| Проверка | Всего | Прошли | Не прошли |
|---|---:|---:|---:|
| Обычные тесты, Debug | 354 | 109 | 245 |
| Обычные тесты, ASan/UBSan | 354 | 95 | 259 |
| Измеряемые входы по 100 МиБ, Release | 24 | 0 | 24 |

В sanitizer-прогоне **27 случаев остановлены с сообщением об undefined behavior**. Четырнадцать из них в обычной сборке выглядели успешными: 12 проверок постоянного вектора и 2 проверки огромной недопустимой ширины. Остальные уже проваливали обычные утверждения. Отсутствие аварии в обычной сборке не означает определённого поведения.

Обе полные сборки и регистрации GoogleTest прошли. Обычный набор состоит из 55 определений с параметризацией; ни один тест не отключён и не пропущен. 337 прежних случаев дополнены 17 наглядными проверками полного процесса. Формулировки EXPECT/ASSERT не ослаблялись ради зелёного результата. Две формы TYPED_TEST_SUITE приведены к строгому C++17 без предупреждения о пропущенном variadic-аргументе.

## Как устроены результаты

- [TEST_GUIDE.md](TEST_GUIDE.md) объясняет вход, ожидание и цель **каждого из 55 определений теста**.
- [CASE_RESULTS.md](CASE_RESULTS.md) перечисляет **каждый из 354 исполненных вариантов** с двумя статусами и причиной.
- [CODE_REVIEW.md](CODE_REVIEW.md) разбирает причины в текущем исходнике и даёт направления самостоятельного исправления.
- [performance/RESULTS.md](performance/RESULTS.md) содержит результаты всех 24 больших векторов и замеры времени.

Сборка: Apple Clang 21.0.0, arm64 macOS, C++17, CMake 4.3.2. Debug без санитайзеров использует стандартные флаги CMake. Диагностическая сборка добавляет `-O1 -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -fno-omit-frame-pointer`. Поэтому различие результатов связано не только с дополнительными проверками, но и с допустимой свободой компилятора при UB. Это снимок состояния исходника, а не результат будущих исправлений.

SHA-256 `src/VectorPacker.h`: `c1be01e6df4f310677dcf8a50ca8e9c6e8867e03d26ea464405dd3dd54cf1226`.

## Почему проваливаются тесты

### S — неверный диапазон квантованных кодов

В конструкторе вычисляется `pow(n, 2) - 1`. Это квадрат числа бит, а требуется `2^n - 1`.

| n | Текущий максимум | Требуемый максимум |
|---:|---:|---:|
| 2 | 3 | 3 |
| 3 | 8 | 7 |
| 4 | 15 | 15 |
| 5 | 24 | 31 |
| 6 | 35 | 63 |
| 7 | 48 | 127 |
| 8 | 63 | 255 |
| 16 | 255 | 65535 |

Поэтому большинство параметризованных проверок упаковки проходят только для **2 и 4 бит**. У трёх бит особый эффект: код 8 — это `1000₂`, он не помещается в трёхбитное поле и загрязняет соседнее поле/дополнение.

Пример из настоящего `MinimumAndMaximumUseTheEntireCodeRange/3`: вход `{10,20}`, ожидаемые коды `{0,7}`, слово `{56}` (`0x0038`); получено `{64}` (`0x0040`). Независимое чтение видит `{0,0}`, а лишняя единица оказывается за пределами двух полей. Ошибка объясняется масштабом до упаковки; это не доказательство неверного переноса через слова.

### L — распаковка создаёт вдвое больше элементов

`resize(valueCount)` уже создаёт `valueCount` элементов, заполненных нулями. Затем `emplace_back()` добавляет ещё `valueCount` результатов.

В `PipelineExample.FourBitFloatValuesHaveExplicitCodesWordsAndReconstruction` успешно прошли проверки кодов и слов:

```text
коды:  0 1 3 5 7 9 11 15 15 11 9 7 5 3 1 0
слова: 0x5310 0xFB97 0x79BF 0x0135
```

Первый провал — `actual.size() == expectedDecoded.size()`: **32 против 16**. Это наглядный пример исправной первой половины процесса и ошибки при формировании распакованного вектора.

В `UnpackFloating.IntermediateCodesRestoreFractionalValues<float>` получено **16 вместо 8**. ASSERT размера завершил тест, поэтому этот прогон ещё не оценил его поэлементные проверки точности. После исправления длины они начнут выполняться и могут обнаружить следующие проблемы.

Все непустые проверки распаковки затронуты этой ошибкой. Тест `InputWordsAreNotModified` проходит, потому что проверяет только сохранность входа и не утверждает корректность выходного вектора.

### C — постоянный вход и NaN

При `min == max` формула содержит `0/0`. Затем NaN преобразуется в `uint16_t`, и только после этого вызывается `clamp`. Санитайзер останавливает программу:

```text
nan is outside the range of representable values of type 'unsigned short'
```

Все 12 проверок непустых констант проходят в обычном Debug на этом компьютере, но проваливаются под UBSan. Это не допустимый способ получить нулевые коды. Согласованное с пользователем поведение требует отдельной ветви постоянного диапазона.

### K — проверка ширины выполняется после опасного вычисления

Для `65536` и `SIZE_MAX` преобразование `pow(n,2)-1` в `int` выходит за диапазон раньше, чем выполняется `throw logic_error`. Оба обычных теста исключения выглядят успешными, но оба sanitizer-теста завершаются на UB в инициализаторе.

### R — преобразование в double происходит слишком поздно

`static_cast<double>(max - min)` сначала вычисляет разность в исходном типе. Для `INT_MIN..INT_MAX` уже сама разность переполняет `int`. Под UBSan все восемь `SignedIntegerExtremes...` останавливаются на этом месте.

В обычном тесте с четырьмя битами середина получила код 15 вместо 7: фактические коды `{0,15,15}`, ожидаемые `{0,7,15}`. Результат после UB нельзя использовать как переносимое объяснение вычислений; точная причина подтверждена санитайзером.

Для крайних конечных `float`/`double` разность может стать бесконечностью. Последующее `inf/inf` даёт NaN, и падает преобразование к целому. Поэтому название теста «конечный диапазон» не означает, что промежуточная арифметика тоже конечна.

### W и N — широкие границы и узкий промежуточный код

При восстановлении постоянных `INT64_MAX`/`UINT64_MAX` вычисление через double округляет верхнюю границу до следующей степени двойки, и преобразование назад становится UB. В двух соответствующих `UnpackValues.ZeroCodesWithEqualBounds...` это подтверждено UBSan, дополнительно к неверному размеру.

В `UnpackNarrowValues` извлечённый 16-битный код преждевременно хранится в `int8_t`/`uint8_t`. Одновременно действует неверный `m_maxValue` для 16 бит. В варианте `signed char` санитайзер дополнительно видит попытку преобразовать 25700 в `signed char`; ограничение через clamp происходит слишком поздно.

## Дополнительная проверка границ вне набора 354

Независимый минимальный вызов `unpack<float>({0},0,1)` при 3 битах проверен под ASan и выявил `heap-buffer-overflow`: алгоритм округляет число полей вверх до шести и читает отсутствующее второе слово для шестого поля.

Обычные тесты распаковки и большие входы намеренно используют полные блоки. У текущего API нет исходного count, поэтому корректное количество значений для неполных блоков пока невозможно задать однозначно. **Эта часть пользовательского процесса пока не покрыта полноценными round-trip-тестами.** Замена округления вверх на вниз уберёт одну причину чтения за границей, но сама по себе не восстановит исходную длину.

## Сводка по каждому определению теста

В колонках указано «прошло / провалилось». Точная комбинация ширины/типа находится в [CASE_RESULTS.md](CASE_RESULTS.md). Причины S/L/C/K/R/W/N раскрыты выше. Успешный исход относится только к утверждениям конкретного теста; первый ASSERT может остановить более поздние проверки.

| Определение | Debug | ASan/UBSan | Основная причина / смысл |
|---|---:|---:|---|
| `FloatingValues.FractionalBoundsAreNotTruncatedToInt` | 0 / 2 | 0 / 2 | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FractionalNegativeRangeIsPreserved` | 0 / 2 | 0 / 2 | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.QuantizationTruncatesInsteadOfRoundingToNearest` | 0 / 2 | 0 / 2 | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FiniteExtremeRangeDoesNotOverflow` | 0 / 2 | 0 / 2 | R/C: бесконечная разность, NaN и опасное преобразование в код. |
| `FloatingValues.VerySmallNonzeroRangeIsNotTreatedAsConstant` | 0 / 2 | 0 / 2 | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `PipelineExample.FourBitFloatValuesHaveExplicitCodesWordsAndReconstruction` | 0 / 1 | 0 / 1 | L: коды и слова верны; распаковка возвращает 32 элемента вместо 16. |
| `ConstantValues.EmptyInputProducesNoWords` | 6 / 0 | 6 / 0 | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord` | 6 / 0 | 0 / 6 | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes` | 6 / 0 | 0 / 6 | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `PackerReference.EmptyCodesProduceNoWords` | 1 / 0 | 1 / 0 | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `PackerReference.WriterMatchesFixedWordsForEveryWidth` | 1 / 0 | 1 / 0 | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `PackerReference.ReaderMatchesFixedWordsForEveryWidth` | 1 / 0 | 1 / 0 | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `PackerReference.ReaderIgnoresBitsBeyondRequestedElementCount` | 1 / 0 | 1 / 0 | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `UnpackValues.EmptyInputProducesNoValues` | 6 / 0 | 6 / 0 | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant` | 0 / 6 | 0 / 6 | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackFloating.IntermediateCodesRestoreFractionalValues` | 0 / 2 | 0 / 2 | L: первый ASSERT размера останавливает тест до проверки точности значений. |
| `UnpackFloating.PackThenUnpackErrorDoesNotExceedOneQuantizationStep` | 0 / 2 | 0 / 2 | L: первый ASSERT размера останавливает тест до проверки точности значений. |
| `UnpackNarrowValues.FullWidthCodeIsNotNarrowedBeforeDenormalization` | 0 / 2 | 0 / 2 | L/N/S: двойной размер, сужение кода до денормировки, неверный масштаб; signed char также UB. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords` | 8 / 0 | 8 / 0 | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified` | 8 / 0 | 8 / 0 | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction` | 0 / 8 | 0 / 8 | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth` | 8 / 0 | 8 / 0 | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError` | 15 / 0 | 13 / 2 | K: pow преобразуется в int до проверки недопустимой ширины. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages` | 0 / 8 | 0 / 8 | L: упаковка проходит; распаковка возвращает 32 вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages` | 0 / 8 | 0 / 8 | L: упаковка проходит; распаковка возвращает 32 вместо 16. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp` | 2 / 6 | 2 / 6 | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified` | 8 / 0 | 8 / 0 | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly` | 0 / 8 | 0 / 8 | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |

## Как повторять во время обучения

Команды полной сборки и запуска — в [README.md](README.md). Для короткой итерации после исправления максимума кода удобно начать с:

```sh
build/debug/tests/unit_tests --gtest_filter='*MinimumAndMaximumUseTheEntireCodeRange*'
build/debug/tests/unit_tests --gtest_filter='PipelineExample.*'
build/debug/tests/unit_tests --gtest_filter='*SingleElementProducesOneZeroWord*'
```

При чтении ошибки сначала найдите вход и ожидаемое в TEST_GUIDE, затем первое упавшее утверждение. Исправляйте одну причину в реализации и повторяйте связанную группу. После локальных проверок запускайте весь набор и санитайзеры: обычный PASS не исключает UB. Затем повторите Release-нагрузку. Этот отчёт автоматически не обновляется после изменения исходника.

Первичные логи текущего запуска сохранены в `/private/tmp/packedarray-audit-20260908-debug` и `/private/tmp/packedarray-audit-20260908-asan` (`final.xml`, логи CTest, `Testing/Temporary/LastTest.log`). Содержательное резюме каждого случая сохранено в Markdown, поэтому временные XML не нужны для чтения отчёта.
