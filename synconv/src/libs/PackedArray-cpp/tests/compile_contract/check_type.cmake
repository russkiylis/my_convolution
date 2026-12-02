cmake_minimum_required(VERSION 3.16)

foreach(required_var IN ITEMS PACKER_CXX_COMPILER PACKER_SOURCE_DIR
        PACKER_PROBE_SOURCE PACKER_WORD_TYPE PACKER_EXPECT_REJECTION
        PACKER_PROBE_WORK_DIR)
    if(NOT DEFINED ${required_var} OR "${${required_var}}" STREQUAL "")
        message(FATAL_ERROR "Required test argument is missing: ${required_var}")
    endif()
endforeach()

file(MAKE_DIRECTORY "${PACKER_PROBE_WORK_DIR}")

function(check_compilation word_type result_var diagnostics_var)
    if(PACKER_MSVC)
        set(compile_flags /nologo /std:c++17 /Zs "/I${PACKER_SOURCE_DIR}" "/DTEST_WORD_TYPE=${word_type}")
    else()
        set(compile_flags -std=c++17 -fsyntax-only "-I${PACKER_SOURCE_DIR}" "-DTEST_WORD_TYPE=${word_type}")
        if(PACKER_SYSROOT)
            list(APPEND compile_flags -isysroot "${PACKER_SYSROOT}")
        endif()
    endif()
    execute_process(
        COMMAND "${PACKER_CXX_COMPILER}" ${compile_flags} "${PACKER_PROBE_SOURCE}"
        WORKING_DIRECTORY "${PACKER_PROBE_WORK_DIR}"
        RESULT_VARIABLE compile_result
        OUTPUT_VARIABLE compile_stdout
        ERROR_VARIABLE compile_stderr
        TIMEOUT 10
    )
    if(NOT "${compile_result}" MATCHES "^[0-9]+$")
        message(FATAL_ERROR "Compiler could not run for ${word_type}: ${compile_result}\n${compile_stderr}")
    endif()
    set(${result_var} "${compile_result}" PARENT_SCOPE)
    set(${diagnostics_var} "${compile_stdout}${compile_stderr}" PARENT_SCOPE)
endfunction()

if(PACKER_EXPECT_REJECTION)
    # Сначала убеждаемся, что компилятор и заголовки работают для разрешённого
    # uint16_t: сломанное окружение не должно давать ложный успех compile-fail.
    check_compilation("std::uint16_t" control_result control_diagnostics)
    if(NOT control_result EQUAL 0)
        message(FATAL_ERROR "Positive control uint16_t failed; rejection test is inconclusive.\n${control_diagnostics}")
    endif()
endif()

check_compilation("${PACKER_WORD_TYPE}" result diagnostics)

if(PACKER_EXPECT_REJECTION)
    # Успех компилятора здесь означает провал теста: класс пропустил тип,
    # которым нельзя представлять беззнаковые целые кодовые слова.
    if(result EQUAL 0)
        message(FATAL_ERROR
            "Expected compile-time rejection of codeword type ${PACKER_WORD_TYPE}, "
            "but VectorPacker<float, ${PACKER_WORD_TYPE}>(2) compiled successfully. "
            "Restrict codeword types when the class is instantiated, before pack/unpack are called.")
    endif()
    message(STATUS "Codeword type ${PACKER_WORD_TYPE} was rejected at compile time as expected.")
else()
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Supported codeword type ${PACKER_WORD_TYPE} did not compile.\n${diagnostics}")
    endif()
    message(STATUS "Supported codeword type ${PACKER_WORD_TYPE} compiled successfully.")
endif()
