/**
 * @file test_main.cpp
 * @brief Run the C++ suite or one isolated CTest case.
 */
#include "test_cases.h"
#include "TestRunner.h"

#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return run_test_suite("^cpp$");
    }
    const std::string_view test_case(argv[1]);
    try
    {
        if (argc == 2 && test_case == "encrypter")
        {
            return test_encrypter();
        }
        if (argc == 2 && test_case == "session")
        {
            return test_flash_session();
        }
        if (argc == 2 && test_case == "loader")
        {
            return test_flash_loader();
        }
        if (argc == 3 && test_case == "session_locking")
        {
            return test_flash_session_locking(argv[2]);
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cerr << "Usage: tests_cpp [encrypter|session|loader|session_locking <module>]\n";
    return 2;
}
