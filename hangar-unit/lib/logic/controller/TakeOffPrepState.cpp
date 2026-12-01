//
// Created by aedua on 12/1/2026.
//

#include "TakeOffPrepState.h"
#include "ControllerTask.h"

void TakeOffPrepState::outputs(ControllerTask& context)
{
    context.blackBoard().setDoorCommand(DoorCommand::OPEN_DOOR);
    context.blackBoard().setHangarState(HangarState::TAKEOFF_PREP);
}

ControllerState* TakeOffPrepState::next(ControllerTask& context)
{
    HangarBlackBoard& bb = context.blackBoard();

    if (bb.getDoorState() == DoorState::OPEN)
    {
        return &context.departureState;
    }
    return this;
}
