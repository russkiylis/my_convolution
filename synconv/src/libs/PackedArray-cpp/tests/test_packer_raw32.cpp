#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

#include "VectorPacker.h"

namespace {
using PackedArrayCpp::VectorPacker;
using Word = std::uint32_t;

template <class T>
class Raw32 : public ::testing::Test {
protected:
    static_assert(sizeof(T) * CHAR_BIT == 32);
    VectorPacker<T, Word> packer{32};

    static std::vector<T> Input() {
        if constexpr (std::is_same_v<T, float>) {
            return {-2.5f, 1.25f, -0.0f, 0.0f, 0.1f, 0.0f};
        } else if constexpr (std::is_signed_v<T>) {
            return {-17, 0, 1, -2, 19, 0};
        } else {
            return {17u, 0u, 1u, 2u, 19u, 0u};
        }
    }

    static void ExpectSameBytes(const std::vector<T>& actual,
                                const std::vector<T>& expected) {
        ASSERT_EQ(actual.size(), expected.size());
        if (!expected.empty()) {
            EXPECT_EQ(std::memcmp(actual.data(), expected.data(),
                                  expected.size() * sizeof(T)), 0);
        }
    }
};

struct RawTypeNames {
    template <class T>
    static std::string GetName(int) {
        if constexpr (std::is_same_v<T, float>) return "Float";
        if constexpr (std::is_same_v<T, int>) return "Int";
        return "UnsignedInt";
    }
};

using RawInputTypes = ::testing::Types<float, int, unsigned int>;
TYPED_TEST_SUITE(Raw32, RawInputTypes, RawTypeNames);

TYPED_TEST(Raw32, PackPreservesEveryByteAndDoesNotChangeInput) {
    // Проверяем pack отдельно: создаёт элементы, сохраняет все байты и вход.
    const auto input = TestFixture::Input();
    const auto before = input;
    const auto words = this->packer.pack(input);

    ASSERT_EQ(words.size(), input.size());
    EXPECT_EQ(std::memcmp(words.data(), input.data(), input.size() * sizeof(TypeParam)), 0);
    TestFixture::ExpectSameBytes(input, before);
}

TYPED_TEST(Raw32, UnpackKnownWordsWorksWithoutCallingPack) {
    // Независимый вход для unpack: ошибка pack не может скрыть ошибку unpack.
    // У float здесь обычные IEEE-754 значения 1, 2 и 0, у целых — коды 1, 2 и 0.
    if constexpr (std::is_same_v<TypeParam, float>) {
        if (!std::numeric_limits<float>::is_iec559) GTEST_SKIP() << "Requires IEEE-754 float";
    }
    const std::vector<Word> words = [] {
        if constexpr (std::is_same_v<TypeParam, float>) {
            return std::vector<Word>{0x3F800000u, 0x40000000u, 0u};
        } else {
            return std::vector<Word>{1u, 2u, 0u};
        }
    }();
    const auto before = words;
    const std::vector<TypeParam> expected{TypeParam{1}, TypeParam{2}, TypeParam{0}};

    TestFixture::ExpectSameBytes(this->packer.unpack(words, TypeParam{}, TypeParam{}, 3), expected);
    EXPECT_EQ(words, before);
}

TYPED_TEST(Raw32, RoundTripPreservesExactBitsIncludingTrailingZeros) {
    // Raw обязан восстановить исходные биты; у float различаем даже +0 и -0.
    const auto input = TestFixture::Input();
    const auto words = this->packer.pack(input);
    const auto decoded = this->packer.unpack(words, TypeParam{}, TypeParam{}, input.size());
    TestFixture::ExpectSameBytes(decoded, input);
}

TYPED_TEST(Raw32, ExplicitCountSelectsPrefixIncludingZero) {
    // Лишние слова не увеличивают результат, count=0 означает пустой вектор.
    const auto input = TestFixture::Input();
    const auto words = this->packer.pack(input);
    for (std::size_t count = 0; count <= input.size(); ++count) {
        SCOPED_TRACE(count);
        auto expected = input;
        expected.resize(count);
        TestFixture::ExpectSameBytes(
            this->packer.unpack(words, TypeParam{}, TypeParam{}, count), expected);
    }
}

TYPED_TEST(Raw32, MissingWordsAreRejectedBeforeAllocatingTheResult) {
    // Проверяем недостаток слов и заведомо невозможную длину, а не огромные значения.
    const auto words = this->packer.pack(TestFixture::Input());
    EXPECT_THROW(this->packer.unpack(words, TypeParam{}, TypeParam{}, words.size() + 1),
                 std::invalid_argument);
    EXPECT_THROW(this->packer.unpack(words, TypeParam{}, TypeParam{},
                                    std::numeric_limits<std::size_t>::max()),
                 std::invalid_argument);
    EXPECT_THROW(this->packer.unpack({}, TypeParam{}, TypeParam{}, 1), std::invalid_argument);
}

TYPED_TEST(Raw32, EmptyInputWorksWithBothUnpackOverloads) {
    // Пустые данные не должны требовать чтения или записи через data().
    EXPECT_TRUE(this->packer.pack({}).empty());
    EXPECT_TRUE(this->packer.unpack({}, TypeParam{}, TypeParam{}, 0).empty());
    EXPECT_TRUE(this->packer.unpack({}, TypeParam{}, TypeParam{}).empty());
}

TYPED_TEST(Raw32, ThreeArgumentUnpackReadsEveryWordAndIgnoresBounds) {
    // В raw min/max не участвуют: значения вне [10, 11] тоже сохраняются точно.
    const auto input = TestFixture::Input();
    const auto words = this->packer.pack(input);
    TestFixture::ExpectSameBytes(this->packer.unpack(words, TypeParam{10}, TypeParam{11}), input);
}

TYPED_TEST(Raw32, ConstantInputPreservesItsBytesInsteadOfBecomingZeroCodes) {
    // Нулевые коды нужны при нормировке константы; raw сохраняет саму константу.
    const std::vector<TypeParam> input(5, TypeParam{7});
    const auto words = this->packer.pack(input);
    ASSERT_EQ(words.size(), input.size());
    EXPECT_EQ(std::memcmp(words.data(), input.data(), input.size() * sizeof(TypeParam)), 0);
    TestFixture::ExpectSameBytes(this->packer.unpack(words, TypeParam{7}, TypeParam{7}, 5), input);
    TestFixture::ExpectSameBytes(this->packer.unpack(words, TypeParam{7}, TypeParam{7}, 2),
                                std::vector<TypeParam>(2, TypeParam{7}));
}

TYPED_TEST(Raw32, RepeatedCallsWithDifferentLengthsDoNotKeepOldData) {
    // Один объект используется повторно: короткие и пустые входы не получают старый хвост.
    for (const std::size_t count : {6, 1, 0, 5, 2}) {
        SCOPED_TRACE(count);
        auto input = TestFixture::Input();
        input.resize(count);
        const auto words = this->packer.pack(input);
        ASSERT_EQ(words.size(), count);
        TestFixture::ExpectSameBytes(this->packer.unpack(words, TypeParam{}, TypeParam{}, count), input);
    }
}

TEST(Raw32Examples, FloatWordsMatchKnownIeee754Patterns) {
    // Ручной эталон отличает копирование представления float от числового cast/нормировки.
    if (sizeof(float) * CHAR_BIT != 32 || !std::numeric_limits<float>::is_iec559) {
        GTEST_SKIP() << "Requires 32-bit IEEE-754 float";
    }
    VectorPacker<float, Word> packer(32);
    const std::vector<Word> expected{0x3F800000u, 0x40000000u, 0x80000000u};
    EXPECT_EQ(packer.pack({1.0f, 2.0f, -0.0f}), expected);

    const auto decoded = packer.unpack(expected, 0.0f, 0.0f, 3);
    ASSERT_EQ(decoded.size(), 3u);
    EXPECT_EQ(decoded[0], 1.0f);
    EXPECT_EQ(decoded[1], 2.0f);
    EXPECT_EQ(decoded[2], 0.0f);
    EXPECT_TRUE(std::signbit(decoded[2]));
}

} // namespace
