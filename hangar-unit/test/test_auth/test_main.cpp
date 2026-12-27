//
// Created by Eduard on 25/12/2026.
//

#include <unity.h>
#include <string.h>
#include "auth/Sha256.h"
#include "auth/HmacSha256.h"
#include "auth/Authenticator.h"

// Returns predictable "random" numbers: 1, 2, 3, ...
class FakeRandom : public IRandom {
public:
    uint32_t counter = 0;
    uint32_t next32() override { return ++counter; }
};

static FakeRandom* rng = nullptr;
static Authenticator* auth = nullptr;

static const uint8_t KEY[32] = {
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10,
    0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20
};

void setUp() {
    rng = new FakeRandom();
    auth = new Authenticator(KEY, sizeof KEY, "drone", *rng);
}

void tearDown() {
    delete auth;
    delete rng;
}

static void sha256Hex(const char* text, char out[65]) {
    Sha256 sha;
    uint8_t hash[32];
    sha.update(reinterpret_cast<const uint8_t*>(text), strlen(text));
    sha.finish(hash);
    toHex(hash, 32, out);
}

// ===========================================================================
// SHA-256: official test vectors (FIPS 180-4 examples)
// ===========================================================================

void test_sha256_empty() {
    char hex[65];
    sha256Hex("", hex);
    TEST_ASSERT_EQUAL_STRING("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", hex);
}

void test_sha256_abc() {
    char hex[65];
    sha256Hex("abc", hex);
    TEST_ASSERT_EQUAL_STRING("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", hex);
}

void test_sha256_two_blocks() {
    char hex[65];
    sha256Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", hex);
    TEST_ASSERT_EQUAL_STRING("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", hex);
}

void test_sha256_in_pieces_same_result() {
    Sha256 sha;
    uint8_t hash[32];
    char hex[65];
    sha.update(reinterpret_cast<const uint8_t*>("a"), 1);
    sha.update(reinterpret_cast<const uint8_t*>("bc"), 2);
    sha.finish(hash);
    toHex(hash, 32, hex);
    TEST_ASSERT_EQUAL_STRING("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", hex);
}

// ===========================================================================
// HMAC-SHA256: RFC 4231 test cases
// ===========================================================================

void test_hmac_rfc4231_case1() {
    uint8_t key[20];
    memset(key, 0x0b, sizeof key);
    const char* data = "Hi There";
    uint8_t mac[32];
    char hex[65];
    hmacSha256(key, sizeof key, reinterpret_cast<const uint8_t*>(data), strlen(data), mac);
    toHex(mac, 32, hex);
    TEST_ASSERT_EQUAL_STRING("b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7", hex);
}

void test_hmac_rfc4231_case2() {
    const char* key = "Jefe";
    const char* data = "what do ya want for nothing?";
    uint8_t mac[32];
    char hex[65];
    hmacSha256(reinterpret_cast<const uint8_t*>(key), strlen(key),
               reinterpret_cast<const uint8_t*>(data), strlen(data), mac);
    toHex(mac, 32, hex);
    TEST_ASSERT_EQUAL_STRING("5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", hex);
}

void test_hmac_rfc4231_case6_long_key() {
    uint8_t key[131];
    memset(key, 0xaa, sizeof key);
    const char* data = "Test Using Larger Than Block-Size Key - Hash Key First";
    uint8_t mac[32];
    char hex[65];
    hmacSha256(key, sizeof key, reinterpret_cast<const uint8_t*>(data), strlen(data), mac);
    toHex(mac, 32, hex);
    TEST_ASSERT_EQUAL_STRING("60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54", hex);
}

void test_constant_time_equals() {
    TEST_ASSERT_TRUE(constantTimeEquals("abcdef", "abcdef", 6));
    TEST_ASSERT_FALSE(constantTimeEquals("abcdef", "abcdeg", 6));
    TEST_ASSERT_FALSE(constantTimeEquals("abcdef", "xbcdef", 6));
}

// ===========================================================================
// Authenticator
// ===========================================================================

static void answerFor(const char* nonce, uint32_t reqId, char out[HMAC_HEX_SIZE]) {
    Authenticator::computeAnswer(KEY, sizeof KEY, nonce, "drone", reqId, out);
}

void test_nonce_is_32_lowercase_hex_chars() {
    char nonce[NONCE_HEX_SIZE];
    auth->createChallenge(1, nonce);
    TEST_ASSERT_EQUAL(32, (int)strlen(nonce));
    for (int i = 0; i < 32; i++) {
        TEST_ASSERT_TRUE((nonce[i] >= '0' && nonce[i] <= '9') || (nonce[i] >= 'a' && nonce[i] <= 'f'));
    }
    TEST_ASSERT_EQUAL_STRING("00000001000000020000000300000004", nonce);   // from FakeRandom
}

void test_every_challenge_has_a_new_nonce() {
    char first[NONCE_HEX_SIZE];
    char second[NONCE_HEX_SIZE];
    auth->createChallenge(1, first);
    auth->createChallenge(2, second);
    TEST_ASSERT_TRUE(strcmp(first, second) != 0);
}

void test_correct_answer_is_accepted() {
    char nonce[NONCE_HEX_SIZE];
    char answer[HMAC_HEX_SIZE];
    auth->createChallenge(3483, nonce);
    answerFor(nonce, 3483, answer);
    TEST_ASSERT_TRUE(auth->verify(3483, answer));
}

void test_answer_can_be_used_only_once() {
    char nonce[NONCE_HEX_SIZE];
    char answer[HMAC_HEX_SIZE];
    auth->createChallenge(7, nonce);
    answerFor(nonce, 7, answer);
    TEST_ASSERT_TRUE(auth->verify(7, answer));
    TEST_ASSERT_FALSE(auth->verify(7, answer));          // replay
}

void test_wrong_answer_is_refused_and_uses_up_the_nonce() {
    char nonce[NONCE_HEX_SIZE];
    char answer[HMAC_HEX_SIZE];
    auth->createChallenge(7, nonce);
    answerFor(nonce, 7, answer);
    char wrong[HMAC_HEX_SIZE];
    strcpy(wrong, answer);
    wrong[0] = (wrong[0] == 'a') ? 'b' : 'a';
    TEST_ASSERT_FALSE(auth->verify(7, wrong));
    TEST_ASSERT_FALSE(auth->verify(7, answer));          // no second attempt
}

void test_answer_for_old_nonce_is_refused() {
    char oldNonce[NONCE_HEX_SIZE];
    char newNonce[NONCE_HEX_SIZE];
    char oldAnswer[HMAC_HEX_SIZE];
    auth->createChallenge(9, oldNonce);
    answerFor(oldNonce, 9, oldAnswer);
    auth->createChallenge(9, newNonce);                  // new landing request, same id
    TEST_ASSERT_FALSE(auth->verify(9, oldAnswer));
}

void test_wrong_req_id_is_refused_but_challenge_stays() {
    char nonce[NONCE_HEX_SIZE];
    char answer[HMAC_HEX_SIZE];
    auth->createChallenge(10, nonce);
    answerFor(nonce, 10, answer);
    TEST_ASSERT_FALSE(auth->verify(11, answer));
    TEST_ASSERT_TRUE(auth->hasPendingChallenge());
    TEST_ASSERT_TRUE(auth->verify(10, answer));
}

void test_answer_computed_for_other_req_id_is_refused() {
    char nonce[NONCE_HEX_SIZE];
    char answer[HMAC_HEX_SIZE];
    auth->createChallenge(10, nonce);
    answerFor(nonce, 99, answer);                        // bound to another exchange
    TEST_ASSERT_FALSE(auth->verify(10, answer));
}

void test_answer_with_other_key_is_refused() {
    char nonce[NONCE_HEX_SIZE];
    char answer[HMAC_HEX_SIZE];
    uint8_t otherKey[32] = {};
    auth->createChallenge(5, nonce);
    Authenticator::computeAnswer(otherKey, sizeof otherKey, nonce, "drone", 5, answer);
    TEST_ASSERT_FALSE(auth->verify(5, answer));
}

void test_verify_without_challenge_is_refused() {
    TEST_ASSERT_FALSE(auth->verify(1, "0000000000000000000000000000000000000000000000000000000000000000"));
}

void test_short_or_null_answer_is_refused() {
    char nonce[NONCE_HEX_SIZE];
    auth->createChallenge(1, nonce);
    TEST_ASSERT_FALSE(auth->verify(1, "abc"));
    auth->createChallenge(1, nonce);
    TEST_ASSERT_FALSE(auth->verify(1, nullptr));
}

void test_answer_matches_protocol_example_format() {
    // the message is "<nonce>|<droneId>|<reqId>": same inputs, same answer, every time
    char a[HMAC_HEX_SIZE];
    char b[HMAC_HEX_SIZE];
    answerFor("4be1a09c37d2f5e8b06a1c9d2e7f4a31", 3483, a);
    answerFor("4be1a09c37d2f5e8b06a1c9d2e7f4a31", 3483, b);
    TEST_ASSERT_EQUAL_STRING(a, b);
    TEST_ASSERT_EQUAL(64, (int)strlen(a));

    // and it is exactly HMAC(key, that string)
    const char* message = "4be1a09c37d2f5e8b06a1c9d2e7f4a31|drone|3483";
    uint8_t mac[32];
    char expected[65];
    hmacSha256(KEY, sizeof KEY, reinterpret_cast<const uint8_t*>(message), strlen(message), mac);
    toHex(mac, 32, expected);
    TEST_ASSERT_EQUAL_STRING(expected, a);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_sha256_empty);
    RUN_TEST(test_sha256_abc);
    RUN_TEST(test_sha256_two_blocks);
    RUN_TEST(test_sha256_in_pieces_same_result);
    RUN_TEST(test_hmac_rfc4231_case1);
    RUN_TEST(test_hmac_rfc4231_case2);
    RUN_TEST(test_hmac_rfc4231_case6_long_key);
    RUN_TEST(test_constant_time_equals);
    RUN_TEST(test_nonce_is_32_lowercase_hex_chars);
    RUN_TEST(test_every_challenge_has_a_new_nonce);
    RUN_TEST(test_correct_answer_is_accepted);
    RUN_TEST(test_answer_can_be_used_only_once);
    RUN_TEST(test_wrong_answer_is_refused_and_uses_up_the_nonce);
    RUN_TEST(test_answer_for_old_nonce_is_refused);
    RUN_TEST(test_wrong_req_id_is_refused_but_challenge_stays);
    RUN_TEST(test_answer_computed_for_other_req_id_is_refused);
    RUN_TEST(test_answer_with_other_key_is_refused);
    RUN_TEST(test_verify_without_challenge_is_refused);
    RUN_TEST(test_short_or_null_answer_is_refused);
    RUN_TEST(test_answer_matches_protocol_example_format);
    return UNITY_END();
}
