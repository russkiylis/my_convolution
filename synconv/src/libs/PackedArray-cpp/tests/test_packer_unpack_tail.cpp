#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>

namespace {
using PackedArrayCpp::VectorPacker;
using namespace packer_test;

// Чтение за границей под ASan завершает процесс. Изолируем каждый вызов,
// чтобы остальные случаи тоже выполнились. Ожидаем УСПЕХ, а не падение:
// неверные значения, лишние элементы и сигнал санитайзера проваливают тест.
template <class Check>
void ExpectCleanSuccess(Check check) {
    EXPECT_EXIT(
        {
            const auto outcome = check();
            if (!outcome) {
                std::cerr << outcome.message() << '\n';
                std::_Exit(EXIT_FAILURE);
            }
            std::_Exit(EXIT_SUCCESS);
        },
        ::testing::ExitedWithCode(EXIT_SUCCESS), "");
}

template <class T>
::testing::AssertionResult DecodeMatches(std::size_t bits, const Codes& words,
                                        T min, T max, const std::vector<T>& expected) {
    // Свежий объект не мог запомнить длину от предшествующего pack().
    VectorPacker<T, Word> decoder(bits);
    const auto actual = decoder.unpack(words, min, max, expected.size());
    if (actual.size() != expected.size()) {
        return ::testing::AssertionFailure()
            << "bits=" << bits << ", words=" << words.size()
            << ": decoded " << actual.size() << " values; expected " << expected.size()
            << ". Padding must not become additional values.";
    }
    for (std::size_t index = 0; index < expected.size(); ++index) {
        if (actual[index] != expected[index]) {
            return ::testing::AssertionFailure()
                << "bits=" << bits << ", index=" << index
                << ": decoded " << actual[index] << "; expected " << expected[index];
        }
    }
    return ::testing::AssertionSuccess();
}

Codes AlternatingCodes(std::size_t count, std::size_t bits) {
    Codes codes(count, 0);
    for (std::size_t index = 1; index < count; index += 2) {
        codes[index] = MaxCode(bits);
    }
    return codes;
}

void ExpectEndpoints(std::size_t bits, const Codes& codes) {
    SCOPED_TRACE("bits=" + std::to_string(bits) + ", count=" + std::to_string(codes.size()));
    // Берём только концы обычного диапазона: здесь нет погрешности квантования.
    std::vector<int> expected;
    for (const auto code : codes) expected.push_back(code == 0 ? 10 : 20);
    const auto words = PackBits(codes, bits); // Независимый побитовый эталон.
    ExpectCleanSuccess([&] { return DecodeMatches(bits, words, 10, 20, expected); });
}

std::size_t AlignedBlock(std::size_t bits) {
    return WordBits / std::gcd(WordBits, bits);
}

class UnpackTailDeathTest : public ::testing::TestWithParam<std::size_t> {};

// originalCount отделяет настоящие значения от нулевого заполнения слова.
// Заодно проверяем, что декодер не читает неполное поле за концом вектора.
// Ширина 16 служит контролем: один элемент всегда занимает целое слово.
TEST_P(UnpackTailDeathTest, SingleCodeReturnsExactlyOneValue) {
    ExpectEndpoints(GetParam(), Codes{0});
}

TEST_P(UnpackTailDeathTest, TwoCodesReturnExactlyTwoValues) {
    const auto bits = GetParam();
    ExpectEndpoints(bits, Codes{0, MaxCode(bits)});
}

TEST_P(UnpackTailDeathTest, OneElementBeforeAlignedBlockPreservesLength) {
    const auto bits = GetParam();
    const auto block = AlignedBlock(bits);
    // У 16 бит нет неполного слова; проверяем один полноценный элемент.
    const auto count = block > 1 ? block - 1 : 1;
    ExpectEndpoints(bits, AlternatingCodes(count, bits));
}

TEST_P(UnpackTailDeathTest, ExactlyAlignedBlockStillWorks) {
    const auto bits = GetParam();
    ExpectEndpoints(bits, AlternatingCodes(AlignedBlock(bits), bits));
}

TEST_P(UnpackTailDeathTest, OneElementAfterAlignedBlockPreservesLength) {
    const auto bits = GetParam();
    ExpectEndpoints(bits, AlternatingCodes(AlignedBlock(bits) + 1, bits));
}

TEST_P(UnpackTailDeathTest, SeveralFullBlocksAndOneTailValuePreserveLength) {
    const auto bits = GetParam();
    ExpectEndpoints(bits, AlternatingCodes(3 * AlignedBlock(bits) + 1, bits));
}

TEST_P(UnpackTailDeathTest, RealTrailingMinimumValuesAreNotRemoved) {
    const auto bits = GetParam();
    // Последние три кода 0 — настоящие значения 10, а не заполнение слова.
    ExpectEndpoints(bits, Codes{0, MaxCode(bits), 0, 0, 0});
}

INSTANTIATE_TEST_SUITE_P(AllSupportedBits, UnpackTailDeathTest,
    ::testing::Values(std::size_t{2}, 3, 4, 5, 6, 7, 8, 16),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });

TEST(UnpackTailRegressionDeathTest, ThreeBitPackedPairDoesNotReadPastOneWord) {
    const std::vector<float> input{0.0f, 7.0f};
    VectorPacker<float, Word> encoder(3);
    const auto words = encoder.pack(input);
    ASSERT_EQ(words, (Codes{0x0038}));

    // 6 полезных битов + 10 битов заполнения: вернуть нужно только два числа.
    // Регрессия: чтение шестого поля от бита 15 вышло бы за единственное слово.
    ExpectCleanSuccess([&] { return DecodeMatches(3, words, 0.0f, 7.0f, input); });
}

TEST(UnpackTailRegressionDeathTest, LegacyOverloadReadsOnlyCompleteFields) {
    // Без count старый API не отличает заполнение от данных, но не должен
    // читать неполное шестое поле за границей единственного слова.
    ExpectCleanSuccess([] {
        VectorPacker<int, Word> decoder(3);
        const auto actual = decoder.unpack(Codes{0x0038}, 0, 7);
        if (actual != std::vector<int>({0, 7, 0, 0, 0})) {
            return ::testing::AssertionFailure()
                << "Legacy unpack must decode exactly five complete three-bit fields.";
        }
        return ::testing::AssertionSuccess();
    });
}

TEST(UnpackTailRegressionDeathTest, IdenticalWordsCanRepresentDifferentOriginalLengths) {
    const Codes words{0x00F0};
    // Все три разных входа имеют одинаковые min/max и одинаковые слова.
    // Ни удаление нулей с конца, ни размер words не восстановят их длину.
    for (const std::size_t count : {2, 3, 4}) {
        SCOPED_TRACE(count);
        std::vector<int> expected(count, 0);
        expected[1] = 15;
        VectorPacker<int, Word> encoder(4);
        ASSERT_EQ(encoder.pack(expected), words);
        ExpectCleanSuccess([&] { return DecodeMatches(4, words, 0, 15, expected); });
    }
}

TEST(UnpackTailRegressionDeathTest, LastRealValueMayCrossIntoTheFinalWord) {
    // 6 * 3 = 18 полезных битов. Шестой код действительно пересекает границу
    // слов: чтение из второго слова требуется для восстановления настоящего кода.
    const Codes codes{0, 7, 0, 7, 0, 7};
    const auto words = PackBits(codes, 3);
    ASSERT_EQ(words, (Codes{0x8E38, 0x0003}));
    const std::vector<int> expected{0, 7, 0, 7, 0, 7};
    ExpectCleanSuccess([&] { return DecodeMatches(3, words, 0, 7, expected); });
}

template <class T>
class UnpackConstantTailDeathTest : public ::testing::Test {};
using OrdinaryTypes = ::testing::Types<int, unsigned int, float, double>;
TYPED_TEST_SUITE(UnpackConstantTailDeathTest, OrdinaryTypes, );

TYPED_TEST(UnpackConstantTailDeathTest, ThreeEqualValuesDoNotGrowIntoPadding) {
    const std::vector<TypeParam> expected(3, TypeParam{7});
    for (const auto bits : SupportedWidths()) {
        SCOPED_TRACE(bits);
        VectorPacker<TypeParam, Word> encoder(bits);
        const auto words = encoder.pack(expected);
        ASSERT_EQ(words, PackBits(Codes(3, 0), bits));
        ExpectCleanSuccess([&] {
            return DecodeMatches(bits, words, TypeParam{7}, TypeParam{7}, expected);
        });
    }
}

::testing::AssertionResult RejectsMissingBits(const Codes& words, std::size_t count) {
    VectorPacker<int, Word> decoder(3);
    try {
        (void)decoder.unpack(words, 0, 7, count);
    } catch (const std::invalid_argument&) {
        return ::testing::AssertionSuccess();
    }
    return ::testing::AssertionFailure()
        << "Expected std::invalid_argument: " << words.size() << " words cannot hold "
        << count << " complete three-bit values.";
}

TEST(UnpackTailRegressionDeathTest, EmptyWordsWithZeroCountReturnEmptyVector) {
    ExpectCleanSuccess([] {
        return DecodeMatches(3, Codes{}, 0, 7, std::vector<int>{});
    });
}

TEST(UnpackTailRegressionDeathTest, EmptyWordsWithNonzeroCountAreRejected) {
    // Проверка длины должна происходить до раннего возврата для пустого input.
    ExpectCleanSuccess([] { return RejectsMissingBits(Codes{}, 1); });
}

TEST(UnpackTailRegressionDeathTest, CountRequiringMoreBitsThanAvailableIsRejected) {
    // Одно слово содержит 16 бит, шесть трёхбитных значений требуют 18.
    ExpectCleanSuccess([] { return RejectsMissingBits(Codes{0x0038}, 6); });
}

} // namespace
