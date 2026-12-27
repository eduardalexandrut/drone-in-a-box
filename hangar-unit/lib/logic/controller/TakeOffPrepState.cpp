#include "TakeOffPrepState.h"
#include "ControllerTask.h"

// TAKEOFF_PREP: take-off accepted, door opening

void TakeOffPrepState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::OPEN_DOOR);
    bb.setHangarState(HangarState::TAKEOFF_PREP);
}

ControllerState* TakeOffPrepState::next(ControllerTask& context) {
    // the drone is still inside: closing the door now is safe
    if (context.emergencyRequested()) {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    context.discardRequest();

    if (context.blackBoard().getDoorState() == DoorState::OPEN) {
        return &context.departureState;
    }
    return this;
}
