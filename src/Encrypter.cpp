/**
 * @file Encrypter.cpp
 * @brief OpenSSL EVP implementation of the encrypted record format.
 */
#include "Encrypter.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <algorithm>
#include <climits>
#include <memory>
#include <stdexcept>

namespace
{
using CipherContext = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;
constexpr std::array<Byte, 4> MAGIC{'S', 'F', 1, 0};
constexpr std::size_t NONCE_OFFSET = 8;

int hex_digit(char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f')
    {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'F')
    {
        return value - 'A' + 10;
    }
    return -1;
}

void require(bool success, const char *message)
{
    if (!success)
    {
        throw std::runtime_error(message);
    }
}

CipherContext make_context()
{
    CipherContext context(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    require(context != nullptr, "Cannot allocate OpenSSL cipher context");
    return context;
}

// Explicit byte serialization: no dependence on native struct layout or endianness.
std::array<Byte, NONCE_OFFSET> make_prefix(std::size_t length)
{
    std::array<Byte, NONCE_OFFSET> prefix{};
    std::copy(MAGIC.begin(), MAGIC.end(), prefix.begin());
    for (std::size_t i = 0; i < 4; ++i)
    {
        prefix[4 + i] = static_cast<Byte>(length >> (8 * i));
    }
    return prefix;
}

ByteBuffer digest(const Byte *data, std::size_t size)
{
    ByteBuffer result(Encrypter::HASH_SIZE);
    unsigned int length = 0;
    require(EVP_Digest(data, size, result.data(), &length, EVP_sha256(), nullptr) == 1 &&
                length == result.size(),
            "SHA-256 failed");
    return result;
}
} // namespace

Encrypter::Encrypter(std::string_view key_hex)
{
    if (key_hex.size() != KEY_SIZE * 2 ||
        !std::all_of(key_hex.begin(), key_hex.end(), [](char c) { return hex_digit(c) >= 0; }))
    {
        throw std::invalid_argument("Encryption key must contain 64 hexadecimal characters");
    }
    for (std::size_t i = 0; i < KEY_SIZE; ++i)
    {
        m_key[i] =
            static_cast<Byte>((hex_digit(key_hex[2 * i]) << 4) | hex_digit(key_hex[2 * i + 1]));
    }
}

Encrypter::~Encrypter()
{
    OPENSSL_cleanse(m_key.data(), m_key.size());
}

std::size_t Encrypter::record_size(std::size_t plaintext_size)
{
    // EVP update functions accept int lengths and may require extra output capacity.
    if (plaintext_size == 0 ||
        plaintext_size > static_cast<std::size_t>(INT_MAX - EVP_MAX_BLOCK_LENGTH))
    {
        throw std::invalid_argument("Invalid plaintext size");
    }
    return plaintext_size + RECORD_OVERHEAD;
}

ByteBuffer Encrypter::hash(const ByteBuffer &data)
{
    return digest(data.data(), data.size());
}

ByteBuffer Encrypter::encrypt(const ByteBuffer &plaintext) const
{
    ByteBuffer record(record_size(plaintext.size()));
    const auto prefix = make_prefix(plaintext.size());
    std::copy(prefix.begin(), prefix.end(), record.begin());
    Byte *nonce = record.data() + NONCE_OFFSET;
    require(RAND_bytes(nonce, static_cast<int>(NONCE_SIZE)) == 1, "Nonce generation failed");

    auto context = make_context();
    require(EVP_EncryptInit_ex(context.get(), EVP_aes_256_gcm(), nullptr, m_key.data(), nonce) == 1,
            "AES-GCM initialization failed");
    int length = 0;
    require(EVP_EncryptUpdate(context.get(), nullptr, &length, record.data(),
                              static_cast<int>(HEADER_SIZE)) == 1,
            "AES-GCM header authentication failed");

    ByteBuffer ciphertext(plaintext.size() + EVP_MAX_BLOCK_LENGTH);
    require(EVP_EncryptUpdate(context.get(), ciphertext.data(), &length, plaintext.data(),
                              static_cast<int>(plaintext.size())) == 1,
            "AES-GCM encryption failed");
    int final_length = 0;
    require(EVP_EncryptFinal_ex(context.get(), ciphertext.data() + length, &final_length) == 1,
            "AES-GCM encryption finalization failed");
    require(static_cast<std::size_t>(length + final_length) == plaintext.size(),
            "Unexpected AES-GCM ciphertext size");
    ciphertext.resize(plaintext.size());

    Byte *payload = record.data() + HEADER_SIZE;
    std::copy(ciphertext.begin(), ciphertext.end(), payload);
    const auto checksum = hash(ciphertext);
    std::copy(checksum.begin(), checksum.end(), payload + ciphertext.size());
    Byte *tag = payload + ciphertext.size() + HASH_SIZE;
    require(EVP_CIPHER_CTX_ctrl(context.get(), EVP_CTRL_GCM_GET_TAG, static_cast<int>(TAG_SIZE),
                                tag) == 1,
            "Cannot obtain AES-GCM tag");
    return record;
}

ByteBuffer Encrypter::decrypt(const ByteBuffer &record) const
{
    require(record.size() > RECORD_OVERHEAD, "Invalid encrypted record size");
    const auto size = record.size() - RECORD_OVERHEAD;
    record_size(size);
    const auto prefix = make_prefix(size);
    require(std::equal(prefix.begin(), prefix.end(), record.begin()),
            "Invalid encrypted record header");

    const Byte *nonce = record.data() + NONCE_OFFSET;
    const Byte *ciphertext = record.data() + HEADER_SIZE;
    const Byte *stored_hash = ciphertext + size;
    const auto checksum = digest(ciphertext, size);
    require(CRYPTO_memcmp(checksum.data(), stored_hash, HASH_SIZE) == 0, "SHA-256 mismatch");

    auto context = make_context();
    require(EVP_DecryptInit_ex(context.get(), EVP_aes_256_gcm(), nullptr, m_key.data(), nonce) == 1,
            "AES-GCM initialization failed");
    int length = 0;
    require(EVP_DecryptUpdate(context.get(), nullptr, &length, record.data(),
                              static_cast<int>(HEADER_SIZE)) == 1,
            "AES-GCM header authentication failed");
    std::array<Byte, TAG_SIZE> tag{};
    std::copy_n(stored_hash + HASH_SIZE, TAG_SIZE, tag.begin());
    require(EVP_CIPHER_CTX_ctrl(context.get(), EVP_CTRL_GCM_SET_TAG, static_cast<int>(TAG_SIZE),
                                tag.data()) == 1,
            "Cannot set AES-GCM tag");

    ByteBuffer plaintext(size + EVP_MAX_BLOCK_LENGTH);
    int final_length = 0;
    if (EVP_DecryptUpdate(context.get(), plaintext.data(), &length, ciphertext,
                          static_cast<int>(size)) != 1 ||
        EVP_DecryptFinal_ex(context.get(), plaintext.data() + length, &final_length) != 1 ||
        static_cast<std::size_t>(length + final_length) != size)
    {
        OPENSSL_cleanse(plaintext.data(), plaintext.size());
        throw std::runtime_error("AES-GCM authentication failed");
    }
    plaintext.resize(size);
    return plaintext;
}
