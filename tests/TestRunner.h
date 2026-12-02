/**
 * @file TestRunner.h
 * @brief Launch a labeled CTest suite without invoking a command shell.
 */
#ifndef SECUREFLASH_TEST_RUNNER_H
#define SECUREFLASH_TEST_RUNNER_H

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <process.h>
#else
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

/* Individual cases run in child processes to isolate singleton and module state. */
static int run_test_suite(const char *label)
{
    char command[] = SECUREFLASH_CTEST_COMMAND;
    char directory_option[] = "--test-dir";
    char directory[] = SECUREFLASH_TEST_BINARY_DIR;
    char config_option[] = "-C";
    char config[] = SECUREFLASH_TEST_CONFIG;
    char label_option[] = "-L";
    char label_pattern[16];
    char output_option[] = "--output-on-failure";
    char empty_option[] = "--no-tests=error";
    if (strlen(label) >= sizeof label_pattern)
    {
        return 1;
    }
    memcpy(label_pattern, label, strlen(label) + 1);
    char *arguments[] = {command,      directory_option, directory,     config_option, config,
                         label_option, label_pattern,    output_option, empty_option,  NULL};
#if defined(_WIN32)
    const intptr_t result = _spawnv(_P_WAIT, command, arguments);
    if (result == -1)
    {
        perror("Cannot start CTest");
    }
    return result == 0 ? 0 : 1;
#else
    const pid_t child = fork();
    if (child == -1)
    {
        perror("Cannot start CTest");
        return 1;
    }
    if (child == 0)
    {
        execv(command, arguments);
        perror("Cannot execute CTest");
        _exit(1);
    }
    int status = 0;
    while (waitpid(child, &status, 0) == -1)
    {
        if (errno != EINTR)
        {
            perror("Cannot wait for CTest");
            return 1;
        }
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 0 : 1;
#endif
}

#endif
