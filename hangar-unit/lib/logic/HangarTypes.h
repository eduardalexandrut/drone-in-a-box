//
// Created by Eduard on 22/11/2026.
//

#ifndef DRONE_IN_A_BOX_HANGARTYPES_H
#define DRONE_IN_A_BOX_HANGARTYPES_H
#pragma once

enum DoorCommand { OPEN_DOOR, CLOSE_DOOR };
enum DoorState { CLOSING, CLOSED, OPENING, OPEN };
enum HangarState {
    IDLE, TAKEOFF_PREP, DEPARTURE, DRONE_OUT, AUTHENTICATING, LANDING_PREP,
    LANDING_WAIT, DENYING, ALARM
};
enum class DroneState {
    UNKNOWN,        // nothing received yet
    AT_REST,
    TAKEOFF_REQ,
    LEAVING,
    IN_MISSION,
    RETURNING,
    LANDING_REQ,
    AUTH_RESPONSE,
    HOLDING,
    LANDING,
    EMERGENCY
};

enum class AlarmCause {
    NONE,
    EMERGENCY_CLOSE,
    DEPARTURE_TIMEOUT,
    LANDING_TIMEOUT,
    DRONE_OFFLINE
};

enum class DenialReason
{
    NONE,
   BAD_WEATHER,
   DRONE_NOT_PRESENT,
   AUTH_FAILED,
   AUTH_TIMEOUT
};

inline const char* toString(DroneState s) {
    switch (s) {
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
inline const char* toString( DoorState doorState ) {
    switch( doorState ) {
        case DoorState::CLOSING:
            return "CLOSING";
        case DoorState::OPEN:
            return "OPEN";
        case DoorState::CLOSED:
            return "CLOSED";
        case DoorState::OPENING:
            return "OPENING";
    }
    return "?";
};

inline const char* toString( HangarState hangarState ) {
    switch( hangarState ) {
        case HangarState::IDLE:
            return "IDLE";
        case HangarState::TAKEOFF_PREP:
            return "TAKEOFF_PREP";
        case HangarState::DEPARTURE:
            return "DEPARTURE";
        case HangarState::DRONE_OUT:
            return "DRONE_OUT";
        case HangarState::AUTHENTICATING:
            return "AUTHENTICATING";
        case HangarState::LANDING_PREP:
            return "LANDING_PREP";
        case HangarState::LANDING_WAIT:
            return "LANDING_WAIT";
        case HangarState::DENYING:
            return "DENYING";
        case HangarState::ALARM:
            return "ALARM";
    }
    return "?";
}

#endif //DRONE_IN_A_BOX_HANGARTYPES_H
