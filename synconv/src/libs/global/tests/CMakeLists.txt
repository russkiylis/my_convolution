add_executable(sparkline_tests sparkline_test.cpp)
target_link_libraries(sparkline_tests PRIVATE global GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(sparkline_tests)
