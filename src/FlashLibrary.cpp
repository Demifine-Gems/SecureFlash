/**
 * @file FlashLibrary.cpp
 * @brief Platform-specific library loading and ABI validation.
 */
#include "FlashLibrary.h"

#include <filesystem>
#include <stdexcept>
#include <string>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bit>
#include <vector>
#elif defined(__linux__)
#include <dlfcn.h>
#else
#error "FlashLibrary currently supports Windows and Linux"
#endif

namespace
{
std::filesystem::path library_path()
{
#if defined(_WIN32)
    std::vector<wchar_t> filename(32768);
    const auto length =
        GetModuleFileNameW(nullptr, filename.data(), static_cast<DWORD>(filename.size()));
    if (length == 0 || length >= filename.size())
    {
        throw std::runtime_error("Cannot locate executable directory");
    }
    const std::filesystem::path executable(std::wstring(filename.data(), length));
    return executable.parent_path() / "flash.dll";
#else
    return std::filesystem::read_symlink("/proc/self/exe").parent_path() / "flash.so";
#endif
}

void *load_module()
{
    const auto path = library_path();
#if defined(_WIN32)
    // Use an absolute path and restrict the dependency search to safe locations.
    auto handle = LoadLibraryExW(path.c_str(), nullptr,
                                  LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                      LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (handle == nullptr)
    {
        const auto error = GetLastError();
        throw std::runtime_error("Cannot load flash library: " + path.string() +
                                 " (Windows error " + std::to_string(error) + ")");
    }
    return handle;
#else
    void *handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr)
    {
        const char *error = dlerror();
        throw std::runtime_error("Cannot load flash library: " + path.string() +
                                 " (" + (error ? error : "unknown error") + ")");
    }
    return handle;
#endif
}

void unload_module(void *handle) noexcept
{
    if (handle != nullptr)
    {
#if defined(_WIN32)
        FreeLibrary(static_cast<HMODULE>(handle));
#else
        dlclose(handle);
#endif
    }
}

template <typename Function>
Function load_symbol(void *handle, const char *name)
{
#if defined(_WIN32)
    const auto address = GetProcAddress(static_cast<HMODULE>(handle), name);
    if (address != nullptr)
    {
        // Windows supplies a generic function pointer. Recover the exact ABI type.
        return std::bit_cast<Function>(address);
    }
#else
    dlerror();
    void *address = dlsym(handle, name);
    if (dlerror() == nullptr && address != nullptr)
    {
        // POSIX explicitly supports conversion of dlsym results to function pointers.
        return reinterpret_cast<Function>(address);
    }
#endif
    throw std::runtime_error(std::string("Missing flash symbol: ") + name);
}
} // namespace

FlashLibrary::FlashLibrary() : m_handle(load_module())
{
    try
    {
        // This bootstrap function must retain its signature across ABI versions.
        get_abi_version =
            load_symbol<decltype(get_abi_version)>(m_handle, "flash_get_abi_version");
        const auto abi = get_abi_version();
        if (abi != FLASH_ABI_VERSION)
        {
            throw std::runtime_error("Incompatible flash library ABI: expected " +
                                     std::to_string(FLASH_ABI_VERSION) + ", got " +
                                     std::to_string(abi));
        }

        // Resolve the remaining mandatory symbols only after accepting the ABI.
        get_version = load_symbol<decltype(get_version)>(m_handle, "flash_get_version");
        open = load_symbol<decltype(open)>(m_handle, "flash_open");
        close = load_symbol<decltype(close)>(m_handle, "flash_close");
        read = load_symbol<decltype(read)>(m_handle, "flash_read");
        write = load_symbol<decltype(write)>(m_handle, "flash_write");
        erase_sector = load_symbol<decltype(erase_sector)>(m_handle, "flash_erase_sector");
        status_string =
            load_symbol<decltype(status_string)>(m_handle, "flash_status_string");
    }
    catch (...)
    {
        // A constructor that throws does not run this object's destructor.
        unload_module(m_handle);
        throw;
    }
}

FlashLibrary::~FlashLibrary()
{
    unload_module(m_handle);
}
