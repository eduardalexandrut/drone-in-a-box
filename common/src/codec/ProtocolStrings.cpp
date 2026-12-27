//
// Created by aedua on 12/3/2026.
//

#include "codec/ProtocolStrings.h"
#include <string.h>

// ---------------------------------------------------------------------------
// enum -> string
// ---------------------------------------------------------------------------

const char* toString(MessageType value) {
    switch (value) {
        case MessageType::STATE:         return "STATE";
        case MessageType::STATUS:        return "STATUS";
        case MessageType::DOOR:          return "DOOR";
        case MessageType::ENVIRONMENT:   return "ENVIRONMENT";
        case MessageType::TELEMETRY:     return "TELEMETRY";
        case MessageType::TAKEOFF_REQ:   return "TAKEOFF_REQ";
        case MessageType::LANDING_REQ:   return "LANDING_REQ";
        case MessageType::AUTH_RESPONSE: return "AUTH_RESPONSE";
        case MessageType::CHALLENGE:     return "CHALLENGE";
        case MessageType::GRANTED:       return "GRANTED";
        case MessageType::DENIED:        return "DENIED";
        case MessageType::CMD:           return "CMD";
        case MessageType::CMD_REPLY:     return "CMD_REPLY";
    }
    return "?";
}

const char* toString(MessageSrc value) {
    switch (value) {
        case MessageSrc::DRONE:        return "drone";
        case MessageSrc::HANGAR:       return "hangar";
        case MessageSrc::CONTROL_UNIT: return "controlunit";
    }
    return "?";
}

const char* toString(HangarState value) {
    switch (value) {
        case HangarState::IDLE:           return "IDLE";
        case HangarState::TAKEOFF_PREP:   return "TAKEOFF_PREP";
        case HangarState::DEPARTURE:      return "DEPARTURE";
        case HangarState::DRONE_OUT:      return "DRONE_OUT";
        case HangarState::AUTHENTICATING: return "AUTHENTICATING";
        case HangarState::LANDING_PREP:   return "LANDING_PREP";
        case HangarState::LANDING_WAIT:   return "LANDING_WAIT";
        case HangarState::DENYING:        return "DENYING";
        case HangarState::ALARM:          return "ALARM";
    }
    return "?";
}

const char* toString(DroneState value) {
    switch (value) {
        case DroneState::UNKNOWN:       return "UNKNOWN";
        case DroneState::AT_REST:       return "AT_REST";
        case DroneState::TAKEOFF_REQ:   return "TAKEOFF_REQ";
        case DroneState::LEAVING:       return "LEAVING";
        case DroneState::IN_MISSION:    return "IN_MISSION";
        case DroneState::RETURNING:     return "RETURNING";
        case DroneState::LANDING_REQ:   return "LANDING_REQ";
        case DroneState::AUTH_RESPONSE: return "AUTH_RESPONSE";
        case DroneState::HOLDING:       return "HOLDING";
        case DroneState::LANDING:       return "LANDING";
        case DroneState::EMERGENCY:     return "EMERGENCY";
    }
    return "?";
}

const char* toString(DoorState value) {
    switch (value) {
        case DoorState::CLOSED:  return "CLOSED";
        case DoorState::OPENING: return "OPENING";
        case DoorState::OPEN:    return "OPEN";
        case DoorState::CLOSING: return "CLOSING";
    }
    return "?";
}

const char* toString(AlarmCause value) {
    switch (value) {
        case AlarmCause::NONE:              return "NONE";
        case AlarmCause::EMERGENCY_CLOSE:   return "EMERGENCY_CLOSE";
        case AlarmCause::DEPARTURE_TIMEOUT: return "DEPARTURE_TIMEOUT";
        case AlarmCause::LANDING_TIMEOUT:   return "LANDING_TIMEOUT";
        case AlarmCause::DRONE_OFFLINE:     return "DRONE_OFFLINE";
    }
    return "?";
}

const char* toString(DenyReason value) {
    switch (value) {
        case DenyReason::NONE:              return "NONE";
        case DenyReason::BAD_WEATHER:       return "BAD_WEATHER";
        case DenyReason::ALARM_ACTIVE:      return "ALARM_ACTIVE";
        case DenyReason::DRONE_NOT_PRESENT: return "DRONE_NOT_PRESENT";
        case DenyReason::AUTH_FAILED:       return "AUTH_FAILED";
        case DenyReason::AUTH_TIMEOUT:      return "AUTH_TIMEOUT";
    }
    return "?";
}

const char* toString(OperatorCommand value) {
    switch (value) {
        case OperatorCommand::START_MISSION:   return "START_MISSION";
        case OperatorCommand::RECALL:          return "RECALL";
        case OperatorCommand::EMERGENCY_CLOSE: return "EMERGENCY_CLOSE";
        case OperatorCommand::RESET_ALARM:     return "RESET_ALARM";
    }
    return "?";
}

const char* toString(CmdRefusal value) {
    switch (value) {
        case CmdRefusal::NONE:              return "NONE";
        case CmdRefusal::INVALID_STATE:     return "INVALID_STATE";
        case CmdRefusal::BATTERY_LOW:       return "BATTERY_LOW";
        case CmdRefusal::CAUSE_NOT_CLEARED: return "CAUSE_NOT_CLEARED";
    }
    return "?";
}

// ---------------------------------------------------------------------------
// string -> enum
// ---------------------------------------------------------------------------

// Tries every value from the first (0) to `last` and compares its name.
// Works because our enums have no explicit numbers: 0, 1, 2, ... in order.
// If you add a value AFTER the current last one, update `last` below.
template <typename E>
static bool parseEnum(const char* text, E last, E& out) {
    if (text == nullptr) {
        return false;
    }
    for (int i = 0; i <= static_cast<int>(last); i++) {
        E candidate = static_cast<E>(i);
        if (strcmp(text, toString(candidate)) == 0) {
            out = candidate;
            return true;
        }
    }
    return false;
}

bool parse(const char* text, MessageType& out)     { return parseEnum(text, MessageType::CMD_REPLY, out); }
bool parse(const char* text, MessageSrc& out)      { return parseEnum(text, MessageSrc::CONTROL_UNIT, out); }
bool parse(const char* text, HangarState& out)     { return parseEnum(text, HangarState::ALARM, out); }
bool parse(const char* text, DroneState& out)      { return parseEnum(text, DroneState::EMERGENCY, out); }
bool parse(const char* text, DoorState& out)       { return parseEnum(text, DoorState::OPEN, out); }
bool parse(const char* text, AlarmCause& out)      { return parseEnum(text, AlarmCause::DRONE_OFFLINE, out); }
bool parse(const char* text, DenyReason& out)      { return parseEnum(text, DenyReason::AUTH_TIMEOUT, out); }
bool parse(const char* text, OperatorCommand& out) { return parseEnum(text, OperatorCommand::RESET_ALARM, out); }
bool parse(const char* text, CmdRefusal& out)      { return parseEnum(text, CmdRefusal::CAUSE_NOT_CLEARED, out); }