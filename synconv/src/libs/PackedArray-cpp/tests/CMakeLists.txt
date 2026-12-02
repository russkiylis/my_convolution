# Отключаем установку таргетов gtest в систему при 'make install'
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

# Подключаем локальную папку (EXCLUDE_FROM_ALL не компилирует лишние тесты самого gtest)
if(NOT TARGET GTest::gtest_main)
    add_subdirectory(googletest EXCLUDE_FROM_ALL)
endif()

# Только обычные GoogleTest-файлы. У нагрузочного инструмента отдельный main.
file(GLOB TEST_FILES CONFIGURE_DEPENDS "test_*.cpp")

if(TEST_FILES)
    add_executable(unit_tests ${TEST_FILES})
    target_link_libraries(unit_tests PRIVATE PackedArray-cpp GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(unit_tests PROPERTIES LABELS "unit" TIMEOUT 30)
endif()

# Ошибка выбора типа должна обнаруживаться при создании паковщика.
# Отрицательные примеры компилирует CTest, поэтому они не ломают общую сборку.
function(add_codeword_type_contract test_suffix word_type expect_rejection)
    add_test(
        NAME CodewordTypeContract.${test_suffix}
        COMMAND "${CMAKE_COMMAND}"
            "-DPACKER_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
            "-DPACKER_MSVC=${MSVC}"
            "-DPACKER_SYSROOT=${CMAKE_OSX_SYSROOT}"
            "-DPACKER_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../src"
            "-DPACKER_PROBE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/compile_contract/instantiate.cpp"
            "-DPACKER_WORD_TYPE=${word_type}"
            "-DPACKER_EXPECT_REJECTION=${expect_rejection}"
            "-DPACKER_PROBE_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/compile_contract/${test_suffix}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/compile_contract/check_type.cmake"
    )
    set_tests_properties(CodewordTypeContract.${test_suffix}
        PROPERTIES LABELS "compile_contract" TIMEOUT 30)
endfunction()

add_codeword_type_contract(AcceptsUint8  "std::uint8_t"  FALSE)
add_codeword_type_contract(AcceptsUint16 "std::uint16_t" FALSE)
add_codeword_type_contract(AcceptsUint32 "std::uint32_t" FALSE)
add_codeword_type_contract(RejectsInt8   "std::int8_t"   TRUE)
add_codeword_type_contract(RejectsInt16  "std::int16_t"  TRUE)
add_codeword_type_contract(RejectsInt32  "std::int32_t"  TRUE)
add_codeword_type_contract(RejectsBool   "bool"          TRUE)
add_codeword_type_contract(RejectsFloat  "float"         TRUE)
add_codeword_type_contract(RejectsDouble "double"        TRUE)

# 100 MiB и многократные замеры запускаются явно и не замедляют обычный ctest.
add_executable(packer_load_tests EXCLUDE_FROM_ALL performance/vector_packer_load.cpp)
target_link_libraries(packer_load_tests PRIVATE PackedArray-cpp)
target_compile_features(packer_load_tests PRIVATE cxx_std_17)
