#include "LandingWaitState.h"
#include "ControllerTask.h"

// LANDING_WAIT: door fully open, landing granted, waiting for the drone to land

void LandingWaitState::onEnter(ControllerTask& context) {
    context.setEmergencyPending(false);
    context.send(OutgoingType::GRANTED);
}

void LandingWaitState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::OPEN_DOOR);
    bb.setHangarState(HangarState::LANDING_WAIT);
}

ControllerState* LandingWaitState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    // the drone may be in the doorway: remember the emergency, close later (EC-15)
    if (context.emergencyRequested()) {
        context.setEmergencyPending(true);
    }

    context.discardRequest();

    // two independent confirmations: the drone's state and the sensor
    if (bb.getDroneState() == DroneState::AT_REST && bb.isDroneDetected()) {
        if (context.isEmergencyPending()) {
            context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
            return &context.alarmState;
        }
        return &context.idleState;
    }

    if (!bb.isDroneOnline()) {
        context.setAlarmCause(AlarmCause::DRONE_OFFLINE);
        return &context.alarmState;
    }

    if (context.elapsed(ControllerTask::LANDING_TIMEOUT_MS)) {
        context.setAlarmCause(AlarmCause::LANDING_TIMEOUT);
        return &context.alarmState;
    }

    return this;
}
