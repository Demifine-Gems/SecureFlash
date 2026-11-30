# SecureFlash

A small educational flash memory storage simulator in C and C++.

## Project status

**Milestone 1:** raw flash simulator and C/C++ integration.
Encrypted records and asynchronous storage are planned, not implemented yet.

## Build and run

### 1. Prerequisites

| Tool | Purpose |
| --- | --- |
| Git | Clone and update the repository |
| CMake 3.21 or newer | Configure and build the project |
| Ninja | Ninja Multi-Config build generator |
| C11 and C++20 compiler | MSVC on Windows; GCC/G++ or Clang on Linux |
| Visual Studio Code | Optional editor and debugger integration |
| GDB | Linux debugging only |
| clang-format and Doxygen | Optional source formatting and API documentation |

A recent CMake version (3.24+) is recommended for the optional clean
configuration command described below. The current milestone uses only the
standard C and C++ libraries: OpenSSL is not required yet.

### 2. Windows setup (MSVC)

#### Install the tools

Open a regular Windows PowerShell terminal. Install Git, CMake and Ninja
using Windows Package Manager (winget):

```powershell
winget install --id Git.Git -e
winget install --id Kitware.CMake -e
winget install --id Ninja-build.Ninja -e
```

If a tool is already installed, you do not need to install it again.
Alternatively, use the official [Git](https://git-scm.com/download/win),
[CMake](https://cmake.org/download/) and
[Ninja](https://github.com/ninja-build/ninja/releases) downloads.
For a manual installation, add the directories containing the executables
to PATH (for CMake, select the installer's PATH option).

Install [Visual Studio 2022 Build Tools](https://visualstudio.microsoft.com/downloads/)
and select the **Desktop development with C++** workload. Make sure that
the following components are installed:

- MSVC v143 C++ x64/x86 build tools.
- A supported Windows 10 or Windows 11 SDK.

The full Visual Studio IDE is not required. The CMake component in the
workload is optional if you installed CMake separately.

Install [Visual Studio Code](https://code.visualstudio.com/download) if
you want to use the editor and debugger.

#### Initialize the MSVC environment

Close VS Code and any terminals opened before installing the tools.
From the Windows Start menu, open **x64 Native Tools Command Prompt for VS 2022**
or **Developer PowerShell for VS 2022** configured for the x64 target.
These terminals initialize the compiler, linker, include and library paths.

Verify the installation:

```powershell
git --version
cmake --version
ninja --version
cl
```

The cl command should display the Microsoft C/C++ compiler version
for x64. CMake must be at least 3.21. Do not configure with a regular
terminal that cannot find the compiler.

#### Open the repository

If you have not cloned it yet:

```powershell
git clone https://github.com/Demifine-Gems/SecureFlash.git
cd SecureFlash
```

The repository requires an authorized GitHub account while it is private.
If you already have a clone, navigate to its root directory instead.

To use VS Code, launch it from the same developer terminal:

```powershell
code .
```

Open an integrated terminal in VS Code (Terminal > New Terminal) and
repeat the version checks if necessary. The terminal should inherit the
MSVC environment. Close existing VS Code windows first to avoid inheriting
an older environment. If the code command is unavailable, install VS Code
with its PATH option, or open the folder and let the CMake Tools extension
initialize a Visual Studio compiler environment.

### 3. Linux setup

#### Ubuntu / Debian

Use a recent supported distribution (for example Ubuntu 22.04 or later,
or Debian 12 or later). Install the compiler and build tools:

```bash
sudo apt update
sudo apt install build-essential git cmake ninja-build gdb
```

#### Fedora

```bash
sudo dnf install gcc gcc-c++ git cmake ninja-build gdb
```

Verify the installation:

```bash
git --version
cmake --version
ninja --version
gcc --version
g++ --version
gdb --version
```

If the distribution provides CMake older than 3.21, install a newer
version from the [official CMake downloads](https://cmake.org/download/).
Use a compiler with C11/C++20 support. GCC 12 or later is recommended.

If you prefer Clang, install clang and select it before the first
configuration of a new build directory:

```bash
CC=clang CXX=clang++ cmake --preset default
```

To clone and open the project:

```bash
git clone https://github.com/Demifine-Gems/SecureFlash.git
cd SecureFlash
```

Install [VS Code](https://code.visualstudio.com/download) if desired,
then open the repository with code . or File > Open Folder.
If you already have the project, open the existing clone instead.

### 4. Configure, build and test (same commands on both systems)

Run these commands from the repository root, either in VS Code's
integrated terminal or the appropriate system terminal.

Configure once (or after changing build options):

```shell
cmake --preset default
```

Build and test Debug:

```shell
cmake --build --preset debug
ctest --preset debug
```

Build and test Release:

```shell
cmake --build --preset release
ctest --preset release
```

Ninja Multi-Config allows Debug and Release to coexist in build/native.
Debug is suitable for breakpoints and inspecting variables; Release
enables compiler optimizations. No separate configure command is needed
when switching between these configurations.

To rebuild after pulling updates:

```shell
git pull
cmake --preset default
cmake --build --preset debug
ctest --preset debug
```

CTest runs the registered flash unit tests, including overwrite,
persistence, bounds checking, version reporting and the ABI v1 consumer
test. The current milestone defines 11 tests. Test images are isolated
in build directories rather than using the application's flash.bin.

### 5. Run the application

**Windows (PowerShell):**

```powershell
.\build\native\bin\Debug\flash_demo.exe
.\build\native\bin\Release\flash_demo.exe
```

**Linux:**

```bash
./build/native/bin/Debug/flash_demo
./build/native/bin/Release/flash_demo
```

Build the corresponding configuration before running it.

Expected output on the first run with a new flash image:

```text
Flash library: 1.0.0 (ABI 1)
First 16 bytes of flash memory:
FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF
```

The C library opens or creates a persistent 1 MiB image named flash.bin in
the current working directory. Running from the repository root keeps the
same image across Debug and Release. Existing contents are not reset when
the application is restarted. The demo reads the first 16 bytes; encryption
and the interactive console are not implemented yet.

The flash API permits direct byte overwrites for future integrity tests;
it does not emulate physical NOR programming constraints.

### 6. Build output

| File | Windows (MSVC) | Linux |
| --- | --- | --- |
| Example | bin/Debug/flash_demo.exe | bin/Debug/flash_demo |
| Flash runtime library | bin/Debug/flash-1.dll | bin/Debug/libflash.so.1.0.0 |
| Link-time library | lib/Debug/flash-1.lib | bin/Debug/libflash.so |
| Tests | bin/Debug/test_flash.exe and test_flash_abi_v1.exe | bin/Debug/test_flash and test_flash_abi_v1 |

All paths are relative to build/native; replace Debug with Release for
optimized builds. Linux also provides libflash.so.1 for ABI 1. Windows
uses the DLL beside the executable, so no additional DLL PATH entry is
needed for the normal build. Keep the executable and its matching
runtime library together when moving or distributing binaries.

## Visual Studio Code

### Extensions

Open the repository folder in VS Code and install the recommended
extensions when prompted, or search for the following in Extensions
(Ctrl+Shift+X):

- [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools)
  (Microsoft).
- [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools)
  (Microsoft).
- [EditorConfig](https://marketplace.visualstudio.com/items?itemName=EditorConfig.EditorConfig)
  (optional).

The CMake Tools extension is not a replacement for the CMake executable.
On Windows, start VS Code with the MSVC developer environment as described
above.

### Configure and compile

1. Open the Command Palette (Ctrl+Shift+P).
2. Run CMake: Select Configure Preset and choose default.
3. Run CMake: Configure.
4. Choose debug or release using CMake: Select Build Preset.
5. Run CMake: Build.

Alternatively, the repository includes preconfigured VS Code tasks:

| Action | Command |
| --- | --- |
| Build Debug | Ctrl+Shift+B (default build task) |
| Build Release | Tasks: Run Task > CMake: build Release |
| Configure only | Tasks: Run Task > CMake: configure native |
| Test | Run ctest --preset debug or ctest --preset release in the terminal |

### Debug

Open Run and Debug (Ctrl+Shift+D) and select the profile for your platform:

- **SecureFlash: Debug (Windows / MSVC)**
- **SecureFlash: Debug (Linux / GDB)**

Open flash_demo.cpp or flash.c, set a breakpoint with F9 and press F5.
The pre-launch task configures and builds the Debug executable. You can
step into the shared C library as well as the C++ application.

| Shortcut | Action |
| --- | --- |
| F5 | Start or continue |
| F9 | Toggle breakpoint |
| F10 | Step over |
| F11 | Step into |
| Shift+F11 | Step out |
| Shift+F5 | Stop debugging |

The debugger working directory is the repository root. Debug and Release
share the same source code but use separate compiled binaries.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| cmake is not recognized / command not found | Install CMake, check PATH, and restart VS Code and terminals. Run cmake --version. |
| ninja is not recognized / CMAKE_MAKE_PROGRAM is not set | Install Ninja, ensure it is on PATH, and reconfigure. |
| cl is not recognized / no C or C++ compiler found | Install the MSVC C++ workload and use an x64 developer terminal on Windows; install GCC/G++ or Clang on Linux. |
| CMake cannot find CMakePresets.json | Open a terminal in the SecureFlash repository root. |
| Unsupported preset version | Upgrade CMake to at least 3.21. |
| Generator or compiler mismatch | Use a clean build directory when changing the compiler or generator. |
| Executable or DLL not found | Build the selected configuration first and use the bin/Debug or bin/Release paths. Keep the DLL beside the executable. |
| Cannot overwrite a DLL or EXE on Windows | Stop debugging and close the running application before rebuilding. |
| Stale flash_version.h include | Update the repository and reconfigure. Version constants now live directly in flash.h. |
| format, format-check or docs target unavailable | Install clang-format or Doxygen and run cmake --preset default again. |

For a clean configuration with CMake 3.24 or newer:

```shell
cmake --preset default --fresh
cmake --build --preset debug
ctest --preset debug
```

When changing toolchains or if the build cache is still inconsistent,
remove only the generated native build directory and configure again.
Back up any manually stored flash images or other files in that directory
before removing it.

Windows (PowerShell):

```powershell
Remove-Item -Recurse -Force build/native
cmake --preset default
```

Linux:

```bash
rm -rf build/native
cmake --preset default
```

Do not delete the repository or flash.bin in the repository root unless
you deliberately want to reset the simulated device. Warnings are errors
by default; fix compiler warnings instead of disabling the checks
permanently. For a build failure, start by reading the first compiler
or CMake error in the terminal output.

## Cross-compilation

Native portability and cross-compilation are different: native builds run
on the host OS; cross builds target another platform using an external
toolchain. The cross preset uses a separate build/cross directory and
requires SECUREFLASH_TOOLCHAIN_FILE to contain an absolute path to the
target toolchain file.

Example: target Windows x64 from a Linux host with MinGW-w64 installed
(including gcc, g++, and windres). On Ubuntu/Debian, install it with:

```bash
sudo apt install mingw-w64
```

Then configure and build:

    export SECUREFLASH_TOOLCHAIN_FILE="$PWD/cmake/toolchains/mingw-w64-x86_64.cmake"
    cmake --preset cross
    cmake --build --preset cross-debug
    cmake --build --preset cross-release

The output will be Windows executables under build/cross, not native Linux
executables and DLLs. The MinGW C++ runtime DLLs may also be needed on the
target machine. Cross builds do not run target tests by default. Run them on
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

Install the optional tools before using the quality targets.

**Windows:** install LLVM/clang-format and Doxygen using the official
[LLVM releases](https://github.com/llvm/llvm-project/releases) and
[Doxygen downloads](https://www.doxygen.nl/download.html). Make sure
clang-format and doxygen are on PATH and restart the terminal.
The same clang-format version is recommended on all development machines.

**Ubuntu/Debian:**

```bash
sudo apt install clang-format doxygen
```

**Fedora:**

```bash
sudo dnf install clang-tools-extra doxygen
```

Verify clang-format --version and doxygen --version, then reconfigure:

```shell
cmake --preset default
```

Use these commands on either operating system:

    cmake --build --preset debug --target format-check
    cmake --build --preset debug --target format
    cmake --build --preset debug --target docs

Open build/native/docs/html/index.html to read the generated API reference.
These tools are optional for ordinary builds. VS Code formats C and C++
files on save using .clang-format. To make the format check mandatory
before each build, configure with cmake --preset default -DSECUREFLASH_CHECK_FORMAT=ON.
The ordinary build does not require either optional tool.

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
