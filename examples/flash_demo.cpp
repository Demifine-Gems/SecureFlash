/**
 * @file flash_demo.cpp
 * @brief Minimal C++20 demonstration of the C flash API.
 */
#include "flash.h"
#include <array>
#include <iomanip>
#include <iostream>

/**
 * @brief Open the flash image, read its first bytes, and close it.
 * @return Zero on success, one on failure.
 */
int main()
{
    if (flash_get_abi_version() != FLASH_ABI_VERSION)
    {
        std::cerr << "Incompatible flash library ABI\n";
        return 1;
    }

    std::cout << "Flash library: " << flash_get_version() << " (ABI "
              << flash_get_abi_version() << ")\n";

    auto status = flash_open();
    if (status != FLASH_OK)
    {
        std::cerr << flash_status_string(status) << '\n';
        return 1;
    }

    std::array<uint8_t, 16> bytes{};
    status = flash_read(0, bytes.data(), bytes.size());
    const auto close_status = flash_close();

    if (status != FLASH_OK || close_status != FLASH_OK)
    {
        std::cerr << flash_status_string(status != FLASH_OK ? status : close_status) << '\n';
        return 1;
    }

    std::cout << "First 16 bytes of flash memory:\n";
    for (auto byte : bytes)
    {
        std::cout << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
                  << static_cast<unsigned int>(byte) << ' ';
    }
    std::cout << '\n';
    return 0;
}
