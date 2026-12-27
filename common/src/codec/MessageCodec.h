//
// Created by aedua on 12/3/2026.
//

#ifndef DRONE_IN_A_BOX_MESSAGECODEC_H
#define DRONE_IN_A_BOX_MESSAGECODEC_H
#include "codec/Envelope.h"
#include <stddef.h>      // size_t

// Converts an Envelope to the JSON of the protocol and back.
class MessageCodec {
public:
    static const uint32_t PROTOCOL_VERSION = 1;

    // Returns false if the buffer is too small: nothing usable is written.
    static bool encode(const Envelope& in, char* buffer, size_t size);

    // Returns false if the JSON is malformed, the version is unknown,
    // or a required field is missing or wrong. `out` is then not meaningful.
    static bool decode(const char* json, size_t length, Envelope& out);

    // true for the types that carry a reqId (requests, responses, commands, replies)
    static bool hasReqId(MessageType type);
};

#endif //DRONE_IN_A_BOX_MESSAGECODEC_H
