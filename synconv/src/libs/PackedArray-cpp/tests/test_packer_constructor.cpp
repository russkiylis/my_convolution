#include "VectorPacker.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace {
using PackedArrayCpp::VectorPacker;

class ConstructorWidths : public ::testing::TestWithParam<std::size_t> {};

// Сохраняем прежний контракт для 16-битных слов: ширины 2–8 и 16 допустимы.
TEST_P(ConstructorWidths, AcceptsSupportedWidth) {
    EXPECT_NO_THROW((VectorPacker<int, std::uint16_t>(GetParam())));
}

INSTANTIATE_TEST_SUITE_P(AllSupportedBits, ConstructorWidths,
    ::testing::Values(std::size_t{2}, 3, 4, 5, 6, 7, 8, 16),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });

class InvalidWidths : public ::testing::TestWithParam<std::size_t> {};

TEST_P(InvalidWidths, ThrowsLogicError) {
    EXPECT_THROW((VectorPacker<int, std::uint16_t>(GetParam())), std::logic_error);
}

INSTANTIATE_TEST_SUITE_P(RejectedBits, InvalidWidths,
    ::testing::Values(std::size_t{0}, 1, 9, 10, 11, 12, 13, 14, 15, 17),
    [](const ::testing::TestParamInfo<std::size_t>& info) {
        return "Bits" + std::to_string(info.param);
    });
} // namespace
