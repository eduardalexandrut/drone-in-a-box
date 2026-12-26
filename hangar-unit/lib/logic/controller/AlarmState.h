#ifndef DRONE_IN_A_BOX_ALARM_STATE_H
#define DRONE_IN_A_BOX_ALARM_STATE_H

#include "ControllerState.h"

class AlarmState : public ControllerState {
public:
    void outputs(ControllerTask& context) override;
    ControllerState* next(ControllerTask& context) override;

private:
    static bool isCauseCleared(ControllerTask& context);
    static void denyRequest(ControllerTask& context);
};

#endif //DRONE_IN_A_BOX_ALARM_STATE_H
