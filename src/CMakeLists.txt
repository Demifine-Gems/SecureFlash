add_executable(flash_demo main.cpp)
target_link_libraries(flash_demo PRIVATE flash_lib)
secureflash_enable_warnings(flash_demo)
