/**
 * @file test_flash_session_locking.cpp
 * @brief Verify that a blocked flash write does not block queue submission.
 */
#include "FlashSession.h"
#include "test_cases.h"

#include <chrono>
#include <iostream>
#include <filesystem>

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
    std::promise<bool> notified;
    auto notification = notified.get_future();
    auto first = session.write_async(0, {1},
        [&](FlashStatus status)
        {
            // These queries take the two resource locks: the callback must not
            // be invoked while either lock is already held by the writer.
            notified.set_value(status == FLASH_OK && std::this_thread::get_id() != caller &&
                               session.status() == FLASH_OK &&
                               session.status_string(status) == "Fake flash status");
        });
    if (!wait_for_write())
    {
        release_write();
        session.close();
        std::cerr << "Writer did not start\n";
        return 1;
    }
    const bool pending_while_blocked =
        notification.wait_for(std::chrono::seconds(0)) == std::future_status::timeout &&
        first.wait_for(std::chrono::seconds(0)) == std::future_status::timeout;

    auto submission =
        std::async(std::launch::async, [&session] { return session.write_async(1, {2}); });
    const bool independent =
        submission.wait_for(std::chrono::seconds(5)) == std::future_status::ready;

    // Always release the writer, including when a regression blocks submission.
    release_write();
    auto second = submission.get();
    // Observe the callback before ever calling get() on the write future.
    const bool callback_ok =
        notification.wait_for(std::chrono::seconds(5)) == std::future_status::ready &&
        notification.get();
    const auto first_status = first.get();
    const auto second_status = second.get();
    const auto close_status = session.close();
    if (!independent || !pending_while_blocked || !callback_ok)
    {
        std::cerr << "Queue independence or asynchronous callback contract failed\n";
        return 1;
    }
    return first_status == FLASH_OK && second_status == FLASH_OK && close_status == FLASH_OK ? 0
                                                                                             : 1;
}
