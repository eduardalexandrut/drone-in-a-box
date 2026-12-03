#ifndef DRONE_IN_A_BOX_CONTROLLERTASK_H
#define DRONE_IN_A_BOX_CONTROLLERTASK_H

#include <stdint.h>
#include "AbstractTask.h"
#include "HangarBlackBoard.h"
#include "ControllerState.h"
#include "IdleState.h"
#include "TakeOffPrepState.h"
#include "DepartureState.h"
#include "DroneOutState.h"
#include "AuthenticatingState.h"
#include "LandingPrepState.h"
#include "LandingWaitState.h"
#include "DenyingState.h"
#include "AlarmState.h"

class ControllerTask : public AbstractTask {
public:
    // timeouts and durations of the controller FSM
    static const int DEPARTURE_TIMEOUT_MS = 15000;
    static const int AUTH_TIMEOUT_MS = 3000;
    static const int LANDING_TIMEOUT_MS = 20000;
    static const int DENYING_DURATION_MS = 1000;

    explicit ControllerTask(HangarBlackBoard& bb) : bb(bb), current(&idleState) {}

    void tick() override {
        ticksInState++;   // one more period spent in the current state

        ControllerState* nextState = current->next(*this);
        if (nextState != current) {
            current = nextState;
            ticksInState = 0;
            current->onEnter(*this);
        }
        current->outputs(*this);
    }

    // --- used by the states ---------------------------------------------

    HangarBlackBoard& blackBoard() { return bb; }

    bool elapsed(int ms) const { return ticksInState * getPeriod() >= ms; }

    uint32_t getReqId() const { return reqId; }
    void setReqId(uint32_t id) { reqId = id; }

    DenyReason getReason() const { return reason; }
    void setReason(DenyReason r) { reason = r; }

    AlarmCause getAlarmCause() const { return alarmCause; }
    void setAlarmCause(AlarmCause cause) { alarmCause = cause; }

    bool isEmergencyPending() const { return emergencyPending; }
    void setEmergencyPending(bool pending) { emergencyPending = pending; }

    // places a message for the drone in the outbox, with the current request id and reason
    void send(OutgoingType type) {
        OutgoingMessage message;
        message.type = type;
        message.reqId = reqId;
        message.reason = reason;
        bb.outbox().push(message);
    }

    // true if an emergency closure was requested (and consumes the event)
    bool emergencyRequested() {
        bool value = false;
        return bb.emergencyClose().consume(value);
    }

    // drops a request that the current state does not handle
    void discardRequest() {
        Request ignored;
        bb.request().consume(ignored);
    }

    // --- one instance of each state ---------------------------------------

    IdleState idleState;
    TakeOffPrepState takeOffPrepState;
    DepartureState departureState;
    DroneOutState droneOutState;
    AuthenticatingState authenticatingState;
    LandingPrepState landingPrepState;
    LandingWaitState landingWaitState;
    DenyingState denyingState;
    AlarmState alarmState;

private:
    HangarBlackBoard& bb;
    ControllerState* current;
    int ticksInState = 0;

    // variables of the extended FSM
    uint32_t reqId = 0;
    DenyReason reason = DenyReason::NONE;
    AlarmCause alarmCause = AlarmCause::NONE;
    bool emergencyPending = false;
};

#endif //DRONE_IN_A_BOX_CONTROLLERTASK_H
