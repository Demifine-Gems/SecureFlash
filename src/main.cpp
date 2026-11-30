/**
 * @file main.cpp
 * @brief Interactive C++20 console for the public C flash API.
 */
#include "FlashSession.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <future>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace
{
/** @brief Track a submitted write until its worker result is available. */
struct PendingWrite
{
    std::size_t address;
    std::size_t size;
    std::future<FlashStatus> result;
};

/** @brief Parse an unsigned decimal or 0x-prefixed hexadecimal number. */
bool parse_number(std::string_view token, std::size_t &value)
{
    int base = 10;
    if (token.starts_with("0x") || token.starts_with("0X"))
    {
        token.remove_prefix(2);
        base = 16;
    }
    if (token.empty())
    {
        return false;
    }
    const auto result = std::from_chars(token.data(), token.data() + token.size(), value, base);
    return result.ec == std::errc{} && result.ptr == token.data() + token.size();
}

bool read_number(std::istringstream &args, std::size_t &value)
{
    std::string token;
    return static_cast<bool>(args >> token) && parse_number(token, value);
}

bool no_more_arguments(std::istringstream &args)
{
    args >> std::ws;
    return args.eof();
}

bool valid_range(std::size_t address, std::size_t size)
{
    return size != 0 && address <= FLASH_CAPACITY && size <= FLASH_CAPACITY - address;
}

void print_error(FlashStatus status)
{
    std::cout << "ERROR: " << flash_status_string(status) << '\n';
}

void print_version()
{
    std::cout << "Flash library: " << flash_get_version() << " (ABI "
              << flash_get_abi_version() << ")\n";
}

void print_help()
{
    std::cout << "Commands:\n"
              << "  write <address> <text>  Queue an asynchronous write\n"
              << "  flush                   Wait for pending writes and report results\n"
              << "  read <address> <size>   Read bytes as hex and printable ASCII\n"
              << "  erase <sector>          Erase one sector to FF\n"
              << "  version                 Show loaded library version and ABI\n"
              << "  help                    Show commands\n"
              << "  exit                    Drain writes, close the flash image and exit\n"
              << "Addresses and sizes: decimal or 0x-prefixed hexadecimal.\n";
}

void write_command(FlashSession &session, std::istringstream &args,
                   std::vector<PendingWrite> &pending)
{
    std::size_t address = 0;
    std::string text;
    if (!read_number(args, address) || !std::getline(args >> std::ws, text) || text.empty())
    {
        std::cout << "Usage: write <address> <text>\n";
        return;
    }
    if (!valid_range(address, text.size()))
    {
        print_error(FLASH_OUT_OF_BOUNDS);
        return;
    }

    // Copy the text into an owned buffer before handing it to the worker.
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(text.data());
    pending.push_back({address, text.size(),
                       session.write_async(address, {bytes, bytes + text.size()})});
    std::cout << "QUEUED: " << text.size() << " bytes at " << address << '\n';
}

/** @brief Wait for submitted writes and report their actual completion status. */
bool flush_writes(std::vector<PendingWrite> &pending)
{
    bool success = true;
    for (auto &write : pending)
    {
        const auto status = write.result.get();
        if (status == FLASH_OK)
        {
            std::cout << "OK: wrote " << write.size << " bytes at " << write.address << '\n';
        }
        else
        {
            print_error(status);
            success = false;
        }
    }
    pending.clear();
    return success;
}

void read_command(FlashSession &session, std::istringstream &args)
{
    std::size_t address = 0;
    std::size_t size = 0;
    if (!read_number(args, address) || !read_number(args, size) || !no_more_arguments(args) ||
        size == 0)
    {
        std::cout << "Usage: read <address> <size>\n";
        return;
    }
    // Validate before allocating: a request cannot exceed the device capacity.
    if (!valid_range(address, size))
    {
        print_error(FLASH_OUT_OF_BOUNDS);
        return;
    }

    std::vector<std::uint8_t> bytes(size);
    const auto status = session.read(address, bytes);
    if (status != FLASH_OK)
    {
        print_error(status);
        return;
    }

    std::cout << "HEX:" << std::hex << std::uppercase << std::setfill('0');
    for (const auto byte : bytes)
    {
        std::cout << ' ' << std::setw(2) << static_cast<unsigned int>(byte);
    }
    std::cout << std::dec << std::nouppercase << std::setfill(' ') << "\nTEXT: ";
    for (const auto byte : bytes)
    {
        std::cout << (byte >= 0x20 && byte <= 0x7E ? static_cast<char>(byte) : '.');
    }
    std::cout << '\n';
}

void erase_command(FlashSession &session, std::istringstream &args)
{
    std::size_t sector = 0;
    if (!read_number(args, sector) || !no_more_arguments(args))
    {
        std::cout << "Usage: erase <sector>\n";
        return;
    }
    const auto status = session.erase_sector(sector);
    if (status != FLASH_OK)
    {
        print_error(status);
        return;
    }
    std::cout << "OK: erased sector " << sector << '\n';
}

/** @brief Process console commands; write operations run on the dedicated worker. */
int run_console(FlashSession &session)
{
    std::vector<PendingWrite> pending;
    bool success = true;
    const auto drain = [&]
    {
        if (!flush_writes(pending))
        {
            success = false;
        }
    };

    print_help();
    std::string line;
    while (std::cout << "SecureFlash > " << std::flush, std::getline(std::cin, line))
    {
        std::istringstream args(line);
        std::string command;
        if (!(args >> command))
        {
            continue;
        }
        if (command == "write")
        {
            write_command(session, args, pending);
        }
        else if (command == "flush" && no_more_arguments(args))
        {
            drain();
        }
        else if (command == "read")
        {
            drain();
            read_command(session, args);
        }
        else if (command == "erase")
        {
            drain();
            erase_command(session, args);
        }
        else if (command == "version" && no_more_arguments(args))
        {
            print_version();
        }
        else if (command == "help" && no_more_arguments(args))
        {
            print_help();
        }
        else if (command == "exit" && no_more_arguments(args))
        {
            drain();
            return success ? 0 : 1;
        }
        else
        {
            std::cout << "ERROR: unknown command or invalid arguments. Type help.\n";
        }
    }
    drain();
    if (!std::cin.eof())
    {
        std::cerr << "ERROR: console input failed\n";
        return 1;
    }
    return success ? 0 : 1;
}
} // namespace

/** @brief Verify the loaded ABI, open the device and run the console. */
int main()
{
    if (flash_get_abi_version() != FLASH_ABI_VERSION)
    {
        std::cerr << "Incompatible flash library ABI\n";
        return 1;
    }
    print_version();

    auto &session = FlashSession::instance();
    if (session.status() != FLASH_OK)
    {
        std::cerr << flash_status_string(session.status()) << '\n';
        return 1;
    }

    const int result = run_console(session);
    const auto status = session.close();
    if (status != FLASH_OK)
    {
        std::cerr << flash_status_string(status) << '\n';
        return 1;
    }
    return result;
}
