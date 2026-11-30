/**
 * @file ByteBuffer.h
 * @brief Common binary types for the C++ application and OpenSSL.
 */
#ifndef SECUREFLASH_BYTE_BUFFER_H
#define SECUREFLASH_BYTE_BUFFER_H

#include "flash.h"

#include <vector>

using Byte = FlashByte;
using ByteBuffer = std::vector<Byte>;

#endif
