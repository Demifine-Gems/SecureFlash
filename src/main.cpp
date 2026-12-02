/**
 * @file main.cpp
 * @brief Interactive C++20 console for the public C flash API.
 */
#include "Encrypter.h"
#include "FlashSession.h"

#include <charconv>
#include <cstddef>
#include <exception>
#include <future>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <syncstream>
#include <system_error>
#include <utility>
#include <vector>

namespace
{
// Public demonstration key only. Never embed real encryption keys in source code.
constexpr std::string_view DEMO_KEY =
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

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

void print_error(FlashSession &session, FlashStatus status)
{
    std::osyncstream(std::cout) << "ERROR: " << session.status_string(status) << '\n';
}

void print_version(FlashSession &session)
{
    std::osyncstream(std::cout) << "Flash library: " << session.library_version() << " (ABI "
              << session.abi_version() << ")\n";
}

void print_help()
{
    std::osyncstream(std::cout) << "Commands:\n"
              << "  write <address> <text>  Encrypt and queue a record\n"
              << "  raw-write <address> <text>  Queue unencrypted bytes (diagnostic)\n"
              << "  flush                   Wait for pending write completions\n"
              << "  read <address> <size>   Verify and decrypt (original plaintext size)\n"
              << "  raw-read <address> <size>  Read stored bytes (diagnostic)\n"
              << "  erase <sector>          Erase one sector to FF\n"
              << "  version                 Show loaded library version and ABI\n"
              << "  help                    Show commands\n"
              << "  exit                    Drain writes, close the flash image and exit\n"
              << "Addresses and sizes: decimal or 0x-prefixed hexadecimal.\n"
              << "Encrypted operations use a public built-in demonstration key.\n";
}

void write_command(FlashSession &session, const Encrypter &encrypter, bool raw,
                   std::istringstream &args, std::vector<std::future<FlashStatus>> &pending)
{
    std::size_t address = 0;
    std::string text;
    if (!read_number(args, address) || !std::getline(args >> std::ws, text) || text.empty())
    {
        std::osyncstream(std::cout) << "Usage: write <address> <text>\n";
        return;
    }
    if (!valid_range(address, text.size()))
    {
        print_error(session, FLASH_OUT_OF_BOUNDS);
        return;
    }

    const auto stored_size = raw ? text.size() : Encrypter::record_size(text.size());
    if (!valid_range(address, stored_size))
    {
        print_error(session, FLASH_OUT_OF_BOUNDS);
        return;
    }

    ByteBuffer buffer(text.begin(), text.end());
    if (!raw)
    {
        try
        {
            buffer = encrypter.encrypt(buffer);
        }
        catch (const std::exception &error)
        {
            std::osyncstream(std::cout) << "ERROR: " << error.what() << '\n';
            return;
        }
    }
    // Report submission before the worker can finish. Capture metadata by value:
    // the callback may run after this function has returned.
    std::osyncstream(std::cout)
        << "SUBMITTING: " << stored_size << " bytes at " << address << '\n';
    pending.push_back(session.write_async(
        address, std::move(buffer),
        [&session, address, stored_size](FlashStatus status)
        {
            // The writer calls this outside its locks, even while main awaits input.
            if (status == FLASH_OK)
            {
                std::osyncstream(std::cout)
                    << "OK: wrote " << stored_size << " bytes at " << address << std::endl;
            }
            else
            {
                std::osyncstream(std::cout)
                    << "ERROR: " << session.status_string(status) << " (write at " << address
                    << ')' << std::endl;
            }
        }));
}

/** @brief Wait at ordering barriers; completion callbacks already report the results. */
bool flush_writes(std::vector<std::future<FlashStatus>> &pending)
{
    bool success = true;
    for (auto &result : pending)
    {
        try
        {
            if (result.get() != FLASH_OK)
            {
                success = false;
            }
        }
        catch (const std::exception &error)
        {
            std::osyncstream(std::cout) << "ERROR: write callback: " << error.what() << '\n';
            success = false;
        }
        catch (...)
        {
            std::osyncstream(std::cout) << "ERROR: write callback failed\n";
            success = false;
        }
    }
    pending.clear();
    return success;
}

void read_command(FlashSession &session, const Encrypter &encrypter, bool raw,
                  std::istringstream &args)
{
    std::size_t address = 0;
    std::size_t size = 0;
    if (!read_number(args, address) || !read_number(args, size) || !no_more_arguments(args) ||
        size == 0)
    {
        std::osyncstream(std::cout) << "Usage: read <address> <size>\n";
        return;
    }
    // Validate before allocating: a request cannot exceed the device capacity.
    if (!valid_range(address, size))
    {
        print_error(session, FLASH_OUT_OF_BOUNDS);
        return;
    }

    const auto stored_size = raw ? size : Encrypter::record_size(size);
    if (!valid_range(address, stored_size))
    {
        print_error(session, FLASH_OUT_OF_BOUNDS);
        return;
    }

    // Read the complete record in one synchronized flash operation.
    ByteBuffer bytes(stored_size);
    const auto status = session.read(address, bytes);
    if (status != FLASH_OK)
    {
        print_error(session, status);
        return;
    }

    if (!raw)
    {
        try
        {
            bytes = encrypter.decrypt(bytes);
        }
        catch (const std::exception &error)
        {
            std::osyncstream(std::cout) << "ERROR: " << error.what() << '\n';
            return;
        }
    }

    // Keep both lines together, with formatting local to this output block.
    std::osyncstream output(std::cout);
    output << "HEX:" << std::hex << std::uppercase << std::setfill('0');
    for (const auto byte : bytes)
    {
        output << ' ' << std::setw(2) << static_cast<unsigned int>(byte);
    }
    output << std::dec << std::nouppercase << std::setfill(' ') << "\nTEXT: ";
    for (const auto byte : bytes)
    {
        output << (byte >= 0x20 && byte <= 0x7E ? static_cast<char>(byte) : '.');
    }
    output << '\n';
}

void erase_command(FlashSession &session, std::istringstream &args)
{
    std::size_t sector = 0;
    if (!read_number(args, sector) || !no_more_arguments(args))
    {
        std::osyncstream(std::cout) << "Usage: erase <sector>\n";
        return;
    }
    const auto status = session.erase_sector(sector);
    if (status != FLASH_OK)
    {
        print_error(session, status);
        return;
    }
    std::osyncstream(std::cout) << "OK: erased sector " << sector << '\n';
}

/** @brief Process console commands; write operations run on the dedicated worker. */
int run_console(FlashSession &session, const Encrypter &encrypter)
{
    std::vector<std::future<FlashStatus>> pending;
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
    while (true)
    {
        // Emit and flush the prompt before blocking for input.
        std::osyncstream(std::cout) << "SecureFlash > " << std::flush;
        if (!std::getline(std::cin, line))
        {
            break;
        }
        std::istringstream args(line);
        std::string command;
        if (!(args >> command))
        {
            continue;
        }
        if (command == "write" || command == "raw-write")
        {
            write_command(session, encrypter, command == "raw-write", args, pending);
        }
        else if (command == "flush" && no_more_arguments(args))
        {
            drain();
        }
        else if (command == "read" || command == "raw-read")
        {
            drain();
            read_command(session, encrypter, command == "raw-read", args);
        }
        else if (command == "erase")
        {
            drain();
            erase_command(session, args);
        }
        else if (command == "version" && no_more_arguments(args))
        {
            print_version(session);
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
            std::osyncstream(std::cout) << "ERROR: unknown command or invalid arguments. Type help.\n";
        }
    }
    drain();
    if (!std::cin.eof())
    {
        std::osyncstream(std::cerr) << "ERROR: console input failed\n";
        return 1;
    }
    return success ? 0 : 1;
}
} // namespace

/** @brief Verify the loaded ABI, open the device and run the console. */
int main()
{
    // Avoid an unsynchronized implicit cout flush while the writer emits output.
    std::cin.tie(nullptr);
    std::cerr.tie(nullptr);
    try
    {
        // Singleton construction loads and validates the module before opening flash.
        auto &session = FlashSession::instance();
        if (session.status() != FLASH_OK)
        {
            std::osyncstream(std::cerr) << session.status_string(session.status()) << '\n';
            return 1;
        }
        print_version(session);

        const Encrypter encrypter(DEMO_KEY);
        const int result = run_console(session, encrypter);
        const auto status = session.close();
        if (status != FLASH_OK)
        {
            std::osyncstream(std::cerr) << session.status_string(status) << '\n';
            return 1;
        }
        return result;
    }
    catch (const std::exception &error)
    {
        std::osyncstream(std::cerr) << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
