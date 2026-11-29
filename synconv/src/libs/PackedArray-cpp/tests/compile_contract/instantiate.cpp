// Подключаем зависимости явно: этот тест проверяет тип слова, а не includes.
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "VectorPacker.h"

// Для недопустимого типа ошибка нужна уже здесь, до обращения к pack/unpack.
int main() {
    PackedArrayCpp::VectorPacker<float, TEST_WORD_TYPE> packer(2);
    (void)packer;
}
