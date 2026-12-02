/**
 * @file fake_flash_locking.cpp
 * @brief Runtime-loadable gated flash device for the locking regression test.
 */
#include "flash.h"

#include <chrono>
#include <future>

namespace
{
// The fake device deliberately holds the first write until the test releases it.
std::promise<void> write_started;
std::promise<void> release_write;
std::shared_future<void> write_released = release_write.get_future().share();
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

FlashStatus FLASH_CALL flash_read(size_t, FlashByte *, size_t)
{
    return FLASH_OK;
}

FlashStatus FLASH_CALL flash_write(size_t address, const FlashByte *, size_t)
{
    if (address == 0)
    {
        write_started.set_value();
        write_released.wait();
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
    return write_started.get_future().wait_for(std::chrono::seconds(5)) ==
           std::future_status::ready;
}

extern "C" FLASH_API void FLASH_CALL fake_release_write()
{
    release_write.set_value();
}
