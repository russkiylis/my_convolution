#ifndef PACKEDARRAY_CPP_VECTOR_PACKER_H
#define PACKEDARRAY_CPP_VECTOR_PACKER_H

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <vector>
#include <type_traits>
#include <limits>
#include <stdexcept>

namespace PackedArrayCpp {

    template <class decodedValueType_t, class codewordValueType_t>
    class VectorPacker
    {
        // Проверка поддерживаемых типов входных данных
        static_assert(
        std::is_same_v<decodedValueType_t, float> ||
        std::is_same_v<decodedValueType_t, double> ||
        std::is_same_v<decodedValueType_t, int> ||
        std::is_same_v<decodedValueType_t, unsigned int>,
        "VectorPacker supports only float, double, int and unsigned int"
        );

        // Проверка поддерживаемых типов кодовых слов (unsigned)
        static_assert(
        std::is_integral_v<codewordValueType_t> &&
        std::is_unsigned_v<codewordValueType_t> &&
        !std::is_same_v<codewordValueType_t, bool>,
        "Codeword must be an unsigned integer type other than bool"
    );

        using decodedVectorType_t = std::vector<decodedValueType_t>;    // Вектор
        // using codewordValueType_t = uint16_t;     // Тип кодового слова (из них будет вектор на выходе)
        using codewordVectorType_t = std::vector<codewordValueType_t>;

    public:
        explicit VectorPacker(const size_t bitsPerValue) :
            m_bitsPerValue(bitsPerValue)
        {
            if (m_bitsPerValue < 2 || (m_bitsPerValue > 8 && m_bitsPerValue != 16 && m_bitsPerValue != 32)) {
                throw std::logic_error("VectorPacker: Invalid bits per value");
            }
            if (m_bitsPerValue > sizeof(codewordValueType_t) * CHAR_BIT) {
                throw std::logic_error("VectorPacker: bitsPerValue too big for codeword");
            }

            m_maxValue = static_cast<codewordValueType_t>(std::pow(2,bitsPerValue) - 1);
        }

        codewordVectorType_t pack(const decodedVectorType_t& input)
        {
            if (m_bitsPerValue == sizeof(decodedValueType_t) * CHAR_BIT) {
                return packMemcpy(input);
            }
            if (m_bitsPerValue == sizeof(codewordValueType_t) * CHAR_BIT) {
                return packCast(input);
            }
            return packBitwise(input);
        }

        decodedVectorType_t unpack(const codewordVectorType_t& input, const decodedValueType_t& min, const decodedValueType_t& max)
        {
            constexpr size_t bitsPerCodeword = CHAR_BIT * sizeof(codewordValueType_t);
            if (input.size() > std::numeric_limits<size_t>::max() / bitsPerCodeword)
                throw std::invalid_argument("VectorPacker: too many codewords");

            // Без исходной длины читаем все полные поля, включая заполнение.
            return unpack(input, min, max, input.size() * bitsPerCodeword / m_bitsPerValue);
        }

        decodedVectorType_t unpack(const codewordVectorType_t& input, const decodedValueType_t& min,
                                   const decodedValueType_t& max, size_t originalCount)
        {
            if (m_bitsPerValue == sizeof(decodedValueType_t) * CHAR_BIT) {
                return unpackMemcpy(input, originalCount);
            }
            if (m_bitsPerValue == sizeof(codewordValueType_t) * CHAR_BIT) {
                return unpackCast(input, min, max, originalCount);
            }
            return unpackBitwise(input, min, max, originalCount);
        }


    private:

        codewordVectorType_t packBitwise(const decodedVectorType_t& input)
        {
            if (input.empty())
                return {};

            codewordVectorType_t result;    // Вектор кодовых слов (результат)

            // Поиск минимальных и максимальных значений закинутого вектора
            auto minValue = input.front();
            auto maxValue = minValue;
            for (const auto value : input) {
                minValue = std::min(minValue, value);
                maxValue = std::max(maxValue, value);
            }

            constexpr size_t codewordSize = sizeof(codewordValueType_t);   // Количество байт в кодовом слове
            size_t bitsPerCodeword = CHAR_BIT * codewordSize; // Количество битов в кодовом слове

            auto requiredBits = m_bitsPerValue * input.size();     // Сколько бит надо всего
            auto lastCwRemainder = requiredBits % bitsPerCodeword;   // Сколько надо дописать бит в последнее кодовое слово
            auto requiredCodewords = requiredBits / bitsPerCodeword + ((lastCwRemainder > 0) ? 1 : 0);   // Сколько надо всего кодовых слов

            size_t count {0};
            result.resize(requiredCodewords);

            for (auto && value : input) {
                const auto currentIndex = (count * m_bitsPerValue) / bitsPerCodeword; // индекс "текущего" элемента базового массива
                auto offset = (count * m_bitsPerValue) % bitsPerCodeword; // сдвиг (стартовый бит) в рамках элемента базового массива
                auto *p = result.data() + currentIndex; // Указатель на то куда вставлять
                auto tail = bitsPerCodeword - offset;   // Оставшийся хвост
                const bool fits = m_bitsPerValue <= tail; // Вмещается ли полностью в одно кодовое слово
                auto normalizedValue = normalize(value, minValue, maxValue);

                if (fits) {
                    // Если все биты элемента полностью вмещаются в кодовое слово
                    p[0] |= normalizedValue << offset;
                } else {
                    // Если не все биты элемента полностью вмещаются в кодовое слово
                    // \ CODEWORD 1 \ CODEWORD 2 \
                    // \ bit 1 \ bit 2 \ bit 3 \

                    auto part1 = normalizedValue << offset; // часть 1 - в текущий элемент базового массива
                    auto part2 = normalizedValue >> tail; // часть 2 - в следующий элемент базового массива
                    p[0] |= part1;
                    p[1] |= part2;
                }
                ++count;    // Увеличиваем счётчик
            }

            return result;
        }

        decodedVectorType_t unpackBitwise(const codewordVectorType_t& input, const decodedValueType_t& min,
                                   const decodedValueType_t& max, size_t originalCount)
        {
            constexpr size_t codewordSize = sizeof(codewordValueType_t);   // Количество байт в кодовом слове
            size_t bitsPerCodeword = CHAR_BIT * codewordSize; // Количество битов в кодовом слове

            if (originalCount > std::numeric_limits<size_t>::max() / m_bitsPerValue)
                throw std::invalid_argument("VectorPacker: too many values");

            const auto requiredBits = originalCount * m_bitsPerValue;
            const auto requiredCodewords = requiredBits / bitsPerCodeword + (requiredBits % bitsPerCodeword != 0);
            if (requiredCodewords > input.size())
                throw std::invalid_argument("VectorPacker: not enough codewords for originalCount");

            if (originalCount == 0)
                return {};

            decodedVectorType_t result;    // Вектор декодированных значений (результат)
            const auto valueCount = originalCount;
            result.reserve(valueCount);

            for (size_t x = 0; x < valueCount; ++x) {

                codewordValueType_t value {0};
                const size_t currentIndex = (x * m_bitsPerValue) / bitsPerCodeword; // индекс "текущего" элемента базового массива
                const auto offset = (x * m_bitsPerValue) % bitsPerCodeword; // сдвиг (стартовый бит) в рамках элемента базового массива

                const auto mask = m_maxValue;
                const auto *p = input.data() + currentIndex;

                const auto tail = bitsPerCodeword - offset;

                if (m_bitsPerValue <= tail) {
                    // Если все биты элемента полностью вмещаются в кодовое слово

                    // (p[0] >> offset) --> Сдвигаем оттуда, где значение прямо в бок
                    // & mask --> Обнуляем все биты, кроме нужных нам
                    value = (p[0] >> offset) & mask;
                } else {
                    // Если не все биты элемента полностью вмещаются в кодовое слово

                    // Сдвигаем читаемые биты на начало
                    codewordValueType_t part1 = p[0] >> offset;
                    codewordValueType_t part2 = p[1] << tail;

                    value = (part1 | part2) & mask;
                }
                const auto v = denormalize(value, min, max);
                result.push_back(v);
            }

            return result;
        }

        codewordVectorType_t packCast(const decodedVectorType_t& input)
        {
            if (input.empty())
                return {};

            codewordVectorType_t result;    // Вектор кодовых слов (результат)

            // Поиск минимальных и максимальных значений закинутого вектора
            auto minValue = input.front();
            auto maxValue = minValue;
            for (const auto value : input) {
                minValue = std::min(minValue, value);
                maxValue = std::max(maxValue, value);
            }

            result.reserve(input.size());
            for (auto value : input) {
                result.push_back(static_cast<codewordValueType_t>(normalize(value, minValue, maxValue)));
            }

            return result;
        }

        decodedVectorType_t unpackCast(const codewordVectorType_t& input, const decodedValueType_t& min, const decodedValueType_t& max, size_t originalCount)
        {
            if (originalCount > input.size()) {
                throw std::invalid_argument(
                    "VectorPacker: not enough codewords for originalCount"
                );
            }

            decodedVectorType_t result;
            result.reserve(originalCount);

            for (size_t i = 0; i < originalCount; ++i) {
                result.push_back(denormalize(input[i], min, max));
            }

            return result;
        }

        codewordVectorType_t packMemcpy(const decodedVectorType_t& input)
        {
            const auto bytes = input.size() * sizeof(decodedValueType_t);
            const auto wordSize = sizeof(codewordValueType_t);
            const auto wordCount =
                bytes / wordSize + (bytes % wordSize != 0);

            codewordVectorType_t result;
            result.resize(wordCount);

            if (bytes != 0) {
                std::memcpy(result.data(), input.data(), bytes);
            }

            return result;
        }

        decodedVectorType_t unpackMemcpy(
            const codewordVectorType_t& input,
            size_t originalCount)
        {
            const auto availableBytes =
                input.size() * sizeof(codewordValueType_t);

            if (originalCount > availableBytes / sizeof(decodedValueType_t)) {
                throw std::invalid_argument(
                    "VectorPacker: not enough codewords for originalCount"
                );
            }

            decodedVectorType_t result(originalCount);

            const auto bytes =
                originalCount * sizeof(decodedValueType_t);

            if (bytes != 0) {
                std::memcpy(result.data(), input.data(), bytes);
            }

            return result;
        }

        // Нормировка значения
        codewordValueType_t normalize(decodedValueType_t value,
                                decodedValueType_t min,
                                decodedValueType_t max) const
        {
            if (min == max) {
                return 0;
            }

            // Насколько исходное значение больше минимума
            const double offset =
                static_cast<double>(value) - static_cast<double>(min);

            // Ширина диапазона
            const double range =
                static_cast<double>(max) - static_cast<double>(min);

            // Положение значения
            const double position = offset / range;

            // Целочисленный код
            const auto code =
                static_cast<codewordValueType_t>(position * m_maxValue);

            return std::clamp(
                code,
                codewordValueType_t{0},
                static_cast<codewordValueType_t>(m_maxValue)
            );
        }

        // Денормировка значений
        decodedValueType_t denormalize(codewordValueType_t code,
                                     decodedValueType_t min,
                                     decodedValueType_t max) const
        {
            if (min == max) {
                return min;
            }

            // Положение значения
            const double position =
                static_cast<double>(code) / static_cast<double>(m_maxValue);

            // Восстановленное число до преобразования в тип выходного элемента
            const double restored = position * (max - min) + min;

            // Восстановленное число
            const auto value = static_cast<decodedValueType_t>(restored);

            return std::clamp(value, min, max);
        }

        size_t m_bitsPerValue;      // Количество битов на исходное значение
        codewordValueType_t m_maxValue;            // Максимальное значение при нормировке
    };
}



#endif // PACKEDARRAY_CPP_VECTOR_PACKER_H
