//
// Created by aedua on 12/2/2026.
//

#ifndef DRONE_IN_A_BOX_OUTGOINGMESSAGE_H
#define DRONE_IN_A_BOX_OUTGOINGMESSAGE_H
#include <stdint.h>
#include "HangarTypes.h"


enum class OutgoingType
{
    CHALLENGE,
    GRANTED,
    DENIED
};

struct OutgoingMessage
{
    OutgoingType type = OutgoingType::GRANTED;
    uint32_t reqId = 0;
    DenialReason reason = DenialReason::NONE;   // only for DENIED
};

#endif //DRONE_IN_A_BOX_OUTGOINGMESSAGE_H
