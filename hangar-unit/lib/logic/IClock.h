//
// Created by aedua on 12/4/2026.
//

#ifndef DRONE_IN_A_BOX_ICLOCK_H
#define DRONE_IN_A_BOX_ICLOCK_H

#include <stdint.h>

// Milliseconds since boot. On the Pico: millis(). In the tests: a fake clock.
class IClock {
public:
    virtual ~IClock() = default;
    virtual uint32_t now() const = 0;
};

#endif //DRONE_IN_A_BOX_ICLOCK_H

