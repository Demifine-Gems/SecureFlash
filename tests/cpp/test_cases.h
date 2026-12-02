/**
 * @file test_cases.h
 * @brief Entry points for the C++ test runner.
 */
#ifndef SECUREFLASH_CPP_TEST_CASES_H
#define SECUREFLASH_CPP_TEST_CASES_H

int test_encrypter();
int test_flash_session();
int test_flash_session_locking(const char *module_path);
int test_flash_loader();

#endif
