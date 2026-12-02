#include "dbsparklineconvpacker.h"

#include <stdexcept>

void DbSparklineConvPacker::getSparklineConv(std::vector<double> &rawConvolution, const size_t rowSize)
{
    if (rawConvolution.size() == rowSize) {
        maxPool100<double>(rawConvolution);
    } else if (rawConvolution.size() > rowSize) { // Если у нас не один столбец, то свёртку для спарклайна надо предварительно сплюснуть
        flatten(rawConvolution, rowSize);
        maxPool100<double>(rawConvolution);
    } else {
        throw std::logic_error("Ошибка в пожатии свёртки!");
    }
}
