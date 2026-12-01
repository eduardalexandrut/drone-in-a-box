//
// Created by aedua on 12/1/2026.
//

#include "AlarmState.h"
#include "ControllerTask.h"

void AlarmState::outputs(ControllerTask& context)
{
    context.blackBoard().setDoorCommand(DoorCommand::CLOSE_DOOR);
    context.blackBoard().setHangarState(HangarState::ALARM);
    context.blackBoard().setAlarmCause(context.getAlarmCause());
}

ControllerState* AlarmState::next(ControllerTask& context)
{
    HangarBlackBoard& bb = context.blackBoard();

    // requests are refused while in alarm: consume them so they don't linger
    Request request;
    bb.request().consume(request);

    bool reset = false;
    if (bb.resetFromBadge().consume(reset) && isCauseCleared(context)) {
        context.setAlarmCause(AlarmCause::NONE);
        if (bb.isDroneDetected()) {
            return &context.idle;
        }
        return &context.droneOutState;
    }

    return this;
}

bool AlarmState::isCauseCleared(ControllerTask& context)
{
    // a human closed it, a human can reopen it
    if (context.getAlarmCause() == AlarmCause::EMERGENCY_CLOSE) {
        return true;
    }
    // timeouts and drone offline: the drone must be reachable again
    return context.blackBoard().isDroneOnline();
}
