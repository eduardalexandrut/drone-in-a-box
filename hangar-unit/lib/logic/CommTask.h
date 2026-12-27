//
// Created by aedua on 12/4/2026.
//

#ifndef DRONE_IN_A_BOX_COMMTASK_H
#define DRONE_IN_A_BOX_COMMTASK_H
#include "HangarBlackBoard.h"
#include "IClock.h"
#include "../../../common/src/AbstractTask.h"
#include "mqtt/IMqttClient.h"
#include "auth/Authenticator.h"


// The only task that talks to MQTT.
// In:  received messages -> decoded -> events and levels on the blackboard.
// Out: outbox, hangar state, door and environment -> encoded -> published.
class CommTask : public AbstractTask {
public:
    static const int JSON_BUFFER_SIZE = 256;
    static const uint32_t DOOR_PUBLISH_INTERVAL_MS = 250;   // while the door moves

    CommTask(IMqttClient& mqttClient, HangarBlackBoard& bb, const IClock& clock,
             Authenticator& authenticator);

    void tick() override;

    // diagnostics, e.g. for the serial "status" command
    int getInvalidMessages() const { return invalidMessages; }
    int getDroppedMessages() const { return droppedMessages; }

private:
    // the steps of tick()
    void handleIncoming();
    void flushOutbox();
    void publishStateIfChanged(bool force);
    void publishDoorIfChanged(bool force);
    void publishEnvironmentIfChanged(bool force);

    // incoming, by topic
    void handleDroneRequest(const Envelope& env);
    void handleDroneState(const Envelope& env);
    void handleDroneStatus(const Envelope& env);
    void handleCommand(const Envelope& env);

    // outgoing helpers
    Envelope newEnvelope(MessageType type) const;
    Envelope toEnvelope(const OutgoingMessage& message);
    static const char* topicFor(OutgoingType type);
    bool send(const char* topic, const Envelope& env, bool retained);
    void replyToCommand(uint32_t reqId, bool accepted, CmdRefusal reason);

    IMqttClient& mqttClient;
    HangarBlackBoard& bb;
    const IClock& clock;
    Authenticator& authenticator;

    bool wasConnected = false;

    // last values published, to publish again only when they change
    HangarState lastState = HangarState::IDLE;
    AlarmCause lastCause = AlarmCause::NONE;
    bool lastDroneDetected = false;

    DoorState lastDoorState = DoorState::CLOSED;
    uint8_t lastDoorPosition = 0;
    uint32_t lastDoorPublishTime = 0;

    float lastTemperature = 0.0f;
    uint8_t lastHumidity = 0;
    bool lastSafe = false;

    int invalidMessages = 0;   // malformed, or on the wrong topic
    int droppedMessages = 0;   // could not be encoded
};


#endif //DRONE_IN_A_BOX_COMMTASK_H
