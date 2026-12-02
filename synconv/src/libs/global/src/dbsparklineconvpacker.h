#pragma once

#include <cstddef>
#include <vector>

class DbSparklineConvPacker
{
public:
    // Заменяет прямоугольную сетку профилем из 100 отсчётов по азимуту.
    static void getSparklineConv(std::vector<double>& rawConvolution, std::size_t rowSize);
};
