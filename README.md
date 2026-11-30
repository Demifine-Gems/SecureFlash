# SecureFlash

A small educational flash memory storage simulator in C and C++.

## Project status

**Milestone 1:** raw flash simulator and C/C++ integration.
Encrypted records and asynchronous storage are planned, not implemented yet.

## Build and run

Requirements: CMake 3.21+, Ninja, Git, and a C11/C++20 compiler.

- Linux: GCC/G++ or Clang, and GDB for debugging.
- Windows: Visual Studio 2022 Build Tools with the Desktop development with C++
  workload. Use an x64 Developer PowerShell or Developer Command Prompt to
  expose MSVC to CMake/Ninja. VS Code CMake Tools can also initialize the MSVC
  environment.

The following commands are identical on Windows and Linux.

Configure once:

    cmake --preset default

Build and test Debug:

    cmake --build --preset debug
    ctest --preset debug

Build and test Release:

    cmake --build --preset release
    ctest --preset release

Ninja Multi-Config allows both configurations to coexist in build/native.
The Debug executable is:

- Linux: ./build/native/bin/Debug/flash_demo
- Windows (PowerShell): .\build\native\bin\Debug\flash_demo.exe

Release executables are in the corresponding Release directory.
The flash shared library is placed alongside the executables in bin/Debug
or bin/Release. The demo displays the loaded library and ABI versions.
The C library opens or creates its own 1 MiB backing image (flash.bin in the
working directory). The example reads its first 16 bytes. The application
never passes a filename or file handle. The flash API permits direct
byte overwrites to support future integrity tests; it does not emulate
physical NOR programming constraints. The example does not write encrypted records.

## Visual Studio Code

Open the repository folder and install the recommended C/C++ and CMake
Tools extensions. Choose the default configure preset and the debug or
release build preset in CMake Tools.

For debugging, open Run and Debug (Ctrl+Shift+D), choose
SecureFlash: Debug (Windows / MSVC) or SecureFlash: Debug (Linux / GDB),
and press F5. The pre-launch task configures and builds the native Debug
configuration before starting the corresponding debugger. These launch
profiles target flash_demo, the current example. On Windows, use MSVC for
the Windows debugger; on Linux, install GDB.

The CMake: build Debug and CMake: build Release tasks are also available
from Tasks: Run Build Task (Ctrl+Shift+B defaults to Debug).
If you change compiler or generator, delete the corresponding build
directory before configuring again.

## Cross-compilation

Native portability and cross-compilation are different: native builds run
on the host OS; cross builds target another platform using an external
toolchain. The cross preset uses a separate build/cross directory and
requires SECUREFLASH_TOOLCHAIN_FILE to contain an absolute path to the
target toolchain file.

Example: target Windows x64 from a Linux host with MinGW-w64 installed
(including gcc, g++, and windres):

    export SECUREFLASH_TOOLCHAIN_FILE="$PWD/cmake/toolchains/mingw-w64-x86_64.cmake"
    cmake --preset cross
    cmake --build --preset cross-debug
    cmake --build --preset cross-release

The output will be Windows executables under build/cross, not native Linux
executables. Cross builds do not run target tests by default. Run them on
the target OS or configure an appropriate emulator and enable testing.

On Windows, the same cross configure and build commands work with a
compatible externally installed cross toolchain. Set the environment
variable to its absolute CMake toolchain path in PowerShell, for example:

    $env:SECUREFLASH_TOOLCHAIN_FILE = (Resolve-Path 'path/to/toolchain.cmake').Path

A Windows-to-Linux cross compiler and Linux sysroot are not bundled.
Alternatively, use WSL with the native Linux preset to build and debug
Linux executables from a Windows machine; that is a Linux-native build,
not a Windows-host cross build. Remove build/cross before switching to a
different target or toolchain. Future dependencies must also be compiled
for the target architecture and OS.

## Coding standards and API documentation

The project follows [its C11/C++20 coding standard](docs/coding-style.md),
uses clang-format for consistent layout, and documents public interfaces
with Doxygen comments. Compiler warnings are treated as errors by default.

After installing clang-format and Doxygen and reconfiguring, use:

    cmake --build --preset debug --target format-check
    cmake --build --preset debug --target format
    cmake --build --preset debug --target docs

Open build/native/docs/html/index.html to read the generated API reference.
These tools are optional for ordinary builds. VS Code formats C and C++
files on save using .clang-format.

## Flash library and ABI

The initial shared-library release is 1.0.0 (ABI 1). On Windows the runtime
file is flash-1.dll; on Linux it is libflash.so.1.0.0 (SONAME libflash.so.1).
Only the public C API is exported. The version and ABI can be queried with
flash_get_version() and flash_get_abi_version() without opening the device.
Both version constants are maintained in libs/flash/flash.h; CMake reads them
for the shared-library filename and ABI version. No generated header is needed.

To install the release library and its public headers to a local SDK directory:

    cmake --build --preset release
    cmake --install build/native --config Release --prefix build/sdk

See [ABI compatibility policy](docs/flash.md#dynamic-library-and-binary-compatibility)
for versioning rules and the regression-test strategy.

## Architecture

- libs/flash: versioned C11 shared library with a file-backed flash model.
- examples: C++20 example using the C API.
- tests: CTest cases for the flash layer.
- docs: design notes.

Planned: a C++ crypto library wrapping OpenSSL (AES-256-GCM and SHA-256),
a secure record storage library with an asynchronous writer and synchronized
reads, and a console application.

See [flash design notes](docs/flash.md) for the API, limitations and decisions.

This is an educational simulator, not production-grade secure storage.
