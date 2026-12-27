//
// Created by aedua on 12/4/2026.
//

#include "CommTask.h"

#include <cstring>

#include "codec/MessageCodec.h"
#include "mqtt/Topics.h"
#include "mqtt/IncomingMessage.h"

CommTask::CommTask(IMqttClient& mqttClient, HangarBlackBoard& bb, const IClock& clock,
                   Authenticator& authenticator)
    : mqttClient(mqttClient), bb(bb), clock(clock), authenticator(authenticator) {}

void CommTask::tick() {
    mqttClient.update();

    if (!mqttClient.isConnected()) {
        wasConnected = false;
        return;                                  // the outbox waits for the reconnection
    }

    bool justReconnected = !wasConnected;
    wasConnected = true;

    handleIncoming();
    flushOutbox();
    // after a reconnection: publish the current situation anyway (retained topics)
    publishStateIfChanged(justReconnected);
    publishDoorIfChanged(justReconnected);
    publishEnvironmentIfChanged(justReconnected);
}

// ===========================================================================
// Incoming: MQTT -> blackboard
// ===========================================================================

void CommTask::handleIncoming() {
    IncomingMessage message;
    while (mqttClient.popIncoming(message)) {
        Envelope env;
        if (!MessageCodec::decode(message.payload, message.length, env)) {
            invalidMessages++;
            continue;
        }

        // The topic says who may send what: a message is accepted only
        // on the topic where the protocol expects it.
        if (strcmp(message.topic, TOPIC_DRONE_REQUEST) == 0) {
            handleDroneRequest(env);
        } else if (strcmp(message.topic, TOPIC_DRONE_STATE) == 0) {
            handleDroneState(env);
        } else if (strcmp(message.topic, TOPIC_DRONE_STATUS) == 0) {
            handleDroneStatus(env);
        } else if (strcmp(message.topic, TOPIC_CMD_HANGAR) == 0) {
            handleCommand(env);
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
            response.valid = authenticator.verify(env.reqId, env.drone.hmac);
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

        case OperatorCommand::RESET_ALARM: {
            if (bb.getHangarState() != HangarState::ALARM) {
                replyToCommand(env.reqId, false, CmdRefusal::INVALID_STATE);
                break;
            }
            // only the controller knows if the cause is cleared: it sends the reply
            ResetRequest reset;
            reset.fromOperator = true;
            reset.reqId = env.reqId;
            bb.resetAlarm().post(reset);
            break;
        }

        case OperatorCommand::START_MISSION:
        case OperatorCommand::RECALL:
            replyToCommand(env.reqId, false, CmdRefusal::INVALID_STATE);   // drone commands
            break;
    }
}

// ===========================================================================
// Outgoing: blackboard -> MQTT
// ===========================================================================

void CommTask::flushOutbox() {
    OutgoingMessage message;
    while (bb.outbox().peek(message)) {
        Envelope env = toEnvelope(message);
        char buffer[JSON_BUFFER_SIZE];

        if (!MessageCodec::encode(env, buffer, sizeof buffer)) {
            droppedMessages++;                   // our bug: retrying would not help
        } else if (!mqttClient.publish(topicFor(message.type), buffer, false)) {
            return;                              // keep it in the outbox, retry next tick
        }
        bb.outbox().pop(message);                // sent (or dropped): remove it
    }
}

void CommTask::publishStateIfChanged(bool force) {
    HangarState state = bb.getHangarState();
    AlarmCause cause = bb.getAlarmCause();
    bool droneDetected = bb.isDroneDetected();

    bool changed = state != lastState
                   || cause != lastCause
                   || droneDetected != lastDroneDetected;
    if (!changed && !force) {
        return;
    }

    Envelope env = newEnvelope(MessageType::STATE);
    env.hangar.state = state;
    env.hangar.cause = cause;
    env.hangar.droneDetected = droneDetected;

    if (send(TOPIC_HANGAR_STATE, env, true)) {   // retained
        // remember only what was really published: on failure, retry next tick
        lastState = state;
        lastCause = cause;
        lastDroneDetected = droneDetected;
    }
}

void CommTask::publishDoorIfChanged(bool force) {
    DoorState doorState = bb.getDoorState();
    uint8_t position = bb.getDoorPosition();
    uint32_t now = clock.now();

    // a new door state is published at once; while the door moves,
    // the position at most every DOOR_PUBLISH_INTERVAL_MS
    bool stateChanged = doorState != lastDoorState;
    bool positionChanged = position != lastDoorPosition
                           && now - lastDoorPublishTime >= DOOR_PUBLISH_INTERVAL_MS;
    if (!stateChanged && !positionChanged && !force) {
        return;
    }

    Envelope env = newEnvelope(MessageType::DOOR);
    env.hangar.doorState = doorState;
    env.hangar.doorPosition = position;

    if (send(TOPIC_HANGAR_DOOR, env, true)) {
        lastDoorState = doorState;
        lastDoorPosition = position;
        lastDoorPublishTime = now;
    }
}

void CommTask::publishEnvironmentIfChanged(bool force) {
    float temperature = bb.getTemperature();
    uint8_t humidity = bb.getHumidity();
    bool safe = bb.isEnvOk();

    bool changed = temperature != lastTemperature   // exact compare is fine: same sensor value, same float
                   || humidity != lastHumidity
                   || safe != lastSafe;
    if (!changed && !force) {
        return;
    }

    Envelope env = newEnvelope(MessageType::ENVIRONMENT);
    env.hangar.temperature = temperature;
    env.hangar.humidity = humidity;
    env.hangar.safe = safe;

    if (send(TOPIC_HANGAR_ENVIRONMENT, env, true)) {
        lastTemperature = temperature;
        lastHumidity = humidity;
        lastSafe = safe;
    }
}

void CommTask::replyToCommand(uint32_t reqId, bool accepted, CmdRefusal reason) {
    Envelope env = newEnvelope(MessageType::CMD_REPLY);
    env.reqId = reqId;
    env.hangar.cmdReply.accepted = accepted;
    env.hangar.cmdReply.reason = reason;
    send(TOPIC_HANGAR_CMD_REPLY, env, false);
}

// ===========================================================================
// Helpers
// ===========================================================================

Envelope CommTask::newEnvelope(MessageType type) const {
    Envelope env;
    env.type = type;
    env.src = MessageSrc::HANGAR;
    env.ts = clock.now();
    return env;
}

// Not const: a CHALLENGE creates a new nonce in the Authenticator.
// If the publish fails and is retried, a new nonce is made: the one the drone
// finally receives is always the one the Authenticator remembers.
Envelope CommTask::toEnvelope(const OutgoingMessage& message) {
    MessageType type = MessageType::GRANTED;
    switch (message.type) {
        case OutgoingType::CHALLENGE: type = MessageType::CHALLENGE; break;
        case OutgoingType::GRANTED:   type = MessageType::GRANTED;   break;
        case OutgoingType::DENIED:    type = MessageType::DENIED;    break;
        case OutgoingType::CMD_REPLY: type = MessageType::CMD_REPLY; break;
    }

    Envelope env = newEnvelope(type);
    env.reqId = message.reqId;
    env.hangar.reason = message.reason;
    env.hangar.cmdReply.accepted = message.accepted;
    env.hangar.cmdReply.reason = message.refusal;

    if (message.type == OutgoingType::CHALLENGE) {
        authenticator.createChallenge(message.reqId, env.hangar.nonce);
    }
    return env;
}

const char* CommTask::topicFor(OutgoingType type) {
    if (type == OutgoingType::CMD_REPLY) {
        return TOPIC_HANGAR_CMD_REPLY;
    }
    return TOPIC_HANGAR_RESPONSE;
}

bool CommTask::send(const char* topic, const Envelope& env, bool retained) {
    char buffer[JSON_BUFFER_SIZE];
    if (!MessageCodec::encode(env, buffer, sizeof buffer)) {
        droppedMessages++;
        return false;
    }
    return mqttClient.publish(topic, buffer, retained);
}