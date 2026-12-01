//
// Created by aedua on 12/1/2026.
//

#include "DroneOutState.h"
#include "ControllerTask.h"

void DroneOutState::outputs(ControllerTask& context)
{
    context.blackBoard().setDoorCommand(DoorCommand::CLOSE_DOOR);
    context.blackBoard().setHangarState(HangarState::DRONE_OUT);
}

ControllerState* DroneOutState::next(ControllerTask& context)
{
    HangarBlackBoard& bb = context.blackBoard();

    bool emergency;
    if (bb.emergencyClose().consume(emergency))
    {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    Request request;
    if (bb.request().consume(request) && request.type == RequestType::LANDING_REQ)
    {
        // TODO: save request.reqId and go to AUTHENTICATING
    }
    return this;
}
