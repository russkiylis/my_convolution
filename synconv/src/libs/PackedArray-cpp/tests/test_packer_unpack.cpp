// Не подставляем стандартные includes за библиотечный заголовок.
#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <string>

namespace {
using PackedArrayCpp::VectorPacker;
using namespace packer_test;

// Здесь проверяем перегрузку без originalCount на полностью заполненных словах:
// дополнительные нулевые коды являются настоящими элементами теста.
// Неполные слова и точную исходную длину проверяет test_packer_unpack_tail.cpp.
std::size_t AlignedCount(std::size_t bits, std::size_t minimum = 1) {
    const auto block = WordBits / std::gcd(WordBits, bits);
    return ((minimum + block - 1) / block) * block;
}

void ExpectDecodedCodes(const std::vector<int>& actual, const Codes& expected) {
    ASSERT_EQ(actual.size(), expected.size());
    EXPECT_EQ(actual, (std::vector<int>(expected.begin(), expected.end())));
}

class UnpackWidths : public ::testing::TestWithParam<std::size_t> {};

TEST_P(UnpackWidths, FixedWordsDecodeKnownFieldsInOrder) {
    const auto bits = GetParam();
    for (auto test : GoldenCases()) {
        if (test.bits != bits) continue;
        test.codes.resize(AlignedCount(bits, test.codes.size()), 0);
        test.words.resize(test.codes.size() * bits / WordBits, 0);
        VectorPacker<int, Word> packer(bits);
        ExpectDecodedCodes(packer.unpack(test.words, 0, MaxCode(bits)), test.codes);
    }
}

TEST_P(UnpackWidths, ZeroWordsDecodeToMinimumRatherThanNumericZero) {
    const auto bits = GetParam();
    const auto count = AlignedCount(bits, 33);
    VectorPacker<int, Word> packer(bits);
    EXPECT_EQ(packer.unpack(Codes(count * bits / WordBits, 0), 42, 99),
              (std::vector<int>(count, 42)));
}

TEST_P(UnpackWidths, AllOneWordsDecodeToMaximum) {
    const auto bits = GetParam();
    const auto count = AlignedCount(bits, 33);
    VectorPacker<int, Word> packer(bits);
    EXPECT_EQ(packer.unpack(Codes(count * bits / WordBits, 0xFFFF), 42, 99),
              (std::vector<int>(count, 99)));
}

TEST_P(UnpackWidths, ResultContainsExactlyTheEncodedNumberOfValues) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    for (const std::size_t blocks : {1, 2, 3, 15, 16, 17, 127}) {
        SCOPED_TRACE(blocks);
        const auto count = blocks * AlignedCount(bits);
        const Codes codes(count, MaxCode(bits));
        ExpectDecodedCodes(packer.unpack(PackBits(codes, bits), 0, MaxCode(bits)), codes);
    }
}

TEST_P(UnpackWidths, PositiveRangeOffsetIsAppliedToEveryCode) {
    const auto bits = GetParam();
    Codes codes(AlignedCount(bits, 33));
    std::vector<int> expected;
    for (std::size_t index = 0; index < codes.size(); ++index) {
        codes[index] = static_cast<Word>(index % (std::uint32_t{MaxCode(bits)} + 1));
        expected.push_back(10 + codes[index]);
    }
    VectorPacker<int, Word> packer(bits);
    EXPECT_EQ(packer.unpack(PackBits(codes, bits), 10, 10 + MaxCode(bits)), expected);
}

TEST_P(UnpackWidths, NegativeRangePreservesIntermediateValues) {
    const auto bits = GetParam();
    Codes codes(AlignedCount(bits, 33));
    std::vector<int> expected;
    for (std::size_t index = 0; index < codes.size(); ++index) {
        codes[index] = index % 2 ? MaxCode(bits) / 2 : MaxCode(bits);
        expected.push_back(static_cast<int>(codes[index]) - MaxCode(bits));
    }
    VectorPacker<int, Word> packer(bits);
    EXPECT_EQ(packer.unpack(PackBits(codes, bits), -static_cast<int>(MaxCode(bits)), 0), expected);
}

TEST_P(UnpackWidths, EachBitIsReadAtEveryReachableFieldOffset) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    const auto count = AlignedCount(bits, 33);
    for (std::size_t position = 0; position < 33; ++position) {
        SCOPED_TRACE(position);
        for (std::size_t bit = 0; bit < bits; ++bit) {
            SCOPED_TRACE(bit);
            Codes codes(count, 0);
            codes[position] = static_cast<Word>(std::uint32_t{1} << bit);
            ExpectDecodedCodes(packer.unpack(PackBits(codes, bits), 0, MaxCode(bits)), codes);
        }
    }
}

TEST_P(UnpackWidths, NeighbouringOneBitsDoNotLeakIntoAZeroField) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    for (std::size_t position = 0; position < 33; ++position) {
        SCOPED_TRACE(position);
        Codes codes(AlignedCount(bits, 33), MaxCode(bits));
        codes[position] = 0;
        ExpectDecodedCodes(packer.unpack(PackBits(codes, bits), 0, MaxCode(bits)), codes);
    }
}

TEST_P(UnpackWidths, SeededRandomWordsDecodeIndependentExpectedCodes) {
    const auto bits = GetParam();
    const std::uint32_t seed = 0x554E504Bu + static_cast<std::uint32_t>(bits);
    SCOPED_TRACE(seed);
    std::mt19937 random(seed);
    VectorPacker<int, Word> packer(bits);
    for (std::size_t iteration = 0; iteration < 64; ++iteration) {
        SCOPED_TRACE(iteration);
        Codes codes(AlignedCount(bits, 1 + random() % 2048));
        for (auto& code : codes) code = static_cast<Word>(random() & MaxCode(bits));
        ExpectDecodedCodes(packer.unpack(PackBits(codes, bits), 0, MaxCode(bits)), codes);
    }
}

TEST_P(UnpackWidths, EveryRepresentableCodeIsDecoded) {
    const auto bits = GetParam();
    Codes codes;
    for (std::uint32_t code = 0; code <= MaxCode(bits); ++code) {
        codes.push_back(static_cast<Word>(code));
    }
    codes.resize(AlignedCount(bits, codes.size()), 0);
    VectorPacker<int, Word> packer(bits);
    ExpectDecodedCodes(packer.unpack(PackBits(codes, bits), 0, MaxCode(bits)), codes);
}

TEST_P(UnpackWidths, InputWordsAreNotModified) {
    const auto bits = GetParam();
    Codes codes(AlignedCount(bits, 33));
    for (std::size_t index = 0; index < codes.size(); ++index) {
        codes[index] = static_cast<Word>((index * 17u) & MaxCode(bits));
    }
    auto words = PackBits(codes, bits);
    const auto original = words;
    VectorPacker<int, Word> packer(bits);
    (void)packer.unpack(words, 0, MaxCode(bits));
    EXPECT_EQ(words, original);
}

TEST_P(UnpackWidths, RepeatedCallsUseNewBoundsAndReturnIndependentVectors) {
    const auto bits = GetParam();
    const auto count = AlignedCount(bits, 33);
    const auto words = PackBits(Codes(count, MaxCode(bits)), bits);
    VectorPacker<int, Word> packer(bits);
    auto first = packer.unpack(words, 10, 20);
    EXPECT_EQ(first, (std::vector<int>(count, 20)));
    EXPECT_EQ(packer.unpack(words, 30, 40), (std::vector<int>(count, 40)));
    EXPECT_TRUE(packer.unpack({}, 30, 40).empty());
    EXPECT_EQ(packer.unpack(words, 10, 20), first);
    EXPECT_EQ(first, (std::vector<int>(count, 20)));
    ASSERT_FALSE(first.empty());
    first.front() = -999;
    EXPECT_EQ(packer.unpack(words, 10, 20), (std::vector<int>(count, 20)));
}

TEST_P(UnpackWidths, PackThenUnpackPreservesEndpointValuesExactly) {
    const auto bits = GetParam();
    std::vector<int> input(AlignedCount(bits, 33));
    for (std::size_t index = 0; index < input.size(); ++index) input[index] = index % 2 ? 12 : -4;
    VectorPacker<int, Word> packer(bits);
    const auto words = packer.pack(input);
    ASSERT_EQ(words.size(), input.size() * bits / WordBits);
    EXPECT_EQ(packer.unpack(words, -4, 12), input);
}

INSTANTIATE_TEST_SUITE_P(AllSupportedBits, UnpackWidths,
    ::testing::Values(std::size_t{2}, 3, 4, 5, 6, 7, 8, 16),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });

template <class T>
class UnpackValues : public ::testing::Test {};
using UnpackTypes = ::testing::Types<int, unsigned int, float, double>;
TYPED_TEST_SUITE(UnpackValues, UnpackTypes, );

TYPED_TEST(UnpackValues, EmptyInputProducesNoValues) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        EXPECT_TRUE(packer.unpack({}, TypeParam{0}, TypeParam{10}).empty());
    }
}

TYPED_TEST(UnpackValues, ZeroCodesWithEqualBoundsRestoreTheConstant) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        const auto count = AlignedCount(bits, 33);
        const Codes words(count * bits / WordBits, 0);
        VectorPacker<TypeParam, Word> packer(bits);
        for (const auto value : {TypeParam{0}, TypeParam{7}, TypeParam{100}}) {
            SCOPED_TRACE(value);
            EXPECT_EQ(packer.unpack(words, value, value), (std::vector<TypeParam>(count, value)));
        }
    }
}

template <class T>
class UnpackFloating : public ::testing::Test {};
using UnpackFloatTypes = ::testing::Types<float, double>;
TYPED_TEST_SUITE(UnpackFloating, UnpackFloatTypes, );

TYPED_TEST(UnpackFloating, IntermediateCodesRestoreFractionalValues) {
    // 0xE4E4 — коды 0,1,2,3,0,1,2,3 при ширине 2 бита.
    VectorPacker<TypeParam, Word> packer(2);
    const std::vector<TypeParam> expected{TypeParam{0.125}, TypeParam{0.375}, TypeParam{0.625},
        TypeParam{0.875}, TypeParam{0.125}, TypeParam{0.375}, TypeParam{0.625}, TypeParam{0.875}};
    const auto actual = packer.unpack({0xE4E4}, TypeParam{0.125}, TypeParam{0.875});
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index) {
        SCOPED_TRACE(index);
        EXPECT_NEAR(actual[index], expected[index], 8 * std::numeric_limits<TypeParam>::epsilon());
    }
}

TYPED_TEST(UnpackFloating, PackThenUnpackErrorDoesNotExceedOneQuantizationStep) {
    // Квантование с усечением теряет до одного шага диапазона, плюс ошибка float.
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        std::vector<TypeParam> input(16);
        for (std::size_t index = 0; index < input.size(); ++index) {
            input[index] = TypeParam{-1} + static_cast<TypeParam>(index % 9) / TypeParam{4};
        }
        const auto words = packer.pack(input);
        ASSERT_EQ(words.size(), input.size() * bits / WordBits);
        const auto actual = packer.unpack(words, TypeParam{-1}, TypeParam{1});
        ASSERT_EQ(actual.size(), input.size());
        const double epsilon = 8 * std::numeric_limits<TypeParam>::epsilon();
        const double step = 2.0 / MaxCode(bits);
        for (std::size_t index = 0; index < input.size(); ++index) {
            SCOPED_TRACE(index);
            ASSERT_TRUE(std::isfinite(actual[index]));
            EXPECT_GE(actual[index], -1.0 - epsilon);
            EXPECT_LE(actual[index], 1.0 + epsilon);
            EXPECT_NEAR(actual[index], input[index], step + epsilon);
        }
    }
}

TEST(UnpackUnsignedValues, OrdinaryRangeRestoresValuesAndRoundTrips) {
    VectorPacker<unsigned int, Word> packer(4);
    // Коды 0,3,9,15 соответствуют обычным значениям 0,20,60,100.
    const Codes words{0xF930};
    const std::vector<unsigned int> values{0u, 20u, 60u, 100u};
    EXPECT_EQ(packer.unpack(words, 0u, 100u), values);
    EXPECT_EQ(packer.pack(values), words);
}

} // namespace
