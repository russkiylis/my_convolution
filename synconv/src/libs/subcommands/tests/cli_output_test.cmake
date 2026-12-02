# Included by cli_process_test.cmake, which supplies the isolated working
# directory, run_cli, read_csv and fail.
if(test_name MATCHES "^Packed[0-9]+Bits$")
    list(GET args 0 expected_bits)
    list(GET args 1 expected_hex)
    set(options --bounds 0 2 0 1 --steps 1 1 -p rectangle 1 1 7 0.2 -b ${expected_bits})
    run_cli(0 generate ${options})
    read_csv("${stdout}")
    if(NOT (min_h EQUAL 0 AND max_h EQUAL 2 AND min_v EQUAL 0 AND max_v EQUAL 1
            AND step_h EQUAL 1 AND step_v EQUAL 1 AND bits EQUAL expected_bits
            AND rows EQUAL 2 AND cols EQUAL 3 AND minimum EQUAL 0 AND maximum EQUAL 7
            AND payload STREQUAL expected_hex))
        fail("Expected a 2 x 3 grid with only sample [1,1] set, hex ${expected_hex}. Got ${stdout}")
    endif()
    run_cli(0 generate ${options} --only-conv)
    string(STRIP "${stdout}" hex_only)
    if(NOT hex_only STREQUAL expected_hex)
        fail("--only-conv returned '${hex_only}', expected '${expected_hex}'")
    endif()

elseif(test_name STREQUAL "GaussianThroughCli")
    # Along the equator the samples at offsets 0, 1 and 2 are
    # 10, 10*exp(-0.5), 10*exp(-2). Their 8-bit codes are 255, 138, 0.
    run_cli(0 generate --bounds 0 2 0 0 -p gauss 0 0 10 1)
    read_csv("${stdout}")
    if(NOT (minimum GREATER 1.35335 AND minimum LESS 1.35336
            AND maximum EQUAL 10 AND payload STREQUAL "00008aff"))
        fail("Gaussian samples or their range differ: ${stdout}")
    endif()
elseif(test_name STREQUAL "TriangleThroughCli")
    # A half-width of one degree gives values [10, 5, 0, 0, 0].
    run_cli(0 generate --bounds 0 2 0 0 --steps 0.5 1 -p triangle 0 0 10 1)
    read_csv("${stdout}")
    if(NOT (minimum EQUAL 0 AND maximum EQUAL 10 AND payload STREQUAL "00007fff00000000"))
        fail("Triangular samples or their range differ: ${stdout}")
    endif()
elseif(test_name STREQUAL "InclusiveGridDimensions")
    # Three degrees at 0.1 degrees give 31 columns including both endpoints.
    run_cli(0 generate --bounds 10 13 -2 0 --steps 0.1 0.25 -b 32)
    read_csv("${stdout}")
    string(LENGTH "${payload}" hex_digits)
    if(NOT (rows EQUAL 9 AND cols EQUAL 31 AND hex_digits EQUAL 2232))
        fail("Expected 9 x 31, one word per sample. Got ${rows} x ${cols}, ${hex_digits} hex digits")
    endif()
elseif(test_name STREQUAL "SparklineExpandsShortProfile")
    set(options generate --bounds 0 2 0 0 -p rectangle 1 0 7 0.2 --sparkline-conv)
    # Source columns [0,7,0] fill 34, 33 and 33 bins respectively.
    # Codes 34..66 are all 31, so bits 170..334 in the payload are set.
    string(REPEAT "00000000" 5 zero_words)
    string(REPEAT "ffffffff" 4 one_words)
    set(expected "${zero_words}fffffc00${one_words}00007fff${zero_words}")
    run_cli(0 ${options})
    if(NOT stdout STREQUAL expected)
        fail("Expected 100 packed 5-bit codes as bare hex:\n${expected}\nGot:\n${stdout}")
    endif()
    run_cli(0 ${options} --bits 32)
    if(NOT stdout STREQUAL expected)
        fail("--bits 32 changed the sparkline format: ${stdout}")
    endif()
    run_cli(0 ${options} --only-conv)
    if(NOT stdout STREQUAL expected)
        fail("--only-conv changed the sparkline format: ${stdout}")
    endif()
elseif(test_name STREQUAL "SparklinePoolsLongProfile")
    # From two rows and 201 columns, bin 1 takes the sum 4+4 at column 3
    # and bin 99 takes 4 at column 200. Their 5-bit codes are 31 and 15.
    run_cli(0 generate --bounds 0 200 0 1 --sparkline-conv
        -p rectangle 3 0 4 0.2 -p rectangle 3 1 4 0.2 -p rectangle 200 1 4 0.2)
    string(REPEAT "00000000" 14 zero_words)
    set(expected "000003e0${zero_words}00078000")
    if(NOT stdout STREQUAL expected)
        fail("Expected column sums and max-pooling to produce:\n${expected}\nGot:\n${stdout}")
    endif()
elseif(test_name MATCHES "^(SeededConfigRoundTrip|DirectSeedMatchesConfig)$")
    set(options --bounds 0 31 0 1 -n normal 5 1 -n uniform 0 2)
    run_cli(0 create-config ${options} --seed 0 -o seeded.toml)
    run_cli(0 generate -c seeded.toml)
    set(reference "${stdout}")
    if(test_name STREQUAL "DirectSeedMatchesConfig")
        run_cli(0 generate ${options} --seed 0)
        if(NOT stdout STREQUAL reference)
            fail("Passing --seed 0 directly must reproduce the CSV generated with seed=0 in TOML")
        endif()
    else()
        run_cli(0 generate -c seeded.toml)
        if(NOT stdout STREQUAL reference)
            fail("The same seeded config yielded different output")
        endif()
        run_cli(0 create-config ${options} --seed 4294967295 -o other-seed.toml)
        run_cli(0 generate -c other-seed.toml)
        if(stdout STREQUAL reference)
            fail("Changing the seed did not change the generated sequence")
        endif()
    endif()
elseif(test_name STREQUAL "GenerateReportsOutputFailure" OR test_name STREQUAL "GenerateReportsBrokenPipe")
    set(redirect_stdout [=[exec "$@" 1</dev/null]=])
    if(test_name STREQUAL "GenerateReportsBrokenPipe")
        execute_process(COMMAND mkfifo output.fifo WORKING_DIRECTORY "${work_dir}" COMMAND_ERROR_IS_FATAL ANY)
        # Wait for the only reader to close before starting the CLI.
        set(redirect_stdout [=[
            : < output.fifo &
            reader=$!
            exec > output.fifo
            wait "$reader" || exit 1
            exec "$@"
        ]=])
    endif()
    foreach(output_mode IN ITEMS csv hex)
        set(options generate --bounds 0 3 0 0)
        if(output_mode STREQUAL "hex")
            list(APPEND options --only-conv)
        endif()
        execute_process(COMMAND /bin/sh -c "${redirect_stdout}" sh "${cli}" ${options}
            WORKING_DIRECTORY "${work_dir}"
            RESULT_VARIABLE status ERROR_VARIABLE diagnostic TIMEOUT 15)
        if(NOT status STREQUAL "103" OR NOT diagnostic MATCHES "stdout")
            fail("Expected a handled write error in ${output_mode} mode, got exit ${status}: ${diagnostic}")
        endif()
    endforeach()
else()
    fail("Unknown output test: ${test_name}")
endif()
