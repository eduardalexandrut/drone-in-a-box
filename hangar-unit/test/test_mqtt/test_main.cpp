//
// Created by aedua on 12/4/2026.
//

#include <unity.h>
#include <string.h>
#include <string>
#include <vector>
#include "mqtt/Topics.h"
#include "mqtt/IMqttClient.h"
#include "IncomingMessage.h"
#include "CommTask.h"

// MQTT client for the tests: no network.
// - inject() simulates a message arriving from the broker
// - published records everything CommTask sent
class FakeMqttClient : public IMqttClient {
public:
    struct Published {
        std::string topic;
        std::string payload;
        bool retained;
    };

    bool connected = true;
    bool failPublish = false;              // simulate a publish that does not go through
    int updateCalls = 0;
    std::vector<Published> published;

    void update() override { updateCalls++; }

    bool isConnected() const override { return connected; }

    bool publish(const char* topic, const char* payload, bool retained) override {
        if (!connected || failPublish) {
            return false;
        }
        published.push_back({topic, payload, retained});
        return true;
    }

    bool popIncoming(IncomingMessage& out) override {
        if (inbox.empty()) {
            return false;
        }
        out = inbox.front();
        inbox.erase(inbox.begin());
        return true;
    }

    void inject(const char* topic, const char* payload) {
        IncomingMessage message;
        strncpy(message.topic, topic, IncomingMessage::TOPIC_SIZE - 1);
        message.length = strlen(payload);
        memcpy(message.payload, payload, message.length);   // no '\0', like MQTT
        inbox.push_back(message);
    }

    // how many messages were published on a topic
    int countOn(const char* topic) const {
        int n = 0;
        for (const Published& p : published) {
            if (p.topic == topic) n++;
        }
        return n;
    }

    // the last message published on a topic ("" if none)
    std::string lastOn(const char* topic) const {
        for (int i = static_cast<int>(published.size()) - 1; i >= 0; i--) {
            if (published[i].topic == topic) return published[i].payload;
        }
        return "";
    }

private:
    std::vector<IncomingMessage> inbox;
};

class FakeClock : public IClock {
public:
    uint32_t time = 1000;
    uint32_t now() const override { return time; }
};

struct Fixture {
    HangarBlackBoard bb;
    FakeMqttClient mqtt;
    FakeClock clock;
    CommTask comm{mqtt, bb, clock};

    Fixture() { comm.init(100); }
};

static Fixture* f = nullptr;

void setUp() { f = new Fixture(); }
void tearDown() { delete f; f = nullptr; }

static bool contains(const std::string& text, const char* part) {
    return text.find(part) != std::string::npos;
}

static void pushOutgoing(OutgoingType type, uint32_t reqId, DenyReason reason = DenyReason::NONE) {
    OutgoingMessage m;
    m.type = type;
    m.reqId = reqId;
    m.reason = reason;
    f->bb.outbox().push(m);
}

// first tick: publishes the initial state, then forget it
static void connectAndClear() {
    f->comm.tick();
    f->mqtt.published.clear();
}

// ===========================================================================
// connection
// ===========================================================================

void test_tick_always_updates_client() {
    f->mqtt.connected = false;
    f->comm.tick();
    f->comm.tick();
    TEST_ASSERT_EQUAL(2, f->mqtt.updateCalls);
}

void test_disconnected_does_nothing() {
    f->mqtt.connected = false;
    f->mqtt.inject(TOPIC_DRONE_REQUEST, R"({"v":1,"type":"TAKEOFF_REQ","src":"drone","ts":1,"reqId":5})");
    f->comm.tick();
    TEST_ASSERT_FALSE(f->bb.request().isPending());
    TEST_ASSERT_EQUAL(0, (int)f->mqtt.published.size());
}

// ===========================================================================
// incoming
// ===========================================================================

void test_takeoff_request_is_posted() {
    f->mqtt.inject(TOPIC_DRONE_REQUEST, R"({"v":1,"type":"TAKEOFF_REQ","src":"drone","ts":1,"reqId":3482})");
    f->comm.tick();
    Request r;
    TEST_ASSERT_TRUE(f->bb.request().consume(r));
    TEST_ASSERT_EQUAL(RequestType::TAKEOFF_REQ, r.type);
    TEST_ASSERT_EQUAL_UINT32(3482, r.reqId);
}

void test_landing_request_is_posted() {
    f->mqtt.inject(TOPIC_DRONE_REQUEST, R"({"v":1,"type":"LANDING_REQ","src":"drone","ts":1,"reqId":3483})");
    f->comm.tick();
    Request r;
    TEST_ASSERT_TRUE(f->bb.request().consume(r));
    TEST_ASSERT_EQUAL(RequestType::LANDING_REQ, r.type);
}

void test_auth_response_is_posted_but_refused_until_authenticator() {
    f->mqtt.inject(TOPIC_DRONE_REQUEST,
        R"({"v":1,"type":"AUTH_RESPONSE","src":"drone","ts":1,"reqId":3483,"data":{"hmac":"0000000000000000000000000000000000000000000000000000000000000000"}})");
    f->comm.tick();
    AuthResponse a;
    TEST_ASSERT_TRUE(f->bb.authResponse().consume(a));
    TEST_ASSERT_EQUAL_UINT32(3483, a.reqId);
    TEST_ASSERT_FALSE(a.valid);
}

void test_drone_state_sets_level() {
    f->mqtt.inject(TOPIC_DRONE_STATE, R"({"v":1,"type":"STATE","src":"drone","ts":1,"data":{"state":"IN_MISSION"}})");
    f->comm.tick();
    TEST_ASSERT_EQUAL(DroneState::IN_MISSION, f->bb.getDroneState());
}

void test_drone_status_sets_online() {
    f->bb.setDroneOnline(true);
    f->mqtt.inject(TOPIC_DRONE_STATUS, R"({"v":1,"type":"STATUS","src":"drone","ts":1,"data":{"online":false}})");
    f->comm.tick();
    TEST_ASSERT_FALSE(f->bb.isDroneOnline());
}

void test_several_messages_in_one_tick() {
    f->mqtt.inject(TOPIC_DRONE_STATUS, R"({"v":1,"type":"STATUS","src":"drone","ts":1,"data":{"online":true}})");
    f->mqtt.inject(TOPIC_DRONE_STATE, R"({"v":1,"type":"STATE","src":"drone","ts":1,"data":{"state":"AT_REST"}})");
    f->mqtt.inject(TOPIC_DRONE_REQUEST, R"({"v":1,"type":"TAKEOFF_REQ","src":"drone","ts":1,"reqId":1})");
    f->comm.tick();
    TEST_ASSERT_TRUE(f->bb.isDroneOnline());
    TEST_ASSERT_EQUAL(DroneState::AT_REST, f->bb.getDroneState());
    TEST_ASSERT_TRUE(f->bb.request().isPending());
}

void test_malformed_message_is_counted() {
    f->mqtt.inject(TOPIC_DRONE_REQUEST, "{not json");
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->comm.getInvalidMessages());
    TEST_ASSERT_FALSE(f->bb.request().isPending());
}

void test_request_on_wrong_topic_is_refused() {
    // a takeoff request must come on dib/drone/request, not on dib/drone/state
    f->mqtt.inject(TOPIC_DRONE_STATE, R"({"v":1,"type":"TAKEOFF_REQ","src":"drone","ts":1,"reqId":1})");
    f->comm.tick();
    TEST_ASSERT_FALSE(f->bb.request().isPending());
    TEST_ASSERT_EQUAL(1, f->comm.getInvalidMessages());
}

void test_command_on_drone_topic_is_refused() {
    f->mqtt.inject(TOPIC_DRONE_REQUEST,
        R"({"v":1,"type":"CMD","src":"controlunit","ts":1,"reqId":57,"data":{"command":"EMERGENCY_CLOSE"}})");
    f->comm.tick();
    TEST_ASSERT_FALSE(f->bb.emergencyClose().isPending());
}

// ===========================================================================
// commands
// ===========================================================================

void test_emergency_close_is_posted_and_accepted() {
    connectAndClear();
    f->mqtt.inject(TOPIC_CMD_HANGAR,
        R"({"v":1,"type":"CMD","src":"controlunit","ts":1,"reqId":57,"data":{"command":"EMERGENCY_CLOSE"}})");
    f->comm.tick();
    TEST_ASSERT_TRUE(f->bb.emergencyClose().isPending());
    std::string reply = f->mqtt.lastOn(TOPIC_HANGAR_CMD_REPLY);
    TEST_ASSERT_TRUE(contains(reply, "\"reqId\":57"));
    TEST_ASSERT_TRUE(contains(reply, "\"accepted\":true"));
}

void test_reset_alarm_refused_when_not_in_alarm() {
    connectAndClear();
    f->bb.setHangarState(HangarState::IDLE);
    f->mqtt.inject(TOPIC_CMD_HANGAR,
        R"({"v":1,"type":"CMD","src":"controlunit","ts":1,"reqId":58,"data":{"command":"RESET_ALARM"}})");
    f->comm.tick();
    TEST_ASSERT_FALSE(f->bb.resetFromBadge().isPending());
    std::string reply = f->mqtt.lastOn(TOPIC_HANGAR_CMD_REPLY);
    TEST_ASSERT_TRUE(contains(reply, "\"accepted\":false"));
    TEST_ASSERT_TRUE(contains(reply, "INVALID_STATE"));
}

void test_reset_alarm_forwarded_when_in_alarm() {
    f->bb.setHangarState(HangarState::ALARM);
    connectAndClear();
    f->mqtt.inject(TOPIC_CMD_HANGAR,
        R"({"v":1,"type":"CMD","src":"controlunit","ts":1,"reqId":59,"data":{"command":"RESET_ALARM"}})");
    f->comm.tick();
    TEST_ASSERT_TRUE(f->bb.resetFromBadge().isPending());
}

void test_drone_command_refused_by_hangar() {
    connectAndClear();
    f->mqtt.inject(TOPIC_CMD_HANGAR,
        R"({"v":1,"type":"CMD","src":"controlunit","ts":1,"reqId":60,"data":{"command":"START_MISSION"}})");
    f->comm.tick();
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_CMD_REPLY), "INVALID_STATE"));
}

// ===========================================================================
// outbox
// ===========================================================================

void test_granted_is_published_on_response_topic() {
    connectAndClear();
    pushOutgoing(OutgoingType::GRANTED, 3483);
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_RESPONSE));
    TEST_ASSERT_EQUAL_STRING(R"({"v":1,"type":"GRANTED","src":"hangar","ts":1000,"reqId":3483})",
                             f->mqtt.lastOn(TOPIC_HANGAR_RESPONSE).c_str());
    TEST_ASSERT_FALSE(f->mqtt.published.back().retained);
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());
}

void test_denied_carries_reason() {
    connectAndClear();
    pushOutgoing(OutgoingType::DENIED, 7, DenyReason::BAD_WEATHER);
    f->comm.tick();
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_RESPONSE), "\"reason\":\"BAD_WEATHER\""));
}

void test_outbox_emptied_in_order() {
    connectAndClear();
    pushOutgoing(OutgoingType::CHALLENGE, 1);
    pushOutgoing(OutgoingType::GRANTED, 1);
    f->comm.tick();
    TEST_ASSERT_EQUAL(2, f->mqtt.countOn(TOPIC_HANGAR_RESPONSE));
    TEST_ASSERT_TRUE(contains(f->mqtt.published[0].payload, "CHALLENGE"));
    TEST_ASSERT_TRUE(contains(f->mqtt.published[1].payload, "GRANTED"));
}

void test_outbox_kept_while_disconnected() {
    f->mqtt.connected = false;
    pushOutgoing(OutgoingType::GRANTED, 9);
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->bb.outbox().size());

    f->mqtt.connected = true;
    f->comm.tick();
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_RESPONSE));
}

void test_outbox_kept_if_publish_fails() {
    connectAndClear();
    pushOutgoing(OutgoingType::GRANTED, 9);
    f->mqtt.failPublish = true;
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->bb.outbox().size());

    f->mqtt.failPublish = false;
    f->comm.tick();
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());
}

// ===========================================================================
// hangar state
// ===========================================================================

void test_state_published_retained_on_first_connection() {
    f->bb.setHangarState(HangarState::IDLE);
    f->bb.setDroneDetected(true);
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_STATE));
    TEST_ASSERT_TRUE(f->mqtt.published.back().retained);
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_STATE), "\"state\":\"IDLE\""));
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_STATE), "\"droneDetected\":true"));
}

void test_state_not_republished_if_unchanged() {
    f->comm.tick();
    for (int i = 0; i < 10; i++) f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_STATE));
}

void test_state_published_when_it_changes() {
    connectAndClear();
    f->bb.setHangarState(HangarState::TAKEOFF_PREP);
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_STATE));
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_STATE), "TAKEOFF_PREP"));
}

void test_state_published_when_drone_detected_changes() {
    connectAndClear();
    f->bb.setDroneDetected(true);
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_STATE));
}

void test_alarm_state_carries_cause() {
    connectAndClear();
    f->bb.setHangarState(HangarState::ALARM);
    f->bb.setAlarmCause(AlarmCause::DRONE_OFFLINE);
    f->comm.tick();
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_STATE), "\"cause\":\"DRONE_OFFLINE\""));
}

void test_state_republished_after_reconnection() {
    connectAndClear();
    f->mqtt.connected = false;
    f->comm.tick();
    f->mqtt.connected = true;
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_STATE));   // same state, published again
}

void test_state_retried_if_publish_fails() {
    connectAndClear();
    f->bb.setHangarState(HangarState::DEPARTURE);
    f->mqtt.failPublish = true;
    f->comm.tick();
    f->mqtt.failPublish = false;
    f->comm.tick();
    TEST_ASSERT_EQUAL(1, f->mqtt.countOn(TOPIC_HANGAR_STATE));
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_STATE), "DEPARTURE"));
}

void test_timestamp_from_clock() {
    f->clock.time = 123456;
    f->comm.tick();
    TEST_ASSERT_TRUE(contains(f->mqtt.lastOn(TOPIC_HANGAR_STATE), "\"ts\":123456"));
}

int main() {
    UNITY_BEGIN();
    // connection
    RUN_TEST(test_tick_always_updates_client);
    RUN_TEST(test_disconnected_does_nothing);
    // incoming
    RUN_TEST(test_takeoff_request_is_posted);
    RUN_TEST(test_landing_request_is_posted);
    RUN_TEST(test_auth_response_is_posted_but_refused_until_authenticator);
    RUN_TEST(test_drone_state_sets_level);
    RUN_TEST(test_drone_status_sets_online);
    RUN_TEST(test_several_messages_in_one_tick);
    RUN_TEST(test_malformed_message_is_counted);
    RUN_TEST(test_request_on_wrong_topic_is_refused);
    RUN_TEST(test_command_on_drone_topic_is_refused);
    // commands
    RUN_TEST(test_emergency_close_is_posted_and_accepted);
    RUN_TEST(test_reset_alarm_refused_when_not_in_alarm);
    RUN_TEST(test_reset_alarm_forwarded_when_in_alarm);
    RUN_TEST(test_drone_command_refused_by_hangar);
    // outbox
    RUN_TEST(test_granted_is_published_on_response_topic);
    RUN_TEST(test_denied_carries_reason);
    RUN_TEST(test_outbox_emptied_in_order);
    RUN_TEST(test_outbox_kept_while_disconnected);
    RUN_TEST(test_outbox_kept_if_publish_fails);
    // hangar state
    RUN_TEST(test_state_published_retained_on_first_connection);
    RUN_TEST(test_state_not_republished_if_unchanged);
    RUN_TEST(test_state_published_when_it_changes);
    RUN_TEST(test_state_published_when_drone_detected_changes);
    RUN_TEST(test_alarm_state_carries_cause);
    RUN_TEST(test_state_republished_after_reconnection);
    RUN_TEST(test_state_retried_if_publish_fails);
    RUN_TEST(test_timestamp_from_clock);
    return UNITY_END();
}