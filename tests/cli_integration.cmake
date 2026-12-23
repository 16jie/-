# 对真实构建出的 cev.exe 做端到端冒烟测试。
# 由 CTest 调用：cmake -DCEV_EXE=<path> -P cli_integration.cmake

if(NOT DEFINED CEV_EXE)
    message(FATAL_ERROR "CEV_EXE is not defined")
endif()
if(NOT EXISTS "${CEV_EXE}")
    message(FATAL_ERROR "cev executable not found: ${CEV_EXE}")
endif()

function(run_cev case_name expected_result)
    execute_process(
        COMMAND "${CEV_EXE}" ${ARGN}
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error_output)
    string(STRIP "${output}" trimmed_output)
    if(expected_result STREQUAL "success")
        if(NOT result EQUAL 0)
            message(FATAL_ERROR "[${case_name}] exit=${result}, stderr=${error_output}")
        endif()
    else()
        if(result EQUAL 0)
            message(FATAL_ERROR "[${case_name}] should fail, stdout=${output}")
        endif()
        if(error_output STREQUAL "")
            message(FATAL_ERROR "[${case_name}] should explain the failure on stderr")
        endif()
    endif()
    set(CEV_LAST_OUTPUT "${trimmed_output}" PARENT_SCOPE)
    set(CEV_LAST_ERROR "${error_output}" PARENT_SCOPE)
endfunction()

# 1) 直接输出一个数字，范围 1..6。
run_cev(direct_range success 1 6)
if(NOT CEV_LAST_OUTPUT MATCHES "^[1-6]$")
    message(FATAL_ERROR "unexpected output for 1..6: [${CEV_LAST_OUTPUT}]")
endif()

# 2) 上下限相等且两端都包含时，只可能是这个数。
run_cev(single_value success 5 5)
if(NOT CEV_LAST_OUTPUT STREQUAL "5")
    message(FATAL_ERROR "expected 5, got [${CEV_LAST_OUTPUT}]")
endif()

# 3) 两端都不包含时，-10..10 的结果必须在 -9..9 内。
run_cev(exclusive_both success --exclude-lower --exclude-upper -10 10)
if(NOT CEV_LAST_OUTPUT MATCHES "^-?[0-9]$")
    message(FATAL_ERROR "unexpected output for (-10, 10): [${CEV_LAST_OUTPUT}]")
endif()

# 4) 64 位整数全范围。
run_cev(full_int64_range success -9223372036854775808 9223372036854775807)
if(NOT CEV_LAST_OUTPUT MATCHES "^-?[0-9]+$")
    message(FATAL_ERROR "unexpected output for int64 full range: [${CEV_LAST_OUTPUT}]")
endif()

# 5) 空范围必须失败，不能输出结果。
run_cev(empty_range_fails failure 5 5 --exclude-lower)

# 6) 语法错误必须失败。
run_cev(too_few_arguments_fails failure 1)
run_cev(unknown_option_fails failure --definitely-not-an-option 1 2)

# 7) 帮助和版本应当成功。
run_cev(help_success success --help)
if(CEV_LAST_OUTPUT STREQUAL "")
    message(FATAL_ERROR "help output is empty")
endif()

run_cev(version_success success --version)
if(NOT CEV_LAST_OUTPUT MATCHES "v0\\.1")
    message(FATAL_ERROR "version output does not contain v0.1: [${CEV_LAST_OUTPUT}]")
endif()

message(STATUS "CLI integration tests passed")
