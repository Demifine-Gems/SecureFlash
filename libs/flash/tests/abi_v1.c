/**
 * @file abi_v1.c
 * @brief Consumer of the frozen flash ABI v1 contract.
 *
 * Do not include the current flash.h or change these declarations when
 * extending ABI v1. This test must keep linking against compatible releases.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "test_cases.h"

#if defined(_WIN32)
#define ABI_V1_IMPORT __declspec(dllimport)
#define ABI_V1_CALL __cdecl
#else
#define ABI_V1_IMPORT
#define ABI_V1_CALL
#endif

typedef int32_t AbiV1Status;
ABI_V1_IMPORT const char *ABI_V1_CALL flash_get_version(void);
ABI_V1_IMPORT uint32_t ABI_V1_CALL flash_get_abi_version(void);
ABI_V1_IMPORT AbiV1Status ABI_V1_CALL flash_open(void);
ABI_V1_IMPORT AbiV1Status ABI_V1_CALL flash_close(void);
ABI_V1_IMPORT AbiV1Status ABI_V1_CALL flash_read(size_t address, uint8_t *buffer, size_t size);
ABI_V1_IMPORT AbiV1Status ABI_V1_CALL flash_write(size_t address, const uint8_t *buffer,
                                                  size_t size);
ABI_V1_IMPORT AbiV1Status ABI_V1_CALL flash_erase_sector(size_t sector);
ABI_V1_IMPORT const char *ABI_V1_CALL flash_status_string(AbiV1Status status);

int test_abi_v1(void)
{
    const char *version = flash_get_version();
    if (version == NULL || version[0] == '\0' || flash_get_abi_version() != 1u)
    {
        return 1;
    }

    uint8_t data[] = {0xAA, 0x55};
    uint8_t actual[sizeof data] = {0};
    if (flash_read(0, actual, sizeof actual) != 5 || flash_open() != 0)
    {
        return 1;
    }

    int result = 0;
    if (flash_open() != 6 || flash_read(0, NULL, 1) != 1 || flash_read(1048576u, actual, 1) != 2 ||
        flash_erase_sector(0) != 0 || flash_write(0, data, sizeof data) != 0 ||
        flash_read(0, actual, sizeof actual) != 0 || memcmp(data, actual, sizeof data) != 0 ||
        flash_status_string(0) == NULL)
    {
        result = 1;
    }
    if (flash_close() != 0)
    {
        result = 1;
    }
    return result;
}
