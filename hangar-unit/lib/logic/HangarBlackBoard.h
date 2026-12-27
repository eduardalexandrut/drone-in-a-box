#ifndef DRONE_IN_A_BOX_HANGARBLACKBOARD_H
#define DRONE_IN_A_BOX_HANGARBLACKBOARD_H

#include "AuthResponse.h"
#include "Event.h"
#include "HangarTypes.h"
#include "OutgoingMessage.h"
#include "Request.h"
#include "FixedQueue.h"
#include "ResetRequest.h"
#include "../../../common/src/Event.h"

class HangarBlackBoard {
public:
    static const int OUTBOX_SIZE = 4;

    DoorState getDoorState() const { return doorState; }
    DoorCommand getDoorCommand() const { return doorCommand; }
    int getDoorPosition() const { return doorPosition; }
    HangarState getHangarState() const { return hangarState; }
    int getTemperature() const { return temperature; }
    int getHumidity() const { return humidity; }
    bool isEnvOk() const { return envOk; }
    bool isDroneDetected() const { return droneDetected; }
    Event<bool>& resetFromBadge() { return resetFromBadgeEvent; }
    Event<Request>& request() { return requestEvent; }
    DroneState getDroneState() const { return droneState; }
    bool isDroneOnline() const { return droneOnline; }
    Event<bool>& emergencyClose() { return emergencyCloseEvent; }
    AlarmCause getAlarmCause() const { return alarmCause; }
    DenyReason getDenyReason() const { return denyReason; }

    void setDoorState(DoorState doorState) { this->doorState = doorState; }
    void setDoorCommand(DoorCommand doorCommand) { this->doorCommand = doorCommand; }
    void setDoorPosition(int doorPosition) { this->doorPosition = doorPosition; }
    void setHangarState(HangarState hangarState) { this->hangarState = hangarState; }
    void setTemperature(int temperature) { this->temperature = temperature; }
    void setHumidity(int humidity) { this->humidity = humidity; }
    void setEnvOk(bool envOk) { this->envOk = envOk; }
    void setDroneDetected(bool droneDetected) { this->droneDetected = droneDetected; }
    void setDroneState(DroneState droneState) { this->droneState = droneState; }
    void setDroneOnline(bool droneOnline) { this->droneOnline = droneOnline; }
    void setAlarmCause(AlarmCause cause) { this->alarmCause = cause; }
    void setDenyReason(DenyReason reason) { this->denyReason = reason; }

    FixedQueue<OutgoingMessage, OUTBOX_SIZE>& outbox() { return outboxQueue; }
    Event<AuthResponse>& authResponse() { return authResponseEvent; }
    Event<ResetRequest>& resetAlarm() { return resetAlarmEvent; }



private:
    DoorState doorState = DoorState::CLOSED;
    DoorCommand doorCommand = DoorCommand::CLOSE_DOOR;
    int doorPosition = 0;   // 0 = closed, 100 = open
    HangarState hangarState = HangarState::IDLE;
    int temperature = 0;
    int humidity = 0;
    bool envOk = false;
    bool droneDetected = false;
    Event<bool> resetFromBadgeEvent;// a reference, so producer and consumer work on the same object
    Event<Request> requestEvent;
    DroneState droneState = DroneState::UNKNOWN;
    bool droneOnline = false;
    Event<bool> emergencyCloseEvent;
    AlarmCause alarmCause;
    FixedQueue<OutgoingMessage, OUTBOX_SIZE> outboxQueue;

    DenyReason denyReason = DenyReason::NONE;
    Event<AuthResponse> authResponseEvent;

    Event<ResetRequest> resetAlarmEvent;


};

#endif //DRONE_IN_A_BOX_HANGARBLACKBOARD_H