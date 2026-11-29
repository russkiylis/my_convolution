// Заголовок библиотеки намеренно первый: тест не должен подставлять его includes.
#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <string>

namespace {
using PackedArrayCpp::VectorPacker;
using namespace packer_test;

// Word — uint16_t: эта группа сохраняет прежние проверки после смены API.
class ValidWidths : public ::testing::TestWithParam<std::size_t> {};

TEST_P(ValidWidths, EmptyVectorProducesNoWords) {
    VectorPacker<int, Word> packer(GetParam());
    EXPECT_TRUE(packer.pack({}).empty());
}

TEST_P(ValidWidths, MinimumAndMaximumUseTheEntireCodeRange) {
    VectorPacker<int, Word> packer(GetParam());
    ExpectEncoding(packer.pack({10, 20}), {0, MaxCode(GetParam())}, GetParam());
}

TEST_P(ValidWidths, IntegerFractionsAreScaledBeforeTruncation) {
    // Промежуточное деление должно сохранить дробь; отбрасываем её лишь в коде.
    const auto bits = GetParam();
    const auto max = MaxCode(bits);
    VectorPacker<int, Word> packer(bits);
    ExpectEncoding(packer.pack({0, 1, 2, 3, 4}),
                   {0, Word(max / 4), Word(max / 2), Word(3u * max / 4), max}, bits);
}

TEST_P(ValidWidths, NegativeAndPositiveValuesShareOneRange) {
    const auto bits = GetParam();
    const auto max = MaxCode(bits);
    VectorPacker<int, Word> packer(bits);
    ExpectEncoding(packer.pack({-20, -10, 0, 10, 20}),
                   {0, Word(max / 4), Word(max / 2), Word(3u * max / 4), max}, bits);
}

TEST_P(ValidWidths, NegativeOnlyRangeIsNormalized) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    ExpectEncoding(packer.pack({-30, -20, -10}),
                   {0, Word(MaxCode(bits) / 2), MaxCode(bits)}, bits);
}

TEST_P(ValidWidths, UnsortedInputPreservesItsOriginalOrder) {
    const auto bits = GetParam();
    const auto max = MaxCode(bits);
    VectorPacker<int, Word> packer(bits);
    ExpectEncoding(packer.pack({3, 0, 4, 1, 2}),
                   {Word(3u * max / 4), 0, max, Word(max / 4), Word(max / 2)}, bits);
}

TEST_P(ValidWidths, DescendingInputIsNotSortedDuringPacking) {
    const auto bits = GetParam();
    const auto max = MaxCode(bits);
    VectorPacker<int, Word> packer(bits);
    ExpectEncoding(packer.pack({4, 3, 2, 1, 0}),
                   {max, Word(3u * max / 4), Word(max / 2), Word(max / 4), 0}, bits);
}

TEST_P(ValidWidths, InputVectorIsNotModified) {
    VectorPacker<int, Word> packer(GetParam());
    const std::vector<int> original{9, -4, 3, 8, 1, -4, 9};
    auto input = original;
    (void)packer.pack(input);
    EXPECT_EQ(input, original);
}

TEST_P(ValidWidths, RepeatedCallsRecalculateRangeAndKeepEarlierResults) {
    const auto bits = GetParam();
    const auto max = MaxCode(bits);
    VectorPacker<int, Word> packer(bits);
    auto first = packer.pack({0, 10, 20});
    ExpectEncoding(first, {0, Word(max / 2), max}, bits);
    ExpectEncoding(packer.pack({120, 100, 110}), {max, 0, Word(max / 2)}, bits);
    EXPECT_TRUE(packer.pack({}).empty());
    EXPECT_EQ(packer.pack({0, 10, 20}), first);
    ExpectEncoding(first, {0, Word(max / 2), max}, bits);
    ASSERT_FALSE(first.empty());
    first[0] ^= Word{0xFFFF};
    ExpectEncoding(packer.pack({0, 10, 20}), {0, Word(max / 2), max}, bits);
}

TEST_P(ValidWidths, UnsignedValuesUseOrdinaryRange) {
    const auto bits = GetParam();
    const auto max = MaxCode(bits);
    VectorPacker<unsigned int, Word> packer(bits);
    ExpectEncoding(packer.pack({0u, 25u, 50u, 75u, 100u}),
                   {0, Word(max / 4), Word(max / 2), Word(3u * max / 4), max}, bits);
}

INSTANTIATE_TEST_SUITE_P(AllSupportedBits, ValidWidths,
    ::testing::Values(std::size_t{2}, 3, 4, 5, 6, 7, 8, 16),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });

template <class T>
class FloatingValues : public ::testing::Test {};
using FloatTypes = ::testing::Types<float, double>;
TYPED_TEST_SUITE(FloatingValues, FloatTypes, );

TYPED_TEST(FloatingValues, FractionalBoundsAreNotTruncatedToInt) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        ExpectEncoding(packer.pack({TypeParam{0.25}, TypeParam{0.5}, TypeParam{0.75}}),
                       {0, Word(MaxCode(bits) / 2), MaxCode(bits)}, bits);
    }
}

TYPED_TEST(FloatingValues, FractionalNegativeRangeIsPreserved) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        ExpectEncoding(packer.pack({TypeParam{-0.75}, TypeParam{-0.5}, TypeParam{-0.25}}),
                       {0, Word(MaxCode(bits) / 2), MaxCode(bits)}, bits);
    }
}

TYPED_TEST(FloatingValues, QuantizationTruncatesInsteadOfRoundingToNearest) {
    // Например, 0.5 * 7 = 3.5 превращается в код 3, а не в 4.
    VectorPacker<TypeParam, Word> packer(3);
    ExpectEncoding(packer.pack({TypeParam{0}, TypeParam{0.125}, TypeParam{0.25},
                                TypeParam{0.5}, TypeParam{0.75}, TypeParam{0.875}, TypeParam{1}}),
                   {0, 0, 1, 3, 5, 6, 7}, 3);
}

} // namespace
