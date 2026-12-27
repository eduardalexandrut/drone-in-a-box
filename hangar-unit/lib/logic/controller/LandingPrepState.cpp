#include "LandingPrepState.h"
#include "ControllerTask.h"

// LANDING_PREP: landing accepted, door opening

void LandingPrepState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::OPEN_DOOR);
    bb.setHangarState(HangarState::LANDING_PREP);
}

ControllerState* LandingPrepState::next(ControllerTask& context) {
    // the drone is still outside and has not been granted: closing now is safe
    if (context.emergencyRequested()) {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    context.discardRequest();

    if (context.blackBoard().getDoorState() == DoorState::OPEN) {
        return &context.landingWaitState;
    }
    return this;
}
