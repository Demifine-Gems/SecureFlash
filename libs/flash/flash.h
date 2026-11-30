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

/* Single device per process. The caller must serialize all API calls. */
typedef enum {
    FLASH_OK = 0,
    FLASH_INVALID_ARGUMENT,
    FLASH_OUT_OF_BOUNDS,
    FLASH_IO_ERROR,
    FLASH_INVALID_IMAGE,
    FLASH_ERASE_REQUIRED,
    FLASH_NOT_OPEN,
    FLASH_ALREADY_OPEN
} FlashStatus;

/* Open or create the library-owned flash image. A second open is an error. */
FlashStatus flash_open(void);
/* Close the image without erasing its contents. */
FlashStatus flash_close(void);

/* Empty ranges are allowed. A write cannot change bits from 0 to 1. */
FlashStatus flash_read(size_t address,
                       uint8_t *buffer, size_t size);
FlashStatus flash_write(size_t address,
                        const uint8_t *buffer, size_t size);
FlashStatus flash_erase_sector(size_t sector);
const char *flash_status_string(FlashStatus status);

#ifdef __cplusplus
}
#endif
#endif
