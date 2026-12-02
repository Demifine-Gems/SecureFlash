/**
 * @file test_flash_session_locking.cpp
 * @brief Verify that a blocked flash write does not block queue submission.
 */
#include "FlashSession.h"
#include "test_cases.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <filesystem>
#include <semaphore>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bit>
#else
#include <dlfcn.h>
#endif

int test_flash_session_locking(const char *module_path)
{
    auto &session = FlashSession::instance();
    using WaitForWrite = bool(FLASH_CALL *)();
    using ReleaseWrite = void(FLASH_CALL *)();
    WaitForWrite wait_for_write = nullptr;
    ReleaseWrite release_write = nullptr;

    // Resolve controls from the same fake module already owned by FlashSession.
    // Avoid a link-time dependency, so this executable can also test bad modules.
#if defined(_WIN32)
    const std::filesystem::path path(module_path);
    auto handle = LoadLibraryExW(
        path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (handle != nullptr)
    {
        wait_for_write = std::bit_cast<WaitForWrite>(GetProcAddress(handle, "fake_wait_for_write"));
        release_write = std::bit_cast<ReleaseWrite>(GetProcAddress(handle, "fake_release_write"));
        FreeLibrary(handle);
    }
#else
    void *handle = dlopen(module_path, RTLD_NOW | RTLD_LOCAL);
    if (handle != nullptr)
    {
        wait_for_write = reinterpret_cast<WaitForWrite>(dlsym(handle, "fake_wait_for_write"));
        release_write = reinterpret_cast<ReleaseWrite>(dlsym(handle, "fake_release_write"));
        dlclose(handle);
    }
#endif
    if (wait_for_write == nullptr || release_write == nullptr)
    {
        std::cerr << "Cannot resolve fake flash controls\n";
        return 1;
    }
    const auto caller = std::this_thread::get_id();
    std::atomic<bool> callback_entered{false};
    std::binary_semaphore callback_started{0};
    std::binary_semaphore release_callback{0};
    std::binary_semaphore submitted{0};
    bool callback_ok = false;
    FlashStatus second_status = FLASH_NOT_OPEN;

    session.write_async(0, {1},
                        [&](FlashStatus status)
                        {
                            callback_entered.store(true);
                            callback_ok = status == FLASH_OK &&
                                          std::this_thread::get_id() != caller &&
                                          session.status() == FLASH_OK &&
                                          session.status_string(status) == "Fake flash status";
                            callback_started.release();
                            // Leave the second write queued, outside the device lock.
                            release_callback.acquire();
                        });

    if (!wait_for_write())
    {
        release_write();
        release_callback.release();
        session.close();
        std::cerr << "Writer did not start\n";
        return 1;
    }
    const bool pending_while_blocked = !callback_entered.load();

    std::jthread submission([&]
    {
        session.write_async(1, {0x22},
                            [&](FlashStatus status) { second_status = status; });
        submitted.release();
    });
    const bool independent = submitted.try_acquire_for(std::chrono::seconds(5));

    // Always release the device, including if submission blocks.
    release_write();
    submission.join();

    if (!callback_started.try_acquire_for(std::chrono::seconds(5)))
    {
        release_callback.release();
        session.close();
        std::cerr << "Writer did not notify completion\n";
        return 1;
    }

    // The writer is paused in the first callback. The second write is still
    // queued; a read must finish and see the previous value.
    ByteBuffer actual(1);
    const bool read_before_queued_write =
        session.read(1, actual) == FLASH_OK && actual[0] == 0x11;

    release_callback.release();
    const bool flushed = session.flush();
    const bool read_after_flush = session.read(1, actual) == FLASH_OK && actual[0] == 0x22;
    const auto close_status = session.close();

    if (!independent || !pending_while_blocked || !callback_ok || !read_before_queued_write ||
        !flushed || !read_after_flush || second_status != FLASH_OK || close_status != FLASH_OK)
    {
        std::cerr << "Queue independence, callback or read ordering contract failed\n";
        return 1;
    }
    return 0;
}
