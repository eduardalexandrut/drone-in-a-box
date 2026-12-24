//
// Created by Eduard on 25/12/2026.
//

#ifndef DRONE_IN_A_BOX_AUTHRESPONSE_H
#define DRONE_IN_A_BOX_AUTHRESPONSE_H
#include <cstdint>

// The drone's answer to the authentication challenge, already checked:
// CommTask asks the Authenticator to verify the HMAC and posts only the verdict.
// The controller decides what to do with it (land, or deny with AUTH_FAILED).
struct AuthResponse {
    uint32_t reqId = 0;
    bool valid = false;
};

#endif //DRONE_IN_A_BOX_AUTHRESPONSE_H
