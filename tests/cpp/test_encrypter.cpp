/**
 * @file test_encrypter.cpp
 * @brief Verify encryption, hashing and rejection of modified records.
 */
#include "Encrypter.h"
#include "test_cases.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{
constexpr std::string_view TEST_KEY =
    "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";
constexpr std::string_view OTHER_KEY =
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff";

bool rejects(const Encrypter &encrypter, const ByteBuffer &record)
{
    try
    {
        (void)encrypter.decrypt(record);
        return false;
    }
    catch (const std::runtime_error &)
    {
        return true;
    }
}
} // namespace

int test_encrypter()
{
    const Encrypter encrypter(TEST_KEY);
    const Encrypter wrong_key(OTHER_KEY);
    const ByteBuffer plaintext{0, 0xFF, 'H', 'e', 'l', 'l', 'o'};
    const ByteBuffer expected_hash{0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40,
                                   0xde, 0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17,
                                   0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad};
    const auto record = encrypter.encrypt(plaintext);
    const auto second = encrypter.encrypt(plaintext);
    if (Encrypter::hash({'a', 'b', 'c'}) != expected_hash ||
        record.size() != Encrypter::record_size(plaintext.size()) ||
        encrypter.decrypt(record) != plaintext || encrypter.decrypt(second) != plaintext ||
        record == second || !rejects(wrong_key, record))
    {
        return 1;
    }

    // Header, nonce, ciphertext, hash and authentication tag must all be checked.
    const auto payload = Encrypter::HEADER_SIZE;
    for (const auto offset : {std::size_t{0}, std::size_t{4}, std::size_t{8}, payload,
                              payload + plaintext.size(), record.size() - 1})
    {
        auto corrupted = record;
        corrupted[offset] ^= 1;
        if (!rejects(encrypter, corrupted))
        {
            return 1;
        }
    }

    // Recomputing the unkeyed hash cannot forge a valid authentication tag.
    auto forged = record;
    forged[payload] ^= 1;
    const Byte *start = forged.data() + payload;
    const auto hash = Encrypter::hash(ByteBuffer(start, start + plaintext.size()));
    std::copy(hash.begin(), hash.end(), forged.data() + payload + plaintext.size());
    if (!rejects(encrypter, forged))
    {
        return 1;
    }
    auto truncated = record;
    truncated.pop_back();
    if (!rejects(encrypter, truncated) || !rejects(encrypter, {}))
    {
        return 1;
    }
    try
    {
        const Encrypter invalid_key("1234");
        return 1;
    }
    catch (const std::invalid_argument &)
    {
    }
    std::cout << "Encryption, SHA-256 and tamper checks passed\n";
    return 0;
}
