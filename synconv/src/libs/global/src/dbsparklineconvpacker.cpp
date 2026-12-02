#include "dbsparklineconvpacker.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

void DbSparklineConvPacker::getSparklineConv(std::vector<double>& rawConvolution, std::size_t rowSize)
{
    if (rowSize == 0 || rawConvolution.empty() || rawConvolution.size() % rowSize != 0) {
        throw std::invalid_argument("Для спарклайна нужна непустая сетка из полных строк");
    }

    std::vector<double> columnSums(rawConvolution.begin(), rawConvolution.begin() + rowSize);
    for (std::size_t row = rowSize; row < rawConvolution.size(); row += rowSize) {
        for (std::size_t column = 0; column < rowSize; ++column) {
            columnSums[column] += rawConvolution[row + column];
        }
    }

    constexpr std::size_t sampleCount = 100;
    const auto boundary = [rowSize](std::size_t i) {
        // floor(i * rowSize / 100) без переполнения промежуточного произведения.
        return i * (rowSize / sampleCount) + i * (rowSize % sampleCount) / sampleCount;
    };
    std::vector<double> profile(sampleCount);
    for (std::size_t i = 0; i < sampleCount; ++i) {
        const auto first = boundary(i);
        // На коротком профиле пустая группа повторяет значение в её начале.
        const auto end = std::max(first + 1, boundary(i + 1));
        profile[i] = *std::max_element(columnSums.begin() + first, columnSums.begin() + end);
    }
    rawConvolution = std::move(profile);
}
