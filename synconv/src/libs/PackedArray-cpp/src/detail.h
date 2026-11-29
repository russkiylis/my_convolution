#ifndef PACKEDARRAY_CPP_DETAIL_H
#define PACKEDARRAY_CPP_DETAIL_H
#include <array>

namespace PackedArrayCpp::detail {

        struct HexPair {
            char c[2];
        };

        constexpr std::array<PackedArrayCpp::detail::HexPair, 256> makeHexTable();

}

#endif // PACKEDARRAY_CPP_DETAIL_H
