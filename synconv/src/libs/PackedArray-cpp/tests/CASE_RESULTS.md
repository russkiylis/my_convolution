# Все результаты по отдельным случаям — 8 сентября 2026

Это фактически выполненные 354 случая. Таблица сохраняет варианты ширины и числового типа; описание входов каждого определения находится в [каталоге](TEST_GUIDE.md), расшифровка причин — в [разборе результатов](TEST_RESULTS.md).

`UB` означает остановку санитайзером. В обычной сборке такой же случай может выглядеть успешным. Причина в таблице указывает обнаруженную проблему; один тест не доказывает отсутствие других дефектов после первого ASSERT.

| Случай CTest | Debug | ASan/UBSan | Причина / предел вывода |
|---|---|---|---|
| `FloatingValues.FractionalBoundsAreNotTruncatedToInt<float>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FractionalNegativeRangeIsPreserved<float>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.QuantizationTruncatesInsteadOfRoundingToNearest<float>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FiniteExtremeRangeDoesNotOverflow<float>` | FAIL | UB | R/C: бесконечная разность, NaN и опасное преобразование в код. |
| `FloatingValues.VerySmallNonzeroRangeIsNotTreatedAsConstant<float>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FractionalBoundsAreNotTruncatedToInt<double>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FractionalNegativeRangeIsPreserved<double>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.QuantizationTruncatesInsteadOfRoundingToNearest<double>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `FloatingValues.FiniteExtremeRangeDoesNotOverflow<double>` | FAIL | UB | R/C: бесконечная разность, NaN и опасное преобразование в код. |
| `FloatingValues.VerySmallNonzeroRangeIsNotTreatedAsConstant<double>` | FAIL | FAIL | S: неверный максимум кода; проверка ширины 2/4 внутри цикла не делает всю группу успешной. |
| `PipelineExample.FourBitFloatValuesHaveExplicitCodesWordsAndReconstruction` | FAIL | FAIL | L: коды и слова верны; распаковка возвращает 32 элемента вместо 16. |
| `ConstantValues.EmptyInputProducesNoWords<int>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord<int>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes<int>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.EmptyInputProducesNoWords<unsigned int>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord<unsigned int>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes<unsigned int>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.EmptyInputProducesNoWords<long long>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord<long long>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes<long long>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.EmptyInputProducesNoWords<unsigned long long>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord<unsigned long long>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes<unsigned long long>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.EmptyInputProducesNoWords<float>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord<float>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes<float>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.EmptyInputProducesNoWords<double>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `ConstantValues.SingleElementProducesOneZeroWord<double>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `ConstantValues.RepeatedConstantRetainsLengthUsingZeroCodes<double>` | PASS | UB | C: min == max даёт NaN; обычный PASS не гарантирует корректность. |
| `PackerReference.EmptyCodesProduceNoWords` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `PackerReference.WriterMatchesFixedWordsForEveryWidth` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `PackerReference.ReaderMatchesFixedWordsForEveryWidth` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `PackerReference.ReaderIgnoresBitsBeyondRequestedElementCount` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `UnpackValues.EmptyInputProducesNoValues<int>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant<int>` | FAIL | FAIL | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackValues.EmptyInputProducesNoValues<unsigned int>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant<unsigned int>` | FAIL | FAIL | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackValues.EmptyInputProducesNoValues<long long>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant<long long>` | FAIL | UB | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackValues.EmptyInputProducesNoValues<unsigned long long>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant<unsigned long long>` | FAIL | UB | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackValues.EmptyInputProducesNoValues<float>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant<float>` | FAIL | FAIL | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackValues.EmptyInputProducesNoValues<double>` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `UnpackValues.ZeroCodesWithEqualBoundsRestoreTheConstant<double>` | FAIL | FAIL | L: двойной размер; для int64/uint64 также W: округление верхней границы и UB при cast. |
| `UnpackFloating.IntermediateCodesRestoreFractionalValues<float>` | FAIL | FAIL | L: первый ASSERT размера останавливает тест до проверки точности значений. |
| `UnpackFloating.PackThenUnpackErrorDoesNotExceedOneQuantizationStep<float>` | FAIL | FAIL | L: первый ASSERT размера останавливает тест до проверки точности значений. |
| `UnpackFloating.IntermediateCodesRestoreFractionalValues<double>` | FAIL | FAIL | L: первый ASSERT размера останавливает тест до проверки точности значений. |
| `UnpackFloating.PackThenUnpackErrorDoesNotExceedOneQuantizationStep<double>` | FAIL | FAIL | L: первый ASSERT размера останавливает тест до проверки точности значений. |
| `UnpackNarrowValues.FullWidthCodeIsNotNarrowedBeforeDenormalization<unsigned char>` | FAIL | FAIL | L/N/S: двойной размер, сужение кода до денормировки, неверный масштаб; signed char также UB. |
| `UnpackNarrowValues.FullWidthCodeIsNotNarrowedBeforeDenormalization<signed char>` | FAIL | UB | L/N/S: двойной размер, сужение кода до денормировки, неверный масштаб; signed char также UB. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/3` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/5` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/6` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/7` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/8` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.EmptyVectorProducesNoWords/16` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.MinimumAndMaximumUseTheEntireCodeRange/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.IntegerFractionsAreScaledBeforeTruncation/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeAndPositiveValuesShareOneRange/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.NegativeOnlyRangeIsNormalized/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsortedInputPreservesItsOriginalOrder/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.DescendingInputIsNotSortedDuringPacking/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/2` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/3` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/4` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/5` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/6` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/7` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/8` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.InputVectorIsNotModified/16` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.RepeatedCallsRecalculateRangeAndKeepEarlierResults/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/2` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/3` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/4` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/5` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/6` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/7` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/8` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.SignedIntegerExtremesDoNotOverflowDuringSubtraction/16` | FAIL | UB | R: max - min переполняет int до преобразования в double. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedIntegerRangeIsNotNarrowedToInt/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.LargeInt64ValuesRetainTheirSmallDifferences/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ValidWidths.UnsignedValuesAboveInt64MaxRetainTheirSmallDifferences/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/3` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/5` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/6` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/7` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/8` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/ConstructorWidths.AcceptsSupportedWidth/16` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/0` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/1` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/9` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/10` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/11` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/12` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/13` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/14` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/15` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/17` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/31` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/32` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/64` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/65536` | PASS | UB | K: pow преобразуется в int до проверки недопустимой ширины. |
| `RejectedBits/InvalidWidths.ThrowsLogicError/18446744073709551615` | PASS | UB | K: pow преобразуется в int до проверки недопустимой ширины. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/2` | FAIL | FAIL | L: упаковка проходит; распаковка возвращает 32 вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/3` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/4` | FAIL | FAIL | L: упаковка проходит; распаковка возвращает 32 вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/5` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/6` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/7` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/8` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.FloatValuesTravelThroughAllSixStages/16` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/2` | FAIL | FAIL | L: упаковка проходит; распаковка возвращает 32 вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/3` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/4` | FAIL | FAIL | L: упаковка проходит; распаковка возвращает 32 вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/5` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/6` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/7` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/8` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PipelineWidths.DoubleValuesTravelThroughAllSixStages/16` | FAIL | FAIL | S + L: неверные коды/слова, затем 32 результата вместо 16. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.AlternatingEndpointsMatchFixedWords/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMaximumWorksAtEveryReachableBitOffset/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SingleMinimumDoesNotClearNeighbouringFields/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.SeededRandomEndpointsMatchIndependentBitWriter/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.RandomIntermediateValuesMatchExactRationalQuantization/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/2` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/3` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/4` | PASS | PASS | PASS: заявленные утверждения этого случая выполнены в обеих сборках. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/5` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/6` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/7` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/8` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/PackingProperties.EveryRepresentableCodeAppearsInExactDyadicRamp/16` | FAIL | FAIL | S: n² - 1 вместо 2ⁿ - 1; при n=3 код 8 выходит за границу поля. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.FixedWordsDecodeKnownFieldsInOrder/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ZeroWordsDecodeToMinimumRatherThanNumericZero/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.AllOneWordsDecodeToMaximum/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.ResultContainsExactlyTheEncodedNumberOfValues/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PositiveRangeOffsetIsAppliedToEveryCode/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NegativeRangePreservesIntermediateValues/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EachBitIsReadAtEveryReachableFieldOffset/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.NeighbouringOneBitsDoNotLeakIntoAZeroField/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.SeededRandomWordsDecodeIndependentExpectedCodes/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.EveryRepresentableCodeIsDecoded/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/2` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/3` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/4` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/5` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/6` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/7` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/8` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.InputWordsAreNotModified/16` | PASS | PASS | PASS проверяет только указанное свойство входа/пустоты, а не весь цикл. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.RepeatedCallsUseNewBoundsAndReturnIndependentVectors/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/2` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/3` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/4` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/5` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/6` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/7` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/8` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
| `AllSupportedBits/UnpackWidths.PackThenUnpackPreservesEndpointValuesExactly/16` | FAIL | FAIL | L: лишние начальные элементы из resize + emplace_back; для n != 2,4 также неверный масштаб S. |
