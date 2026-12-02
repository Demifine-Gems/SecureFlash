/**
 * @file FlashLibrary.h
 * @brief RAII owner of the runtime-loaded C flash library.
 */
#ifndef SECUREFLASH_FLASH_LIBRARY_H
#define SECUREFLASH_FLASH_LIBRARY_H

#include "flash.h"

/**
 * @brief Load the flash library beside the executable and validate its ABI.
 * @note Function pointer types come from the public C header, including the
 *       Windows calling convention. No flash import library is needed.
 * @warning The module must remain loaded while any function pointer is used.
 */
class FlashLibrary
{
  public:
    /** @throws std::runtime_error If loading, ABI validation or symbol lookup fails. */
    FlashLibrary();
    ~FlashLibrary();

    FlashLibrary(const FlashLibrary &) = delete;
    FlashLibrary &operator=(const FlashLibrary &) = delete;
    FlashLibrary(FlashLibrary &&) = delete;
    FlashLibrary &operator=(FlashLibrary &&) = delete;

    decltype(&flash_get_abi_version) get_abi_version = nullptr;
    decltype(&flash_get_version) get_version = nullptr;
    decltype(&flash_open) open = nullptr;
    decltype(&flash_close) close = nullptr;
    decltype(&flash_read) read = nullptr;
    decltype(&flash_write) write = nullptr;
    decltype(&flash_erase_sector) erase_sector = nullptr;
    decltype(&flash_status_string) status_string = nullptr;

  private:
    void *m_handle = nullptr;
};

#endif
