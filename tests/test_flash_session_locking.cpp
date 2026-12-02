/**
 * @file test_flash_session_locking.cpp
 * @brief Verify that a blocked flash write does not block queue submission.
 */
#include "FlashSession.h"

#include <chrono>
#include <iostream>

// The fake module is linked only for its two test-control functions.
extern "C" FLASH_API bool FLASH_CALL fake_wait_for_write();
extern "C" FLASH_API void FLASH_CALL fake_release_write();

int main()
{
    auto &session = FlashSession::instance();
    auto first = session.write_async(0, {1});
    if (!fake_wait_for_write())
    {
        fake_release_write();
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
    fake_release_write();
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
