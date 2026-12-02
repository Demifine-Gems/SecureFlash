add_executable(tests_c test_main.c test_flash.c abi_v1.c)
target_link_libraries(tests_c PRIVATE flash_lib)
target_include_directories(tests_c PRIVATE "${PROJECT_SOURCE_DIR}/tests")
target_compile_definitions(tests_c PRIVATE
    SECUREFLASH_CTEST_COMMAND="${CMAKE_CTEST_COMMAND}"
    SECUREFLASH_TEST_BINARY_DIR="${PROJECT_BINARY_DIR}"
    SECUREFLASH_TEST_CONFIG="$<CONFIG>")
secureflash_enable_warnings(tests_c)
if(MSVC)
    target_compile_definitions(tests_c PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

foreach(case erased persistence bounds overwrite cross_sector_overwrite erase invalid_image invalid_arguments lifecycle version abi_v1)
    set(work_dir "${CMAKE_CURRENT_BINARY_DIR}/work/$<CONFIG>/${case}")
    file(GENERATE OUTPUT "${work_dir}/.secureflash-test-directory"
        CONTENT "SecureFlash C test fixture\n")
    add_test(NAME flash.${case} COMMAND tests_c ${case})
    set_tests_properties(flash.${case} PROPERTIES
        WORKING_DIRECTORY "${work_dir}" LABELS c)
endforeach()
