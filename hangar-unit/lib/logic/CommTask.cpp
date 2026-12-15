//
// Created by aedua on 12/4/2026.
//

#include "CommTask.h"

#include <cstring>

#include "codec/MessageCodec.h"
#include "mqtt/Topics.h"
#include "IncomingMessage.h"

CommTask::CommTask(IMqttClient& mqttClient, HangarBlackBoard& bb, IClock &clock):
mqttClient(mqttClient), bb(bb), clock(clock) {}

void CommTask::tick()
{
    mqttClient.update();

    const bool isConnected = mqttClient.isConnected();

    if (!isConnected)
    {
        wasConnected = false;
        return;
    }

    bool justReconnected = !wasConnected;
    wasConnected = true;

    handleIncoming();
    flushOutbox();
    publishStateIfChanged(justReconnected);


}

// Incoming: MQTT -> blackboard

void CommTask::handleIncoming()
{
    IncomingMessage message;

    while (mqttClient.popIncoming(message))
    {
        Envelope envelope;
        if (!MessageCodec::decode(message.payload, message.length,envelope))
        {
            invalidMessages++;
            continue;
        }

        // The topic says who may send what: a message is accepted only
        // on the topic where the protocol expects it.
        if (strcmp(message.topic, TOPIC_DRONE_REQUEST) == 0) {
            handleDroneRequest(envelope);
        } else if (strcmp(message.topic, TOPIC_DRONE_STATE) == 0) {
            handleDroneState(envelope);
        } else if (strcmp(message.topic, TOPIC_DRONE_STATUS) == 0) {
            handleDroneStatus(envelope);
        } else if (strcmp(message.topic, TOPIC_CMD_HANGAR) == 0) {
            handleCommand(envelope);
        } else {
            invalidMessages++;                   // a topic we are not interested in
        }
    }

}

void CommTask::handleDroneRequest(const Envelope& env) {
    switch (env.type) {
        case MessageType::TAKEOFF_REQ:
        case MessageType::LANDING_REQ: {
            Request request;
            request.type = (env.type == MessageType::TAKEOFF_REQ)
                           ? RequestType::TAKEOFF_REQ
                           : RequestType::LANDING_REQ;
            request.reqId = env.reqId;
            bb.request().post(request);
            break;
        }
        case MessageType::AUTH_RESPONSE: {
            AuthResponse response;
            response.reqId = env.reqId;
            // TODO Authenticator: compare env.drone.hmac with the expected HMAC.
            // Until then every answer is refused, so nobody lands by mistake.
            response.valid = false;
            bb.authResponse().post(response);
            break;
        }
        default:
            invalidMessages++;                   // not a request
            break;
    }
}

void CommTask::handleDroneState(const Envelope& env) {
    if (env.type != MessageType::STATE) {
        invalidMessages++;
        return;
    }
    bb.setDroneState(env.drone.state);
}

void CommTask::handleDroneStatus(const Envelope& env) {
    if (env.type != MessageType::STATUS) {
        invalidMessages++;
        return;
    }
    bb.setDroneOnline(env.status.online);
}

void CommTask::handleCommand(const Envelope& env) {
    if (env.type != MessageType::CMD) {
        invalidMessages++;
        return;
    }

    switch (env.controlUnit.command) {
        case OperatorCommand::EMERGENCY_CLOSE:
            bb.emergencyClose().post(true);
            replyToCommand(env.reqId, true, CmdRefusal::NONE);
            break;

        case OperatorCommand::RESET_ALARM:
            if (bb.getHangarState() != HangarState::ALARM) {
                replyToCommand(env.reqId, false, CmdRefusal::INVALID_STATE);
                break;
            }
            // TODO: only the controller knows if the cause is cleared, so it
            // should give the result (accepted or CAUSE_NOT_CLEARED).
            // For now: the reset is forwarded and the command is accepted.
            bb.resetFromBadge().post(true);
            replyToCommand(env.reqId, true, CmdRefusal::NONE);
            break;

        case OperatorCommand::START_MISSION:
        case OperatorCommand::RECALL:
            replyToCommand(env.reqId, false, CmdRefusal::INVALID_STATE);   // drone commands
            break;
    }
}

// Outgoing: blackboard -> MQTT

void CommTask::publishStateIfChanged(bool force)
{
    HangarState hangarState = bb.getHangarState();
    AlarmCause alarmCause = bb.getAlarmCause();
    bool droneDetected = bb.isDroneDetected();

    const bool hasChanged = hangarState != lastState
    || alarmCause != lastCause
    || droneDetected != lastDroneDetected;

    if (!hasChanged && !force)
    {
        return;
    }

    Envelope env = newEnvelope(MessageType::STATE);
    env.hangar.state = hangarState;
    env.hangar.cause = alarmCause;
    env.hangar.droneDetected = droneDetected;

    if (send(TOPIC_HANGAR_STATE, env, true))
    {
        lastState = hangarState;
        lastCause = alarmCause;
        lastDroneDetected = droneDetected;
    }

    // TODO: dib/hangar/door and dib/hangar/environment, when the blackboard
    // has the door position, the temperature and the humidity.
}


void CommTask::flushOutbox()
{
    OutgoingMessage outgoing_message;

    while (bb.outbox().peek(outgoing_message))
    {
        Envelope envelope = toEnvelope(outgoing_message);
        char buffer[JSON_BUFFER_SIZE];

        if (!MessageCodec::encode(envelope, buffer, sizeof buffer))
        {
            droppedMessages++;
        }  else if (!mqttClient.publish(TOPIC_HANGAR_RESPONSE, buffer, false)) {
            return;                              // keep it in the outbox, retry next tick
        }
        bb.outbox().pop(outgoing_message);                // sent (or dropped): remove it
    }
}

void CommTask::replyToCommand(uint32_t reqId, bool accepted, CmdRefusal reason) {
    Envelope env = newEnvelope(MessageType::CMD_REPLY);
    env.reqId = reqId;
    env.hangar.cmdReply.accepted = accepted;
    env.hangar.cmdReply.reason = reason;
    send(TOPIC_HANGAR_CMD_REPLY, env, false);
}

// HELPERS

Envelope CommTask::newEnvelope(MessageType type) const {
    Envelope env;
    env.type = type;
    env.src = MessageSrc::HANGAR;
    env.ts = clock.now();
    return env;
}

Envelope CommTask::toEnvelope(const OutgoingMessage& message) const {
    MessageType type = MessageType::GRANTED;
    switch (message.type) {
    case OutgoingType::CHALLENGE: type = MessageType::CHALLENGE; break;
    case OutgoingType::GRANTED:   type = MessageType::GRANTED;   break;
    case OutgoingType::DENIED:    type = MessageType::DENIED;    break;
    }

    Envelope env = newEnvelope(type);
    env.reqId = message.reqId;
    env.hangar.reason = message.reason;
    // TODO Authenticator: env.hangar.nonce for CHALLENGE (empty for now)
    return env;
}

bool CommTask::send(const char* topic, const Envelope& env, bool retained) {
    char buffer[JSON_BUFFER_SIZE];
    if (!MessageCodec::encode(env, buffer, sizeof buffer)) {
        droppedMessages++;
        return false;
    }
    return mqttClient.publish(topic, buffer, retained);
}
