//
// Created by aedua on 12/3/2026.
//

#ifndef DRONE_IN_A_BOX_AUTHRESPONSE_H
#define DRONE_IN_A_BOX_AUTHRESPONSE_H
#include <cstdint>

// The drone's answer to the authentication challenge.
// For now `valid` is decided by whoever posts the event (the serial command
// "auth <reqId> ok|bad"). With the Authenticator, the event will carry the
// HMAC, and the controller will verify it.
struct AuthResponse
{
    uint32_t reqId = 0;
    bool valid = false;
};
#endif //DRONE_IN_A_BOX_AUTHRESPONSE_H
