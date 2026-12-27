//
// Created by aedua on 12/3/2026.
//

#ifndef DRONE_IN_A_BOX_ENVELOPE_H
#define DRONE_IN_A_BOX_ENVELOPE_H
#include <cstdint>

#include "HangarTypes.h"

enum class MessageSrc
{
    DRONE,
    HANGAR,
    CONTROL_UNIT
};

// inline const char* toString(MessageSrc s) {
//     switch (s) {
//     case MessageSrc::DRONE:       return "DRONE";
//     case MessageSrc::HANGAR:       return "HANGAR";
//     case MessageSrc::CONTROL_UNIT: return "CONTROL_UNIT";
//     }
//     return "?";
// }

enum class MessageType
{

    DOOR,
    ENVIRONMENT,
    TELEMETRY,
    STATE,
    STATUS,
    TAKEOFF_REQ,
    LANDING_REQ,
    AUTH_RESPONSE,
    CHALLENGE,
    GRANTED,
    DENIED,
    CMD,
    CMD_REPLY

};

// Operator commands sent by the control unit on dib/cmd/<device>
// (not called "Command": that name is already used by the serial CommandParser)
enum class OperatorCommand { START_MISSION, RECALL, EMERGENCY_CLOSE, RESET_ALARM };

// Why a command was refused (in CMD_REPLY)
enum class CmdRefusal { NONE, INVALID_STATE, BATTERY_LOW, CAUSE_NOT_CLEARED };

// Sizes of the hex strings, +1 for the final '\0'
static const int NONCE_HEX_SIZE = 32 + 1;   // 16 bytes
static const int HMAC_HEX_SIZE = 64 + 1;    // 32 bytes (SHA-256)

// Reply to an operator command: used by both hangar and drone
struct CmdReplyData {
    bool accepted = false;
    CmdRefusal reason = CmdRefusal::NONE;
};

// Everything the HANGAR publishes
struct HangarData {
    // STATE (dib/hangar/state)
    HangarState state = HangarState::IDLE;
    AlarmCause cause = AlarmCause::NONE;   // only in ALARM
    bool droneDetected = false;

    // DOOR (dib/hangar/door)
    DoorState doorState = DoorState::CLOSED;
    uint8_t doorPosition = 0;              // 0..100 %

    // ENVIRONMENT (dib/hangar/environment)
    float temperature = 0.0f;              // degrees Celsius
    uint8_t humidity = 0;                  // %
    bool safe = false;

    // CHALLENGE (dib/hangar/response)
    char nonce[NONCE_HEX_SIZE] = {};

    // DENIED (dib/hangar/response)
    DenyReason reason = DenyReason::NONE;

    // CMD_REPLY (dib/hangar/cmd-reply)
    CmdReplyData cmdReply;
};

// Everything the DRONE publishes
struct DroneData {
    // STATE (dib/drone/state)
    DroneState state = DroneState::UNKNOWN;

    // TELEMETRY (dib/drone/telemetry)
    uint8_t battery = 0;                   // %
    bool charging = false;
    float speed = 0.0f;                    // m/s
    float acceleration = 0.0f;             // m/s^2
    float altitude = 0.0f;                 // m
    float groundDistance = 0.0f;           // m
    float distanceFromHangar = 0.0f;       // m
    float roll = 0.0f;                     // degrees
    float pitch = 0.0f;                    // degrees
    uint8_t progress = 0;                  // %
    uint8_t segment = 0;
    uint8_t segments = 0;
    bool hasError = false;                 // false = "error": null
    int16_t errorCode = 0;

    // AUTH_RESPONSE (dib/drone/request)
    char hmac[HMAC_HEX_SIZE] = {};

    // CMD_REPLY (dib/drone/cmd-reply)
    CmdReplyData cmdReply;
};

// Everything the CONTROL UNIT publishes
struct ControlUnitData {
    // CMD (dib/cmd/drone, dib/cmd/hangar)
    OperatorCommand command = OperatorCommand::RESET_ALARM;
};

// STATUS is the same for every device
struct StatusData {
    bool online = false;
};

// ---------------------------------------------------------------------------
// The envelope
// ---------------------------------------------------------------------------

struct Envelope {
    uint32_t v = 1;
    MessageType type = MessageType::STATE;
    MessageSrc src = MessageSrc::HANGAR;
    uint32_t ts = 0;          // sender's uptime in ms
    uint32_t reqId = 0;       // only requests, responses, commands, replies

    // only the part matching `src` and `type` is meaningful
    HangarData hangar;
    DroneData drone;
    ControlUnitData controlUnit;
    StatusData status;
};

#endif //DRONE_IN_A_BOX_ENVELOPE_H
