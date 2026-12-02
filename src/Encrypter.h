/**
 * @file Encrypter.h
 * @brief Authenticated encryption and SHA-256 records using OpenSSL.
 */
#ifndef SECUREFLASH_ENCRYPTER_H
#define SECUREFLASH_ENCRYPTER_H

#include "ByteBuffer.h"

#include <array>
#include <cstddef>
#include <string_view>

/**
 * @brief Encrypt and decrypt self-contained binary records with AES-256-GCM.
 * @note Each operation owns its OpenSSL context. The key is immutable after construction.
 */
class Encrypter
{
  public:
    static constexpr std::size_t KEY_SIZE = 32;
    static constexpr std::size_t NONCE_SIZE = 12;
    static constexpr std::size_t TAG_SIZE = 16;
    static constexpr std::size_t HASH_SIZE = 32;
    static constexpr std::size_t HEADER_SIZE = 8 + NONCE_SIZE;
    static constexpr std::size_t RECORD_OVERHEAD = HEADER_SIZE + HASH_SIZE + TAG_SIZE;

    /** @brief Load a 256-bit key encoded as exactly 64 hexadecimal characters. */
    explicit Encrypter(std::string_view key_hex);
    ~Encrypter();

    Encrypter(const Encrypter &) = delete;
    Encrypter &operator=(const Encrypter &) = delete;
    Encrypter(Encrypter &&) = delete;
    Encrypter &operator=(Encrypter &&) = delete;

    /** @brief Return the serialized size for a non-empty plaintext. */
    static std::size_t record_size(std::size_t plaintext_size);

    /** @brief Compute a 32-byte SHA-256 digest. */
    static ByteBuffer hash(const ByteBuffer &data);

    /** @brief Return header, ciphertext, SHA-256 of ciphertext, and GCM tag. */
    ByteBuffer encrypt(const ByteBuffer &plaintext) const;

    /** @brief Verify the hash and authentication tag before returning plaintext. */
    ByteBuffer decrypt(const ByteBuffer &record) const;

  private:
    std::array<Byte, KEY_SIZE> m_key{};
};

#endif
