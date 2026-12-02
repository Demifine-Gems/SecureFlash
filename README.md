# SecureFlash

A small educational flash memory storage simulator in C and C++.

## Project status

**Milestone 5:** explicit runtime loading and ABI validation of the C flash library,
with authenticated encrypted records and asynchronous C++20 writes.

## Build and run

### 1. Prerequisites

| Tool | Purpose |
| --- | --- |
| Git | Clone and update the repository |
| CMake 3.21 or newer | Configure and build the project |
| Ninja | Ninja Multi-Config build generator |
| OpenSSL 3.0 or newer | libcrypto development headers and libraries |
| C11 and C++20 compiler | MSVC or another compatible toolchain on Windows; GCC/G++ or Clang on Linux |
| Visual Studio Code | Optional editor and debugger integration |
| GDB | Linux debugging only |
| clang-format and Doxygen | Optional source formatting and API documentation |

A recent CMake version (3.24+) is recommended for the optional clean
configuration command described below. CMake locates OpenSSL through
find_package(OpenSSL) and links the C++ Encrypter against OpenSSL::Crypto.
The C flash library itself remains independent of OpenSSL.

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

If you choose MSVC, install [Visual Studio Build Tools or Community](https://visualstudio.microsoft.com/downloads/)
(2022 or newer) and select the **Desktop development with C++** workload. Make sure that
the following components are installed:

- MSVC C++ x64/x86 build tools.
- A supported Windows 10 or Windows 11 SDK.

The full Visual Studio IDE is not required. The CMake component in the
workload is optional if you installed CMake separately.

Install [Visual Studio Code](https://code.visualstudio.com/download) if
you want to use the editor and debugger.

#### Set up the project once (MSVC only)

The build presets use Ninja Multi-Config on both Windows and Linux.
They do not require the Visual Studio IDE or select a specific compiler
automatically through a platform-specific preset. Select a compiler
before configuring a new build directory.

After cloning the project on a machine, open a normal PowerShell terminal
in the repository root and run the helper once:

```powershell
.\scripts\prepare-env.ps1
```

The helper discovers an installed MSVC toolchain with vswhere and invokes
Microsoft's Launch-VsDevShell.ps1 for x64. It sets the compiler and SDK
environment, checks that CMake,
CTest, Git and Ninja are available, installs vcpkg if needed, ensures
OpenSSL is installed for x64-windows, and configures CMake with the vcpkg
toolchain. The first run downloads and builds dependencies as necessary
and requires internet access. It saves the compiler/SDK environment and
dependency paths in CMakeUserPresets.json, which is local to this checkout
and ignored by Git. Subsequent configure, build and test commands use these
presets from ordinary terminals and VS Code, including after a restart.
It does not change permanent Windows environment variables, compile
SecureFlash or run its tests. Unrelated existing user presets are preserved.

The helper reuses VCPKG_ROOT when set, an existing C:\vcpkg checkout,
or a per-user checkout in %LOCALAPPDATA%\SecureFlash\vcpkg. If you
already use another writable vcpkg installation, specify it explicitly:

```powershell
.\scripts\prepare-env.ps1 -VcpkgRoot 'D:\tools\vcpkg'
```

When a cached build uses a different toolchain or triplet, the helper
renames build/native to a unique native-backup-* directory before
configuring. Nothing in that directory is deleted. This migration occurs
only when necessary; keep or remove the backup after checking its contents.
The script uses vcpkg's classic mode and app-local runtime DLL deployment.
The dependencies are not pinned to a specific vcpkg revision.

To choose a specific installation, pass its root path:

```powershell
.\scripts\prepare-env.ps1 -InstallationPath 'C:\Program Files\Microsoft Visual Studio\18\Community'
```

Alternatively, use an x64 Developer PowerShell for Visual Studio or
an x64 Native Tools Command Prompt, which already initialize MSVC.
If local script execution is restricted, use the official developer
terminal rather than changing organization-wide execution policies.

The saved presets are windows (configure), windows-debug and
windows-release (build/test). Verify them from a new PowerShell terminal:

```powershell
cmake --list-presets=all
cmake --build --preset windows-debug
ctest --preset windows-debug
```

Run the helper again only if you move the checkout to another machine,
delete CMakeUserPresets.json, change the Visual Studio/SDK or dependency
installation paths, or want to select a different installation. Later runs
reuse the dependencies without automatically upgrading them. To refresh
CMake configuration, run cmake --preset windows. The terminal itself does
not need cl on PATH; CMake applies the saved environment to its processes.

If you prefer a different Windows toolchain (for example MinGW-w64),
install it separately, put its binaries on PATH, skip the Windows preparation script
and select the compiler explicitly in a clean build directory. Example:

```powershell
cmake --preset default -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
```

The existing Windows debugger profile uses MSVC; another toolchain
may require its own debugger configuration. Alternative Windows
toolchains have not been verified by this setup guide.

#### Open the repository

If you have not cloned it yet:

```powershell
git clone https://github.com/Demifine-Gems/SecureFlash.git
cd SecureFlash
```

The repository requires an authorized GitHub account while it is private.
If you already have a clone, navigate to its root directory instead.

After the one-time setup, open VS Code normally or run:

```powershell
code .
```

Build tasks automatically use the saved Windows presets. There is no need
to restart VS Code from a developer shell. In CMake Tools, select the
windows configure preset and windows-debug or windows-release build preset.
If the code command is unavailable, enable it in the VS Code installation.

### 3. Linux setup

#### Ubuntu / Debian

Use a recent supported distribution (for example Ubuntu 22.04 or later,
or Debian 12 or later). Install the compiler and build tools:

```bash
sudo apt update
sudo apt install build-essential git cmake ninja-build gdb libssl-dev openssl
```

#### Fedora

```bash
sudo dnf install gcc gcc-c++ git cmake ninja-build gdb openssl-devel openssl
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

#### Prepare the GCC environment and configure CMake

From the repository root in a Bash terminal:

```bash
source ./scripts/prepare-env.sh
```

The script checks CMake, CTest, Ninja, GCC and G++, exports CC=gcc and
CXX=g++, reports the OpenSSL version if pkg-config can find it, and
runs cmake --preset default. CMake verifies OpenSSL 3.0 or newer. The
script reports which system development package to install if configuration
fails; it does not invoke sudo or install packages automatically on Linux.
Use source so that exports remain available in your current shell. It does
not compile or run tests.
GCC is normally already available on PATH, so after the first configuration
there is no need to run the script in every new terminal unless you need
to select GCC or refresh the build configuration. For Clang, use the
manual configuration above instead.

### 4. Configure, build and test

On Windows, prepare-env.ps1 handles vcpkg, OpenSSL and the CMake toolchain
automatically. There is no separate manual dependency installation step.
It uses [vcpkg's CMake integration](https://learn.microsoft.com/vcpkg/users/buildsystems/cmake-integration).
On Linux, use the system packages listed above. For manual configuration
without the helper, OPENSSL_ROOT_DIR may point to a compatible OpenSSL
installation. Cross builds still require OpenSSL compiled for the target,
not the host.


Run these commands from the repository root, either in VS Code's
integrated terminal or the appropriate system terminal.

Prepare and configure before the first build:

Windows (PowerShell with MSVC):

```powershell
.\scripts\prepare-env.ps1
```

Linux (Bash with GCC):

```bash
source ./scripts/prepare-env.sh
```

The Windows script configures with the saved windows preset; the Linux
script uses default. Both stop if configuration fails. To configure again,
use cmake --preset windows on Windows or cmake --preset default on Linux.
CMake caches the compiler selection; clean
build/native before switching toolchains or generators.

Build and test on Windows from any ordinary terminal:

```shell
cmake --build --preset windows-debug
ctest --preset windows-debug
cmake --build --preset windows-release
ctest --preset windows-release
```

Build and test Debug on Linux:

```shell
cmake --build --preset debug
ctest --preset debug
```

Build and test Release on Linux:

```shell
cmake --build --preset release
ctest --preset release
```

Ninja Multi-Config allows Debug and Release to coexist in build/native.
Debug is suitable for breakpoints and inspecting variables; Release
enables compiler optimizations. No separate configure command is needed
when switching between these configurations.

To rebuild after pulling updates, run git pull, then build and test.
Reconfigure with cmake --preset windows on Windows or cmake --preset default
on Linux when needed. Ordinary source edits, new terminals and Debug/Release
switches do not require preparing the environment again.

In the remaining CLI examples, Windows users should replace the default
configure preset with windows and the debug/release build or test presets
with windows-debug/windows-release.

CTest runs the registered flash unit tests, including overwrite,
persistence, bounds checking, version reporting and the ABI v1 consumer
test, an end-to-end console test, a concurrent session test and a lock
independence regression test, plus encrypted record unit tests.
The project defines 18 tests, including rejection of a missing library, an incompatible
ABI and a missing mandatory export. Test images are isolated
in build directories rather than using the application's flash.bin.

The C library owns its 11 tests in libs/flash/tests and builds the tests_c
executable. The seven C++ and application integration tests live in tests/cpp
and share the tests_cpp executable. The C source in tests/cpp/fixtures only
builds deliberately incomplete modules for the C++ loader tests.

To build the two test executables and run each group on Windows:

```powershell
cmake --build --preset windows-debug --target tests_c tests_cpp
.\build\native\bin\Debug\tests_c.exe
.\build\native\bin\Debug\tests_cpp.exe
```

Without arguments, each executable launches its CTest group. Keep the
configured build tree and CTest installation available: individual cases
run in separate processes and marked working directories to isolate the
singleton, fake modules and flash images. Building tests_cpp also builds
the console and fake libraries required by its integration cases.

Alternatively, select a group directly with CTest:

```powershell
ctest --preset windows-debug -L '^c$'
ctest --preset windows-debug -L '^cpp$'
```

On Linux, use the debug preset and executable paths
./build/native/bin/Debug/tests_c and ./build/native/bin/Debug/tests_cpp.

[GitHub Actions](https://github.com/Demifine-Gems/SecureFlash/actions) builds and tests
Debug and Release on Ubuntu/GCC and Windows/MSVC.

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

FlashSession constructs a FlashLibrary RAII owner, which explicitly loads
flash.dll (Windows) or flash.so (Linux) from the executable's directory.
It resolves flash_get_abi_version first and rejects a different ABI before
resolving the remaining mandatory exports or opening the flash image.
Windows uses LoadLibraryExW / GetProcAddress / FreeLibrary; Linux uses
dlopen / dlsym / dlclose. The console does not link the flash import library.
A missing or incompatible module produces a startup error.

| Command | Purpose |
| --- | --- |
| `write <address> <text>` | Encrypt and queue a complete record at a byte address |
| `raw-write <address> <text>` | Write unencrypted bytes for diagnostics |
| `flush` | Explicitly wait for queued writes and callbacks |
| `read <address> <size>` | Read and decrypt current stored bytes; size is the original plaintext length |
| `raw-read <address> <size>` | Inspect the stored bytes without decryption |
| `erase <sector>` | Restore a 4 KiB sector to 0xFF (destructive) |
| `version` | Query the loaded library release and ABI |
| `help` | List commands |
| `exit` | Drain pending writes, close the device and exit |

Addresses, sizes and sector indices can be decimal or 0x-prefixed
hexadecimal. Text is stored without a terminating null byte. Whitespace
separating the address from the text is skipped. Read displays decrypted
bytes as hex and printable ASCII. Raw commands are diagnostic only.

The console uses a fixed public 256-bit demonstration key (DEMO_KEY in
src/main.cpp). No environment variable or startup argument is needed,
including when launching from VS Code. This deliberately simplifies the
educational demo: anyone with the source or executable can obtain the key.
Never use this key or hardcode actual secrets in a production application.
Records written previously using a different key cannot be decrypted
with the built-in key. Existing flash images are not automatically erased
or migrated. Encrypter itself still accepts arbitrary valid keys, and its
unit tests verify rejection of records encrypted with a different key.

Example session (help text omitted):

```text
Flash library: 1.1.0 (ABI 1)
SecureFlash > write 100 Hello World
SUBMITTING: 79 bytes at 100
SecureFlash > flush
OK: wrote 79 bytes at 100
OK: writes flushed
SecureFlash > read 100 11
HEX: 48 65 6C 6C 6F 20 57 6F 72 6C 64
TEXT: Hello World
SecureFlash > raw-read 100 4
HEX: 53 46 01 00
TEXT: SF..
SecureFlash > exit
```

AES-256-GCM uses a fresh 12-byte random nonce for each encryption. The
record format is a 20-byte header (magic, length, nonce), ciphertext,
32-byte SHA-256 of ciphertext, then a 16-byte authentication tag.
Each encrypted write occupies the plaintext length plus 68 bytes.
Choose non-overlapping addresses manually; overwriting part of an
encrypted record invalidates it. Reads require the original plaintext
length and starting address. Existing raw data is not automatically
converted; use raw-read to inspect it.

The C library owns a persistent 1 MiB image named flash.bin in the
current working directory. Running from the repository root keeps the
same image across Debug and Release. Existing contents are preserved.
The C++ FlashSession singleton opens the device once and starts a dedicated
writer thread. It cannot be copied or moved. Its private destructor calls
close() as a fallback; normal shutdown explicitly drains accepted writes,
joins the worker and closes the image, checking the result. The module stays
loaded until the singleton is destroyed so version and error queries remain valid.

The C library defines FlashByte as unsigned char and requires eight-bit
bytes. The C++ layer aliases FlashByte as Byte and uses ByteBuffer
(std::vector<Byte>) for reads and writes. These byte pointers are directly
compatible with OpenSSL. The common aliases live in src/ByteBuffer.h.
Reads fill a caller-owned, pre-sized buffer by reference. Writes take the
buffer by value (copy or move), so the queued request owns the data.
write_async returns void and accepts an optional WriteCallback. Accepted
writes notify the callback on the worker after I/O. Rejected requests
notify the submitting thread synchronously. A failed write, rejected request
or throwing callback sets a session-wide failure flag without stopping the worker.
The worker processes a FIFO queue. Separate mutexes protect the queue and
logical session status (m_queue_mutex), the C device (m_flash_mutex), and
the shutdown sequence (m_close_mutex). Queue submission does not wait for
flash I/O. Reads and erases briefly check the logical session status while
holding the device mutex, then perform I/O without holding the queue mutex.
The condition variable releases the queue mutex while waiting; lock_guard
protects ordinary critical sections. Shutdown rejects new operations, drains
accepted writes without holding either resource mutex during join(), and
closes the C device under the device mutex.
The console prints SUBMITTING before handing off each write. The writer
then reports OK or ERROR immediately through the callback, even while the
main thread is waiting for input. All normal console output uses C++20
std::osyncstream so each complete output block is emitted without mixing
with another block. The input stream is untied from cout; the prompt is
explicitly flushed before reading. Terminal input echo is not synchronized
by osyncstream, so an asynchronous message can appear next to a prompt or
typed command.

Callbacks execute outside the device and queue locks. There are no
promises, futures or pending result vectors. Reads and erases acquire the
same device mutex as the writer, but do not wait for queued writes. A read
can observe old data (or an invalid encrypted record) if the relevant
write has not run yet; an erase can be followed by an already queued write.
The mutex guarantees mutual exclusion, not submission order or fairness.

Use the explicit flush command when read-after-write ordering is needed.
FlashSession::flush waits on a condition variable until the queue is empty
and the worker is no longer processing an accepted write or its callback.
It returns whether all writes and notifications have succeeded so far.
Callbacks must not call flush or close, or wait for other queued writes.
Normal exit calls close, drains accepted writes and joins the worker;
the final exit status also reflects the accumulated write/callback failure
flag. All stateful C calls must go through the singleton. Once closed,
the singleton cannot reopen the device in the same process.

The Encrypter class uses the EVP API and RAII-owned OpenSSL contexts.
The console encrypts before queuing a write and checks both SHA-256 and
the authenticated GCM tag before displaying plaintext. SHA-256 alone is
not authentication: GCM provides keyed integrity. The raw commands can
bypass encryption; do not use this simulator for sensitive data. It has no
record index, crash-atomic commits, replay prevention or production key
management. The flash API permits direct byte overwrites.

### 6. Build output

| File | Windows (MSVC) | Linux |
| --- | --- | --- |
| Example | bin/Debug/flash_demo.exe | bin/Debug/flash_demo |
| Flash runtime library | bin/Debug/flash.dll | bin/Debug/flash.so |
| Link-time library (C ABI tests only) | lib/Debug/flash.lib | bin/Debug/flash.so |
| C tests | bin/Debug/tests_c.exe | bin/Debug/tests_c |
| C++ tests | bin/Debug/tests_cpp.exe | bin/Debug/tests_cpp |

All paths are relative to build/native; replace Debug with Release for
optimized builds. Both platforms use the fixed runtime filename beside
flash_demo, independent of the working directory. Keep the executable and
its compatible runtime library together when moving or distributing binaries.
OpenSSL remains a separate dependency of the application.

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
On Windows, run the one-time setup and select the windows configure preset.

### Configure and compile

The repository includes preconfigured VS Code tasks that invoke the same
CMake CLI presets as the terminal. Windows tasks use the saved windows
presets, so they work from VS Code opened normally after the one-time setup:

| Action | Command |
| --- | --- |
| Build Debug | Ctrl+Shift+B (default build task) |
| Build Release | Tasks: Run Task > CMake: build Release |
| Configure only | Tasks: Run Task > CMake: configure native |
| Test | Windows: ctest --preset windows-debug or windows-release; Linux: ctest --preset debug or release |

### Debug

Open Run and Debug (Ctrl+Shift+D) and select the profile for your platform:

- **SecureFlash: Debug (Windows / MSVC, build first)** (recommended on Windows)
- **SecureFlash: Debug (Windows / MSVC, prebuilt)**
- **SecureFlash: Debug (Linux / GDB)**

On Windows, run prepare-env.ps1 once, then select the build-first profile. Open src/main.cpp,
src/Encrypter.cpp, src/FlashLibrary.cpp, src/FlashSession.cpp or flash.c, set a breakpoint
with F9 and press F5. Enter commands in the integrated terminal, not the
Debug Console. The build-first profile rebuilds Debug before launching. The prebuilt
profile does not run CMake or require a compiler environment in VS Code.

The build-first Windows profile and Linux profile run a pre-launch
build task. All profiles use the built-in demonstration key; no debugger
environment variables are required. You can step into the shared C library
as well as the C++ application.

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
| cl is not recognized / no C or C++ compiler found | For MSVC, run the one-time setup and use windows/windows-debug/windows-release presets. cl need not be on the terminal PATH. For other compilers, ensure their binaries are on PATH. |
| MSVC C1083: cannot open include file stddef.h | Use the saved Windows presets. Rerun setup if the compiler/SDK paths changed; repair the C++ workload and Windows SDK if files are missing. |
| Windows preset not found / VS Code task fails | Run scripts/prepare-env.ps1 once in this checkout to generate CMakeUserPresets.json. Select windows in CMake Tools. |
| CMake cannot find CMakePresets.json | Open a terminal in the SecureFlash repository root. |
| Unsupported preset version | Upgrade CMake to at least 3.21. |
| Generator or compiler mismatch | Use a clean build directory when changing the compiler or generator. |
| Cannot load flash library | Build the selected configuration and keep flash.dll or flash.so beside flash_demo, not just in the working directory. |
| Incompatible flash library ABI | Replace the module with one built for the application's expected ABI. |
| Missing flash symbol | Use a module exporting every mandatory function declared in flash.h. |
| Cannot overwrite a DLL or EXE on Windows | Stop debugging and close the running application before rebuilding. |
| Stale flash_version.h include | Update the repository and reconfigure. Version constants now live directly in flash.h. |
| format, format-check or docs target unavailable | Install clang-format or Doxygen and run cmake --preset default again. |

For a clean configuration with CMake 3.24 or newer, keep the local user
presets and run on Windows:

```shell
cmake --preset windows --fresh
cmake --build --preset windows-debug
ctest --preset windows-debug
```

On Linux:

```shell
cmake --preset default --fresh
cmake --build --preset debug
ctest --preset debug
```

When changing toolchains or generators (including migration from the
previous Visual Studio/MSBuild preset), or if the build cache is still
inconsistent, remove only the generated native build directory and
configure again. For MSVC, the saved windows preset restores the environment.
Back up any manually stored flash images or other files in that directory
before removing it.

Windows (PowerShell):

```powershell
Remove-Item -Recurse -Force build/native
cmake --preset windows
```

Linux:

```bash
rm -rf build/native
source ./scripts/prepare-env.sh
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

The C library remains version 1.1.0 (ABI 1). Its runtime filename is always
flash.dll on Windows or flash.so on Linux; the filename does not encode the
ABI. Only explicitly exported C functions are resolved. FlashLibrary
checks flash_get_abi_version() against FLASH_ABI_VERSION before resolving
the other functions and opening the image. Both version constants remain
in libs/flash/flash.h, and CMake checks that the ABI equals the release
major version.

To replace the flash implementation, stop the application, build only
the flash target, and replace the module beside the existing executable:

    cmake --build --preset debug --target flash_lib

A compatible module can be used without recompiling flash_demo. An
incompatible ABI is rejected at startup. Executables from earlier versions
that implicitly linked flash-1.dll or libflash.so.1 must be rebuilt once
to use the new loader. The ABI check is a compatibility check, not a
security signature; only load trusted binaries.

To install the release library and its public headers to a local SDK directory:

    cmake --build --preset release
    cmake --install build/native --config Release --prefix build/sdk

See [ABI compatibility policy](docs/flash.md#dynamic-library-and-binary-compatibility)
for versioning rules and the regression-test strategy.

## Architecture

- libs/flash: C11 shared library with a fixed runtime filename and versioned ABI;
  its C tests and tests_c runner live in libs/flash/tests.
- src: interactive C++20 console, RAII FlashLibrary runtime loader,
  thread-safe FlashSession singleton, common ByteBuffer types and independent
  OpenSSL Encrypter class.
- tests/cpp: C++ and integration cases, the tests_cpp runner and fake module fixtures.
- tests/TestRunner.h: shared C/C++ support for launching each labeled CTest suite.
- docs: design notes.

Planned: record allocation/indexing and explicit commit validation.

See [flash design notes](docs/flash.md) for the API, limitations and decisions.

This is an educational simulator, not production-grade secure storage.
