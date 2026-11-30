# Milestone 1: NOR flash simulation

## Model

- Capacity: 1 MiB.
- Sector size: 4 KiB (256 sectors).
- Erased byte: 0xFF.
- Programming changes 1 bits to 0 bits. A 0-to-1 transition requires erasing
  the sector first.
- Byte addressing, including ranges spanning sector boundaries.
- The backing file persists data between runs.

## C API

The C library owns a single private FILE pointer and the backing filename.
flash_open() creates or opens flash.bin in the working directory.
flash_read reads bytes, flash_write programs bytes, flash_erase_sector
erases a sector, and flash_close() closes the image without erasing it.
The application does not pass a filename or device handle.
All device operations return a FlashStatus, including open and close.
Opening twice returns FLASH_ALREADY_OPEN; reading, writing, erasing or
closing before opening returns FLASH_NOT_OPEN.
flash_status_string converts status values into human-readable diagnostics.

Address checks avoid arithmetic overflow by subtracting the address from
capacity. Before programming, every byte is checked for illegal bit
transitions. No bytes are modified if this validation fails.

## Integration and concurrency

The header provides extern "C" linkage for C++ callers. The C library has
no dependencies on cryptography or C++ threading. Callers must serialize
all API calls, including open and close. Simultaneous access to the same
image from different processes is not supported. The future storage layer
will serialize access within the process. CTest uses isolated working
directories so tests never operate on the application's image.

## Limitations

This is a simplified NOR model: it does not emulate page-program
alignment, wear, timing, power failures, bad sectors or device-specific
commands. Writes flush the C stream, but fflush is not a guarantee of
physical durability or atomicity. I/O failures may leave partially modified
data. The future record format will include integrity and commit validation.

No keys, encryption or authentication exist at this layer. Do not store
sensitive plaintext in the current demonstration.
