/**
 * @file flash_demo.cpp
 * @brief Interactive C++20 console for the public C flash API.
 */
#include "flash.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace
{
/** @brief Owns an open flash session and closes it on scope exit. */
class FlashSession
{
public:
    FlashSession() noexcept : m_status(flash_open())
    {
    }

    ~FlashSession()
    {
        if (m_status == FLASH_OK)
        {
            flash_close();
        }
    }

    FlashSession(const FlashSession &) = delete;
    FlashSession &operator=(const FlashSession &) = delete;

    /** @brief Return the status of opening the device. */
    FlashStatus status() const noexcept
    {
        return m_status;
    }

    /** @brief Close explicitly so the caller can report any I/O error. */
    FlashStatus close() noexcept
    {
        if (m_status != FLASH_OK)
        {
            return FLASH_NOT_OPEN;
        }
        m_status = FLASH_NOT_OPEN;
        return flash_close();
    }

private:
    FlashStatus m_status;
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
              << "  write <address> <text>  Write or overwrite text bytes\n"
              << "  read <address> <size>   Read bytes as hex and printable ASCII\n"
              << "  erase <sector>          Erase one sector to FF\n"
              << "  version                 Show loaded library version and ABI\n"
              << "  help                    Show commands\n"
              << "  exit                    Close the flash image and exit\n"
              << "Addresses and sizes: decimal or 0x-prefixed hexadecimal.\n";
}

void write_command(std::istringstream &args)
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

    // The string owns the buffer for the duration of this synchronous C call.
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(text.data());
    const auto status = flash_write(address, bytes, text.size());
    if (status != FLASH_OK)
    {
        print_error(status);
        return;
    }
    std::cout << "OK: wrote " << text.size() << " bytes at " << address << '\n';
}

void read_command(std::istringstream &args)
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
    const auto status = flash_read(address, bytes.data(), bytes.size());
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

void erase_command(std::istringstream &args)
{
    std::size_t sector = 0;
    if (!read_number(args, sector) || !no_more_arguments(args))
    {
        std::cout << "Usage: erase <sector>\n";
        return;
    }
    const auto status = flash_erase_sector(sector);
    if (status != FLASH_OK)
    {
        print_error(status);
        return;
    }
    std::cout << "OK: erased sector " << sector << '\n';
}

/** @brief Process console commands synchronously until exit or end of input. */
int run_console()
{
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
            write_command(args);
        }
        else if (command == "read")
        {
            read_command(args);
        }
        else if (command == "erase")
        {
            erase_command(args);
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
            return 0;
        }
        else
        {
            std::cout << "ERROR: unknown command or invalid arguments. Type help.\n";
        }
    }
    if (!std::cin.eof())
    {
        std::cerr << "ERROR: console input failed\n";
        return 1;
    }
    return 0;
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

    FlashSession session;
    if (session.status() != FLASH_OK)
    {
        std::cerr << flash_status_string(session.status()) << '\n';
        return 1;
    }

    const int result = run_console();
    const auto status = session.close();
    if (status != FLASH_OK)
    {
        std::cerr << flash_status_string(status) << '\n';
        return 1;
    }
    return result;
}
