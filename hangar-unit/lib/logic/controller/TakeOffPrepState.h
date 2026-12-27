#ifndef DRONE_IN_A_BOX_TAKE_OFF_PREP_STATE_H
#define DRONE_IN_A_BOX_TAKE_OFF_PREP_STATE_H

#include "ControllerState.h"

class TakeOffPrepState : public ControllerState {
public:
    void outputs(ControllerTask& context) override;
    ControllerState* next(ControllerTask& context) override;
};

#endif //DRONE_IN_A_BOX_TAKE_OFF_PREP_STATE_H
