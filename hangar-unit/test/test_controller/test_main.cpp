//
// Created by aedua on 12/1/2026.
//
#include <unity.h>

#include "../../lib/logic/Request.h"
#include "controller/ControllerTask.h"

// ---------------------------------------------------------------------------
// Test fixture and helpers
// ---------------------------------------------------------------------------

static const int CONTROLLER_PERIOD = 100;   // ms, as in main.cpp

// A blackboard and a controller, with the conditions of a normal day:
// good weather and the drone inside the hangar.
struct Fixture {
    HangarBlackBoard bb;
    ControllerTask controller{bb};

    Fixture() {
        controller.init(CONTROLLER_PERIOD);
        bb.setEnvOk(true);
        bb.setDroneDetected(true);
    }
};

static void postRequest(HangarBlackBoard& bb, RequestType type, uint32_t reqId) {
    Request request;
    request.type = type;
    request.reqId = reqId;
    bb.request().post(request);
}

static void tickN(ControllerTask& controller, int n) {
    for (int i = 0; i < n; i++) controller.tick();
}

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------------------
// IdleState
// ---------------------------------------------------------------------------

void test_idle_closes_the_door() {
    Fixture f;
    f.bb.setDoorCommand(DoorCommand::OPEN_DOOR);   // the output must overwrite it

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getDoorCommand() == DoorCommand::CLOSE_DOOR);
}

void test_idle_publishes_its_state() {
    Fixture f;

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::IDLE);
}

void test_idle_stays_idle_without_requests() {
    Fixture f;

    tickN(f.controller, 10);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::IDLE);
}

void test_idle_accepts_takeoff_with_good_weather_and_drone_inside() {
    Fixture f;
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 42);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::TAKEOFF_PREP);
}

void test_idle_rejects_takeoff_with_bad_weather() {
    Fixture f;
    f.bb.setEnvOk(false);
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 42);

    f.controller.tick();

    // TODO: DENYING once the state exists
    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::IDLE);
}

void test_idle_rejects_takeoff_without_drone() {
    Fixture f;
    f.bb.setDroneDetected(false);
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 42);

    f.controller.tick();

    // TODO: DENYING once the state exists
    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::IDLE);
}

void test_idle_ignores_landing_request() {
    Fixture f;
    postRequest(f.bb, RequestType::LANDING_REQ, 42);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::IDLE);
}

void test_idle_consumes_the_request() {
    Fixture f;
    f.bb.setEnvOk(false);
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 42);

    f.controller.tick();

    TEST_ASSERT_FALSE(f.bb.request().isPending());
}

int main() {
    UNITY_BEGIN();

    // IdleState
    RUN_TEST(test_idle_closes_the_door);
    RUN_TEST(test_idle_publishes_its_state);
    RUN_TEST(test_idle_stays_idle_without_requests);
    RUN_TEST(test_idle_accepts_takeoff_with_good_weather_and_drone_inside);
    RUN_TEST(test_idle_rejects_takeoff_with_bad_weather);
    RUN_TEST(test_idle_rejects_takeoff_without_drone);
    RUN_TEST(test_idle_ignores_landing_request);
    RUN_TEST(test_idle_consumes_the_request);

    return UNITY_END();
}