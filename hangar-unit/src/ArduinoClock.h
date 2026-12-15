//
// Created by Eduard on 15/12/2026.
//

#ifndef DRONE_IN_A_BOX_ARDUINOCLOCK_H
#define DRONE_IN_A_BOX_ARDUINOCLOCK_H
#include <cstdint>
#include <Arduino.h>
#include "IClock.h"
// The real clock: milliseconds since boot
class ArduinoClock : public IClock {
public:
    uint32_t now() const override { return millis(); }
};
#endif //DRONE_IN_A_BOX_ARDUINOCLOCK_H
