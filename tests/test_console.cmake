# End-to-end test of the interactive console in an isolated CTest directory.
if(NOT DEFINED APP OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "APP and WORK_DIR are required")
endif()
if(NOT EXISTS "${WORK_DIR}/.secureflash-test-directory")
    message(FATAL_ERROR "Refusing to modify an unmarked test directory")
endif()
file(REMOVE "${WORK_DIR}/flash.bin")

function(run_console commands)
    file(WRITE "${WORK_DIR}/commands.txt" "${commands}")
    execute_process(COMMAND "${APP}"
        WORKING_DIRECTORY "${WORK_DIR}"
        INPUT_FILE "${WORK_DIR}/commands.txt"
        OUTPUT_VARIABLE output
        ERROR_VARIABLE errors
        RESULT_VARIABLE result
        TIMEOUT 15)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "Console failed: ${result}\n${output}\n${errors}")
    endif()
    foreach(expected IN LISTS ARGN)
        string(FIND "${output}" "${expected}" position)
        if(position EQUAL -1)
            message(FATAL_ERROR "Missing output: ${expected}\n${output}\n${errors}")
        endif()
    endforeach()
endfunction()

run_console("write 100 Hello World\nread 100 11\nwrite 0x65 a\nflush\nread 100 11\nwrite 1048575 xx\nread -1 4\nread 100 0\nread 100 4 extra\nerase 256\nwrite 100\nunknown\nversion\nwrite 300 pending\nexit\n"
    "Flash library: "
    "QUEUED: 11 bytes at 100"
    "OK: wrote 11 bytes at 100"
    "OK: wrote 7 bytes at 300"
    "HEX: 48 65 6C 6C 6F 20 57 6F 72 6C 64"
    "TEXT: Hello World"
    "OK: wrote 1 bytes at 101"
    "TEXT: Hallo World"
    "ERROR: Address out of bounds"
    "Usage: read <address> <size>"
    "Usage: write <address> <text>"
    "ERROR: unknown command or invalid arguments")

# A second process must see the previous writes. EOF also closes the device.
run_console("read 100 11\nread 300 7\nerase 0\nread 100 2\n"
    "TEXT: Hallo World"
    "TEXT: pending"
    "OK: erased sector 0"
    "HEX: FF FF"
    "TEXT: ..")

file(REMOVE "${WORK_DIR}/commands.txt" "${WORK_DIR}/flash.bin")
