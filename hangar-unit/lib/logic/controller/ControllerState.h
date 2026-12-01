//
// Created by aedua on 11/26/2026.
//

#ifndef DRONE_IN_A_BOX_CONTROLLERSTATE_H
#define DRONE_IN_A_BOX_CONTROLLERSTATE_H

class ControllerTask;

class ControllerState
{
  public:
    virtual ~ControllerState() = default;
    virtual void onEnter(ControllerTask& context) {};
    virtual void outputs(ControllerTask& context) = 0;
    virtual ControllerState* next(ControllerTask& context) = 0;
};
#endif //DRONE_IN_A_BOX_CONTROLLERSTATE_H
