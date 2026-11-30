cmake_minimum_required(VERSION 3.30)

# Visual Studio/MSBuild supplies the compiler and SDK environment automatically.
# Only enforce this for the native Windows preset, not external toolchains.
if(SECUREFLASH_NATIVE_WINDOWS AND NOT CMAKE_GENERATOR MATCHES "^Visual Studio ")
    message(FATAL_ERROR
        "The native Windows preset requires a Visual Studio generator. "
        "Install Visual Studio with Desktop development with C++ and use "
        "CMake 4.2+ for VS 2026. Clean the build directory and reconfigure.")
endif()

project(SecureFlash VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
message(STATUS "Host system: ${CMAKE_HOST_SYSTEM_NAME}")
message(STATUS "Target system: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Cross-compiling: ${CMAKE_CROSSCOMPILING}")

# Keep runtime binaries together so Windows can load the DLL without PATH changes.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)

include(cmake/QualityTools.cmake)
include(CTest)
add_subdirectory(libs/flash)
add_subdirectory(examples)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
