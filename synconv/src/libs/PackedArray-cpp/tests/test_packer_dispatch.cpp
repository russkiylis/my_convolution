#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <climits>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace {
using PackedArrayCpp::VectorPacker;
using packer_test::Codes;
using packer_test::MaxCode;
using packer_test::PackBits;
using packer_test::ReadBits;
using packer_test::Word;

template <class T, class CastWord, class BitwiseWord, std::size_t Bits>
struct DispatchConfiguration {
    using Value = T;
    using CastStorage = CastWord;
    using BitwiseStorage = BitwiseWord;
    static constexpr std::size_t bits = Bits;
};

using DispatchConfigurations = ::testing::Types<
    DispatchConfiguration<float, std::uint8_t, std::uint16_t, 8>,
    DispatchConfiguration<double, std::uint8_t, std::uint16_t, 8>,
    DispatchConfiguration<int, std::uint8_t, std::uint16_t, 8>,
    DispatchConfiguration<unsigned int, std::uint8_t, std::uint16_t, 8>,
    DispatchConfiguration<float, std::uint16_t, std::uint32_t, 16>,
    DispatchConfiguration<double, std::uint16_t, std::uint32_t, 16>,
    DispatchConfiguration<int, std::uint16_t, std::uint32_t, 16>,
    DispatchConfiguration<unsigned int, std::uint16_t, std::uint32_t, 16>>;

template <class T>
std::string SourceTypeName() {
    if constexpr (std::is_same_v<T, float>) return "Float";
    if constexpr (std::is_same_v<T, double>) return "Double";
    if constexpr (std::is_same_v<T, int>) return "Int";
    return "UnsignedInt";
}

struct DispatchNames {
    template <class Config>
    static std::string GetName(int) {
        return SourceTypeName<typename Config::Value>() + "Bits" + std::to_string(Config::bits);
    }
};

template <class Config>
class DispatchPaths : public ::testing::Test {
protected:
    using Value = typename Config::Value;
    using CastWord = typename Config::CastStorage;
    using BitwiseWord = typename Config::BitwiseStorage;
    static constexpr auto Bits = Config::bits;

    // В первом объекте один код равен целому слову (cast), во втором два кода
    // делят слово (bitwise). Нормировка у этих публичных конфигураций одинакова.
    VectorPacker<Value, CastWord> cast{Bits};
    VectorPacker<Value, BitwiseWord> bitwise{Bits};

    static Value Min() {
        if constexpr (std::is_floating_point_v<Value>) return Value{0.25};
        else return Value{10};
    }

    static Value Max() {
        if constexpr (std::is_floating_point_v<Value>) return Value{1.25};
        else return Value{18};
    }

    static std::vector<Value> Input() {
        std::vector<Value> result;
        for (const unsigned numerator : {0, 1, 4, 7, 8, 6, 2, 0, 0}) {
            if constexpr (std::is_floating_point_v<Value>) {
                result.push_back(Min() + static_cast<Value>(numerator) / Value{8});
            } else {
                result.push_back(Min() + static_cast<Value>(numerator));
            }
        }
        return result;
    }

    static Codes ExpectedCodes() {
        Codes result;
        // Положение numerator/8 точно; ожидание считаем целочисленно.
        for (const unsigned numerator : {0, 1, 4, 7, 8, 6, 2, 0, 0}) {
            result.push_back(static_cast<Word>(numerator * MaxCode(Bits) / 8));
        }
        return result;
    }

    static std::vector<Value> ExpectedValues(const Codes& codes) {
        std::vector<Value> result;
        for (const Word code : codes) {
            if constexpr (std::is_floating_point_v<Value>) {
                // Диапазон [0.25, 1.25] имеет ширину ровно один.
                result.push_back(static_cast<Value>(0.25 + double(code) / MaxCode(Bits)));
            } else {
                result.push_back(static_cast<Value>(10u + std::uint32_t{code} * 8u / MaxCode(Bits)));
            }
        }
        return result;
    }

    static void ExpectValues(const std::vector<Value>& actual, const std::vector<Value>& expected) {
        ASSERT_EQ(actual.size(), expected.size());
        for (std::size_t index = 0; index < expected.size(); ++index) {
            SCOPED_TRACE(index);
            if constexpr (std::is_floating_point_v<Value>) {
                EXPECT_NEAR(actual[index], expected[index], 4 * std::numeric_limits<Value>::epsilon());
            } else {
                EXPECT_EQ(actual[index], expected[index]);
            }
        }
    }
};

TYPED_TEST_SUITE(DispatchPaths, DispatchConfigurations, DispatchNames);

TYPED_TEST(DispatchPaths, QuantizedCodesAndStorageMatchIndependentReferences) {
    // Смена ветки меняет размер слов, но сохраняет нормированные коды и их порядок.
    using CastWord = typename TestFixture::CastWord;
    using BitwiseWord = typename TestFixture::BitwiseWord;
    const auto input = TestFixture::Input();
    const auto codes = TestFixture::ExpectedCodes();
    const auto castWords = this->cast.pack(input);
    const auto bitwiseWords = this->bitwise.pack(input);
    EXPECT_EQ(castWords, PackBits<CastWord>(codes, TestFixture::Bits));
    EXPECT_EQ(bitwiseWords, PackBits<BitwiseWord>(codes, TestFixture::Bits));
    EXPECT_EQ(ReadBits(castWords, TestFixture::Bits, input.size()), codes);
    EXPECT_EQ(ReadBits(bitwiseWords, TestFixture::Bits, input.size()), codes);
}

TYPED_TEST(DispatchPaths, FullSequenceDecodesIdenticallyThroughBothPaths) {
    // Проверяем обратную формулу и полный путь; дробные значения квантованы.
    const auto input = TestFixture::Input();
    const auto expected = TestFixture::ExpectedValues(TestFixture::ExpectedCodes());
    const auto castWords = this->cast.pack(input);
    const auto bitwiseWords = this->bitwise.pack(input);
    const auto castValues = this->cast.unpack(castWords, TestFixture::Min(), TestFixture::Max(), input.size());
    const auto bitwiseValues = this->bitwise.unpack(bitwiseWords, TestFixture::Min(), TestFixture::Max(), input.size());
    EXPECT_EQ(castValues, bitwiseValues);
    TestFixture::ExpectValues(castValues, expected);
    TestFixture::ExpectValues(bitwiseValues, expected);
}

TYPED_TEST(DispatchPaths, OriginalCountSelectsTheSamePrefixInBothPaths) {
    // originalCount задаёт число возвращаемых элементов даже при лишних словах.
    const auto input = TestFixture::Input();
    const auto castWords = this->cast.pack(input);
    const auto bitwiseWords = this->bitwise.pack(input);
    for (const std::size_t count : {1, 3, 7, 8}) {
        SCOPED_TRACE(count);
        auto expected = TestFixture::ExpectedValues(TestFixture::ExpectedCodes());
        expected.resize(count);
        const auto castValues = this->cast.unpack(castWords, TestFixture::Min(), TestFixture::Max(), count);
        const auto bitwiseValues = this->bitwise.unpack(bitwiseWords, TestFixture::Min(), TestFixture::Max(), count);
        EXPECT_EQ(castValues, bitwiseValues);
        TestFixture::ExpectValues(castValues, expected);
        TestFixture::ExpectValues(bitwiseValues, expected);
    }
}

TYPED_TEST(DispatchPaths, ZeroCountIgnoresNonemptyStorageForOrdinaryAndEqualBounds) {
    // При запросе нуля элементов результат пуст даже для диапазона-константы.
    using Value = typename TestFixture::Value;
    const auto input = TestFixture::Input();
    const auto castWords = this->cast.pack(input);
    const auto bitwiseWords = this->bitwise.pack(input);
    EXPECT_TRUE(this->cast.unpack(castWords, TestFixture::Min(), TestFixture::Max(), 0).empty());
    EXPECT_TRUE(this->bitwise.unpack(bitwiseWords, TestFixture::Min(), TestFixture::Max(), 0).empty());
    EXPECT_TRUE(this->cast.unpack(castWords, Value{7}, Value{7}, 0).empty());
    EXPECT_TRUE(this->bitwise.unpack(bitwiseWords, Value{7}, Value{7}, 0).empty());
}

TYPED_TEST(DispatchPaths, MissingCodesAreRejectedBeforeDecodingEvenWithEqualBounds) {
    // В cast-буфере три поля, в bitwise-буфере четыре с заполнением: пяти нет.
    using Value = typename TestFixture::Value;
    using CastWord = typename TestFixture::CastWord;
    using BitwiseWord = typename TestFixture::BitwiseWord;
    const Codes codes{0, MaxCode(TestFixture::Bits), 0};
    const auto castWords = PackBits<CastWord>(codes, TestFixture::Bits);
    const auto bitwiseWords = PackBits<BitwiseWord>(codes, TestFixture::Bits);
    EXPECT_THROW(this->cast.unpack(castWords, TestFixture::Min(), TestFixture::Max(), 5), std::invalid_argument);
    EXPECT_THROW(this->bitwise.unpack(bitwiseWords, TestFixture::Min(), TestFixture::Max(), 5), std::invalid_argument);
    EXPECT_THROW(this->cast.unpack(castWords, Value{7}, Value{7}, 5), std::invalid_argument);
    EXPECT_THROW(this->bitwise.unpack(bitwiseWords, Value{7}, Value{7}, 5), std::invalid_argument);
}

TYPED_TEST(DispatchPaths, EmptyStorageRejectsNonzeroCountForOrdinaryAndEqualBounds) {
    // Пустой вектор допустим только с count=0; min==max не отменяет проверку длины.
    using Value = typename TestFixture::Value;
    EXPECT_TRUE(this->cast.pack({}).empty());
    EXPECT_TRUE(this->bitwise.pack({}).empty());
    EXPECT_TRUE(this->cast.unpack({}, TestFixture::Min(), TestFixture::Max(), 0).empty());
    EXPECT_TRUE(this->bitwise.unpack({}, TestFixture::Min(), TestFixture::Max(), 0).empty());
    EXPECT_THROW(this->cast.unpack({}, TestFixture::Min(), TestFixture::Max(), 1), std::invalid_argument);
    EXPECT_THROW(this->bitwise.unpack({}, TestFixture::Min(), TestFixture::Max(), 1), std::invalid_argument);
    EXPECT_THROW(this->cast.unpack({}, Value{7}, Value{7}, 1), std::invalid_argument);
    EXPECT_THROW(this->bitwise.unpack({}, Value{7}, Value{7}, 1), std::invalid_argument);
}

TYPED_TEST(DispatchPaths, TrailingZeroCodesRemainRealMinimumValues) {
    // Три конечных нулевых кода — данные, а не заполнение, их нельзя отбрасывать.
    using CastWord = typename TestFixture::CastWord;
    using BitwiseWord = typename TestFixture::BitwiseWord;
    const Codes codes{0, MaxCode(TestFixture::Bits), 0, 0, 0};
    const auto expected = TestFixture::ExpectedValues(codes);
    const auto castWords = this->cast.pack(expected);
    const auto bitwiseWords = this->bitwise.pack(expected);
    EXPECT_EQ(castWords, PackBits<CastWord>(codes, TestFixture::Bits));
    EXPECT_EQ(bitwiseWords, PackBits<BitwiseWord>(codes, TestFixture::Bits));
    EXPECT_EQ(this->cast.unpack(castWords, TestFixture::Min(), TestFixture::Max(), expected.size()), expected);
    EXPECT_EQ(this->bitwise.unpack(bitwiseWords, TestFixture::Min(), TestFixture::Max(), expected.size()), expected);
}

TYPED_TEST(DispatchPaths, ConstantInputsKeepTheirLengthAndObeyOriginalCount) {
    // Нулевые коды восстанавливают константу, но число элементов всё равно задаёт count.
    using Value = typename TestFixture::Value;
    using CastWord = typename TestFixture::CastWord;
    using BitwiseWord = typename TestFixture::BitwiseWord;
    const std::vector<Value> input(5, Value{7});
    const auto castWords = this->cast.pack(input);
    const auto bitwiseWords = this->bitwise.pack(input);
    EXPECT_EQ(castWords, PackBits<CastWord>(Codes(5, 0), TestFixture::Bits));
    EXPECT_EQ(bitwiseWords, PackBits<BitwiseWord>(Codes(5, 0), TestFixture::Bits));
    EXPECT_EQ(this->cast.unpack(castWords, Value{7}, Value{7}, 5), input);
    EXPECT_EQ(this->bitwise.unpack(bitwiseWords, Value{7}, Value{7}, 5), input);
    const std::vector<Value> prefix(3, Value{7});
    EXPECT_EQ(this->cast.unpack(castWords, Value{7}, Value{7}, 3), prefix);
    EXPECT_EQ(this->bitwise.unpack(bitwiseWords, Value{7}, Value{7}, 3), prefix);
    EXPECT_TRUE(this->cast.unpack(castWords, Value{7}, Value{7}, 0).empty());
    EXPECT_TRUE(this->bitwise.unpack(bitwiseWords, Value{7}, Value{7}, 0).empty());
    EXPECT_THROW(this->cast.unpack(castWords, Value{7}, Value{7}, 7), std::invalid_argument);
    EXPECT_THROW(this->bitwise.unpack(bitwiseWords, Value{7}, Value{7}, 7), std::invalid_argument);
}

template <class T>
class PublicRawDispatch : public ::testing::Test {};
using OrdinaryInputTypes = ::testing::Types<float, double, int, unsigned int>;

struct InputTypeNames {
    template <class T>
    static std::string GetName(int) { return SourceTypeName<T>(); }
};

TYPED_TEST_SUITE(PublicRawDispatch, OrdinaryInputTypes, InputTypeNames);

TYPED_TEST(PublicRawDispatch, ConstructorAllowsNative32ButRejectsNative64) {
    // Для float/int/unsigned int разрешён raw на 32 битах. Собственная ширина
    // double равна 64 битам и остаётся запрещённой; double с n=32 нормируется.
    using Packer = VectorPacker<TypeParam, std::uint32_t>;
    constexpr auto nativeBits = sizeof(TypeParam) * CHAR_BIT;
    ASSERT_TRUE(nativeBits == 32 || nativeBits == 64);
    if constexpr (nativeBits == 32) {
        EXPECT_NO_THROW((Packer(nativeBits)));
    } else {
        EXPECT_THROW((Packer(nativeBits)), std::logic_error);
    }
}

} // namespace
