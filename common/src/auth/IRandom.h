#ifndef DRONE_IN_A_BOX_IRANDOM_H
#define DRONE_IN_A_BOX_IRANDOM_H

#include <stdint.h>

// Source of random numbers for the nonces.
// On the Pico: the hardware generator of the RP2350. In the tests: a fake one.
class IRandom {
public:
    virtual ~IRandom() = default;
    virtual uint32_t next32() = 0;
};

#endif //DRONE_IN_A_BOX_IRANDOM_H
