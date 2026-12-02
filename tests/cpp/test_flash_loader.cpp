/**
 * @file test_flash_loader.cpp
 * @brief Probe the real FlashSession constructor without linking the flash library.
 */
#include "FlashSession.h"
#include "test_cases.h"

#include <exception>
#include <iostream>

int test_flash_loader()
{
    try
    {
        auto &session = FlashSession::instance();
        return session.status() == FLASH_OK && session.close() == FLASH_OK ? 0 : 2;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
