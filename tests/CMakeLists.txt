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

# Replace the C device with a gated fake to test lock granularity deterministically.
add_executable(test_flash_session_locking
    test_flash_session_locking.cpp
    "${PROJECT_SOURCE_DIR}/src/FlashSession.cpp")
target_include_directories(test_flash_session_locking PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/libs/flash")
target_compile_definitions(test_flash_session_locking PRIVATE FLASH_BUILDING_LIBRARY)
target_link_libraries(test_flash_session_locking PRIVATE Threads::Threads)
secureflash_enable_warnings(test_flash_session_locking)
add_test(NAME flash.session_locking COMMAND test_flash_session_locking)
set_tests_properties(flash.session_locking PROPERTIES TIMEOUT 20)

# Unit tests for encrypted records and authentication failure.
add_executable(test_encrypter test_encrypter.cpp)
target_link_libraries(test_encrypter PRIVATE encrypter_lib)
secureflash_enable_warnings(test_encrypter)
add_test(NAME crypto.encrypter COMMAND test_encrypter)
set_tests_properties(crypto.encrypter PROPERTIES TIMEOUT 20)
