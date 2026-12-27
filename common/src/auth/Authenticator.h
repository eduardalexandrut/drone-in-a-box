#ifndef DRONE_IN_A_BOX_AUTHENTICATOR_H
#define DRONE_IN_A_BOX_AUTHENTICATOR_H

#include <stddef.h>
#include <stdint.h>
#include "auth/IRandom.h"
#include "codec/Envelope.h"          // NONCE_HEX_SIZE, HMAC_HEX_SIZE

// Challenge-response authentication of the drone (protocol: "Authentication handshake").
//
//   1. createChallenge(): new random nonce for this reqId, sent in the CHALLENGE
//   2. the drone answers HMAC-SHA256(key, "<nonce>|<droneId>|<reqId>") in hex
//   3. verify(): computes the same HMAC and compares in constant time
//
// Each nonce allows ONE attempt: after verify() it is forgotten, so a captured
// answer cannot be replayed (EC-8).
class Authenticator {
public:
    static const int NONCE_BYTES = 16;

    // key: the shared secret (secrets.h). The key is not copied: it must live as long as this object.
    Authenticator(const uint8_t* key, size_t keyLength, const char* droneId, IRandom& random);

    // Generates and remembers a new nonce for reqId; writes it as hex into nonceHex.
    void createChallenge(uint32_t reqId, char nonceHex[NONCE_HEX_SIZE]);

    // true if hmacHex is the right answer to the current challenge of reqId.
    // A wrong reqId is refused but does NOT use up the challenge (it was not meant for it).
    bool verify(uint32_t reqId, const char* hmacHex);

    bool hasPendingChallenge() const { return pending; }

    // The HMAC both sides compute. Public and static: the drone uses the same function.
    static void computeAnswer(const uint8_t* key, size_t keyLength,
                              const char* nonceHex, const char* droneId, uint32_t reqId,
                              char hmacHex[HMAC_HEX_SIZE]);

private:
    const uint8_t* key;
    size_t keyLength;
    const char* droneId;
    IRandom& random;

    bool pending = false;
    uint32_t challengeReqId = 0;
    char nonce[NONCE_HEX_SIZE] = {};
};

#endif //DRONE_IN_A_BOX_AUTHENTICATOR_H
