/**
 * @file fake_flash_locking.cpp
 * @brief Runtime-loadable gated flash device for the locking regression test.
 */
#include "flash.h"

#include <chrono>
#include <semaphore>

namespace
{
// The fake device deliberately holds the first write until the test releases it.
std::binary_semaphore write_started{0};
std::binary_semaphore release_write{0};
// Deterministic device state, protected by FlashSession's device mutex.
FlashByte stored = 0x11;
} // namespace

// This separate test module has the same public ABI as the real device.
const char *FLASH_CALL flash_get_version(void)
{
    return FLASH_VERSION_STRING;
}

uint32_t FLASH_CALL flash_get_abi_version(void)
{
    return FLASH_ABI_VERSION;
}

FlashStatus FLASH_CALL flash_open(void)
{
    return FLASH_OK;
}

FlashStatus FLASH_CALL flash_close(void)
{
    return FLASH_OK;
}

FlashStatus FLASH_CALL flash_read(size_t address, FlashByte *buffer, size_t size)
{
    if (address == 1 && size == 1)
    {
        buffer[0] = stored;
    }
    return FLASH_OK;
}

FlashStatus FLASH_CALL flash_write(size_t address, const FlashByte *buffer, size_t size)
{
    if (address == 0)
    {
        write_started.release();
        release_write.acquire();
    }
    else if (address == 1 && size == 1)
    {
        stored = buffer[0];
    }
    return FLASH_OK;
}

FlashStatus FLASH_CALL flash_erase_sector(size_t)
{
    return FLASH_OK;
}

const char *FLASH_CALL flash_status_string(FlashStatus)
{
    return "Fake flash status";
}

extern "C" FLASH_API bool FLASH_CALL fake_wait_for_write()
{
    return write_started.try_acquire_for(std::chrono::seconds(5));
}

extern "C" FLASH_API void FLASH_CALL fake_release_write()
{
    release_write.release();
}
