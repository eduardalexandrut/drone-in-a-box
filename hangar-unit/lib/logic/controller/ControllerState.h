#ifndef DRONE_IN_A_BOX_CONTROLLERSTATE_H
#define DRONE_IN_A_BOX_CONTROLLERSTATE_H

class ControllerTask;   // forward declaration: no #include of ControllerTask.h here

class ControllerState {
public:
    virtual ~ControllerState() = default;
    virtual void onEnter(ControllerTask&) {}
    virtual void outputs(ControllerTask& context) = 0;
    virtual ControllerState* next(ControllerTask& context) = 0;
};

#endif //DRONE_IN_A_BOX_CONTROLLERSTATE_H
