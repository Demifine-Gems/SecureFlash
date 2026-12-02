/**
 * @file test_flash_session.cpp
 * @brief Exercise singleton initialization, concurrent access and shutdown.
 */
#include "FlashSession.h"
#include "test_cases.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(std::is_same_v<Byte, unsigned char>);

namespace
{
// Only tests that need read-after-write ordering explicitly wait.
FlashStatus write_and_wait(FlashSession &session, std::size_t address, ByteBuffer data)
{
    FlashStatus result = FLASH_NOT_OPEN;
    session.write_async(address, std::move(data), [&](FlashStatus status) { result = status; });
    session.flush();
    return result;
}
} // namespace

int test_flash_session()
{
    if (!std::ifstream(".secureflash-test-directory"))
    {
        std::cerr << "Run this test through CTest.\n";
        return 1;
    }
    std::error_code error;
    std::filesystem::remove("flash.bin", error);
    if (error)
    {
        return 1;
    }

    constexpr std::size_t count = 4;
    std::array<FlashSession *, count> instances{};
    std::array<bool, count> passed{};
    std::vector<std::jthread> producers;
    for (std::size_t i = 0; i < count; ++i)
    {
        producers.emplace_back(
            [&, i]
            {
                auto &session = FlashSession::instance();
                instances[i] = &session;
                const auto value = static_cast<Byte>(i + 1);
                const auto result = write_and_wait(session, i, {value});
                ByteBuffer actual(1);
                passed[i] = session.status() == FLASH_OK && result == FLASH_OK &&
                            session.read(i, actual) == FLASH_OK && actual[0] == value;
            });
    }
    producers.clear(); // Joining jthreads also synchronizes access to the results.

    auto &session = FlashSession::instance();
    for (std::size_t i = 0; i < count; ++i)
    {
        if (instances[i] != &session || !passed[i])
        {
            return 1;
        }
    }

    if (!session.flush())
    {
        return 1;
    }

    // A throwing callback marks the session failed without killing the writer.
    session.write_async(210, {0x42},
                        [](FlashStatus) { throw std::runtime_error("test callback failure"); });
    if (session.flush())
    {
        return 1;
    }
    ByteBuffer written(1);
    if (session.read(210, written) != FLASH_OK || written[0] != 0x42 ||
        write_and_wait(session, 211, {0x43}) != FLASH_OK)
    {
        return 1;
    }

    // Rejections report their status synchronously, outside the queue lock.
    const auto caller = std::this_thread::get_id();
    bool rejected_notified = false;
    session.write_async(FLASH_CAPACITY, {1},
                        [&](FlashStatus status)
                        {
                            rejected_notified = status == FLASH_OUT_OF_BOUNDS &&
                                                std::this_thread::get_id() == caller &&
                                                session.status() == FLASH_OK;
                        });
    if (!rejected_notified)
    {
        return 1;
    }
    // A copied buffer belongs to the request even if the caller changes its own copy.
    ByteBuffer original{0xAA, 0xBB, 0x00, 0xFF};
    FlashStatus copied = FLASH_NOT_OPEN;
    session.write_async(200, original, [&](FlashStatus status) { copied = status; });
    original[0] = 0;
    ByteBuffer readback(4);
    session.flush();
    if (copied != FLASH_OK || session.read(200, readback) != FLASH_OK ||
        readback != ByteBuffer{0xAA, 0xBB, 0x00, 0xFF})
    {
        return 1;
    }

    ByteBuffer empty;
    if (session.read(FLASH_CAPACITY, empty) != FLASH_OK ||
        write_and_wait(session, FLASH_CAPACITY, empty) != FLASH_OK)
    {
        return 1;
    }

    FlashStatus first = FLASH_NOT_OPEN;
    FlashStatus second = FLASH_NOT_OPEN;
    session.write_async(100, {0xAA}, [&](FlashStatus status) { first = status; });
    ByteBuffer replacement{0x55};
    session.write_async(100, std::move(replacement), [&](FlashStatus status) { second = status; });
    session.flush();
    if (first != FLASH_OK || second != FLASH_OK)
    {
        return 1;
    }
    ByteBuffer actual(1);
    if (session.read(100, actual) != FLASH_OK || actual[0] != 0x55 ||
        session.erase_sector(0) != FLASH_OK || session.read(100, actual) != FLASH_OK ||
        actual[0] != 0xFF)
    {
        return 1;
    }

    // Close with writes still outstanding. Every accepted request must complete.
    std::array<FlashStatus, 128> results{};
    results.fill(FLASH_NOT_OPEN);
    for (std::size_t i = 0; i < results.size(); ++i)
    {
        session.write_async(100, {static_cast<Byte>(i)},
                            [&, i](FlashStatus status) { results[i] = status; });
    }
    std::array<FlashStatus, 2> closed{};
    {
        std::jthread first_closer([&] { closed[0] = session.close(); });
        std::jthread second_closer([&] { closed[1] = session.close(); });
    }
    if (!((closed[0] == FLASH_OK && closed[1] == FLASH_NOT_OPEN) ||
          (closed[1] == FLASH_OK && closed[0] == FLASH_NOT_OPEN)))
    {
        return 1;
    }
    for (const auto result : results)
    {
        if (result != FLASH_OK)
        {
            return 1;
        }
    }
    if (session.read(100, actual) != FLASH_NOT_OPEN ||
        session.erase_sector(0) != FLASH_NOT_OPEN || session.status() != FLASH_NOT_OPEN ||
        &FlashSession::instance() != &session)
    {
        return 1;
    }

    // A closed session also notifies the submitting thread exactly once.
    unsigned closed_notifications = 0;
    session.write_async(0, {1},
        [&](FlashStatus status)
        {
            if (status == FLASH_NOT_OPEN && std::this_thread::get_id() == caller &&
                session.status() == FLASH_NOT_OPEN)
            {
                ++closed_notifications;
            }
        });
    if (closed_notifications != 1 || session.flush())
    {
        return 1;
    }

    // Verify that the final queued overwrite is persisted after shutdown.
    std::ifstream image("flash.bin", std::ios::binary);
    image.seekg(100);
    if (image.get() != 127)
    {
        return 1;
    }
    image.close();
    std::filesystem::remove("flash.bin", error);
    return error ? 1 : 0;
}
