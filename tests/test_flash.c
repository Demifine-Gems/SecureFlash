#include "flash.h"
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #condition); \
        result = 1; goto cleanup; \
    } \
} while (0)

int main(int argc, char **argv)
{
    FlashDevice *device = NULL;
    FILE *file = NULL;
    int result = 0;
    char path[128];
    uint8_t data[] = {0xAA, 0x55, 0x00, 0xF0};
    uint8_t actual[sizeof data] = {0};
    if (argc != 2)
        return 1;
    int n = snprintf(path, sizeof path, "test_flash_%s.bin", argv[1]);
    if (n < 0 || n >= (int)sizeof path)
        return 1;
    remove(path);

    if (strcmp(argv[1], "invalid_image") == 0) {
        file = fopen(path, "wb");
        CHECK(file != NULL);
        CHECK(fputc(0xAA, file) != EOF);
        int closed = fclose(file);
        file = NULL;
        CHECK(closed == 0);
        CHECK(flash_open(&device, path) == FLASH_INVALID_IMAGE);
        CHECK(device == NULL);
        file = fopen(path, "rb");
        CHECK(file != NULL);
        CHECK(fgetc(file) == 0xAA);
        CHECK(fgetc(file) == EOF);
        goto cleanup;
    }
    CHECK(flash_open(&device, path) == FLASH_OK);
    if (strcmp(argv[1], "erased") == 0) {
        CHECK(flash_read(device, 0, actual, sizeof actual) == FLASH_OK);
        for (size_t i = 0; i < sizeof actual; ++i)
            CHECK(actual[i] == 0xFF);
        CHECK(flash_read(device, FLASH_CAPACITY - sizeof actual, actual,
                         sizeof actual) == FLASH_OK);
        for (size_t i = 0; i < sizeof actual; ++i)
            CHECK(actual[i] == 0xFF);
    } else if (strcmp(argv[1], "persistence") == 0) {
        size_t address = FLASH_SECTOR_SIZE - 2;
        CHECK(flash_write(device, address, data, sizeof data) == FLASH_OK);
        flash_close(device);
        device = NULL;
        CHECK(flash_open(&device, path) == FLASH_OK);
        CHECK(flash_read(device, address, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(data, actual, sizeof data) == 0);
    } else if (strcmp(argv[1], "bounds") == 0) {
        CHECK(flash_read(device, FLASH_CAPACITY - 1, actual, 2) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_write(device, FLASH_CAPACITY, data, 1) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_read(device, SIZE_MAX, actual, 1) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_write(device, 1, data, SIZE_MAX) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_erase_sector(device, FLASH_SECTOR_COUNT) == FLASH_OUT_OF_BOUNDS);
        CHECK(flash_read(device, FLASH_CAPACITY, NULL, 0) == FLASH_OK);
    } else if (strcmp(argv[1], "programming") == 0) {
        uint8_t zeros[] = {0, 0, 0, 0};
        uint8_t illegal[] = {0, 0xFF, 0, 0};
        CHECK(flash_write(device, 0, data, sizeof data) == FLASH_OK);
        CHECK(flash_write(device, 0, illegal, sizeof illegal) == FLASH_ERASE_REQUIRED);
        CHECK(flash_read(device, 0, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(data, actual, sizeof data) == 0);
        CHECK(flash_write(device, 0, zeros, sizeof zeros) == FLASH_OK);
        CHECK(flash_read(device, 0, actual, sizeof actual) == FLASH_OK);
        CHECK(memcmp(zeros, actual, sizeof zeros) == 0);
    } else if (strcmp(argv[1], "erase") == 0) {
        CHECK(flash_write(device, FLASH_SECTOR_SIZE - 1, data, sizeof data) == FLASH_OK);
        CHECK(flash_erase_sector(device, 1) == FLASH_OK);
        CHECK(flash_read(device, FLASH_SECTOR_SIZE - 1, actual, sizeof actual) == FLASH_OK);
        CHECK(actual[0] == data[0]);
        for (size_t i = 1; i < sizeof actual; ++i)
            CHECK(actual[i] == 0xFF);
    } else if (strcmp(argv[1], "invalid_arguments") == 0) {
        FlashDevice *other = NULL;
        CHECK(flash_open(NULL, path) == FLASH_INVALID_ARGUMENT);
        CHECK(flash_open(&other, NULL) == FLASH_INVALID_ARGUMENT);
        CHECK(other == NULL);
        CHECK(flash_read(NULL, 0, actual, 1) == FLASH_INVALID_ARGUMENT);
        CHECK(flash_write(device, 0, NULL, 1) == FLASH_INVALID_ARGUMENT);
        CHECK(flash_erase_sector(NULL, 0) == FLASH_INVALID_ARGUMENT);
        flash_close(NULL);
    } else {
        result = 1;
    }
cleanup:
    if (file != NULL)
        fclose(file);
    flash_close(device);
    remove(path);
    return result;
}
