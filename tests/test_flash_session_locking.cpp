/**
 * @file test_flash_session_locking.cpp
 * @brief Verify that a blocked flash write does not block queue submission.
 */
#include "FlashSession.h"

#include <chrono>
#include <iostream>

namespace
{
// The fake device deliberately holds the first write until the test releases it.
std::promise<void> write_started;
std::promise<void> release_write;
std::shared_future<void> write_released = release_write.get_future().share();
} // namespace

// These C API definitions replace the real device only in this test executable.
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

int main()
{
    auto &session = FlashSession::instance();
    auto started = write_started.get_future();
    auto first = session.write_async(0, {1});
    if (started.wait_for(std::chrono::seconds(5)) != std::future_status::ready)
    {
        release_write.set_value();
        std::cerr << "Writer did not start\n";
        return 1;
    }

    auto submission = std::async(std::launch::async, [&session]
    {
        return session.write_async(1, {2});
    });
    const bool independent =
        submission.wait_for(std::chrono::seconds(5)) == std::future_status::ready;

    // Always release the writer, including when a regression blocks submission.
    release_write.set_value();
    auto second = submission.get();
    const auto first_status = first.get();
    const auto second_status = second.get();
    const auto close_status = session.close();
    if (!independent)
    {
        std::cerr << "Queue submission blocked on flash I/O\n";
        return 1;
    }
    return first_status == FLASH_OK && second_status == FLASH_OK && close_status == FLASH_OK
               ? 0
               : 1;
}
