//
// Created by aedua on 12/3/2026.
//
#include <unity.h>
#include <string.h>
#include "codec/MessageCodec.h"
#include "codec/ProtocolStrings.h"
#include  <cstdio>

void setUp() {}
void tearDown() {}

static char buffer[512];
static Envelope env;

// decode helper: the payload is passed with its length, like MQTT does
static bool decode(const char* json) {
    return MessageCodec::decode(json, strlen(json), env);
}

static const char* HMAC = "9f2c000000000000000000000000000000000000000000000000000000e71a00";
static const char* NONCE = "4be1a09c37d2f5e8b06a1c9d2e7f4a31";

// ===========================================================================
// ProtocolStrings
// ===========================================================================

void test_src_strings_match_protocol() {
    TEST_ASSERT_EQUAL_STRING("drone", toString(MessageSrc::DRONE));
    TEST_ASSERT_EQUAL_STRING("hangar", toString(MessageSrc::HANGAR));
    TEST_ASSERT_EQUAL_STRING("controlunit", toString(MessageSrc::CONTROL_UNIT));
}

void test_parse_every_hangar_state_back() {
    for (int i = 0; i <= static_cast<int>(HangarState::ALARM); i++) {
        HangarState original = static_cast<HangarState>(i);
        HangarState parsed = HangarState::IDLE;
        TEST_ASSERT_TRUE(parse(toString(original), parsed));
        TEST_ASSERT_EQUAL(original, parsed);
    }
}

void test_parse_every_message_type_back() {
    for (int i = 0; i <= static_cast<int>(MessageType::CMD_REPLY); i++) {
        MessageType original = static_cast<MessageType>(i);
        MessageType parsed = MessageType::STATE;
        TEST_ASSERT_TRUE(parse(toString(original), parsed));
        TEST_ASSERT_EQUAL(original, parsed);
    }
}

void test_parse_unknown_or_null_fails() {
    DroneState s;
    TEST_ASSERT_FALSE(parse("FLYING", s));
    TEST_ASSERT_FALSE(parse("at_rest", s));     // case matters
    TEST_ASSERT_FALSE(parse(nullptr, s));
}

// ===========================================================================
// decode: what the hangar receives
// ===========================================================================

void test_decode_takeoff_request() {
    TEST_ASSERT_TRUE(decode(R"({"v":1,"type":"TAKEOFF_REQ","src":"drone","ts":128450,"reqId":3482})"));
    TEST_ASSERT_EQUAL(MessageType::TAKEOFF_REQ, env.type);
    TEST_ASSERT_EQUAL(MessageSrc::DRONE, env.src);
    TEST_ASSERT_EQUAL_UINT32(128450, env.ts);
    TEST_ASSERT_EQUAL_UINT32(3482, env.reqId);
}

void test_decode_landing_request() {
    TEST_ASSERT_TRUE(decode(R"({"v":1,"type":"LANDING_REQ","src":"drone","ts":412900,"reqId":3483})"));
    TEST_ASSERT_EQUAL(MessageType::LANDING_REQ, env.type);
    TEST_ASSERT_EQUAL_UINT32(3483, env.reqId);
}

void test_decode_auth_response() {
    char json[200];
    snprintf(json, sizeof json,
             R"({"v":1,"type":"AUTH_RESPONSE","src":"drone","ts":1,"reqId":3483,"data":{"hmac":"%s"}})", HMAC);
    TEST_ASSERT_TRUE(decode(json));
    TEST_ASSERT_EQUAL_STRING(HMAC, env.drone.hmac);
}

void test_decode_auth_response_with_short_hmac_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"AUTH_RESPONSE","src":"drone","ts":1,"reqId":3,"data":{"hmac":"abc"}})"));
}

void test_decode_drone_state() {
    TEST_ASSERT_TRUE(decode(R"({"v":1,"type":"STATE","src":"drone","ts":90180,"data":{"state":"IN_MISSION"}})"));
    TEST_ASSERT_EQUAL(DroneState::IN_MISSION, env.drone.state);
}

void test_decode_status_offline() {
    TEST_ASSERT_TRUE(decode(R"({"v":1,"type":"STATUS","src":"drone","ts":0,"data":{"online":false}})"));
    TEST_ASSERT_FALSE(env.status.online);
}

void test_decode_emergency_command() {
    TEST_ASSERT_TRUE(decode(R"({"v":1,"type":"CMD","src":"controlunit","ts":1731690000,"reqId":57,"data":{"command":"EMERGENCY_CLOSE"}})"));
    TEST_ASSERT_EQUAL(OperatorCommand::EMERGENCY_CLOSE, env.controlUnit.command);
    TEST_ASSERT_EQUAL_UINT32(57, env.reqId);
    TEST_ASSERT_EQUAL_UINT32(1731690000u, env.ts);
}

void test_decode_payload_without_terminator() {
    // MQTT gives bytes + length: the decoder must not read past `length`
    const char payload[] = R"({"v":1,"type":"GRANTED","src":"hangar","ts":5,"reqId":9}GARBAGE)";
    size_t length = strlen(payload) - strlen("GARBAGE");
    TEST_ASSERT_TRUE(MessageCodec::decode(payload, length, env));
    TEST_ASSERT_EQUAL(MessageType::GRANTED, env.type);
}

// ===========================================================================
// decode: invalid input must be rejected, never crash
// ===========================================================================

void test_decode_malformed_json_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"TAKEOFF_REQ")"));
    TEST_ASSERT_FALSE(decode("hello"));
    TEST_ASSERT_FALSE(decode(""));
}

void test_decode_wrong_version_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":2,"type":"TAKEOFF_REQ","src":"drone","ts":1,"reqId":1})"));
}

void test_decode_unknown_type_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"FLY","src":"drone","ts":1,"reqId":1})"));
}

void test_decode_unknown_src_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"TAKEOFF_REQ","src":"DRONE","ts":1,"reqId":1})"));
}

void test_decode_missing_req_id_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"LANDING_REQ","src":"drone","ts":1})"));
}

void test_decode_req_id_as_string_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"LANDING_REQ","src":"drone","ts":1,"reqId":"7"})"));
}

void test_decode_missing_data_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"STATE","src":"drone","ts":1})"));
}

void test_decode_unknown_drone_state_fails() {
    TEST_ASSERT_FALSE(decode(R"({"v":1,"type":"STATE","src":"drone","ts":1,"data":{"state":"DANCING"}})"));
}

void test_decode_not_an_object_fails() {
    TEST_ASSERT_FALSE(decode("[1,2,3]"));
    TEST_ASSERT_FALSE(decode("42"));
}

// ===========================================================================
// encode: what the hangar sends
// ===========================================================================

static Envelope hangarMessage(MessageType type, uint32_t reqId) {
    Envelope e;
    e.type = type;
    e.src = MessageSrc::HANGAR;
    e.ts = 100;
    e.reqId = reqId;
    return e;
}

void test_encode_granted() {
    Envelope e = hangarMessage(MessageType::GRANTED, 3483);
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_EQUAL_STRING(R"({"v":1,"type":"GRANTED","src":"hangar","ts":100,"reqId":3483})", buffer);
}

void test_encode_denied_with_reason() {
    Envelope e = hangarMessage(MessageType::DENIED, 3483);
    e.hangar.reason = DenyReason::BAD_WEATHER;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_EQUAL_STRING(
        R"({"v":1,"type":"DENIED","src":"hangar","ts":100,"reqId":3483,"data":{"reason":"BAD_WEATHER"}})", buffer);
}

void test_encode_challenge_with_nonce() {
    Envelope e = hangarMessage(MessageType::CHALLENGE, 3483);
    strcpy(e.hangar.nonce, NONCE);
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_EQUAL_STRING(
        R"({"v":1,"type":"CHALLENGE","src":"hangar","ts":100,"reqId":3483,"data":{"nonce":"4be1a09c37d2f5e8b06a1c9d2e7f4a31"}})",
        buffer);
}

void test_encode_hangar_state_without_cause() {
    Envelope e = hangarMessage(MessageType::STATE, 0);
    e.hangar.state = HangarState::IDLE;
    e.hangar.droneDetected = true;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_EQUAL_STRING(
        R"({"v":1,"type":"STATE","src":"hangar","ts":100,"data":{"state":"IDLE","droneDetected":true}})", buffer);
}

void test_encode_hangar_alarm_state_with_cause() {
    Envelope e = hangarMessage(MessageType::STATE, 0);
    e.hangar.state = HangarState::ALARM;
    e.hangar.cause = AlarmCause::DRONE_OFFLINE;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_EQUAL_STRING(
        R"({"v":1,"type":"STATE","src":"hangar","ts":100,"data":{"state":"ALARM","cause":"DRONE_OFFLINE","droneDetected":false}})",
        buffer);
}

void test_encode_cmd_reply_refused() {
    Envelope e = hangarMessage(MessageType::CMD_REPLY, 57);
    e.hangar.cmdReply.accepted = false;
    e.hangar.cmdReply.reason = CmdRefusal::CAUSE_NOT_CLEARED;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_EQUAL_STRING(
        R"({"v":1,"type":"CMD_REPLY","src":"hangar","ts":100,"reqId":57,"data":{"accepted":false,"reason":"CAUSE_NOT_CLEARED"}})",
        buffer);
}

void test_encode_buffer_too_small_fails() {
    Envelope e = hangarMessage(MessageType::GRANTED, 1);
    char small[20];
    TEST_ASSERT_FALSE(MessageCodec::encode(e, small, sizeof small));
}

// ===========================================================================
// round trip: encode then decode gives back the same values
// ===========================================================================

void test_round_trip_environment() {
    Envelope e = hangarMessage(MessageType::ENVIRONMENT, 0);
    e.hangar.temperature = 18.5f;
    e.hangar.humidity = 62;
    e.hangar.safe = true;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_TRUE(decode(buffer));
    TEST_ASSERT_EQUAL_FLOAT(18.5f, env.hangar.temperature);
    TEST_ASSERT_EQUAL_UINT8(62, env.hangar.humidity);
    TEST_ASSERT_TRUE(env.hangar.safe);
}

void test_round_trip_door() {
    Envelope e = hangarMessage(MessageType::DOOR, 0);
    e.hangar.doorState = DoorState::OPENING;
    e.hangar.doorPosition = 45;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_TRUE(decode(buffer));
    TEST_ASSERT_EQUAL(DoorState::OPENING, env.hangar.doorState);
    TEST_ASSERT_EQUAL_UINT8(45, env.hangar.doorPosition);
}

void test_round_trip_telemetry_with_null_error() {
    Envelope e;
    e.type = MessageType::TELEMETRY;
    e.src = MessageSrc::DRONE;
    e.drone.battery = 74;
    e.drone.speed = 8.25f;
    e.drone.altitude = 30.0f;
    e.drone.pitch = -1.5f;
    e.drone.segment = 3;
    e.drone.segments = 6;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_NOT_NULL(strstr(buffer, "\"error\":null"));
    TEST_ASSERT_TRUE(decode(buffer));
    TEST_ASSERT_EQUAL_UINT8(74, env.drone.battery);
    TEST_ASSERT_EQUAL_FLOAT(8.25f, env.drone.speed);
    TEST_ASSERT_EQUAL_FLOAT(-1.5f, env.drone.pitch);
    TEST_ASSERT_EQUAL_UINT8(6, env.drone.segments);
    TEST_ASSERT_FALSE(env.drone.hasError);
}

void test_round_trip_drone_cmd_reply_accepted() {
    Envelope e;
    e.type = MessageType::CMD_REPLY;
    e.src = MessageSrc::DRONE;
    e.reqId = 57;
    e.drone.cmdReply.accepted = true;
    TEST_ASSERT_TRUE(MessageCodec::encode(e, buffer, sizeof buffer));
    TEST_ASSERT_NULL(strstr(buffer, "reason"));     // no reason when accepted
    TEST_ASSERT_TRUE(decode(buffer));
    TEST_ASSERT_TRUE(env.drone.cmdReply.accepted);
}

int main() {
    UNITY_BEGIN();
    // strings
    RUN_TEST(test_src_strings_match_protocol);
    RUN_TEST(test_parse_every_hangar_state_back);
    RUN_TEST(test_parse_every_message_type_back);
    RUN_TEST(test_parse_unknown_or_null_fails);
    // decode
    RUN_TEST(test_decode_takeoff_request);
    RUN_TEST(test_decode_landing_request);
    RUN_TEST(test_decode_auth_response);
    RUN_TEST(test_decode_auth_response_with_short_hmac_fails);
    RUN_TEST(test_decode_drone_state);
    RUN_TEST(test_decode_status_offline);
    RUN_TEST(test_decode_emergency_command);
    RUN_TEST(test_decode_payload_without_terminator);
    // decode invalid
    RUN_TEST(test_decode_malformed_json_fails);
    RUN_TEST(test_decode_wrong_version_fails);
    RUN_TEST(test_decode_unknown_type_fails);
    RUN_TEST(test_decode_unknown_src_fails);
    RUN_TEST(test_decode_missing_req_id_fails);
    RUN_TEST(test_decode_req_id_as_string_fails);
    RUN_TEST(test_decode_missing_data_fails);
    RUN_TEST(test_decode_unknown_drone_state_fails);
    RUN_TEST(test_decode_not_an_object_fails);
    // encode
    RUN_TEST(test_encode_granted);
    RUN_TEST(test_encode_denied_with_reason);
    RUN_TEST(test_encode_challenge_with_nonce);
    RUN_TEST(test_encode_hangar_state_without_cause);
    RUN_TEST(test_encode_hangar_alarm_state_with_cause);
    RUN_TEST(test_encode_cmd_reply_refused);
    RUN_TEST(test_encode_buffer_too_small_fails);
    // round trip
    RUN_TEST(test_round_trip_environment);
    RUN_TEST(test_round_trip_door);
    RUN_TEST(test_round_trip_telemetry_with_null_error);
    RUN_TEST(test_round_trip_drone_cmd_reply_accepted);
    return UNITY_END();
}
