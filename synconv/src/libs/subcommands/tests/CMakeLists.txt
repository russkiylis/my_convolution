add_executable(subcommands_tests
        config_options_test.cpp
        generate_config_test.cpp
        option_validation_test.cpp
)

target_link_libraries(subcommands_tests PRIVATE
        subcommands
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(subcommands_tests)

add_dependencies(subcommands_tests synconv)
include(cli_process_tests.cmake)
