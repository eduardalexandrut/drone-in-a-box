//
// Created by aedua on 12/1/2026.
//
// IdleState.cpp
#include "IdleState.h"
#include "ControllerTask.h"
#include "TakeOffPrepState.h"

void IdleState::outputs(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
    bb.setHangarState(HangarState::IDLE);
}

ControllerState* IdleState::next(ControllerTask& context) {
    HangarBlackBoard& bb = context.blackBoard();
    Request request;
    if (bb.request().consume(request) && request.type == RequestType::TAKEOFF_REQ) {
        if (bb.isDroneDetected() && bb.isEnvOk()) {
            return &context.takeOffPrepState;
        }
        // TODO: DENYING, with the reason
    }
    return this;
}