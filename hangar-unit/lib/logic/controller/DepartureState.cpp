#include "DepartureState.h"
#include "ControllerTask.h"

// DEPARTURE: door fully open, take-off granted, waiting for the drone to be out

void DepartureState::onEnter(ControllerTask& context) {
    context.setEmergencyPending(false);
    context.send(OutgoingType::GRANTED);
}

void DepartureState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::OPEN_DOOR);
    bb.setHangarState(HangarState::DEPARTURE);
}

ControllerState* DepartureState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    // the drone may be in the doorway: remember the emergency, close later (EC-15)
    if (context.emergencyRequested()) {
        context.setEmergencyPending(true);
    }

    context.discardRequest();

    // two independent confirmations: the drone's state and the sensor
    if (bb.getDroneState() == DroneState::IN_MISSION && !bb.isDroneDetected()) {
        if (context.isEmergencyPending()) {
            context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
            return &context.alarmState;
        }
        return &context.droneOutState;
    }

    if (!bb.isDroneOnline()) {
        context.setAlarmCause(AlarmCause::DRONE_OFFLINE);
        return &context.alarmState;
    }

    if (context.elapsed(ControllerTask::DEPARTURE_TIMEOUT_MS)) {
        context.setAlarmCause(AlarmCause::DEPARTURE_TIMEOUT);
        return &context.alarmState;
    }

    return this;
}
