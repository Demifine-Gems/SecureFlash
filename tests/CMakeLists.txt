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
