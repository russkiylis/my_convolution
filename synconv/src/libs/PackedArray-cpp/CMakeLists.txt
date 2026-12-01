cmake_minimum_required(VERSION 3.28)
project(PackedArray-cpp)

set(CMAKE_CXX_STANDARD 17)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
        "*.cpp"
        "*.h"
)

# добавление директории с исходниками
add_subdirectory(src)

## Добавление директории с тестами
#if(ENABLE_GTEST)
#    enable_testing()
#    add_subdirectory(tests)
#endif()
