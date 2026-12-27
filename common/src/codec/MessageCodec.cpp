//
// Created by aedua on 12/3/2026.
//
// Each reader returns false if the field is missing or has the wrong type.
#include "codec/MessageCodec.h"
#include <ArduinoJson.h>
#include <string.h>
#include "codec/ProtocolStrings.h"
#include <cstdio>

static bool decodeData(JsonVariantConst data, Envelope& out);

static bool readBool(JsonVariantConst object, const char* key, bool& out) {
    JsonVariantConst value = object[key];
    if (!value.is<bool>()) return false;
    out = value.as<bool>();
    return true;
}

static bool readFloat(JsonVariantConst object, const char* key, float& out) {
    JsonVariantConst value = object[key];
    if (!value.is<float>()) return false;      // also true for integers, e.g. 30
    out = value.as<float>();
    return true;
}

static bool readUint8(JsonVariantConst object, const char* key, uint8_t& out) {
    JsonVariantConst value = object[key];
    if (!value.is<uint8_t>()) return false;    // false also if out of 0..255
    out = value.as<uint8_t>();
    return true;
}

static bool readUint32(JsonVariantConst object, const char* key, uint32_t& out) {
    JsonVariantConst value = object[key];
    if (!value.is<uint32_t>()) return false;
    out = value.as<uint32_t>();
    return true;
}

// Reads a string field and converts it with the matching parse() overload
template <typename E>
static bool readEnum(JsonVariantConst object, const char* key, E& out) {
    return parse(object[key].as<const char*>(), out);
}

// Copies a hex string that must have exactly `length` characters
static bool readHex(JsonVariantConst object, const char* key, char* out, size_t length) {
    const char* text = object[key].as<const char*>();
    if (text == nullptr || strlen(text) != length) return false;
    memcpy(out, text, length);
    out[length] = '\0';
    return true;
}

// The CMD_REPLY data lives in the part of the sender
static const CmdReplyData& cmdReplyOf(const Envelope& e) {
    return e.src == MessageSrc::DRONE ? e.drone.cmdReply : e.hangar.cmdReply;
}

static CmdReplyData& cmdReplyOf(Envelope& e) {
    return e.src == MessageSrc::DRONE ? e.drone.cmdReply : e.hangar.cmdReply;
}

// ===========================================================================
// encode
// ===========================================================================

// Fills "data" according to the message type. Types without data add nothing.
static void encodeData(const Envelope& in, JsonDocument& doc) {
    switch (in.type) {
        case MessageType::STATE: {
            JsonObject data = doc["data"].to<JsonObject>();
            if (in.src == MessageSrc::DRONE) {
                data["state"] = toString(in.drone.state);
            } else {
                data["state"] = toString(in.hangar.state);
                if (in.hangar.state == HangarState::ALARM) {
                    data["cause"] = toString(in.hangar.cause);
                }
                data["droneDetected"] = in.hangar.droneDetected;
            }
            break;
        }
        case MessageType::STATUS: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["online"] = in.status.online;
            break;
        }
        case MessageType::DOOR: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["state"] = toString(in.hangar.doorState);
            data["position"] = in.hangar.doorPosition;
            break;
        }
        case MessageType::ENVIRONMENT: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["temperature"] = in.hangar.temperature;
            data["humidity"] = in.hangar.humidity;
            data["safe"] = in.hangar.safe;
            break;
        }
        case MessageType::TELEMETRY: {
            const DroneData& d = in.drone;
            JsonObject data = doc["data"].to<JsonObject>();
            data["battery"] = d.battery;
            data["charging"] = d.charging;
            data["speed"] = d.speed;
            data["acceleration"] = d.acceleration;
            data["altitude"] = d.altitude;
            data["groundDistance"] = d.groundDistance;
            data["distanceFromHangar"] = d.distanceFromHangar;
            data["roll"] = d.roll;
            data["pitch"] = d.pitch;
            data["progress"] = d.progress;
            data["segment"] = d.segment;
            data["segments"] = d.segments;
            if (d.hasError) {
                data["error"] = d.errorCode;
            } else {
                data["error"] = nullptr;           // "error": null
            }
            break;
        }
        case MessageType::AUTH_RESPONSE: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["hmac"] = in.drone.hmac;
            break;
        }
        case MessageType::CHALLENGE: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["nonce"] = in.hangar.nonce;
            break;
        }
        case MessageType::DENIED: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["reason"] = toString(in.hangar.reason);
            break;
        }
        case MessageType::CMD: {
            JsonObject data = doc["data"].to<JsonObject>();
            data["command"] = toString(in.controlUnit.command);
            break;
        }
        case MessageType::CMD_REPLY: {
            const CmdReplyData& reply = cmdReplyOf(in);
            JsonObject data = doc["data"].to<JsonObject>();
            data["accepted"] = reply.accepted;
            if (!reply.accepted) {
                data["reason"] = toString(reply.reason);
            }
            break;
        }
        case MessageType::TAKEOFF_REQ:
        case MessageType::LANDING_REQ:
        case MessageType::GRANTED:
            break;                                  // no "data"
    }
}

bool MessageCodec::encode(const Envelope& in, char* buffer, size_t size) {
    JsonDocument doc;

    doc["v"] = in.v;
    doc["type"] = toString(in.type);
    doc["src"] = toString(in.src);
    doc["ts"] = in.ts;
    if (hasReqId(in.type)) {
        doc["reqId"] = in.reqId;
    }
    encodeData(in, doc);

    if (doc.overflowed()) {
        return false;                               // out of memory while building
    }
    if (measureJson(doc) + 1 > size) {              // +1 for the final '\0'
        return false;
    }
    serializeJson(doc, buffer, size);
    return true;
}

// ===========================================================================
// decode
// ===========================================================================

// Reads "data" according to the message type. false if a required field is wrong.
bool MessageCodec::decode(const char* json, size_t length, Envelope& out) {
    out = Envelope();                               // start from the defaults

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, json, length);
    if (error) {
        return false;                               // malformed JSON
    }
    JsonVariantConst root = doc.as<JsonVariantConst>();

    if (!readUint32(root, "v", out.v) || out.v != PROTOCOL_VERSION) {
        return false;
    }
    if (!readEnum(root, "type", out.type)) return false;
    if (!readEnum(root, "src", out.src)) return false;
    if (!readUint32(root, "ts", out.ts)) return false;

    if (hasReqId(out.type) && !readUint32(root, "reqId", out.reqId)) {
        return false;
    }

    return decodeData(root["data"], out);
}

static bool decodeData(JsonVariantConst data, Envelope& out) {
    switch (out.type) {
        case MessageType::STATE:
            if (out.src == MessageSrc::DRONE) {
                return readEnum(data, "state", out.drone.state);
            }
            if (!readEnum(data, "state", out.hangar.state)) return false;
            if (!readBool(data, "droneDetected", out.hangar.droneDetected)) return false;
            if (out.hangar.state == HangarState::ALARM) {
                return readEnum(data, "cause", out.hangar.cause);   // required only in ALARM
            }
            return true;

        case MessageType::STATUS:
            return readBool(data, "online", out.status.online);

        case MessageType::DOOR:
            return readEnum(data, "state", out.hangar.doorState)
                && readUint8(data, "position", out.hangar.doorPosition);

        case MessageType::ENVIRONMENT:
            return readFloat(data, "temperature", out.hangar.temperature)
                && readUint8(data, "humidity", out.hangar.humidity)
                && readBool(data, "safe", out.hangar.safe);

        case MessageType::TELEMETRY: {
            DroneData& d = out.drone;
            bool ok = readUint8(data, "battery", d.battery)
                   && readBool(data, "charging", d.charging)
                   && readFloat(data, "speed", d.speed)
                   && readFloat(data, "acceleration", d.acceleration)
                   && readFloat(data, "altitude", d.altitude)
                   && readFloat(data, "groundDistance", d.groundDistance)
                   && readFloat(data, "distanceFromHangar", d.distanceFromHangar)
                   && readFloat(data, "roll", d.roll)
                   && readFloat(data, "pitch", d.pitch)
                   && readUint8(data, "progress", d.progress)
                   && readUint8(data, "segment", d.segment)
                   && readUint8(data, "segments", d.segments);
            if (!ok) return false;

            JsonVariantConst error = data["error"];
            if (error.isNull()) {                   // null or missing
                d.hasError = false;
                return true;
            }
            if (!error.is<int16_t>()) return false;
            d.hasError = true;
            d.errorCode = error.as<int16_t>();
            return true;
        }

        case MessageType::AUTH_RESPONSE:
            return readHex(data, "hmac", out.drone.hmac, HMAC_HEX_SIZE - 1);

        case MessageType::CHALLENGE:
            return readHex(data, "nonce", out.hangar.nonce, NONCE_HEX_SIZE - 1);

        case MessageType::DENIED:
            return readEnum(data, "reason", out.hangar.reason);

        case MessageType::CMD:
            return readEnum(data, "command", out.controlUnit.command);

        case MessageType::CMD_REPLY: {
            CmdReplyData& reply = cmdReplyOf(out);
            if (!readBool(data, "accepted", reply.accepted)) return false;
            if (!reply.accepted) {
                return readEnum(data, "reason", reply.reason);  // required only if refused
            }
            return true;
        }

        case MessageType::TAKEOFF_REQ:
        case MessageType::LANDING_REQ:
        case MessageType::GRANTED:
            return true;                            // no "data"
    }
    return false;
}

// ===========================================================================

bool MessageCodec::hasReqId(MessageType type) {
    switch (type) {
        case MessageType::TAKEOFF_REQ:
        case MessageType::LANDING_REQ:
        case MessageType::AUTH_RESPONSE:
        case MessageType::CHALLENGE:
        case MessageType::GRANTED:
        case MessageType::DENIED:
        case MessageType::CMD:
        case MessageType::CMD_REPLY:
            return true;
        default:
            return false;
    }
}