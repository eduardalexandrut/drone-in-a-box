//
// Created by aedua on 12/4/2026.
//

#ifndef DRONE_IN_A_BOX_COMMTASK_H
#define DRONE_IN_A_BOX_COMMTASK_H
#include "HangarBlackBoard.h"
#include "IClock.h"
#include "../../../common/src/AbstractTask.h"
#include "mqtt/IMqttClient.h"


class CommTask : public AbstractTask
{
public:
    static const int JSON_BUFFER_SIZE = 256;

    CommTask(IMqttClient& mqttClient, HangarBlackBoard& bb, IClock &clock);
    void tick() override;
    void begin();

    // diagnostics, e.g. for the serial "status" command
    int getInvalidMessages() const { return invalidMessages; }
    int getDroppedMessages() const { return droppedMessages; }

private:
    // the four steps of tick()
    void handleIncoming();
    void publishStateIfChanged(bool force);
    void flushOutbox();

    // incoming, by topic
    void handleDroneRequest(const Envelope& envelope);
    void handleDroneState(const Envelope& envelope);
    void handleDroneStatus(const Envelope& envelope);
    void handleCommand(const Envelope& envelope);

    // outgoing helpers
    Envelope newEnvelope(MessageType type) const;
    Envelope toEnvelope(const OutgoingMessage& message) const;
    bool send(const char* topic, const Envelope& env, bool retained);
    void replyToCommand(uint32_t reqId, bool accepted, CmdRefusal reason);

    IMqttClient& mqttClient;
    HangarBlackBoard& bb;
    IClock& clock;
    bool wasConnected = false;

    // last hangar state published, to publish again only when it changes
    HangarState lastState = HangarState::IDLE;
    AlarmCause lastCause = AlarmCause::NONE;
    bool lastDroneDetected = false;

    int invalidMessages = 0;   // malformed, or on the wrong topic
    int droppedMessages = 0;   // could not be encoded
};


#endif //DRONE_IN_A_BOX_COMMTASK_H
