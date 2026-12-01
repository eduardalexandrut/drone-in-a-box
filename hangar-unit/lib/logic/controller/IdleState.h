// IdleState.h
#ifndef DRONE_IN_A_BOX_IDLESTATE_H
#define DRONE_IN_A_BOX_IDLESTATE_H

#include "ControllerState.h"

// IDLE: drone inside, door closed
class IdleState : public ControllerState {
public:
    void outputs(ControllerTask& context) override;
    ControllerState* next(ControllerTask& context) override;
};

#endif //DRONE_IN_A_BOX_IDLESTATE_H