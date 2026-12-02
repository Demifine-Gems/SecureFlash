add_executable(test_flash test_flash.c)
target_link_libraries(test_flash PRIVATE flash_lib)
secureflash_enable_warnings(test_flash)
if(MSVC)
    target_compile_definitions(test_flash PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
foreach(case erased persistence bounds overwrite cross_sector_overwrite erase invalid_image invalid_arguments lifecycle version)
    # Each test owns its backing image, even across Debug and Release builds.
    set(work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/${case}")
    file(GENERATE OUTPUT "${work_dir}/.secureflash-test-directory" CONTENT "SecureFlash test fixture\n")
    add_test(NAME flash.${case} COMMAND test_flash ${case})
    set_tests_properties(flash.${case} PROPERTIES WORKING_DIRECTORY "${work_dir}")
endforeach()

# Compile a consumer against frozen ABI v1 declarations, not the current header.
# This guards the source-level contract and runtime linking of the baseline ABI.
# When ABI v2 is introduced, run this test against the retained ABI v1 library.
add_executable(test_flash_abi_v1 abi_v1.c)
target_link_libraries(test_flash_abi_v1 PRIVATE flash_lib)
secureflash_enable_warnings(test_flash_abi_v1)
set(abi_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/abi_v1")
file(GENERATE OUTPUT "${abi_work_dir}/.secureflash-test-directory"
    CONTENT "SecureFlash ABI v1 test fixture\n")
add_test(NAME flash.abi_v1 COMMAND test_flash_abi_v1)
set_tests_properties(flash.abi_v1 PROPERTIES WORKING_DIRECTORY "${abi_work_dir}")

# Exercise the console against the shared library using redirected input.
set(console_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/console")
file(GENERATE OUTPUT "${console_work_dir}/.secureflash-test-directory"
    CONTENT "SecureFlash console test fixture\n")
add_test(NAME flash.console
    COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:flash_demo>"
        "-DWORK_DIR=${console_work_dir}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_console.cmake")

# Test the C++ singleton and its worker in a dedicated fixture directory.
add_executable(test_flash_session test_flash_session.cpp)
target_link_libraries(test_flash_session PRIVATE flash_session_lib)
secureflash_enable_warnings(test_flash_session)
set(session_work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/session")
file(GENERATE OUTPUT "${session_work_dir}/.secureflash-test-directory"
    CONTENT "SecureFlash session test fixture\n")
add_test(NAME flash.session COMMAND test_flash_session)
set_tests_properties(flash.session PROPERTIES
    WORKING_DIRECTORY "${session_work_dir}"
    TIMEOUT 20)

# Load a gated fake device from a separate binary directory. The test links
# only its control functions; the production wrapper still resolves the C API.
set(locking_dir "${CMAKE_CURRENT_BINARY_DIR}/locking")
add_library(fake_flash_locking SHARED fake_flash_locking.cpp)
set_target_properties(fake_flash_locking PROPERTIES
    OUTPUT_NAME flash PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${locking_dir}"
    LIBRARY_OUTPUT_DIRECTORY "${locking_dir}"
    ARCHIVE_OUTPUT_DIRECTORY "${locking_dir}")
target_include_directories(fake_flash_locking PRIVATE "${PROJECT_SOURCE_DIR}/libs/flash")
target_compile_definitions(fake_flash_locking PRIVATE FLASH_BUILDING_LIBRARY)
target_link_libraries(fake_flash_locking PRIVATE Threads::Threads)
secureflash_enable_warnings(fake_flash_locking)

add_executable(test_flash_session_locking test_flash_session_locking.cpp)
set_target_properties(test_flash_session_locking PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${locking_dir}")
target_link_libraries(test_flash_session_locking PRIVATE flash_session_lib fake_flash_locking)
secureflash_enable_warnings(test_flash_session_locking)
add_test(NAME flash.session_locking COMMAND test_flash_session_locking)
set_tests_properties(flash.session_locking PROPERTIES TIMEOUT 20)

# Negative loader tests: each fixture lives beside a private copy of the probe.
add_executable(test_flash_loader test_flash_loader.cpp)
target_link_libraries(test_flash_loader PRIVATE flash_session_lib)
secureflash_enable_warnings(test_flash_loader)
foreach(case wrong_abi missing_symbol)
    add_library(loader_${case} SHARED flash_loader_fixture.c)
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
            "-DPROBE=$<TARGET_FILE:test_flash_loader>"
            "-DWORK_DIR=${loader_work_dir}"
            "-DEXPECTED=${expected}"
            ${module_arg}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/test_flash_loader.cmake")
    set_tests_properties(flash.loader.${case} PROPERTIES TIMEOUT 20)
endforeach()

# Unit tests for encrypted records and authentication failure.
add_executable(test_encrypter test_encrypter.cpp)
target_link_libraries(test_encrypter PRIVATE encrypter_lib)
secureflash_enable_warnings(test_encrypter)
add_test(NAME crypto.encrypter COMMAND test_encrypter)
set_tests_properties(crypto.encrypter PROPERTIES TIMEOUT 20)
