#include "AlarmState.h"
#include "ControllerTask.h"

// ALARM: door closed, every request refused until a reset

void AlarmState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
    bb.setHangarState(HangarState::ALARM);
    bb.setAlarmCause(context.getAlarmCause());
}

ControllerState* AlarmState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    // already in alarm: further requests and emergency closures are dropped
    context.discardRequest();
    context.emergencyRequested();

    bool reset = false;
    if (bb.resetFromBadge().consume(reset) && isCauseCleared(context)) {
        context.setAlarmCause(AlarmCause::NONE);
        if (bb.isDroneDetected()) {
            return &context.idleState;
        }
        return &context.droneOutState;
    }

    return this;
}

bool AlarmState::isCauseCleared(ControllerTask& context) {
    // a human closed it, a human can reopen it
    if (context.getAlarmCause() == AlarmCause::EMERGENCY_CLOSE) {
        return true;
    }
    // timeouts and drone offline: the drone must be reachable again
    return context.blackBoard().isDroneOnline();
}

// The drone gets an immediate answer instead of waiting for its timeout
void AlarmState::denyRequest(ControllerTask &context) {
    Request request;
    if (!context.blackBoard().request().consume(request)) {
        return;
    }

    context.setReqId(request.reqId);
    context.setReason(DenyReason::ALARM_ACTIVE);
    context.send(OutgoingType::DENIED);
    context.setReason(DenyReason::NONE);
}
