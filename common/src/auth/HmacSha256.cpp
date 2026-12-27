#include "auth/HmacSha256.h"
#include <string.h>

void hmacSha256(const uint8_t* key, size_t keyLength,
                const uint8_t* message, size_t messageLength,
                uint8_t mac[Sha256::HASH_SIZE]) {
    Sha256 sha;

    // keys longer than a block are hashed first; shorter ones are padded with zeros
    uint8_t blockKey[Sha256::BLOCK_SIZE] = {};
    if (keyLength > Sha256::BLOCK_SIZE) {
        sha.update(key, keyLength);
        sha.finish(blockKey);
    } else {
        memcpy(blockKey, key, keyLength);
    }

    uint8_t innerPad[Sha256::BLOCK_SIZE];
    uint8_t outerPad[Sha256::BLOCK_SIZE];
    for (size_t i = 0; i < Sha256::BLOCK_SIZE; i++) {
        innerPad[i] = blockKey[i] ^ 0x36;
        outerPad[i] = blockKey[i] ^ 0x5c;
    }

    // inner = SHA256(innerPad + message)
    uint8_t inner[Sha256::HASH_SIZE];
    sha.update(innerPad, Sha256::BLOCK_SIZE);
    sha.update(message, messageLength);
    sha.finish(inner);

    // mac = SHA256(outerPad + inner)
    sha.update(outerPad, Sha256::BLOCK_SIZE);
    sha.update(inner, Sha256::HASH_SIZE);
    sha.finish(mac);
}

void toHex(const uint8_t* bytes, size_t length, char* out) {
    static const char DIGITS[] = "0123456789abcdef";
    for (size_t i = 0; i < length; i++) {
        out[i * 2] = DIGITS[bytes[i] >> 4];
        out[i * 2 + 1] = DIGITS[bytes[i] & 0x0f];
    }
    out[length * 2] = '\0';
}

bool constantTimeEquals(const char* a, const char* b, size_t length) {
    uint8_t difference = 0;
    for (size_t i = 0; i < length; i++) {
        difference |= static_cast<uint8_t>(a[i] ^ b[i]);   // no early exit
    }
    return difference == 0;
}
