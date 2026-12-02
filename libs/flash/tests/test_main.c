/**
 * @file test_main.c
 * @brief Run the C suite or one isolated CTest case.
 */
#include "test_cases.h"
#include "TestRunner.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return run_test_suite("^c$");
    }
    if (argc != 2)
    {
        fprintf(stderr, "Usage: tests_c [case]\n");
        return 2;
    }
    if (strcmp(argv[1], "abi_v1") == 0)
    {
        return test_abi_v1();
    }
    return test_flash(argv[1]);
}
