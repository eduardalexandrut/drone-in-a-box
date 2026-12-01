//
// Created by aedua on 12/1/2026.
//

#ifndef DRONE_IN_A_BOX_ALARMSTATE_H
#define DRONE_IN_A_BOX_ALARMSTATE_H
#include "ControllerState.h"


class AlarmState : public ControllerState
{
public:
    void outputs(ControllerTask& context) override;
    ControllerState* next(ControllerTask& context) override;

private:
    static bool isCauseCleared(ControllerTask& context);
};


#endif //DRONE_IN_A_BOX_ALARMSTATE_H
