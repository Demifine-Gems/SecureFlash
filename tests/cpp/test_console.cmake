# End-to-end test of the interactive console in an isolated CTest directory.
if(NOT DEFINED APP OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "APP and WORK_DIR are required")
endif()
if(NOT EXISTS "${WORK_DIR}/.secureflash-test-directory")
    message(FATAL_ERROR "Refusing to modify an unmarked test directory")
endif()
file(REMOVE "${WORK_DIR}/flash.bin")
# The console uses a public built-in demo key, without environment setup.
unset(ENV{SECUREFLASH_KEY})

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
        if(expected MATCHES "^OK: wrote ")
            # A completion is printed by the callback, not again at a barrier.
            string(REGEX MATCHALL "${expected}([^0-9]|$)" occurrences "${output}")
            list(LENGTH occurrences count)
            if(NOT count EQUAL 1)
                message(FATAL_ERROR "Expected one write notification: ${expected}\n${output}")
            endif()
        endif()
    endforeach()
endfunction()

run_console("raw-write 100 Hello World\nflush\nraw-read 100 11\nraw-write 0x65 a\nflush\nraw-read 100 11\nwrite 1048575 xx\nread -1 4\nread 100 0\nread 100 4 extra\nerase 256\nwrite 100\nunknown\nversion\nraw-write 300 pending\nwrite 4096 Hello World\nflush\nread 4096 11\nraw-read 4096 4\nwrite 8192 secret\nexit\n"
    "Flash library: "
    "SUBMITTING: 11 bytes at 100"
    "OK: writes flushed"
    "OK: wrote 11 bytes at 100"
    "OK: wrote 7 bytes at 300"
    "OK: wrote 79 bytes at 4096"
    "OK: wrote 74 bytes at 8192"
    "HEX: 53 46 01 00"
    "HEX: 48 65 6C 6C 6F 20 57 6F 72 6C 64"
    "TEXT: Hello World"
    "OK: wrote 1 bytes at 101"
    "TEXT: Hallo World"
    "ERROR: Address out of bounds"
    "Usage: read <address> <size>"
    "Usage: write <address> <text>"
    "ERROR: unknown command or invalid arguments")

# Inspect the serialized record before the second process changes it.
file(READ "${WORK_DIR}/flash.bin" stored OFFSET 4096 LIMIT 79 HEX)
string(FIND "${stored}" "48656c6c6f20576f726c64" plaintext_position)
if(NOT plaintext_position EQUAL -1)
    message(FATAL_ERROR "Encrypted record contains the original plaintext")
endif()

# A second process must recover the same data with the same key.
run_console("raw-read 100 11\nraw-read 300 7\nread 4096 11\nread 8192 6\nread 4096 10\nraw-write 4096 X\nflush\nread 4096 11\nerase 0\nraw-read 100 2\n"
    "TEXT: Hallo World"
    "TEXT: pending"
    "TEXT: Hello World"
    "TEXT: secret"
    "ERROR: Invalid encrypted record header"
    "OK: erased sector 0"
    "HEX: FF FF"
    "TEXT: ..")

# External key variables must not override the built-in demonstration key.
set(ENV{SECUREFLASH_KEY} "ignored")
run_console("read 8192 6\nwrite 12288 test\nflush\nread 12288 4\nexit\n"
    "TEXT: secret"
    "TEXT: test"
    "OK: wrote 72 bytes at 12288")
unset(ENV{SECUREFLASH_KEY})
# Wrong-key rejection remains covered by the dedicated Encrypter unit test.
file(REMOVE "${WORK_DIR}/commands.txt" "${WORK_DIR}/flash.bin")
