cmake_minimum_required(VERSION 3.16)

project(synconv
        VERSION 1.0.0
        DESCRIPTION "CLI-реализация генератора синтетических свёрток"
        LANGUAGES CXX
)

# Установка стандарта C++
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(${PROJECT_NAME}
        main.cpp
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    subcommands
    generator
    global
    PackedArray-cpp
)

target_compile_definitions(${PROJECT_NAME} PUBLIC
    APP_VERSION="${PROJECT_VERSION}"
)

# Добавление флагов компиляции
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    # Для Visual Studio
    add_compile_options(/W4)
    add_compile_options(/utf-8)
else()
    add_compile_options(
            -Wall
            -Wextra
            -Wimplicit-fallthrough
            -Wshadow
            -Wformat=2
            -Wundef
            -Wold-style-cast
    )
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE TRUE
)

# Опция о том, собирать ли тесты
option(ENABLE_GTEST "Включить юнит-тестирование в сборку" ON)
option(ENABLE_GENERATOR_VIEWER "Собрать отдельный 3D-визуализатор generator на Qt 5.15" ON)

if(ENABLE_GTEST)
    enable_testing()
endif()

add_subdirectory(libs)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../third-party" "${CMAKE_CURRENT_BINARY_DIR}/third-party")



if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")

option(ENABLE_DEB "Включить сборку deb-пакета" ON)
if (ENABLE_DEB)
    install(TARGETS synconv
            RUNTIME DESTINATION bin
            LIBRARY DESTINATION lib
    )

    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME "synconv")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_CONTACT "russkiylis <mrddiaminer@gmail.com>")
    set(CPACK_DEBIAN_PACKAGE_DESCRIPTION "CLI-программа для создания синтетических свёрток. Made with love by russkiylis, ChatGPT Astra 6.2 & Gemini 4 Hydrogen, copyleft (ɔ) 2026")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")

    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

    include(CPack)

    add_custom_target(package_deb
            COMMAND ${CMAKE_CPACK_COMMAND} -G DEB --config CPackConfig.cmake
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            DEPENDS synconv
            COMMENT "Сборка .deb пакета через CPack..."
    )

endif()

endif()