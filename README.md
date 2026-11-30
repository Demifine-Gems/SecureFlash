# SecureFlash

A small educational flash memory storage simulator in C and C++.

## Project status

**Milestone 1:** raw flash simulator and C/C++ integration.
Encrypted records and asynchronous storage are planned, not implemented yet.

## Build and run

Requirements: CMake 3.21+, a C11/C++17 compiler and Git.
The Linux preset requires Ninja; the Windows preset requires Visual Studio 2022
(or Build Tools with the Desktop development with C++ workload).

Linux:

    cmake --preset linux-debug
    cmake --build --preset linux-debug
    ctest --preset linux-debug
    ./build/linux-debug/examples/flash_demo

Windows (PowerShell):

    cmake --preset windows-msvc
    cmake --build --preset windows-msvc
    ctest --preset windows-msvc
    .\build\windows-msvc\examples\Debug\flash_demo.exe

The example opens or creates a 1 MiB image named flash.bin and reads its
first 16 bytes. It does not write encrypted records. Pass an optional
filename to use a different image.

## Visual Studio Code

Open the repository folder and install the recommended C/C++ and CMake
Tools extensions. Choose the appropriate configure preset using the
CMake: Select Configure Preset command, then configure and build.
Select flash_demo as the launch target to run or debug.

## Architecture

- libs/flash: C11 static library with a file-backed NOR flash model.
- examples: C++17 example using the C API through RAII.
- tests: CTest cases for the flash layer.
- docs: design notes.

Planned: a C++ crypto library wrapping OpenSSL (AES-256-GCM and SHA-256),
a secure record storage library with an asynchronous writer and synchronized
reads, and a console application.

See [flash design notes](docs/flash.md) for the API, limitations and decisions.

This is an educational simulator, not production-grade secure storage.
