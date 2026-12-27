//
// Created by aedua on 12/2/2026.
//

#ifndef DRONE_IN_A_BOX_OUTGOINGMESSAGE_H
#define DRONE_IN_A_BOX_OUTGOINGMESSAGE_H
#include <stdint.h>

#include "codec/Envelope.h"
#include "HangarTypes.h"


enum class OutgoingType
{
    CHALLENGE,
    GRANTED,
    DENIED,
    CMD_REPLY
};

struct OutgoingMessage
{
    OutgoingType type = OutgoingType::GRANTED;
    uint32_t reqId = 0;
    DenyReason reason = DenyReason::NONE;   // only for DENIED
    bool accepted = false;                  // only for CMD_REPLY
    CmdRefusal refusal = CmdRefusal::NONE;  // only for CMD__REPLY, if not accepted
};

#endif //DRONE_IN_A_BOX_OUTGOINGMESSAGE_H
