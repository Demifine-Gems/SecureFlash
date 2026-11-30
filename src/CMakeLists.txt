# Internal C++ wrapper; the C flash library remains a versioned shared library.
add_library(flash_session_lib STATIC FlashSession.cpp)
target_include_directories(flash_session_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(flash_session_lib PUBLIC flash_lib Threads::Threads)
secureflash_enable_warnings(flash_session_lib)

add_executable(flash_demo main.cpp)
target_link_libraries(flash_demo PRIVATE flash_session_lib)
secureflash_enable_warnings(flash_demo)
