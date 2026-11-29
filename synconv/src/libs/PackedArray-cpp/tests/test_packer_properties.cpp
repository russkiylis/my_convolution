#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <random>
#include <string>

namespace {
using PackedArrayCpp::VectorPacker;
using namespace packer_test;

class PackingProperties : public ::testing::TestWithParam<std::size_t> {};

// Только два исходных значения: эти проверки расположения битов не зависят
// от выбора округления и погрешностей нормировки промежуточных значений.
std::vector<int> EndpointInput(const Codes& codes) {
    std::vector<int> input;
    input.reserve(codes.size());
    for (const auto code : codes) {
        input.push_back(code == 0 ? -4 : 12);
    }
    return input;
}

TEST_P(PackingProperties, AlternatingEndpointsMatchFixedWords) {
    const auto bits = GetParam();
    Codes expected;
    switch (bits) {
        case 2: expected = {0xCCCC, 0x0000}; break;
        case 3: expected = {0x8E38, 0x00E3}; break;
        case 4: expected = {0xF0F0, 0xF0F0, 0x0000}; break;
        case 5: expected = {0x83E0, 0x3E0F, 0x00F8}; break;
        case 6: expected = {0x0FC0, 0xC0FC, 0xFC0F, 0x0000}; break;
        case 7: expected = {0x3F80, 0x0FE0, 0x03F8, 0x00FE}; break;
        case 8: expected = {0xFF00, 0xFF00, 0xFF00, 0xFF00, 0x0000}; break;
        case 16: expected = {0, 0xFFFF, 0, 0xFFFF, 0, 0xFFFF, 0, 0xFFFF, 0}; break;
        default: FAIL() << "Unexpected test parameter";
    }
    VectorPacker<int, Word> packer(bits);
    EXPECT_EQ(packer.pack({-4, 12, -4, 12, -4, 12, -4, 12, -4}), expected);
}

TEST_P(PackingProperties, LengthsAroundWordBoundariesHaveExactSizeAndZeroPadding) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    std::vector<std::size_t> lengths;
    for (std::size_t count = 2; count <= 65; ++count) lengths.push_back(count);
    for (const std::size_t count : {127, 128, 129, 255, 256, 257, 1023, 1024, 1025}) {
        lengths.push_back(count);
    }
    for (const auto count : lengths) {
        SCOPED_TRACE(count);
        Codes codes(count, 0);
        for (std::size_t index = 1; index < count; ++index) {
            codes[index] = index % 2 ? MaxCode(bits) : 0;
        }
        ExpectEncoding(packer.pack(EndpointInput(codes)), codes, bits);
    }
}

TEST_P(PackingProperties, SingleMaximumWorksAtEveryReachableBitOffset) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    for (std::size_t position = 0; position < 33; ++position) {
        SCOPED_TRACE(position);
        Codes codes(33, 0);
        codes[position] = MaxCode(bits);
        ExpectEncoding(packer.pack(EndpointInput(codes)), codes, bits);
    }
}

TEST_P(PackingProperties, SingleMinimumDoesNotClearNeighbouringFields) {
    const auto bits = GetParam();
    VectorPacker<int, Word> packer(bits);
    for (std::size_t position = 0; position < 33; ++position) {
        SCOPED_TRACE(position);
        Codes codes(33, MaxCode(bits));
        codes[position] = 0;
        ExpectEncoding(packer.pack(EndpointInput(codes)), codes, bits);
    }
}

TEST_P(PackingProperties, SeededRandomEndpointsMatchIndependentBitWriter) {
    const auto bits = GetParam();
    const std::uint32_t seed = 0x5041434Bu + static_cast<std::uint32_t>(bits);
    SCOPED_TRACE(seed);
    std::mt19937 random(seed);
    VectorPacker<int, Word> packer(bits);
    for (std::size_t iteration = 0; iteration < 64; ++iteration) {
        SCOPED_TRACE(iteration);
        Codes codes(2 + random() % 2048, 0);
        for (auto& code : codes) code = (random() & 1u) ? MaxCode(bits) : 0;
        // Оба конца диапазона обязательны: random не должен создать константу.
        codes.front() = 0;
        codes.back() = MaxCode(bits);
        ExpectEncoding(packer.pack(EndpointInput(codes)), codes, bits);
    }
}

TEST_P(PackingProperties, RandomIntermediateValuesMatchExactRationalQuantization) {
    const auto bits = GetParam();
    const std::uint32_t seed = 0x5155414Eu + static_cast<std::uint32_t>(bits);
    SCOPED_TRACE(seed);
    std::mt19937 random(seed);
    VectorPacker<int, Word> packer(bits);
    for (std::size_t iteration = 0; iteration < 32; ++iteration) {
        SCOPED_TRACE(iteration);
        std::vector<int> input(2 + random() % 1024);
        for (auto& value : input) value = static_cast<int>(random() % 257);
        input.front() = 0;
        input.back() = 256;
        Codes codes;
        for (const auto value : input) {
            // Делитель — степень двойки. Ожидание считаем целочисленно,
            // без вызова normalize() и без копирования её float-вычислений.
            codes.push_back(static_cast<Word>(std::uint64_t(value) * MaxCode(bits) / 256));
        }
        ExpectEncoding(packer.pack(input), codes, bits);
    }
}

TEST_P(PackingProperties, EveryRepresentableCodeAppearsInExactDyadicRamp) {
    const auto bits = GetParam();
    const std::uint32_t denominator = std::uint32_t{1} << bits;
    std::vector<int> input;
    Codes codes;
    for (std::uint32_t value = 0; value <= denominator; ++value) {
        input.push_back(static_cast<int>(value));
        codes.push_back(static_cast<Word>(std::uint64_t{value} * MaxCode(bits) / denominator));
    }
    VectorPacker<int, Word> packer(bits);
    ExpectEncoding(packer.pack(input), codes, bits);
}

INSTANTIATE_TEST_SUITE_P(AllSupportedBits, PackingProperties,
    ::testing::Values(std::size_t{2}, 3, 4, 5, 6, 7, 8, 16),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });

template <class T>
class ConstantValues : public ::testing::Test {};
using ConstantTypes = ::testing::Types<int, unsigned int, float, double>;
TYPED_TEST_SUITE(ConstantValues, ConstantTypes, );

// Согласовано с пользователем: при min == max каждый квантованный код равен нулю.
TYPED_TEST(ConstantValues, EmptyInputProducesNoWords) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        EXPECT_TRUE(packer.pack({}).empty());
    }
}

TYPED_TEST(ConstantValues, SingleElementProducesOneZeroWord) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        for (const auto value : {TypeParam{0}, TypeParam{7}, TypeParam{100}}) {
            SCOPED_TRACE(value);
            ExpectEncoding(packer.pack({value}), {0}, bits);
        }
    }
}

TYPED_TEST(ConstantValues, RepeatedConstantRetainsLengthUsingZeroCodes) {
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> packer(bits);
        for (const std::size_t count : {2, 3, 15, 16, 17, 33, 129}) {
            SCOPED_TRACE(count);
            for (const auto value : {TypeParam{0}, TypeParam{7}, TypeParam{100}}) {
                SCOPED_TRACE(value);
                ExpectEncoding(packer.pack(std::vector<TypeParam>(count, value)), Codes(count, 0), bits);
            }
        }
    }
}
} // namespace
