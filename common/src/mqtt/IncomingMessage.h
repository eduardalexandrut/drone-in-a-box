//
// Created by aedua on 12/4/2026.
//

#ifndef DRONE_IN_A_BOX_INCOMINGMESSAGE_H
#define DRONE_IN_A_BOX_INCOMINGMESSAGE_H

#include <stddef.h>

// A message as received from the broker: raw topic and payload, not decoded.
struct IncomingMessage {
    static const int TOPIC_SIZE = 48;
    static const int PAYLOAD_SIZE = 256;

    char topic[TOPIC_SIZE] = {};       // always '\0'-terminated
    char payload[PAYLOAD_SIZE] = {};   // the bytes received
    size_t length = 0;                 // how many bytes of payload are valid
};

#endif //DRONE_IN_A_BOX_INCOMINGMESSAGE_H
