/**
 * @file flash.h
 * @brief Public C API for a simulated NOR flash device.
 * @warning The library manages one device per process and is not thread-safe.
 *          The caller must serialize all device operations.
 */
#ifndef SECUREFLASH_FLASH_H
#define SECUREFLASH_FLASH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

/** @brief Total flash capacity in bytes (1 MiB). */
#define FLASH_CAPACITY (1024u * 1024u)
/** @brief Erase sector size in bytes (4 KiB). */
#define FLASH_SECTOR_SIZE 4096u
/** @brief Number of erase sectors. */
#define FLASH_SECTOR_COUNT (FLASH_CAPACITY / FLASH_SECTOR_SIZE)

/** @brief Result codes returned by flash operations. */
typedef enum
{
    FLASH_OK = 0,           /**< Operation completed successfully. */
    FLASH_INVALID_ARGUMENT, /**< Invalid buffer or argument. */
    FLASH_OUT_OF_BOUNDS,    /**< Requested range is outside the device. */
    FLASH_IO_ERROR,         /**< Backing file I/O failed. */
    FLASH_INVALID_IMAGE,    /**< Existing image has an unexpected size. */
    FLASH_ERASE_REQUIRED,   /**< Programming would change a bit from 0 to 1. */
    FLASH_NOT_OPEN,         /**< The device is not open. */
    FLASH_ALREADY_OPEN      /**< The device is already open. */
} FlashStatus;

/**
 * @brief Open or create the library-owned flash image.
 * @return Status of the operation.
 * @retval FLASH_OK The image is ready for use.
 * @retval FLASH_ALREADY_OPEN The device is already open.
 * @retval FLASH_INVALID_IMAGE An existing image has the wrong size.
 * @retval FLASH_IO_ERROR The image could not be opened or initialized.
 * @note A new image is initialized to 0xFF; an existing image is preserved.
 */
FlashStatus flash_open(void);

/**
 * @brief Close the device without erasing its contents.
 * @return Status of the operation.
 * @retval FLASH_OK The device was closed.
 * @retval FLASH_NOT_OPEN The device was not open.
 * @retval FLASH_IO_ERROR Closing the backing file failed.
 * @note The device is closed even when fclose reports an error.
 */
FlashStatus flash_close(void);

/**
 * @brief Read bytes from the flash image.
 * @param[in] address Starting byte offset.
 * @param[out] buffer Destination buffer with room for at least size bytes.
 * @param[in] size Number of bytes to read.
 * @return Status of the operation.
 * @note A null buffer is allowed only for a zero-length operation.
 * @warning On an I/O error, the buffer may be partially modified.
 */
FlashStatus flash_read(size_t address, uint8_t *buffer, size_t size);

/**
 * @brief Program bytes using NOR flash bit-transition rules.
 * @param[in] address Starting byte offset.
 * @param[in] buffer Source buffer containing at least size bytes.
 * @param[in] size Number of bytes to program.
 * @return Status of the operation.
 * @retval FLASH_ERASE_REQUIRED A 0-to-1 transition was requested; no bytes were written.
 * @note A null buffer is allowed only for a zero-length operation.
 * @warning An I/O error can leave the image partially modified.
 */
FlashStatus flash_write(size_t address, const uint8_t *buffer, size_t size);

/**
 * @brief Restore one sector to its erased value (0xFF).
 * @param[in] sector Zero-based sector index.
 * @return Status of the operation.
 * @warning An I/O error can leave the sector partially erased.
 */
FlashStatus flash_erase_sector(size_t sector);

/**
 * @brief Convert a flash status code to a human-readable message.
 * @param[in] status Status code to describe.
 * @return Pointer to a static string; the caller must not modify or free it.
 */
const char *flash_status_string(FlashStatus status);

#ifdef __cplusplus
}
#endif
#endif
