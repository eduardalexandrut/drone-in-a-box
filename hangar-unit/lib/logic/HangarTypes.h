//
// Created by Eduard on 22/11/2026.
//

#ifndef DRONE_IN_A_BOX_HANGARTYPES_H
#define DRONE_IN_A_BOX_HANGARTYPES_H

enum class DoorCommand { OPEN_DOOR, CLOSE_DOOR };

enum class DoorState { CLOSING, CLOSED, OPENING, OPEN };

enum class HangarState
{
    IDLE, TAKEOFF_PREP, DEPARTURE, DRONE_OUT, AUTHENTICATING, LANDING_PREP,
    LANDING_WAIT, DENYING, ALARM
};

enum class DroneState
{
    UNKNOWN, // nothing received yet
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

enum class AlarmCause
{
    NONE,
    EMERGENCY_CLOSE,
    DEPARTURE_TIMEOUT,
    LANDING_TIMEOUT,
    DRONE_OFFLINE
};

enum class DenyReason
{
    NONE,
    BAD_WEATHER,
    ALARM_ACTIVE,
    DRONE_NOT_PRESENT,
    AUTH_FAILED,
    AUTH_TIMEOUT
};

#endif //DRONE_IN_A_BOX_HANGARTYPES_H