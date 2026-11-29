#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "VectorPacker.h"

namespace {
using Packer = PackedArrayCpp::VectorPacker<double, std::uint32_t>;
using Words = std::vector<std::uint32_t>;
constexpr std::uint32_t MaxCode32 = 0xFFFFFFFFu;
constexpr double CodeScale32 = 4294967295.0;
constexpr double Roundoff = 32 * std::numeric_limits<double>::epsilon();

TEST(Normalized32, ConstructorAcceptsThirtyTwoBitsForDouble) {
    // double шире 32 бит: здесь выбирается нормировка, а не копирование его байтов.
    EXPECT_NO_THROW((Packer(32)));
}

TEST(Normalized32, QuartilesUseAllThirtyTwoBitsAndTruncateFractions) {
    // floor((2^32-1)/4) = 0x3FFFFFFF; остальные четверти рассчитаны заранее.
    Packer packer(32);
    const std::vector<double> input{0.0, 0.25, 0.5, 0.75, 1.0};
    const Words expected{0, 0x3FFFFFFFu, 0x7FFFFFFFu, 0xBFFFFFFFu, MaxCode32};
    EXPECT_EQ(packer.pack(input), expected);
}

TEST(Normalized32, ShiftedRangePreservesFractionalBoundsAndOriginalOrder) {
    // Диапазон [-12.5, 3.5] имеет ширину 16; те же четверти идут вперемешку.
    Packer packer(32);
    const std::vector<double> input{3.5, -4.5, -12.5, -0.5, -8.5};
    const Words expected{MaxCode32, 0x7FFFFFFFu, 0, 0xBFFFFFFFu, 0x3FFFFFFFu};
    EXPECT_EQ(packer.pack(input), expected);
}

TEST(Normalized32, IndependentWordsRestoreQuartilesWithinOneQuantizationStep) {
    // Слова заданы без pack(): проверяем обратное преобразование независимо.
    Packer packer(32);
    const Words words{0, 0x3FFFFFFFu, 0x7FFFFFFFu, 0xBFFFFFFFu, MaxCode32};
    const std::vector<double> ideal{-2.0, -1.0, 0.0, 1.0, 2.0};
    const std::vector<double> expected{-2.0, -1.0 - 3.0 / CodeScale32,
        -2.0 / CodeScale32, 1.0 - 1.0 / CodeScale32, 2.0};
    const auto actual = packer.unpack(words, -2.0, 2.0, words.size());
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < actual.size(); ++index) {
        SCOPED_TRACE(index);
        EXPECT_NEAR(actual[index], expected[index], Roundoff);
        EXPECT_NEAR(actual[index], ideal[index], 4.0 / CodeScale32 + Roundoff);
    }
    EXPECT_DOUBLE_EQ(actual.front(), -2.0);
    EXPECT_DOUBLE_EQ(actual.back(), 2.0);
    EXPECT_EQ(packer.unpack(words, -2.0, 2.0), actual);
}

TEST(Normalized32, SeededDyadicValuesMatchIndependentCodesAndRoundTripErrorBound) {
    // Для 0<k<65536 код floor(k*(2^32-1)/65536) равен (k<<16)-1.
    // Так ожидание вычисляется целочисленно, без повторения normalize().
    Packer packer(32);
    std::mt19937 random(0x32324249u);
    std::vector<double> input;
    Words expected;
    for (std::size_t index = 0; index < 4096; ++index) {
        std::uint32_t k = random() % 65537u;
        if (index == 0) k = 0;
        if (index == 4095) k = 65536u;
        input.push_back(-16.0 + static_cast<double>(k) / 2048.0);
        expected.push_back(k == 0 ? 0 : k == 65536u ? MaxCode32 : (k << 16) - 1u);
    }
    const auto words = packer.pack(input);
    ASSERT_EQ(words, expected);
    const auto actual = packer.unpack(words, -16.0, 16.0, input.size());
    ASSERT_EQ(actual.size(), input.size());
    for (std::size_t index = 0; index < input.size(); ++index) {
        SCOPED_TRACE(index);
        ASSERT_TRUE(std::isfinite(actual[index]));
        EXPECT_NEAR(actual[index], input[index], 32.0 / CodeScale32 + Roundoff);
        EXPECT_LE(actual[index], input[index] + Roundoff);
    }
}

TEST(Normalized32, EmptyInputProducesNoWordsOrValues) {
    // Упаковка пустого входа и обе перегрузки распаковки возвращают пустой вектор.
    Packer packer(32);
    EXPECT_TRUE(packer.pack({}).empty());
    EXPECT_TRUE(packer.unpack({}, -1.0, 1.0).empty());
    EXPECT_TRUE(packer.unpack({}, -1.0, 1.0, 0).empty());
}

TEST(Normalized32, ConstantInputsBecomeZeroCodesAndRestoreTheirLength) {
    // При min==max даже дробные и отрицательные константы дают нулевые коды.
    Packer packer(32);
    for (const double value : {-7.25, 0.0, 9.5}) {
        SCOPED_TRACE(value);
        for (const std::size_t count : {1, 3, 17}) {
            SCOPED_TRACE(count);
            const std::vector<double> input(count, value);
            const auto words = packer.pack(input);
            EXPECT_EQ(words, Words(count, 0));
            EXPECT_EQ(packer.unpack(words, value, value, count), input);
        }
    }
}

TEST(Normalized32, OriginalCountDecodesOnlyTheRequestedPrefix) {
    // Лишние слова после префикса не должны добавлять элементы к результату.
    Packer packer(32);
    const Words words{0, 0x7FFFFFFFu, MaxCode32, 0};
    const std::vector<double> expected{0.0, 2147483647.0 / CodeScale32};
    EXPECT_EQ(packer.unpack(words, 0.0, 1.0, 2), expected);
    EXPECT_EQ(packer.unpack(words, 7.5, 7.5, 2), (std::vector<double>{7.5, 7.5}));
}

TEST(Normalized32, ZeroCountIgnoresExistingWordsAndEqualBounds) {
    // count=0 имеет одинаковый смысл для обычного и константного диапазона.
    Packer packer(32);
    const Words words{0, MaxCode32};
    EXPECT_TRUE(packer.unpack(words, -2.0, 2.0, 0).empty());
    EXPECT_TRUE(packer.unpack(words, 7.5, 7.5, 0).empty());
}

TEST(Normalized32, MissingWordsAreRejectedEvenForEmptyStorageAndEqualBounds) {
    // Длину проверяем до декодирования; min==max не разрешает выдумывать данные.
    Packer packer(32);
    const Words words{0, MaxCode32};
    EXPECT_THROW(packer.unpack(words, -2.0, 2.0, 3), std::invalid_argument);
    EXPECT_THROW(packer.unpack(words, 7.5, 7.5, 3), std::invalid_argument);
    EXPECT_THROW(packer.unpack({}, -2.0, 2.0, 1), std::invalid_argument);
    EXPECT_THROW(packer.unpack({}, 7.5, 7.5, 1), std::invalid_argument);
}

TEST(Normalized32, RealTrailingZeroCodesRestoreMinimumValues) {
    // Конечные нули обозначают реальные минимумы 3.5 и сохраняют длину.
    Packer packer(32);
    const Words words{0, MaxCode32, 0, 0, 0};
    const std::vector<double> expected{3.5, 7.5, 3.5, 3.5, 3.5};
    EXPECT_EQ(packer.unpack(words, 3.5, 7.5, expected.size()), expected);
    EXPECT_EQ(packer.pack(expected), words);
}

TEST(Normalized32, RepeatedCallsRecomputeBoundsAndReturnIndependentWords) {
    // Один паковщик применяет новый диапазон на каждом вызове и не хранит результат.
    Packer packer(32);
    const std::vector<double> input{0.25, 0.5, 0.75};
    const auto original = input;
    const Words expected{0, 0x7FFFFFFFu, MaxCode32};
    auto first = packer.pack(input);
    EXPECT_EQ(first, expected);
    EXPECT_EQ(packer.pack({12.5, 10.5, 11.5}), (Words{MaxCode32, 0, 0x7FFFFFFFu}));
    EXPECT_EQ(first, expected);
    EXPECT_EQ(input, original);
    ASSERT_FALSE(first.empty());
    first[0] = MaxCode32;
    EXPECT_EQ(packer.pack(input), expected);
}
} // namespace
