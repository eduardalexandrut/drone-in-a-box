#include "DroneOutState.h"
#include "ControllerTask.h"

// DRONE_OUT: drone in mission, door closed

void DroneOutState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
    bb.setHangarState(HangarState::DRONE_OUT);
    bb.setAlarmCause(AlarmCause::NONE);
    bb.setDenyReason(DenyReason::NONE);
}

ControllerState* DroneOutState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    // an emergency closure has priority over everything else
    if (context.emergencyRequested()) {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    Request request;
    if (bb.request().consume(request) && request.type == RequestType::LANDING_REQ) {
        context.setReqId(request.reqId);
        return &context.authenticatingState;
    }

    return this;
}
