#include "detail.h"
#include <array>

constexpr std::array<PackedArrayCpp::detail::HexPair, 256> PackedArrayCpp::detail::makeHexTable()
{
    std::array<HexPair, 256> lut{};

    for (std::size_t i = 0; i < 256; ++i) {
        constexpr char hexDigits[] = "0123456789abcdef";
        lut[i].c[0] = hexDigits[(i >> 4) & 0x0F]; // Старшая 4-битная половинка
        lut[i].c[1] = hexDigits[i & 0x0F];        // Младшая 4-битная половинка
    }
    return lut;
}

inline constexpr auto HEX_TABLE = PackedArrayCpp::detail::makeHexTable();
