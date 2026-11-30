/**
 * @file flash.h
 * @brief Public C API for a simplified flash storage device.
 * @warning The library manages one device per process and is not thread-safe.
 *          The caller must serialize all device operations.
 */
#ifndef SECUREFLASH_FLASH_H
#define SECUREFLASH_FLASH_H

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#if CHAR_BIT != 8
#error "SecureFlash requires eight-bit bytes"
#endif

/** @brief Semantic release version of the flash library. */
#define FLASH_VERSION_STRING "1.1.0"
/** @brief Major version of the public binary interface. */
#define FLASH_ABI_VERSION 1u

/* Export only the public C API and fix the Windows calling convention. */
#if defined(_WIN32)
#if defined(FLASH_BUILDING_LIBRARY)
#define FLASH_API __declspec(dllexport)
#else
#define FLASH_API __declspec(dllimport)
#endif
#define FLASH_CALL __cdecl
#elif defined(__GNUC__) || defined(__clang__)
#define FLASH_API __attribute__((visibility("default")))
#define FLASH_CALL
#else
#define FLASH_API
#define FLASH_CALL
#endif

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

/** @brief Eight-bit binary data, directly compatible with OpenSSL buffers. */
typedef unsigned char FlashByte;

/** @brief Fixed-width signed status type used by the public ABI. */
typedef int32_t FlashStatus;

/** @brief Stable numeric status codes. Never renumber or reuse these values. */
enum
{
    FLASH_OK = 0,               /**< Operation completed successfully. */
    FLASH_INVALID_ARGUMENT = 1, /**< Invalid buffer or argument. */
    FLASH_OUT_OF_BOUNDS = 2,    /**< Requested range is outside the device. */
    FLASH_IO_ERROR = 3,         /**< Backing file I/O failed. */
    FLASH_INVALID_IMAGE = 4,    /**< Existing image has an unexpected size. */
    FLASH_NOT_OPEN = 5,         /**< The device is not open. */
    FLASH_ALREADY_OPEN = 6      /**< The device is already open. */
};

/**
 * @brief Query the release version of the loaded library.
 * @return Immutable, null-terminated version string owned by the library.
 * @note Valid until the library is unloaded. No open device is required.
 */
FLASH_API const char *FLASH_CALL flash_get_version(void);

/**
 * @brief Query the binary interface version of the loaded library.
 * @return ABI major version.
 * @note No open device is required.
 */
FLASH_API uint32_t FLASH_CALL flash_get_abi_version(void);

/**
 * @brief Open or create the library-owned flash image.
 * @return Status of the operation.
 * @retval FLASH_OK The image is ready for use.
 * @retval FLASH_ALREADY_OPEN The device is already open.
 * @retval FLASH_INVALID_IMAGE An existing image has the wrong size.
 * @retval FLASH_IO_ERROR The image could not be opened or initialized.
 * @note A new image is initialized to 0xFF; an existing image is preserved.
 */
FLASH_API FlashStatus FLASH_CALL flash_open(void);

/**
 * @brief Close the device without erasing its contents.
 * @return Status of the operation.
 * @retval FLASH_OK The device was closed.
 * @retval FLASH_NOT_OPEN The device was not open.
 * @retval FLASH_IO_ERROR Closing the backing file failed.
 * @note The device is closed even when fclose reports an error.
 */
FLASH_API FlashStatus FLASH_CALL flash_close(void);

/**
 * @brief Read bytes from the flash image.
 * @param[in] address Starting byte offset.
 * @param[out] buffer Destination buffer with room for at least size bytes.
 * @param[in] size Number of bytes to read.
 * @return Status of the operation.
 * @note A null buffer is allowed only for a zero-length operation.
 * @warning On an I/O error, the buffer may be partially modified.
 */
FLASH_API FlashStatus FLASH_CALL flash_read(size_t address, FlashByte *buffer, size_t size);

/**
 * @brief Write or overwrite bytes in the flash image.
 * @param[in] address Starting byte offset.
 * @param[in] buffer Source buffer containing at least size bytes.
 * @param[in] size Number of bytes to write.
 * @return Status of the operation.
 * @note Existing bytes in the requested range are replaced; no erase is required.
 *       Bytes outside that range are preserved on success.
 * @note A null buffer is allowed only for a zero-length operation.
 * @warning An I/O error can leave the image partially modified.
 */
FLASH_API FlashStatus FLASH_CALL flash_write(size_t address, const FlashByte *buffer, size_t size);

/**
 * @brief Restore one sector to its erased value (0xFF).
 * @param[in] sector Zero-based sector index.
 * @return Status of the operation.
 * @warning An I/O error can leave the sector partially erased.
 */
FLASH_API FlashStatus FLASH_CALL flash_erase_sector(size_t sector);

/**
 * @brief Convert a flash status code to a human-readable message.
 * @param[in] status Status code to describe.
 * @return Pointer to a static string; the caller must not modify or free it.
 */
FLASH_API const char *FLASH_CALL flash_status_string(FlashStatus status);

#ifdef __cplusplus
}
#endif
#endif
