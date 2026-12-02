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
#include <string_view>
#include <system_error>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(std::is_same_v<Byte, unsigned char>);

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
                auto result = session.write_async(i, {value});
                ByteBuffer actual(1);
                passed[i] = session.status() == FLASH_OK && result.get() == FLASH_OK &&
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

    // A rejected request reports its status synchronously, outside the queue lock.
    const auto caller = std::this_thread::get_id();
    bool rejected_notified = false;
    auto rejected = session.write_async(FLASH_CAPACITY, {1},
        [&](FlashStatus status)
        {
            rejected_notified = status == FLASH_OUT_OF_BOUNDS &&
                                std::this_thread::get_id() == caller &&
                                session.status() == FLASH_OK;
        });
    if (!rejected_notified || rejected.get() != FLASH_OUT_OF_BOUNDS)
    {
        return 1;
    }

    // A throwing callback must not kill the worker or leave its future unresolved.
    auto throwing = session.write_async(210, {0x42},
        [](FlashStatus) { throw std::runtime_error("test callback failure"); });
    try
    {
        (void)throwing.get();
        return 1;
    }
    catch (const std::runtime_error &error)
    {
        if (std::string_view(error.what()) != "test callback failure")
        {
            return 1;
        }
    }
    ByteBuffer written(1);
    if (session.read(210, written) != FLASH_OK || written[0] != 0x42 ||
        session.write_async(211, {0x43}).get() != FLASH_OK)
    {
        return 1;
    }
    // A copied buffer belongs to the request even if the caller changes its own copy.
    ByteBuffer original{0xAA, 0xBB, 0x00, 0xFF};
    auto copied = session.write_async(200, original);
    original[0] = 0;
    ByteBuffer readback(4);
    if (copied.get() != FLASH_OK || session.read(200, readback) != FLASH_OK ||
        readback != ByteBuffer{0xAA, 0xBB, 0x00, 0xFF})
    {
        return 1;
    }

    ByteBuffer empty;
    if (session.read(FLASH_CAPACITY, empty) != FLASH_OK ||
        session.write_async(FLASH_CAPACITY, empty).get() != FLASH_OK)
    {
        return 1;
    }

    auto first = session.write_async(100, {0xAA});
    ByteBuffer replacement{0x55};
    auto second = session.write_async(100, std::move(replacement));
    if (first.get() != FLASH_OK || second.get() != FLASH_OK)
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
    std::vector<std::future<FlashStatus>> pending;
    for (std::size_t i = 0; i < 128; ++i)
    {
        pending.push_back(session.write_async(100, {static_cast<Byte>(i)}));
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
    for (auto &result : pending)
    {
        if (result.get() != FLASH_OK)
        {
            return 1;
        }
    }
    if (session.read(100, actual) != FLASH_NOT_OPEN ||
        session.write_async(100, {1}).get() != FLASH_NOT_OPEN ||
        session.erase_sector(0) != FLASH_NOT_OPEN || session.status() != FLASH_NOT_OPEN ||
        &FlashSession::instance() != &session)
    {
        return 1;
    }

    // A closed session also notifies the submitting thread exactly once.
    unsigned closed_notifications = 0;
    auto closed_write = session.write_async(0, {1},
        [&](FlashStatus status)
        {
            if (status == FLASH_NOT_OPEN && std::this_thread::get_id() == caller &&
                session.status() == FLASH_NOT_OPEN)
            {
                ++closed_notifications;
            }
        });
    if (closed_write.get() != FLASH_NOT_OPEN || closed_notifications != 1)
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
