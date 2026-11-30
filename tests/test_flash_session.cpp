/**
 * @file test_flash_session.cpp
 * @brief Exercise singleton initialization, concurrent access and shutdown.
 */
#include "FlashSession.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>
#include <thread>
#include <vector>

int main()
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
        producers.emplace_back([&, i]
        {
            auto &session = FlashSession::instance();
            instances[i] = &session;
            const auto value = static_cast<std::uint8_t>(i + 1);
            auto result = session.write_async(i, {value});
            std::array<std::uint8_t, 1> actual{};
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

    if (session.write_async(FLASH_CAPACITY, {1}).get() != FLASH_OUT_OF_BOUNDS)
    {
        return 1;
    }
    auto first = session.write_async(100, {0xAA});
    auto second = session.write_async(100, {0x55});
    if (first.get() != FLASH_OK || second.get() != FLASH_OK)
    {
        return 1;
    }
    std::array<std::uint8_t, 1> actual{};
    if (session.read(100, actual) != FLASH_OK || actual[0] != 0x55 ||
        session.erase_sector(0) != FLASH_OK ||
        session.read(100, actual) != FLASH_OK || actual[0] != 0xFF)
    {
        return 1;
    }

    // Close with writes still outstanding. Every accepted request must complete.
    std::vector<std::future<FlashStatus>> pending;
    for (std::size_t i = 0; i < 128; ++i)
    {
        pending.push_back(session.write_async(100, {static_cast<std::uint8_t>(i)}));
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
        session.erase_sector(0) != FLASH_NOT_OPEN ||
        session.status() != FLASH_NOT_OPEN || &FlashSession::instance() != &session)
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
