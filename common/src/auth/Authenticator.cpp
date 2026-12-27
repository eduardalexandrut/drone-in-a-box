#include "auth/Authenticator.h"

#include <stdio.h>
#include <string.h>
#include "auth/HmacSha256.h"

Authenticator::Authenticator(const uint8_t* key, size_t keyLength, const char* droneId, IRandom& random)
    : key(key), keyLength(keyLength), droneId(droneId), random(random) {}

void Authenticator::createChallenge(uint32_t reqId, char nonceHex[NONCE_HEX_SIZE]) {
    uint8_t bytes[NONCE_BYTES];
    for (int i = 0; i < NONCE_BYTES; i += 4) {
        uint32_t r = random.next32();
        bytes[i] = static_cast<uint8_t>(r >> 24);
        bytes[i + 1] = static_cast<uint8_t>(r >> 16);
        bytes[i + 2] = static_cast<uint8_t>(r >> 8);
        bytes[i + 3] = static_cast<uint8_t>(r);
    }
    toHex(bytes, NONCE_BYTES, nonce);

    challengeReqId = reqId;
    pending = true;                          // a new challenge replaces the old one
    memcpy(nonceHex, nonce, NONCE_HEX_SIZE);
}

bool Authenticator::verify(uint32_t reqId, const char* hmacHex) {
    if (!pending || reqId != challengeReqId) {
        return false;
    }
    pending = false;                         // one attempt per nonce

    if (hmacHex == nullptr || strlen(hmacHex) != HMAC_HEX_SIZE - 1) {
        return false;
    }

    char expected[HMAC_HEX_SIZE];
    computeAnswer(key, keyLength, nonce, droneId, reqId, expected);
    return constantTimeEquals(expected, hmacHex, HMAC_HEX_SIZE - 1);
}

void Authenticator::computeAnswer(const uint8_t* key, size_t keyLength,
                                  const char* nonceHex, const char* droneId, uint32_t reqId,
                                  char hmacHex[HMAC_HEX_SIZE]) {
    // message: "<nonce>|<droneId>|<reqId>", e.g. "4be1...4a31|drone|3483"
    char message[NONCE_HEX_SIZE + 64];
    snprintf(message, sizeof message, "%s|%s|%lu", nonceHex, droneId, static_cast<unsigned long>(reqId));

    uint8_t mac[Sha256::HASH_SIZE];
    hmacSha256(key, keyLength,
               reinterpret_cast<const uint8_t*>(message), strlen(message), mac);
    toHex(mac, Sha256::HASH_SIZE, hmacHex);
}
