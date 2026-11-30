# Internal C++ wrapper; the C flash library remains a versioned shared library.
add_library(flash_session_lib STATIC FlashSession.cpp)
target_include_directories(flash_session_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(flash_session_lib PUBLIC flash_lib Threads::Threads)
secureflash_enable_warnings(flash_session_lib)

# Keep cryptography separate from the flash driver and its writer thread.
add_library(encrypter_lib STATIC Encrypter.cpp)
target_include_directories(encrypter_lib PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/libs/flash")
target_link_libraries(encrypter_lib PUBLIC OpenSSL::Crypto)
secureflash_enable_warnings(encrypter_lib)

add_executable(flash_demo main.cpp)
target_link_libraries(flash_demo PRIVATE flash_session_lib encrypter_lib)
secureflash_enable_warnings(flash_demo)
if(MSVC)
    target_compile_definitions(flash_demo PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
