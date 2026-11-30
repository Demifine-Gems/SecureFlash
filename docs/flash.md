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

The opaque FlashDevice handle owns a FILE pointer. flash_open creates or
opens an image, flash_read reads bytes, flash_write programs bytes,
flash_erase_sector erases a sector, and flash_close releases resources.
All operations except close return a FlashStatus. flash_status_string
converts status values into human-readable diagnostics.

Address checks avoid arithmetic overflow by subtracting the address from
capacity. Before programming, every byte is checked for illegal bit
transitions. No bytes are modified if this validation fails.

## Integration and concurrency

The header provides extern "C" linkage for C++ callers. The C library has
no dependencies on cryptography or C++ threading. Callers must serialize
access to a handle and avoid concurrent access to the same image from
different devices or processes. The future storage layer will enforce this.

## Limitations

This is a simplified NOR model: it does not emulate page-program
alignment, wear, timing, power failures, bad sectors or device-specific
commands. Writes flush the C stream, but fflush is not a guarantee of
physical durability or atomicity. I/O failures may leave partially modified
data. The future record format will include integrity and commit validation.

No keys, encryption or authentication exist at this layer. Do not store
sensitive plaintext in the current demonstration.
