//
// Created by Eduard on 25/12/2026.
//

#ifndef DRONE_IN_A_BOX_RESETREQUEST_H
#define DRONE_IN_A_BOX_RESETREQUEST_H

#include <stdint.h>

// A request to leave the ALARM state.
// From the badge (BadgeTask) or from the operator's RESET_ALARM command (CommTask).
struct ResetRequest {
    bool fromOperator = false;   // true: the controller must answer with a CMD_REPLY
    uint32_t reqId = 0;          // reqId of the operator's command (only if fromOperator)
};

#endif //DRONE_IN_A_BOX_RESETREQUEST_H
