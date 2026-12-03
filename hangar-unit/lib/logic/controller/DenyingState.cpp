#include "DenyingState.h"
#include "ControllerTask.h"

// DENYING: sends the denial with its reason, shows it for a short time, then goes back

void DenyingState::onEnter(ControllerTask& context) {
    context.send(OutgoingType::DENIED);
}

void DenyingState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
    bb.setHangarState(HangarState::DENYING);
    bb.setDenyReason(context.getReason());
}

ControllerState* DenyingState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    if (context.emergencyRequested()) {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    context.discardRequest();

    // stay long enough for the red light to be seen
    if (context.elapsed(ControllerTask::DENYING_DURATION_MS)) {
        context.setReason(DenyReason::NONE);
        if (bb.isDroneDetected()) {
            return &context.idleState;
        }
        return &context.droneOutState;
    }

    return this;
}
