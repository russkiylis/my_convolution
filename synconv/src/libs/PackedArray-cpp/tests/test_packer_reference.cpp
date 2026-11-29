#include "packer_test_reference.h"

namespace {
using namespace packer_test;

// Эти проверки самого эталона закрепляют прежний формат слов uint16_t.
// Известные числовые слова проверяют его независимо от реализации паковщика.
TEST(PackerReference, EmptyCodesProduceNoWords) {
    for (const auto bits : SupportedWidths()) {
        EXPECT_TRUE(PackBits({}, bits).empty());
        EXPECT_TRUE(ReadBits({}, bits, 0).empty());
    }
}

TEST(PackerReference, WriterMatchesFixedWordsForEveryWidth) {
    for (const auto& test : GoldenCases()) {
        SCOPED_TRACE(test.bits);
        EXPECT_EQ(PackBits(test.codes, test.bits), test.words);
    }
}

TEST(PackerReference, ReaderMatchesFixedWordsForEveryWidth) {
    for (const auto& test : GoldenCases()) {
        SCOPED_TRACE(test.bits);
        EXPECT_EQ(ReadBits(test.words, test.bits, test.codes.size()), test.codes);
    }
}

TEST(PackerReference, ReaderIgnoresBitsBeyondRequestedElementCount) {
    EXPECT_EQ(ReadBits({0xFFFF}, 3, 2), (Codes{7, 7}));
}
} // namespace
