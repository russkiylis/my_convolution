#ifndef PACKER_TEST_REFERENCE_H
#define PACKER_TEST_REFERENCE_H

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

namespace packer_test {
using Word = std::uint16_t;
using Codes = std::vector<Word>;
constexpr std::size_t WordBits = std::numeric_limits<Word>::digits;
static_assert(WordBits == 16);

// Ширины для этого 16-битного эталона нормировки. Режим 32 бита имеет отдельные тесты.
inline std::array<std::size_t, 8> SupportedWidths() { return {2, 3, 4, 5, 6, 7, 8, 16}; }

inline Word MaxCode(std::size_t bits) {
    return static_cast<Word>((std::uint32_t{1} << bits) - 1);
}

// В этом эталоне коды остаются 16-битными: bitsPerValue не превышает 16. Тип хранения может
// отличаться: один и тот же поток делим на слова по 8, 16 или 32 бита.
template <class StorageWord>
constexpr std::size_t StorageBits = std::numeric_limits<StorageWord>::digits;

// Эталон работает по одному биту, без нормировки и ветки fits/tail из класса.
// Тип по умолчанию сохраняет старые проверки с фиксированными uint16_t-словами.
template <class StorageWord = Word>
std::vector<StorageWord> PackBits(const Codes& codes, std::size_t bits) {
    static_assert(std::is_integral_v<StorageWord> && std::is_unsigned_v<StorageWord>
                  && !std::is_same_v<StorageWord, bool>);
    std::vector<StorageWord> words;
    std::size_t cursor = StorageBits<StorageWord>;
    for (const Word code : codes) {
        for (std::size_t bit = 0; bit < bits; ++bit) {
            if (cursor == StorageBits<StorageWord>) {
                words.push_back(0);
                cursor = 0;
            }
            if ((std::uint32_t{code} >> bit) & 1u) {
                words.back() |= static_cast<StorageWord>(StorageWord{1} << cursor);
            }
            ++cursor;
        }
    }
    return words;
}

template <class StorageWord = Word>
Codes ReadBits(const std::vector<StorageWord>& words, std::size_t bits, std::size_t count) {
    Codes result(count, 0);
    for (std::size_t index = 0; index < count; ++index) {
        for (std::size_t bit = 0; bit < bits; ++bit) {
            const auto position = index * bits + bit;
            const auto value = (words.at(position / StorageBits<StorageWord>)
                                >> (position % StorageBits<StorageWord>)) & 1u;
            result[index] |= static_cast<Word>(value << bit);
        }
    }
    return result;
}

template <class StorageWord = Word>
void ExpectEncoding(const std::vector<StorageWord>& actual,
                    const Codes& expectedCodes, std::size_t bits) {
    constexpr auto wordBits = StorageBits<StorageWord>;
    const auto totalBits = expectedCodes.size() * bits;
    ASSERT_EQ(actual.size(), totalBits / wordBits + (totalBits % wordBits != 0));
    EXPECT_EQ(actual, PackBits<StorageWord>(expectedCodes, bits));
    EXPECT_EQ(ReadBits(actual, bits, expectedCodes.size()), expectedCodes);
    const auto used = totalBits % wordBits;
    if (used != 0) {
        EXPECT_EQ(actual.back() >> used, 0u) << "Nonzero padding bits";
    }
}

struct GoldenCase {
    std::size_t bits;
    Codes codes;
    Codes words;
};

inline std::vector<GoldenCase> GoldenCases() {
    return {
        {2, {0, 1, 2, 3, 0, 1, 2, 3, 0, 3}, {0xE4E4, 0x000C}},
        {3, {0, 1, 2, 3, 4, 5, 6, 7}, {0xC688, 0x00FA}},
        {4, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15},
            {0x3210, 0x7654, 0xBA98, 0xFEDC}},
        {5, {0, 1, 2, 3, 31, 16, 7}, {0x8820, 0xE1F1, 0x0001}},
        {6, {0, 1, 2, 3, 63, 32}, {0x2040, 0x3F0C, 0x0008}},
        {7, {0, 1, 2, 3, 127, 64}, {0x8080, 0xF060, 0x0207}},
        {8, {0, 1, 127, 128, 255}, {0x0100, 0x807F, 0x00FF}},
        {16, {0, 1, 32767, 32768, 65535}, {0x0000, 0x0001, 0x7FFF, 0x8000, 0xFFFF}}
    };
}
} // namespace packer_test
#endif
