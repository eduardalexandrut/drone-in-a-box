//
// Created by aedua on 12/3/2026.
//

#ifndef DRONE_IN_A_BOX_PROTOCOLSTRINGS_H
#define DRONE_IN_A_BOX_PROTOCOLSTRINGS_H


#include "codec/Envelope.h"
#include "ProtocolTypes.h"

// Conversions between enums and the exact strings used in the JSON protocol.
//
// toString(value)        enum -> string   (never fails)
// parse(text, out)       string -> enum   (false if the text is unknown)
//
// Same function name for every enum: the compiler picks the right one
// from the type of the argument (overloading, as in Java).

const char* toString(MessageType value);
const char* toString(MessageSrc value);
const char* toString(HangarState value);
const char* toString(DroneState value);
const char* toString(DoorState value);
const char* toString(AlarmCause value);
const char* toString(DenyReason value);
const char* toString(OperatorCommand value);
const char* toString(CmdRefusal value);

bool parse(const char* text, MessageType& out);
bool parse(const char* text, MessageSrc& out);
bool parse(const char* text, HangarState& out);
bool parse(const char* text, DroneState& out);
bool parse(const char* text, DoorState& out);
bool parse(const char* text, AlarmCause& out);
bool parse(const char* text, DenyReason& out);
bool parse(const char* text, OperatorCommand& out);
bool parse(const char* text, CmdRefusal& out);

#endif //DRONE_IN_A_BOX_PROTOCOLSTRINGS_H
