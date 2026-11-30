/**
 * @file flash.c
 * @brief File-backed implementation of the simplified flash simulator.
 */
#include "flash.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

/* ABI v1 originally used uint8_t pointers. Require the exact same type. */
_Static_assert(_Generic((FlashByte *)0, uint8_t *: 1, default: 0),
               "FlashByte must preserve ABI v1");

/* Private backing file for the single simulated flash device. */
#define FLASH_FILENAME "flash.bin"
static FILE *flash_file = NULL;

static int range_valid(size_t address, size_t size)
{
    /* Avoid overflow in address + size. */
    return address <= FLASH_CAPACITY && size <= FLASH_CAPACITY - address;
}

static FlashStatus seek_to(FILE *file, size_t address)
{
    /* All addresses fit in long on the supported platforms. */
    return fseek(file, (long)address, SEEK_SET) == 0 ? FLASH_OK : FLASH_IO_ERROR;
}

static FlashStatus erase_range(FILE *file, size_t address, size_t size)
{
    FlashByte erased[FLASH_SECTOR_SIZE];
    memset(erased, 0xFF, sizeof(erased));
    if (seek_to(file, address) != FLASH_OK)
    {
        return FLASH_IO_ERROR;
    }
    while (size != 0)
    {
        size_t count = size < sizeof(erased) ? size : sizeof(erased);
        if (fwrite(erased, 1, count, file) != count)
        {
            return FLASH_IO_ERROR;
        }
        size -= count;
    }
    return fflush(file) == 0 ? FLASH_OK : FLASH_IO_ERROR;
}

const char *FLASH_CALL flash_get_version(void)
{
    return FLASH_VERSION_STRING;
}

uint32_t FLASH_CALL flash_get_abi_version(void)
{
    return FLASH_ABI_VERSION;
}

FlashStatus FLASH_CALL flash_open(void)
{
    FILE *file;
    if (flash_file != NULL)
    {
        return FLASH_ALREADY_OPEN;
    }

    file = fopen(FLASH_FILENAME, "r+b");
    if (file != NULL)
    {
        long length;
        if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) < 0)
        {
            fclose(file);
            return FLASH_IO_ERROR;
        }
        if (length != (long)FLASH_CAPACITY)
        {
            fclose(file);
            return FLASH_INVALID_IMAGE;
        }
    }
    else
    {
        /* C11 exclusive creation avoids truncating an existing file. */
        if (errno != ENOENT || (file = fopen(FLASH_FILENAME, "w+bx")) == NULL)
        {
            return FLASH_IO_ERROR;
        }
        if (erase_range(file, 0, FLASH_CAPACITY) != FLASH_OK)
        {
            fclose(file);
            remove(FLASH_FILENAME);
            return FLASH_IO_ERROR;
        }
    }

    /* Publish the device only after the image has been validated. */
    flash_file = file;
    return FLASH_OK;
}

FlashStatus FLASH_CALL flash_close(void)
{
    if (flash_file == NULL)
    {
        return FLASH_NOT_OPEN;
    }

    int result = fclose(flash_file);
    flash_file = NULL;
    return result == 0 ? FLASH_OK : FLASH_IO_ERROR;
}

FlashStatus FLASH_CALL flash_read(size_t address, FlashByte *buffer, size_t size)
{
    if (flash_file == NULL)
    {
        return FLASH_NOT_OPEN;
    }
    if (buffer == NULL && size != 0)
    {
        return FLASH_INVALID_ARGUMENT;
    }
    if (!range_valid(address, size))
    {
        return FLASH_OUT_OF_BOUNDS;
    }
    if (size == 0)
    {
        return FLASH_OK;
    }
    if (seek_to(flash_file, address) != FLASH_OK)
    {
        return FLASH_IO_ERROR;
    }
    return fread(buffer, 1, size, flash_file) == size ? FLASH_OK : FLASH_IO_ERROR;
}

FlashStatus FLASH_CALL flash_write(size_t address, const FlashByte *buffer, size_t size)
{
    if (flash_file == NULL)
    {
        return FLASH_NOT_OPEN;
    }
    if (buffer == NULL && size != 0)
    {
        return FLASH_INVALID_ARGUMENT;
    }
    if (!range_valid(address, size))
    {
        return FLASH_OUT_OF_BOUNDS;
    }
    if (size == 0)
    {
        return FLASH_OK;
    }
    if (seek_to(flash_file, address) != FLASH_OK)
    {
        return FLASH_IO_ERROR;
    }

    if (fwrite(buffer, 1, size, flash_file) != size)
    {
        return FLASH_IO_ERROR;
    }
    return fflush(flash_file) == 0 ? FLASH_OK : FLASH_IO_ERROR;
}

FlashStatus FLASH_CALL flash_erase_sector(size_t sector)
{
    if (flash_file == NULL)
    {
        return FLASH_NOT_OPEN;
    }
    if (sector >= FLASH_SECTOR_COUNT)
    {
        return FLASH_OUT_OF_BOUNDS;
    }
    return erase_range(flash_file, sector * FLASH_SECTOR_SIZE, FLASH_SECTOR_SIZE);
}

const char *FLASH_CALL flash_status_string(FlashStatus status)
{
    switch (status)
    {
    case FLASH_OK:
        return "OK";
    case FLASH_INVALID_ARGUMENT:
        return "Invalid argument";
    case FLASH_OUT_OF_BOUNDS:
        return "Address out of bounds";
    case FLASH_IO_ERROR:
        return "File I/O error";
    case FLASH_INVALID_IMAGE:
        return "Invalid flash image size";
    case FLASH_NOT_OPEN:
        return "Flash device is not open";
    case FLASH_ALREADY_OPEN:
        return "Flash device is already open";
    default:
        return "Unknown flash error";
    }
}
