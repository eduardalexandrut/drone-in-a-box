//
// Created by aedua on 12/1/2026.
//

#ifndef DRONE_IN_A_BOX_DEPARTURESTATE_H
#define DRONE_IN_A_BOX_DEPARTURESTATE_H
#include "ControllerState.h"


class DepartureState : public ControllerState
{
    public:
        void outputs(ControllerTask& context) override;
        ControllerState* next(ControllerTask& context) override;
};


#endif //DRONE_IN_A_BOX_DEPARTURESTATE_H
