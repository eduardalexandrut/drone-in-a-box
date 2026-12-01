//
// Created by aedua on 12/1/2026.
//

#include "DepartureState.h"
#include "ControllerTask.h"

void DepartureState::outputs(ControllerTask& context)
{
    context.blackBoard().setDoorCommand(DoorCommand::OPEN_DOOR);
    context.blackBoard().setHangarState(HangarState::DEPARTURE);
}

ControllerState* DepartureState::next(ControllerTask& context)
{
    HangarBlackBoard& bb = context.blackBoard();

    if (bb.getDroneState() == DroneState::IN_MISSION && !bb.isDroneDetected())
    {
        return this; //&context.droneOutState();
    }
    return this;
}
