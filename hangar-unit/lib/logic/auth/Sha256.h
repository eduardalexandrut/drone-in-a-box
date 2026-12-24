#ifndef DRONE_IN_A_BOX_SHA256_H
#define DRONE_IN_A_BOX_SHA256_H

#include <stddef.h>
#include <stdint.h>

// SHA-256 (FIPS 180-4). Pure C++, no Arduino: same code on the Pico and in the tests.
//
//   Sha256 sha;
//   sha.update(data, length);   // as many times as needed
//   sha.finish(hash);           // hash = 32 bytes
class Sha256 {
public:
    static const size_t HASH_SIZE = 32;
    static const size_t BLOCK_SIZE = 64;

    Sha256() { reset(); }

    void reset();
    void update(const uint8_t* data, size_t length);
    void finish(uint8_t hash[HASH_SIZE]);

private:
    void processBlock(const uint8_t block[BLOCK_SIZE]);

    uint32_t state[8];
    uint8_t buffer[BLOCK_SIZE];
    size_t bufferLength;
    uint64_t totalLength;      // bytes hashed so far
};

#endif //DRONE_IN_A_BOX_SHA256_H
