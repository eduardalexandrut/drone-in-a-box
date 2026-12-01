//
// Created by aedua on 12/1/2026.
//

#ifndef DRONE_IN_A_BOX_REQUEST_H
#define DRONE_IN_A_BOX_REQUEST_H
#include <stdint.h>

enum RequestType
{
    TAKEOFF_REQ,
    LANDING_REQ,
};

struct Request
{
    RequestType type;
    uint32_t reqId = 0;
};
#endif //DRONE_IN_A_BOX_REQUEST_H
