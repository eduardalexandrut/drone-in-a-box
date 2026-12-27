//
// Created by Eduard on 27/12/2026.
//

#ifndef DRONE_IN_A_BOX_PICORANDOM_H
#define DRONE_IN_A_BOX_PICORANDOM_H
#include <cstdint>

// Random numbers for the nonces, from the Pico SDK's generator.
// On the RP2350 it is seeded by the chip's hardware TRNG.
class PicoRandom : public IRandom {
public:
    uint32_t next32() override { return get_rand_32(); }
};


#endif //DRONE_IN_A_BOX_PICORANDOM_H
