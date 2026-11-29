#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <ostream>
#include <random>
#include <string>
#include <type_traits>
#include <utility>

namespace {
using PackedArrayCpp::VectorPacker;
using namespace packer_test;

struct Encoding {
    std::size_t wordBits;
    std::size_t valueBits;
};

// Читаемое имя параметра в сообщениях GoogleTest/CTest вместо дампа байтов.
void PrintTo(const Encoding& encoding, std::ostream* output) {
    *output << "Word" << encoding.wordBits << "Bits" << encoding.valueBits;
}

// 23 пары для нормировки на 2–8 и 16 битах: 7 для uint8_t и по 8 для uint16_t/uint32_t.
// Каждая пара получает отдельное имя в GoogleTest и CTest, без скрытых skip.
std::vector<Encoding> Encodings() {
    std::vector<Encoding> result;
    for (const std::size_t wordBits : {8, 16, 32}) {
        for (const auto bits : SupportedWidths()) {
            if (bits <= wordBits) result.push_back({wordBits, bits});
        }
    }
    return result;
}

template <class T> struct TypeTag { using type = T; };

class CodewordWidths : public ::testing::TestWithParam<Encoding> {
protected:
    template <class Check>
    void WithWord(Check check) {
        switch (GetParam().wordBits) {
            case 8: check(TypeTag<std::uint8_t>{}); break;
            case 16: check(TypeTag<std::uint16_t>{}); break;
            case 32: check(TypeTag<std::uint32_t>{}); break;
            default: FAIL() << "Unexpected codeword width";
        }
    }
};

// Создаём значения, которые дают заранее выбранные коды. Делитель 2^bits
// представим точно: floor((code+1)*(2^bits-1)/2^bits) == code для code > 0.
// В тестовом наборе обязательно есть 0 и MaxCode, задающие общий диапазон.
std::vector<int> ExactCodeInput(const Codes& codes) {
    std::vector<int> input;
    for (const auto code : codes) input.push_back(code == 0 ? 0 : int{code} + 1);
    return input;
}

Codes Endpoints(std::size_t count, std::size_t bits) {
    Codes codes(count, 0);
    for (std::size_t i = 1; i < count; i += 2) codes[i] = MaxCode(bits);
    return codes;
}

template <class T, class W>
void CheckPipeline(std::size_t bits) {
    // Входы обычного масштаба; дробные числа кратны степени двойки.
    const T minimum = [] {
        if constexpr (std::is_floating_point_v<T>) return T{-1.25};
        else if constexpr (std::is_signed_v<T>) return T{-128};
        else return T{10};
    }();
    constexpr int range = std::is_floating_point_v<T> ? 4 : 256;
    const T maximum = static_cast<T>(minimum + range);
    std::mt19937 random(0x574F5244u + static_cast<unsigned>(bits));
    std::vector<T> input;
    Codes codes;
    for (std::size_t i = 0; i < 259; ++i) {
        const unsigned numerator = i == 0 ? 0 : i == 1 ? 256 : random() % 257;
        input.push_back(static_cast<T>(minimum + double(numerator) * range / 256));
        // Ожидаемую нормировку вычисляем целочисленно, без normalize().
        codes.push_back(static_cast<Word>(numerator * MaxCode(bits) / 256));
    }
    const auto original = input;
    VectorPacker<T, W> encoder(bits);
    const auto packed = encoder.pack(input);
    ExpectEncoding(packed, codes, bits);
    EXPECT_EQ(input, original);

    // Новый объект и явная длина: декодер не зависит от истории упаковщика.
    VectorPacker<T, W> decoder(bits);
    const auto decoded = decoder.unpack(packed, minimum, maximum, input.size());
    ASSERT_EQ(decoded.size(), input.size());
    for (std::size_t i = 0; i < input.size(); ++i) {
        SCOPED_TRACE(i);
        const double reference = double(minimum) + double(range) * codes[i] / MaxCode(bits);
        if constexpr (std::is_floating_point_v<T>) {
            const double tolerance = 16 * std::numeric_limits<T>::epsilon();
            ASSERT_TRUE(std::isfinite(decoded[i]));
            EXPECT_NEAR(decoded[i], reference, tolerance);
            EXPECT_NEAR(decoded[i], input[i], double(range) / MaxCode(bits) + tolerance);
        } else {
            EXPECT_EQ(decoded[i], static_cast<T>(reference));
            // Целый результат дополнительно усекается в сторону нуля.
            EXPECT_LE(std::abs(double(decoded[i]) - input[i]), double(range) / MaxCode(bits) + 1);
        }
    }
}

// Полный путь: исходные числа -> нормированные коды -> слова выбранного типа
// -> отдельный декодер -> восстановленные числа с учётом потерь квантования.
TEST_P(CodewordWidths, FloatPipelineMatchesIndependentCodesAndErrorBound) {
    WithWord([&](auto tag) { CheckPipeline<float, typename decltype(tag)::type>(GetParam().valueBits); });
}

TEST_P(CodewordWidths, DoublePipelineMatchesIndependentCodesAndErrorBound) {
    WithWord([&](auto tag) { CheckPipeline<double, typename decltype(tag)::type>(GetParam().valueBits); });
}

TEST_P(CodewordWidths, IntPipelineMatchesIndependentCodesAndErrorBound) {
    WithWord([&](auto tag) { CheckPipeline<int, typename decltype(tag)::type>(GetParam().valueBits); });
}

TEST_P(CodewordWidths, UnsignedIntPipelineMatchesIndependentCodesAndErrorBound) {
    WithWord([&](auto tag) { CheckPipeline<unsigned int, typename decltype(tag)::type>(GetParam().valueBits); });
}

template <class T, class W>
void CheckEmptyAndConstant(std::size_t bits) {
    VectorPacker<T, W> packer(bits);
    EXPECT_TRUE(packer.pack({}).empty());
    EXPECT_TRUE(packer.unpack({}, T{0}, T{10}).empty());
    EXPECT_TRUE(packer.unpack({}, T{0}, T{10}, 0).empty());
    const T constant = [] {
        if constexpr (std::is_floating_point_v<T>) return T{0.375};
        else return T{7};
    }();
    for (const std::size_t count : {1, 2, 3, 7, 8, 9, 15, 16, 17, 31, 32, 33}) {
        SCOPED_TRACE(count);
        const std::vector<T> input(count, constant);
        const auto packed = packer.pack(input);
        ExpectEncoding(packed, Codes(count, 0), bits);
        EXPECT_EQ(packer.unpack(packed, constant, constant, count), input);
    }
}

// При n=2–8/16 константа даёт нулевые нормированные коды, даже если размеры
// float и uint32_t совпадают. Сохранение байтов при n=32 проверяется отдельно.
TEST_P(CodewordWidths, EmptyAndConstantInputsWorkForAllFourSourceTypes) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        CheckEmptyAndConstant<int, W>(bits);
        CheckEmptyAndConstant<unsigned int, W>(bits);
        CheckEmptyAndConstant<float, W>(bits);
        CheckEmptyAndConstant<double, W>(bits);
    });
}

// Размер в словах зависит от выбранного типа; битовое заполнение хвоста — нет.
TEST_P(CodewordWidths, AllShortLengthsHaveExactStorageSizeAndZeroPadding) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        VectorPacker<int, W> packer(bits);
        for (std::size_t count = 0; count <= 97; ++count) {
            SCOPED_TRACE(count);
            const auto codes = Endpoints(count, bits);
            ExpectEncoding(packer.pack(ExactCodeInput(codes)), codes, bits);
        }
    });
}

// За wordBits/gcd(wordBits,bits) позиций перебираются все достижимые сдвиги.
// Единичный бит проверяет в том числе старший бит слова и переход в следующее.
TEST_P(CodewordWidths, EveryCodeBitPacksAtEveryReachableOffset) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        const auto period = StorageBits<W> / std::gcd(StorageBits<W>, bits);
        VectorPacker<int, W> packer(bits);
        for (std::size_t position = 0; position < period; ++position) {
            for (std::size_t bit = 0; bit < bits; ++bit) {
                SCOPED_TRACE("position=" + std::to_string(position) + ", bit=" + std::to_string(bit));
                Codes codes(period + 2, 0);
                codes.back() = MaxCode(bits);
                codes[position] = static_cast<Word>(1u << bit);
                ExpectEncoding(packer.pack(ExactCodeInput(codes)), codes, bits);
            }
        }
    });
}

// Распаковка проверяется на словах эталона, поэтому pack/unpack не могут
// взаимно скрыть одинаковую ошибку расположения битов.
TEST_P(CodewordWidths, EveryCodeBitUnpacksAtEveryReachableOffset) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        const auto period = StorageBits<W> / std::gcd(StorageBits<W>, bits);
        VectorPacker<int, W> decoder(bits);
        for (std::size_t position = 0; position < period; ++position) {
            for (std::size_t bit = 0; bit < bits; ++bit) {
                SCOPED_TRACE("position=" + std::to_string(position) + ", bit=" + std::to_string(bit));
                Codes codes(period + 1, 0);
                codes[position] = static_cast<Word>(1u << bit);
                const auto words = PackBits<W>(codes, bits);
                EXPECT_EQ(decoder.unpack(words, 0, int{MaxCode(bits)}, codes.size()),
                          (std::vector<int>(codes.begin(), codes.end())));
            }
        }
    });
}

// Среди максимальных кодов оставляем один нулевой: соседние единицы не должны
// попадать в его поле ни при упаковке, ни при распаковке на границе слов.
TEST_P(CodewordWidths, NeighbouringOneBitsDoNotLeakIntoZeroFields) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        const auto period = StorageBits<W> / std::gcd(StorageBits<W>, bits);
        VectorPacker<int, W> packer(bits);
        for (std::size_t position = 0; position < period; ++position) {
            SCOPED_TRACE(position);
            Codes codes(period + 2, MaxCode(bits));
            codes[position] = 0;
            ExpectEncoding(packer.pack(ExactCodeInput(codes)), codes, bits);
            EXPECT_EQ(packer.unpack(PackBits<W>(codes, bits), 0, int{MaxCode(bits)}, codes.size()),
                      (std::vector<int>(codes.begin(), codes.end())));
        }
    });
}

// Все коды 0..65535 при bits=16 — это обычные int-входы 0..65536,
// а не экстремальные входные uint64_t. Проверяется отсутствие усечения кода.
TEST_P(CodewordWidths, EveryRepresentableCodePacksAndUnpacks) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        Codes codes;
        for (unsigned code = 0; code <= MaxCode(bits); ++code) codes.push_back(static_cast<Word>(code));
        VectorPacker<int, W> packer(bits);
        ExpectEncoding(packer.pack(ExactCodeInput(codes)), codes, bits);
        EXPECT_EQ(packer.unpack(PackBits<W>(codes, bits), 0, int{MaxCode(bits)}, codes.size()),
                  (std::vector<int>(codes.begin(), codes.end())));
    });
}

// Произвольные слова, включая старший установленный бит, читаем независимо
// от упаковщика. Старый unpack без count должен вернуть только полные поля.
TEST_P(CodewordWidths, RandomWordsDecodeLikeIndependentReaderWithoutModifyingInput) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        std::mt19937 random(0x554E5752u + static_cast<unsigned>(bits));
        VectorPacker<int, W> decoder(bits);
        for (std::size_t wordCount = 1; wordCount <= 33; ++wordCount) {
            SCOPED_TRACE(wordCount);
            std::vector<W> words(wordCount);
            for (auto& word : words) word = static_cast<W>(random());
            words.front() |= static_cast<W>(W{1} << (StorageBits<W> - 1));
            const auto original = words;
            const auto count = wordCount * StorageBits<W> / bits;
            const auto codes = ReadBits(words, bits, count);
            const std::vector<int> expected(codes.begin(), codes.end());
            EXPECT_EQ(decoder.unpack(words, 0, int{MaxCode(bits)}, count), expected);
            EXPECT_EQ(decoder.unpack(words, 0, int{MaxCode(bits)}), expected);
            EXPECT_EQ(words, original);
        }
    });
}

// Лишние биты и даже дополнительные слова за originalCount не являются данными.
// Последние настоящие нулевые коды при этом должны сохраняться.
TEST_P(CodewordWidths, ExplicitCountIgnoresDirtyPaddingAndExtraWords) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        VectorPacker<int, W> decoder(bits);
        for (std::size_t count = 3; count <= StorageBits<W> + 3; ++count) {
            SCOPED_TRACE(count);
            Codes codes(count, 0);
            codes[1] = MaxCode(bits);
            auto words = PackBits<W>(codes, bits);
            const auto used = count * bits % StorageBits<W>;
            if (used != 0) {
                const auto usedMask = (W{1} << used) - 1;
                words.back() |= static_cast<W>(std::numeric_limits<W>::max() ^ usedMask);
            }
            words.push_back(std::numeric_limits<W>::max());
            EXPECT_EQ(decoder.unpack(words, 0, int{MaxCode(bits)}, count),
                      (std::vector<int>(codes.begin(), codes.end())));
        }
    });
}

// Слова создаёт эталон. Проверяем длины до/на/после границы полного блока,
// включая случай, когда последнее значение пересекает границу слов.
TEST_P(CodewordWidths, ExactCountRestoresLengthsAroundAlignedBlocks) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        const auto block = StorageBits<W> / std::gcd(StorageBits<W>, bits);
        VectorPacker<int, W> decoder(bits);
        for (const auto count : {std::size_t{1}, block, block + 1, 2 * block - 1, 3 * block + 1}) {
            SCOPED_TRACE(count);
            const auto codes = Endpoints(count, bits);
            const auto words = PackBits<W>(codes, bits);
            EXPECT_EQ(decoder.unpack(words, 0, int{MaxCode(bits)}, count),
                      (std::vector<int>(codes.begin(), codes.end())));
        }
    });
}

// Удаление последнего нужного слова должно отклоняться до чтения памяти.
// Проверка обязательна и для постоянного диапазона min == max.
TEST_P(CodewordWidths, MissingCodewordsAreRejectedIncludingConstantRanges) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        const auto count = StorageBits<W> / bits + 1;
        auto words = PackBits<W>(Endpoints(count, bits), bits);
        ASSERT_GE(words.size(), 2u);
        words.pop_back();
        VectorPacker<int, W> decoder(bits);
        EXPECT_THROW(decoder.unpack(words, 0, int{MaxCode(bits)}, count), std::invalid_argument);
        EXPECT_THROW(decoder.unpack(words, 7, 7, count), std::invalid_argument);
        EXPECT_THROW(decoder.unpack({}, 0, int{MaxCode(bits)}, 1), std::invalid_argument);
    });
}

// Проверяем защиту арифметики размера, не выделяя огромный вектор.
TEST_P(CodewordWidths, ImpossibleCountIsRejectedBeforeMultiplicationOrAllocation) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        VectorPacker<int, W> decoder(GetParam().valueBits);
        EXPECT_THROW(decoder.unpack({}, 0, 10, std::numeric_limits<std::size_t>::max()),
                     std::invalid_argument);
    });
}

// Нулевая исходная длина означает пустой результат даже при непустом хранилище.
TEST_P(CodewordWidths, ZeroCountReturnsEmptyWithOrWithoutStorage) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        VectorPacker<int, W> decoder(GetParam().valueBits);
        EXPECT_TRUE(decoder.unpack({}, 0, 10, 0).empty());
        EXPECT_TRUE(decoder.unpack({std::numeric_limits<W>::max()}, 0, 10, 0).empty());
    });
}

// Один объект пересчитывает диапазон на каждом pack, не хранит старые биты,
// не изменяет вход и возвращает независимые векторы результатов.
TEST_P(CodewordWidths, RepeatedCallsUseNewRangesAndReturnIndependentStorage) {
    WithWord([&](auto tag) {
        using W = typename decltype(tag)::type;
        const auto bits = GetParam().valueBits;
        VectorPacker<float, W> packer(bits);
        const std::vector<float> input{-1, 1, -1, 1, -1};
        auto first = packer.pack(input);
        const auto saved = first;
        ExpectEncoding(first, Endpoints(input.size(), bits), bits);
        ExpectEncoding(packer.pack({10, 20}), Codes{0, MaxCode(bits)}, bits);
        ExpectEncoding(packer.pack({0.375f}), Codes{0}, bits);
        EXPECT_TRUE(packer.pack({}).empty());
        EXPECT_EQ(packer.pack(input), saved);
        ASSERT_FALSE(first.empty());
        first.front() ^= W{1};
        EXPECT_EQ(packer.pack(input), saved);
        EXPECT_EQ(input, (std::vector<float>{-1, 1, -1, 1, -1}));
    });
}

INSTANTIATE_TEST_SUITE_P(AllStorageAndValueWidths, CodewordWidths,
    ::testing::ValuesIn(Encodings()),
    [](const ::testing::TestParamInfo<Encoding>& info) {
        return "Word" + std::to_string(info.param.wordBits) + "Bits" + std::to_string(info.param.valueBits);
    });

template <class W> class CodewordTypes : public ::testing::Test {};
using StorageTypes = ::testing::Types<std::uint8_t, std::uint16_t, std::uint32_t>;
struct StorageNames {
    template <class W> static std::string GetName(int) {
        return "Uint" + std::to_string(StorageBits<W>);
    }
};
TYPED_TEST_SUITE(CodewordTypes, StorageTypes, StorageNames);

// Выбранный тип должен определять настоящий value_type результата, а не только
// размеры в формулах. Это ловит оставленный vector<uint16_t> в алиасе.
// Проверяем публичный API: normalize/denormalize могут оставаться private.
TYPED_TEST(CodewordTypes, PublicOperationsUseTheSelectedCodewordType) {
    using Packer = VectorPacker<float, TypeParam>;
    using Packed = decltype(std::declval<Packer&>().pack(std::declval<const std::vector<float>&>()));
    using Decoded = decltype(std::declval<Packer&>().unpack(
        std::declval<const Packed&>(), 0.0f, 1.0f, std::size_t{2}));
    EXPECT_TRUE((std::is_same_v<Packed, std::vector<TypeParam>>));
    EXPECT_TRUE((std::is_same_v<Decoded, std::vector<float>>));
    Packer packer(2);
    const auto packed = packer.pack({0, 1});
    EXPECT_EQ(packed, (std::vector<TypeParam>{0x0C}));
    EXPECT_EQ(packer.unpack(packed, 0.0f, 1.0f, 2), (std::vector<float>{0, 1}));
}

// Допустимы 2–8, 16 и 32 бита, если кодовое слово достаточно широкое.
// 32 проверяем отдельно от эталона нормировки, рассчитанного на коды до 16 бит.
TYPED_TEST(CodewordTypes, ConstructorRespectsBothSupportedWidthsAndWordCapacity) {
    using Packer = VectorPacker<int, TypeParam>;
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        if (bits <= StorageBits<TypeParam>) EXPECT_NO_THROW((Packer(bits)));
        else EXPECT_THROW((Packer(bits)), std::logic_error);
    }
    if constexpr (StorageBits<TypeParam> >= 32) {
        EXPECT_NO_THROW((Packer(32)));
    } else {
        EXPECT_THROW((Packer(32)), std::logic_error);
    }
    for (const std::size_t bits : {0, 1, 9, 10, 11, 12, 13, 14, 15, 17, 31, 33, 64}) {
        SCOPED_TRACE(bits);
        EXPECT_THROW((Packer(bits)), std::logic_error);
    }
}

// Ручной пример одного потока 4-битных кодов: группировка по словам меняется,
// сами коды и их порядок сохраняются. Одновременно проверяем новый эталон.
TYPED_TEST(CodewordTypes, FourBitCodesMatchHandWrittenWordsForEachStorageType) {
    Codes codes;
    for (unsigned code = 0; code < 16; ++code) codes.push_back(static_cast<Word>(code));
    const std::vector<TypeParam> expected = [] {
        if constexpr (sizeof(TypeParam) == 1)
            return std::vector<TypeParam>{0x10, 0x32, 0x54, 0x76, 0x98, 0xBA, 0xDC, 0xFE};
        else if constexpr (sizeof(TypeParam) == 2)
            return std::vector<TypeParam>{0x3210, 0x7654, 0xBA98, 0xFEDC};
        else return std::vector<TypeParam>{0x76543210u, 0xFEDCBA98u};
    }();
    EXPECT_EQ(PackBits<TypeParam>(codes, 4), expected);
    EXPECT_EQ(ReadBits(expected, 4, codes.size()), codes);
    VectorPacker<int, TypeParam> packer(4);
    EXPECT_EQ(packer.pack(ExactCodeInput(codes)), expected);
    EXPECT_EQ(packer.unpack(expected, 0, 15, codes.size()), (std::vector<int>(codes.begin(), codes.end())));
}

// 3-битный поток пересекает границы 8/16-битных слов и оставляет хвост в 32-битном.
TYPED_TEST(CodewordTypes, ThreeBitReferenceMatchesHandWrittenWordsAndTail) {
    const Codes codes{0, 1, 2, 3, 4, 5, 6, 7};
    const std::vector<TypeParam> expected = [] {
        if constexpr (sizeof(TypeParam) == 1) return std::vector<TypeParam>{0x88, 0xC6, 0xFA};
        else if constexpr (sizeof(TypeParam) == 2) return std::vector<TypeParam>{0xC688, 0x00FA};
        else return std::vector<TypeParam>{0x00FAC688u};
    }();
    EXPECT_EQ(PackBits<TypeParam>(codes, 3), expected);
    EXPECT_EQ(ReadBits(expected, 3, codes.size()), codes);
    EXPECT_TRUE(PackBits<TypeParam>({}, 3).empty());
    EXPECT_TRUE(ReadBits<TypeParam>({}, 3, 0).empty());
}

TEST(CodewordExamples, Uint32StoresTwoSixteenBitCodesPerWord) {
    VectorPacker<float, std::uint32_t> packer(16);
    const std::vector<float> input{0, 1, 0, 1, 0};
    const std::vector<std::uint32_t> expected{0xFFFF0000u, 0xFFFF0000u, 0};
    EXPECT_EQ(packer.pack(input), expected);
    EXPECT_EQ(packer.unpack(expected, 0.0f, 1.0f, input.size()), input);
}

TEST(CodewordExamples, Uint8RejectsSixteenBitsButAcceptsExactlyEight) {
    using Packer = VectorPacker<float, std::uint8_t>;
    EXPECT_THROW((Packer(16)), std::logic_error);
    Packer packer(8);
    EXPECT_EQ(packer.pack({10, 20}), (std::vector<std::uint8_t>{0, 255}));
}

// Код 2 начинается в бите 30. Его единица в бите 31 не должна превращаться
// в дополнительные единицы при чтении через границу uint32_t-слов.
TEST(CodewordExamples, HighBitDoesNotSignExtendAcrossUint32Boundary) {
    VectorPacker<int, std::uint32_t> packer(3);
    const std::vector<std::uint32_t> words{0x80000038u, 0};
    const std::vector<int> expected{0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 2};
    EXPECT_EQ(packer.unpack(words, 0, 7, expected.size()), expected);
    EXPECT_EQ(packer.pack(ExactCodeInput(Codes(expected.begin(), expected.end()))), words);
}
} // namespace
