#ifndef SECUREFLASH_FLASH_H
#define SECUREFLASH_FLASH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FLASH_CAPACITY (1024u * 1024u)
#define FLASH_SECTOR_SIZE 4096u
#define FLASH_SECTOR_COUNT (FLASH_CAPACITY / FLASH_SECTOR_SIZE)

/* Opaque handle. The caller must serialize access to the image. */
typedef struct FlashDevice FlashDevice;

typedef enum {
    FLASH_OK = 0,
    FLASH_INVALID_ARGUMENT,
    FLASH_OUT_OF_BOUNDS,
    FLASH_IO_ERROR,
    FLASH_NO_MEMORY,
    FLASH_INVALID_IMAGE,
    FLASH_ERASE_REQUIRED
} FlashStatus;

/* Open an existing image or create an erased one. On failure, *device is NULL. */
FlashStatus flash_open(FlashDevice **device, const char *path);
void flash_close(FlashDevice *device);

/* Empty ranges are allowed. A write cannot change bits from 0 to 1. */
FlashStatus flash_read(FlashDevice *device, size_t address,
                       uint8_t *buffer, size_t size);
FlashStatus flash_write(FlashDevice *device, size_t address,
                        const uint8_t *buffer, size_t size);
FlashStatus flash_erase_sector(FlashDevice *device, size_t sector);
const char *flash_status_string(FlashStatus status);

#ifdef __cplusplus
}
#endif
#endif
