/**
 * @file test_flash.c
 * @brief Unit tests of the public C flash API.
 */
#include "flash.h"
#include "test_cases.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(FlashStatus) == 4, "FlashStatus must remain 32-bit");

#define CHECK(condition)                                                           \
    do                                                                             \
    {                                                                              \
        if (!(condition))                                                          \
        {                                                                          \
            fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #condition); \
            result = 1;                                                            \
            goto cleanup;                                                          \
        }                                                                          \
    } while (0)

int test_flash(const char *test_case)
{
    FILE *file = NULL;
    int result = 0;
    const char *path = "flash.bin";
    FlashByte data[] = {0xAA, 0x55, 0x00, 0xF0};
    FlashByte actual[sizeof data] = {0};
    /* Only manipulate the backing file in a dedicated CTest fixture directory. */
    FILE *marker = fopen(".secureflash-test-directory", "rb");
    if (marker == NULL)
    {
        fprintf(stderr, "Run this test through CTest.\n");
        return 1;
    }
    fclose(marker);
    if (remove(path) != 0 && errno != ENOENT)
    {
        return 1;
    }

    if (strcmp(test_case, "version") == 0)
    {
        CHECK(flash_get_version() != NULL);
        CHECK(strcmp(flash_get_version(), FLASH_VERSION_STRING) == 0);
        CHECK(flash_get_abi_version() == FLASH_ABI_VERSION);
        CHECK(flash_read(0, actual, sizeof actual) == FLASH_NOT_OPEN);
        goto cleanup;
    }
    if (strcmp(test_case, "invalid_image") == 0)
    {
        file = fopen(path, "wb");
        CHECK(file != NULL);
        CHECK(fputc(0xAA, file) != EOF);
        int closed = fclose(file);
        file = NULL;
        CHECK(closed == 0);
        CHECK(flash_open() == FLASH_INVALID_IMAGE);
        CHECK(flash_read(0, actual, sizeof actual) == FLASH_NOT_OPEN);
        file = fopen(path, "rb");
        CHECK(file != NULL);
        CHECK(fgetc(file) == 0xAA);
        CHECK(fgetc(file) == EOF);
        goto cleanup;
    }
    if (strcmp(test_case, "lifecycle") == 0)
    {
        CHECK(flash_read(0, actual, sizeof actual) == FLASH_NOT_OPEN);
        CHECK(flash_write(0, data, sizeof data) == FLASH_NOT_OPEN);
        CHECK(flash_erase_sector(0) == FLASH_NOT_OPEN);
        CHECK(flash_close() == FLASH_NOT_OPEN);
        CHECK(flash_open() == FLASH_OK);
        CHECK(flash_open() == FLASH_ALREADY_OPEN);
        CHECK(flash_write(0, data, sizeof data) == FLASH_OK);
        CHECK(flash_close() == FLASH_OK);
        CHECK(flash_close() == FLASH_NOT_OPEN);
        CHECK(flash_read(0, actual, sizeof actual) == FLASH_NOT_OPEN);
        CHECK(flash_open() == FLASH_OK);
        CHECK(flash_read(0, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(data, actual, sizeof data) == 0);
        goto cleanup;
    }
    CHECK(flash_open() == FLASH_OK);
    if (strcmp(test_case, "erased") == 0)
    {
        CHECK(flash_read(0, actual, sizeof actual) == FLASH_OK);
        for (size_t i = 0; i < sizeof actual; ++i)
        {
            CHECK(actual[i] == 0xFF);
        }
        CHECK(flash_read(FLASH_CAPACITY - sizeof actual, actual, sizeof actual) == FLASH_OK);
        for (size_t i = 0; i < sizeof actual; ++i)
        {
            CHECK(actual[i] == 0xFF);
        }
    }
    else if (strcmp(test_case, "persistence") == 0)
    {
        size_t address = FLASH_SECTOR_SIZE - 2;
        CHECK(flash_write(address, data, sizeof data) == FLASH_OK);
        CHECK(flash_close() == FLASH_OK);
        CHECK(flash_open() == FLASH_OK);
        CHECK(flash_read(address, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(data, actual, sizeof data) == 0);
    }
    else if (strcmp(test_case, "bounds") == 0)
    {
        CHECK(flash_read(FLASH_CAPACITY - 1, actual, 2) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_write(FLASH_CAPACITY, data, 1) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_read(SIZE_MAX, actual, 1) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_write(1, data, SIZE_MAX) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_erase_sector(FLASH_SECTOR_COUNT) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_read(FLASH_CAPACITY, NULL, 0) == FLASH_OK);
    }
    else if (strcmp(test_case, "overwrite") == 0)
    {
        const FlashByte initial[] = {0xAA, 0x00, 0x55, 0xBB};
        const FlashByte replacement[] = {0xFF, 0xCC};
        const FlashByte expected[] = {0xAA, 0xFF, 0xCC, 0xBB};

        CHECK(flash_write(100, initial, sizeof initial) == FLASH_OK);
        CHECK(flash_write(101, replacement, sizeof replacement) == FLASH_OK);
        CHECK(flash_read(100, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(expected, actual, sizeof expected) == 0);

        CHECK(flash_close() == FLASH_OK);
        CHECK(flash_open() == FLASH_OK);
        CHECK(flash_read(100, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(expected, actual, sizeof expected) == 0);
    }
    else if (strcmp(test_case, "cross_sector_overwrite") == 0)
    {
        FlashByte initial[FLASH_SECTOR_SIZE + 4];
        FlashByte replacement[FLASH_SECTOR_SIZE + 2];
        FlashByte readback[sizeof initial];
        const size_t address = FLASH_SECTOR_SIZE - 2;

        memset(initial, 0x00, sizeof initial);
        memset(replacement, 0xA5, sizeof replacement);
        CHECK(flash_write(address, initial, sizeof initial) == FLASH_OK);
        CHECK(flash_write(address + 1, replacement, sizeof replacement) == FLASH_OK);
        CHECK(flash_read(address, readback, sizeof readback) == FLASH_OK);
        CHECK(readback[0] == 0x00);
        CHECK(memcmp(readback + 1, replacement, sizeof replacement) == 0);
        CHECK(readback[sizeof readback - 1] == 0x00);
    }
    else if (strcmp(test_case, "erase") == 0)
    {
        CHECK(flash_write(FLASH_SECTOR_SIZE - 1, data, sizeof data) == FLASH_OK);
        CHECK(flash_erase_sector(1) == FLASH_OK);
        CHECK(flash_read(FLASH_SECTOR_SIZE - 1, actual, sizeof actual) == FLASH_OK);
        CHECK(actual[0] == data[0]);
        for (size_t i = 1; i < sizeof actual; ++i)
        {
            CHECK(actual[i] == 0xFF);
        }
    }
    else if (strcmp(test_case, "invalid_arguments") == 0)
    {
        CHECK(flash_read(0, NULL, 1) == FLASH_INVALID_ARGUMENT);
        CHECK(flash_write(0, NULL, 1) == FLASH_INVALID_ARGUMENT);
        CHECK(flash_read(0, NULL, 0) == FLASH_OK);
        CHECK(flash_write(0, NULL, 0) == FLASH_OK);
    }
    else
    {
        result = 1;
    }
cleanup:
    if (file != NULL)
    {
        fclose(file);
    }
    FlashStatus closed = flash_close();
    if (closed != FLASH_OK && closed != FLASH_NOT_OPEN)
    {
        result = 1;
    }
    if (remove(path) != 0 && errno != ENOENT)
    {
        result = 1;
    }
    return result;
}
