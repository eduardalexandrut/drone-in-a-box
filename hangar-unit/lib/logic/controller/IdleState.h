#ifndef DRONE_IN_A_BOX_IDLE_STATE_H
#define DRONE_IN_A_BOX_IDLE_STATE_H

#include "ControllerState.h"

class IdleState : public ControllerState {
public:
    void outputs(ControllerTask& context) override;
    ControllerState* next(ControllerTask& context) override;
};

#endif //DRONE_IN_A_BOX_IDLE_STATE_H
