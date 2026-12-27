#ifndef DRONE_IN_A_BOX_HMACSHA256_H
#define DRONE_IN_A_BOX_HMACSHA256_H

#include <stddef.h>
#include <stdint.h>
#include "auth/Sha256.h"

// HMAC-SHA256 (RFC 2104): a hash that only who knows the key can compute.
void hmacSha256(const uint8_t* key, size_t keyLength,
                const uint8_t* message, size_t messageLength,
                uint8_t mac[Sha256::HASH_SIZE]);

// Writes `length` bytes as lowercase hex, plus the final '\0' (out: 2*length+1 chars)
void toHex(const uint8_t* bytes, size_t length, char* out);

// Compares two strings of `length` chars always looking at every char,
// so the time taken reveals nothing about where they differ.
bool constantTimeEquals(const char* a, const char* b, size_t length);

#endif //DRONE_IN_A_BOX_HMACSHA256_H
