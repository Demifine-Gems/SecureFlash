# Milestone 1: Flash storage simulation

## Model

- Capacity: 1 MiB.
- Sector size: 4 KiB (256 sectors).
- Erased byte: 0xFF.
- Direct byte writes and overwrites are supported without a preceding erase.
- Byte addressing, including ranges spanning sector boundaries.
- The backing file persists data between runs.

## C API

The C library owns a single private FILE pointer and the backing filename.
flash_open() creates or opens flash.bin in the working directory.
flash_read reads bytes, flash_write writes or overwrites bytes, flash_erase_sector
erases a sector, and flash_close() closes the image without erasing it.
The application does not pass a filename or device handle.
All device operations return a FlashStatus, including open and close.
Read and write use FlashByte, a typedef for unsigned char. The header
requires CHAR_BIT == 8, and the implementation checks that FlashByte
is the same type as the original uint8_t on the build target.
Opening twice returns FLASH_ALREADY_OPEN; reading, writing, erasing or
closing before opening returns FLASH_NOT_OPEN.
flash_status_string converts status values into human-readable diagnostics.

Address checks avoid arithmetic overflow by subtracting the address from
capacity. A successful write replaces exactly the requested byte range,
including ranges crossing sector boundaries. No erase is required. This
allows the future C++ storage layer to deliberately corrupt records and
demonstrate integrity verification.

## Dynamic library and binary compatibility

The flash library is a C11 shared library with its own semantic release
version. ABI v1 begins at version 1.0.0; earlier static prototypes are
not covered by the compatibility promise.

- Windows: flash-1.dll with an import library (flash-1.lib for MSVC).
- Linux: libflash.so.1.1.0 with SONAME libflash.so.1.
- Release 1.1.0 adds the FlashByte alias without changing ABI v1.
- Public functions use C linkage and an explicit Windows calling convention.
- FlashStatus is a signed 32-bit integer; its numeric codes are fixed.
- Only explicitly marked FLASH_API functions are exported.
- flash_get_version() and flash_get_abi_version() query the loaded library,
  even before flash_open(). FLASH_VERSION_STRING and FLASH_ABI_VERSION
  represent the header used at compile time.

Both version constants are defined directly in flash.h. CMake reads them
when configuring the build, checks that the ABI matches the major release
version, and reconfigures automatically when the header changes. No
version header is generated. The installed SDK needs only flash.h.

Compatible fixes increment the patch version. Additive, backward-compatible
API changes increment the minor version. A breaking ABI change increments
the major version and changes the DLL name or ELF SONAME. Never change
existing function signatures, calling conventions, status values, public
data layouts, or documented semantics within the same ABI major version.
Use new functions for extensions. Never expose FILE pointers, private
state, C++ classes, or library-owned memory that the caller must free.

Binary compatibility is scoped to the same OS, CPU architecture, ABI and
compatible runtime. size_t follows the target architecture. A Linux shared
object cannot be loaded by Windows or a 32-bit process by a 64-bit one.

The flash.abi_v1 test links a consumer compiled against frozen declarations,
while flash.version checks the loaded library version. These tests are a
baseline, not proof of compatibility between released binaries. For future
releases also run a previously built ABI v1 consumer against the candidate
library without recompiling it, and compare exported symbols.

## Integration and concurrency

The header provides extern "C" linkage for C++ callers. The C library has
no dependencies on cryptography or C++ threading. Callers must serialize
all API calls, including open and close. Simultaneous access to the same
image from different processes is not supported. The C++ FlashSession
singleton in src/FlashSession.h and src/FlashSession.cpp serializes all
stateful calls within one process and performs writes on a dedicated FIFO
worker thread. Both C++ read and write operations use ByteBuffer, an
alias for std::vector<Byte>, with Byte defined as FlashByte. The type
matches OpenSSL's unsigned char buffers directly, without pointer casts.
Reads receive a pre-sized buffer by reference; callers must not access
that buffer concurrently during the read. Writes take the buffer by value,
allowing a copy or transfer of ownership via std::move. The queue owns
all pending buffers, and futures report the actual result of each write. Callers must wait for relevant write futures
to guarantee read-after-write order. The console does this before reads
and erases.

The synchronization responsibilities are separated:

- m_queue_mutex protects the FIFO queue and logical session status.
- m_flash_mutex serializes stateful C device calls, including flash_close().
- m_close_mutex serializes the complete shutdown sequence.

The writer releases the queue mutex before acquiring the flash mutex.
Reads and erases acquire the flash mutex, briefly check status under the
queue mutex, then release the queue mutex before performing I/O. This is
the only nested resource lock order (flash, then queue). No path holds
the queue mutex while waiting for the flash mutex. The condition variable
waits using unique_lock; ordinary critical sections use lock_guard.

Shutdown marks the session closed under the queue mutex, rejecting new
operations, then notifies the worker and joins it without holding either
resource mutex. Accepted writes still complete. An already authorized
read or erase can finish; final flash_close() acquires the flash mutex.
The logical status also represents acceptance, so no additional boolean
is required. Opening occurs before singleton publication and before the
worker is started.

The queue remains unbounded in this educational implementation, but
submitting a write no longer waits for the device mutex. The
flash.session_locking regression test uses a gated fake device to confirm
that a write can be submitted while flash_write() is blocked. Direct C
access outside the wrapper is not synchronized. CTest uses isolated
working directories so tests never operate on the application's image.

## Limitations

This is a functional storage simulator, not a physical NOR emulator.
It does not enforce bit-transition rules or page-program alignment, or
simulate wear, timing, power failures, bad sectors or device-specific commands. Writes flush the C stream, but fflush is not a guarantee of
physical durability or atomicity. I/O failures may leave partially modified
data. The encrypted record format includes integrity validation, but not atomic commit recovery.

No keys, encryption or authentication exist at the C flash layer.
The C++ Encrypter encrypts and authenticates data before submitting a
complete record to FlashSession. See the [encrypted record format](crypto.md).
Do not store sensitive data in this educational demonstration.
