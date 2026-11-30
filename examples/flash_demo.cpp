#include "flash.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <memory>

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "flash.bin";
    FlashDevice *raw = nullptr;
    auto status = flash_open(&raw, path);
    if (status != FLASH_OK) {
        std::cerr << flash_status_string(status) << '\n';
        return 1;
    }
    // RAII: automatically release the C handle.
    std::unique_ptr<FlashDevice, decltype(&flash_close)> flash(raw, &flash_close);
    std::array<uint8_t, 16> bytes{};
    status = flash_read(flash.get(), 0, bytes.data(), bytes.size());
    if (status != FLASH_OK) {
        std::cerr << flash_status_string(status) << '\n';
        return 1;
    }
    std::cout << "First 16 bytes of " << path << ":\n";
    for (auto byte : bytes)
        std::cout << std::hex << std::uppercase << std::setw(2)
                  << std::setfill('0') << static_cast<unsigned int>(byte) << ' ';
    std::cout << '\n';
    return 0;
}
