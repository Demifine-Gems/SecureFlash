add_executable(tests_cpp test_main.cpp test_encrypter.cpp test_flash_session.cpp
    test_flash_session_locking.cpp test_flash_loader.cpp)
target_link_libraries(tests_cpp PRIVATE flash_session_lib encrypter_lib ${CMAKE_DL_LIBS})
target_include_directories(tests_cpp PRIVATE "${PROJECT_SOURCE_DIR}/tests")
target_compile_definitions(tests_cpp PRIVATE
    SECUREFLASH_CTEST_COMMAND="${CMAKE_CTEST_COMMAND}"
    SECUREFLASH_TEST_BINARY_DIR="${PROJECT_BINARY_DIR}"
    SECUREFLASH_TEST_CONFIG="$<CONFIG>")
secureflash_enable_warnings(tests_cpp)

set(console_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/console")
file(GENERATE OUTPUT "${console_work_dir}/.secureflash-test-directory"
    CONTENT "SecureFlash console test fixture\n")
add_test(NAME flash.console
    COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:flash_demo>"
        "-DWORK_DIR=${console_work_dir}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_console.cmake")
set_tests_properties(flash.console PROPERTIES LABELS cpp)

set(session_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/session")
file(GENERATE OUTPUT "${session_work_dir}/.secureflash-test-directory"
    CONTENT "SecureFlash session test fixture\n")
add_test(NAME flash.session COMMAND tests_cpp session)
set_tests_properties(flash.session PROPERTIES
    WORKING_DIRECTORY "${session_work_dir}" TIMEOUT 20 LABELS cpp)

# Only this isolated case loads the gated device; tests_cpp never links it.
add_library(fake_flash_locking SHARED fake_flash_locking.cpp)
set_target_properties(fake_flash_locking PROPERTIES
    OUTPUT_NAME flash PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/locking"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/locking"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/locking")
target_include_directories(fake_flash_locking PRIVATE "${PROJECT_SOURCE_DIR}/libs/flash")
target_compile_definitions(fake_flash_locking PRIVATE FLASH_BUILDING_LIBRARY)
target_link_libraries(fake_flash_locking PRIVATE Threads::Threads)
secureflash_enable_warnings(fake_flash_locking)
set(locking_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/locking")
file(GENERATE OUTPUT "${locking_work_dir}/.secureflash-test-directory"
    CONTENT "SecureFlash locking test fixture\n")
add_test(NAME flash.session_locking
    COMMAND "${CMAKE_COMMAND}"
        "-DPROBE=$<TARGET_FILE:tests_cpp>"
        "-DWORK_DIR=${locking_work_dir}"
        "-DMODULE=$<TARGET_FILE:fake_flash_locking>"
        -DCASE=session_locking -DEXPECTED_RESULT=0
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_flash_loader.cmake")
set_tests_properties(flash.session_locking PROPERTIES TIMEOUT 20 LABELS cpp)

foreach(case wrong_abi missing_symbol)
    add_library(loader_${case} SHARED fixtures/flash_loader_fixture.c)
    set_target_properties(loader_${case} PROPERTIES
        OUTPUT_NAME flash PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/loader/${case}"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/loader/${case}"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/loader/${case}")
    if(case STREQUAL "wrong_abi")
        target_compile_definitions(loader_${case} PRIVATE FIXTURE_ABI=999u)
    else()
        target_compile_definitions(loader_${case} PRIVATE FIXTURE_ABI=1u)
    endif()
    secureflash_enable_warnings(loader_${case})
endforeach()

foreach(case missing_library wrong_abi missing_symbol)
    set(loader_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/loader_${case}")
    file(GENERATE OUTPUT "${loader_work_dir}/.secureflash-test-directory"
        CONTENT "SecureFlash loader test fixture\n")
    set(module_arg)
    if(case STREQUAL "missing_library")
        set(expected "Cannot load flash library")
    elseif(case STREQUAL "wrong_abi")
        set(module_arg "-DMODULE=$<TARGET_FILE:loader_wrong_abi>")
        set(expected "Incompatible flash library ABI: expected 1, got 999")
    else()
        set(module_arg "-DMODULE=$<TARGET_FILE:loader_missing_symbol>")
        set(expected "Missing flash symbol: flash_get_version")
    endif()
    add_test(NAME flash.loader.${case}
        COMMAND "${CMAKE_COMMAND}"
            "-DPROBE=$<TARGET_FILE:tests_cpp>"
            "-DWORK_DIR=${loader_work_dir}"
            "-DEXPECTED=${expected}"
            ${module_arg}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/test_flash_loader.cmake")
    set_tests_properties(flash.loader.${case} PROPERTIES TIMEOUT 20 LABELS cpp)
endforeach()

add_test(NAME crypto.encrypter COMMAND tests_cpp encrypter)
set_tests_properties(crypto.encrypter PROPERTIES TIMEOUT 20 LABELS cpp)

# Building the C++ runner also prepares everything its labeled suite needs.
add_dependencies(tests_cpp flash_demo fake_flash_locking loader_wrong_abi loader_missing_symbol)
