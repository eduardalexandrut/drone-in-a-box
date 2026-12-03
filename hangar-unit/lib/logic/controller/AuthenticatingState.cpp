#include "AuthenticatingState.h"
#include "ControllerTask.h"

// AUTHENTICATING: landing requested, challenge sent, waiting for the answer

void AuthenticatingState::onEnter(ControllerTask& context) {
    context.send(OutgoingType::CHALLENGE);   // TODO: add the nonce (Authenticator)
}

void AuthenticatingState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
    bb.setHangarState(HangarState::AUTHENTICATING);
}

ControllerState* AuthenticatingState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();

    // the drone is outside and the door is closed: the alarm can start at once
    if (context.emergencyRequested()) {
        context.setAlarmCause(AlarmCause::EMERGENCY_CLOSE);
        return &context.alarmState;
    }

    context.discardRequest();

    AuthResponse response;
    if (bb.authResponse().consume(response) && response.reqId == context.getReqId()) {
        if (!response.valid) {
            context.setReason(DenyReason::AUTH_FAILED);
            return &context.denyingState;
        }
        if (!bb.isEnvOk()) {
            context.setReason(DenyReason::BAD_WEATHER);
            return &context.denyingState;
        }
        return &context.landingPrepState;
    }

    if (context.elapsed(ControllerTask::AUTH_TIMEOUT_MS)) {
        context.setReason(DenyReason::AUTH_TIMEOUT);
        return &context.denyingState;
    }

    return this;
}
