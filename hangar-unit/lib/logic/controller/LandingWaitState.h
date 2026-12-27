#ifndef DRONE_IN_A_BOX_LANDING_WAIT_STATE_H
#define DRONE_IN_A_BOX_LANDING_WAIT_STATE_H

#include "ControllerState.h"

class LandingWaitState : public ControllerState {
public:
    void onEnter(ControllerTask& context) override;
    void outputs(ControllerTask& context) override;
    ControllerState* next(ControllerTask& context) override;
};

#endif //DRONE_IN_A_BOX_LANDING_WAIT_STATE_H
