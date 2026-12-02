#pragma once
#include <algorithm>
#include <vector>

class DbSparklineConvPacker
{
public:
    static void getSparklineConv(std::vector<double> &rawConvolution, size_t rowSize);

private:
    template <typename T>
    static void maxPool100(std::vector<T> &inputVector)
    {
        const size_t n = inputVector.size();

        // Проверка на минимальную длину вектора
        if (n < 100) {
            return;
        }

        std::vector<T> result;
        result.reserve(100);

        for (size_t i = 0; i < 100; ++i) {
            auto startIdx = i * n / 100;
            auto endIdx = (i + 1) * n / 100;

            auto startIt = inputVector.begin() + startIdx;
            auto endIt = inputVector.begin() + endIdx;

            auto maxIt = std::max_element(startIt, endIt);

            result.push_back(*maxIt);
        }

        inputVector = std::move(result);
    }

    template <typename T>
    static void flatten(std::vector<T> &inputVector, const size_t rowSize)
    {
        const size_t n = inputVector.size();

        if (rowSize == 0 || n == 0) {
            return;
        }

        if (n < rowSize) {
            return;
        }

        std::vector<T> result(rowSize, T{});

        for (size_t i = 0; i < rowSize; ++i) {
            size_t j = i;
            while (j < n) {
                result[i] += inputVector[j];
                j += rowSize;
            }
        }

        inputVector = std::move(result);
    }

};
