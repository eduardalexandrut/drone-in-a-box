//
// Created by aedua on 11/26/2026.
//

#ifndef DRONE_IN_A_BOX_CONTROLLERTASK_H
#define DRONE_IN_A_BOX_CONTROLLERTASK_H
#include "ControllerState.h"
#include "IdleState.h"
#include "../HangarBlackBoard.h"
#include "../../../../common/src/AbstractTask.h"

class ControllerTask : public AbstractTask
{
    public:
        ControllerTask(HangarBlackBoard& bb): bb(bb), current(&idle) {}

        void tick() override
        {
            ControllerState* next = current->next(*this);

            if (next != current)
            {
                current = next;
                ticksInState = 0;
                current->onEnter(*this);

            } else
            {
                timeElapsed++;
            }

            current->outputs(*this);
        }

        IdleState idle;

private:
    HangarBlackBoard& bb;
    ControllerState* current;
    int ticksInState = 0;
};
#endif //DRONE_IN_A_BOX_CONTROLLERTASK_H
