//
// Created by aedua on 12/4/2026.
//

#ifndef DRONE_IN_A_BOX_IMQTTCLIENT_H
#define DRONE_IN_A_BOX_IMQTTCLIENT_H
#include "../Envelope.h"

struct IncomingMessage;

class IMqttClient
{
public:
    virtual ~IMqttClient() = default;

    // Keeps the connection alive and receives messages. Called at every tick, never blocks for long.
    virtual void update() = 0;

    virtual bool isConnected() const = 0;

    // false if not connected or the message could not be sent
    virtual bool publish(const char* topic, const char* payload, bool retained) = 0;

    // Takes the oldest received message. false if there is none.
    virtual bool popIncoming(IncomingMessage& out) = 0;
};
#endif //DRONE_IN_A_BOX_IMQTTCLIENT_H
