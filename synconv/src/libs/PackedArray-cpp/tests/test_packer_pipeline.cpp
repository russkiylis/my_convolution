#include "VectorPacker.h"

#include "packer_test_reference.h"

#include <cmath>
#include <string>

namespace {
using PackedArrayCpp::VectorPacker;
using namespace packer_test;

// Один тест явно прослеживает весь пользовательский процесс. Вход содержит
// 16 элементов: при любой разрешённой ширине все кодовые слова заполнены.
template <class T>
void CheckAllStages(std::size_t bits) {
    // 1. Входные числа и число битов на одно значение.
    const std::vector<T> input{T{-1}, T{-0.75}, T{-0.5}, T{-0.25}, T{0}, T{0.25}, T{0.5}, T{1},
                              T{1}, T{0.5}, T{0.25}, T{0}, T{-0.25}, T{-0.5}, T{-0.75}, T{-1}};
    VectorPacker<T, Word> packer(bits);

    // 2. Ожидаемая нормировка. numerator/8 — точное положение в [-1,1].
    const std::vector<std::uint32_t> numerators{0, 1, 2, 3, 4, 5, 6, 8, 8, 6, 5, 4, 3, 2, 1, 0};
    Codes expectedCodes;
    for (const auto numerator : numerators) {
        expectedCodes.push_back(static_cast<Word>(numerator * MaxCode(bits) / 8));
    }

    // 3–4. Настоящая упаковка и независимая проверка uint16_t-слов и их полей.
    const auto words = packer.pack(input);
    {
        SCOPED_TRACE("Stages 2-4: quantization, bits, uint16 words");
        ExpectEncoding(words, expectedCodes, bits);
    }
    ASSERT_EQ(words.size(), input.size() * bits / WordBits);

    // 6. Настоящая распаковка. Известные min/max передаются отдельно.
    const auto actual = packer.unpack(words, T{-1}, T{1});
    ASSERT_EQ(actual.size(), input.size()) << "Stage 6: decoded element count";
    const double roundoff = 8 * std::numeric_limits<T>::epsilon();
    const double quantizationStep = 2.0 / MaxCode(bits);
    for (std::size_t index = 0; index < input.size(); ++index) {
        SCOPED_TRACE(index);
        const double expected = -1.0 + 2.0 * expectedCodes[index] / MaxCode(bits);
        ASSERT_TRUE(std::isfinite(actual[index]));
        EXPECT_NEAR(actual[index], expected, roundoff) << "Stage 6: inverse mapping of each code";
        EXPECT_NEAR(actual[index], input[index], quantizationStep + roundoff)
            << "Whole pipeline: quantization error is at most one step";
    }
}

class PipelineWidths : public ::testing::TestWithParam<std::size_t> {};

TEST_P(PipelineWidths, FloatValuesTravelThroughAllSixStages) {
    CheckAllStages<float>(GetParam());
}

TEST_P(PipelineWidths, DoubleValuesTravelThroughAllSixStages) {
    CheckAllStages<double>(GetParam());
}

INSTANTIATE_TEST_SUITE_P(AllSupportedBits, PipelineWidths,
    ::testing::Values(std::size_t{2}, 3, 4, 5, 6, 7, 8, 16),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });

TEST(PipelineExample, FourBitFloatValuesHaveExplicitCodesWordsAndReconstruction) {
    // float -> 4-битные коды -> слова -> восстановленные float.
    const std::vector<float> input{-1, -0.75f, -0.5f, -0.25f, 0, 0.25f, 0.5f, 1,
                                  1, 0.5f, 0.25f, 0, -0.25f, -0.5f, -0.75f, -1};
    const Codes expectedCodes{0, 1, 3, 5, 7, 9, 11, 15, 15, 11, 9, 7, 5, 3, 1, 0};
    const Codes expectedWords{0x5310, 0xFB97, 0x79BF, 0x0135};
    // При диапазоне [-1,1] обратная формула: -1 + code * 2/15.
    const std::vector<float> expectedDecoded{-1, -13.0f/15, -9.0f/15, -5.0f/15, -1.0f/15,
        3.0f/15, 7.0f/15, 1, 1, 7.0f/15, 3.0f/15, -1.0f/15, -5.0f/15, -9.0f/15, -13.0f/15, -1};
    VectorPacker<float, Word> packer(4);
    const auto words = packer.pack(input);
    EXPECT_EQ(words, expectedWords);
    ASSERT_EQ(words.size(), expectedWords.size());
    EXPECT_EQ(ReadBits(words, 4, input.size()), expectedCodes);
    const auto actual = packer.unpack(words, -1.0f, 1.0f);
    ASSERT_EQ(actual.size(), expectedDecoded.size());
    for (std::size_t index = 0; index < actual.size(); ++index) {
        SCOPED_TRACE(index);
        EXPECT_NEAR(actual[index], expectedDecoded[index], 8 * std::numeric_limits<float>::epsilon());
    }
}
} // namespace
