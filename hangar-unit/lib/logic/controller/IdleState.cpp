#include "IdleState.h"
#include "ControllerTask.h"
#include "../HangarTypes.h"

// IDLE: drone inside, door closed

void IdleState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
    bb.setHangarState(HangarState::IDLE);
    bb.setAlarmCause(AlarmCause::NONE);
    bb.setDenyReason(DenyReason::NONE);
}

ControllerState* IdleState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    if (context.emergencyRequested()) {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    Request request;
    if (bb.request().consume(request) && request.type == RequestType::TAKEOFF_REQ) {
        context.setReqId(request.reqId);
        if (!bb.isEnvOk()) {
            context.setReason(DenyReason::BAD_WEATHER);
            return &context.denyingState;
        }
        if (!bb.isDroneDetected()) {
            context.setReason(DenyReason::DRONE_NOT_PRESENT);
            return &context.denyingState;
        }
        return &context.takeOffPrepState;
    }

    return this;
}
