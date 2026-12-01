//
// Created by aedua on 12/1/2026.
//
#include <unity.h>

#include "controller/ControllerTask.h"

// ---------------------------------------------------------------------------
// Test fixture and helpers
// ---------------------------------------------------------------------------

static const int CONTROLLER_PERIOD = 100;   // ms, as in main.cpp
static const int DEPARTURE_TIMEOUT_TICKS = 15000 / CONTROLLER_PERIOD;   // 15 s

// A blackboard and a controller, with the conditions of a normal day:
// good weather, the drone inside the hangar, online and at rest.
struct Fixture {
    HangarBlackBoard bb;
    ControllerTask controller{bb};

    Fixture() {
        controller.init(CONTROLLER_PERIOD);
        bb.setEnvOk(true);
        bb.setDroneDetected(true);
        bb.setDroneOnline(true);
        bb.setDroneState(DroneState::AT_REST);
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

// From IDLE to TAKEOFF_PREP: an accepted take-off request.
static void goToTakeoffPrep(Fixture& f) {
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 42);
    f.controller.tick();
}

// From IDLE to DEPARTURE: the request, then the door fully open.
static void goToDeparture(Fixture& f) {
    goToTakeoffPrep(f);
    f.bb.setDoorState(DoorState::OPEN);
    f.controller.tick();
}

// From IDLE to DRONE_OUT: take-off, door open, then the drone out of the hangar.
static void goToDroneOut(Fixture& f) {
    goToDeparture(f);
    f.bb.setDroneState(DroneState::IN_MISSION);
    f.bb.setDroneDetected(false);
    f.controller.tick();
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

// ---------------------------------------------------------------------------
// TakeOffPrepState
// ---------------------------------------------------------------------------

void test_takeoff_prep_opens_the_door() {
    Fixture f;

    goToTakeoffPrep(f);

    TEST_ASSERT_TRUE(f.bb.getDoorCommand() == DoorCommand::OPEN_DOOR);
}

void test_takeoff_prep_publishes_its_state() {
    Fixture f;

    goToTakeoffPrep(f);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::TAKEOFF_PREP);
}

void test_takeoff_prep_waits_while_door_is_opening() {
    Fixture f;
    goToTakeoffPrep(f);
    f.bb.setDoorState(DoorState::OPENING);

    tickN(f.controller, 10);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::TAKEOFF_PREP);
}

void test_takeoff_prep_goes_to_departure_when_door_is_open() {
    Fixture f;
    goToTakeoffPrep(f);
    f.bb.setDoorState(DoorState::OPEN);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_takeoff_prep_ignores_bad_weather() {
    Fixture f;
    goToTakeoffPrep(f);
    f.bb.setEnvOk(false);   // the request was already accepted in IDLE
    f.bb.setDoorState(DoorState::OPEN);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_takeoff_prep_ignores_new_requests() {
    Fixture f;
    goToTakeoffPrep(f);
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 43);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::TAKEOFF_PREP);
}

// ---------------------------------------------------------------------------
// DepartureState
// ---------------------------------------------------------------------------

void test_departure_keeps_the_door_open() {
    Fixture f;

    goToDeparture(f);

    TEST_ASSERT_TRUE(f.bb.getDoorCommand() == DoorCommand::OPEN_DOOR);
}

void test_departure_publishes_its_state() {
    Fixture f;

    goToDeparture(f);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_waits_while_drone_is_leaving() {
    Fixture f;
    goToDeparture(f);
    f.bb.setDroneState(DroneState::LEAVING);   // still detected inside

    tickN(f.controller, 10);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_needs_drone_state_and_sensor() {
    Fixture f;
    goToDeparture(f);
    f.bb.setDroneState(DroneState::IN_MISSION);   // the drone says it is out...
    f.bb.setDroneDetected(true);                  // ...but the sensor still sees it

    tickN(f.controller, 5);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_needs_sensor_and_drone_state() {
    Fixture f;
    goToDeparture(f);
    f.bb.setDroneDetected(false);               // the sensor no longer sees it...
    f.bb.setDroneState(DroneState::LEAVING);    // ...but the drone is not in mission yet

    tickN(f.controller, 5);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_ignores_bad_weather() {
    Fixture f;
    goToDeparture(f);
    f.bb.setEnvOk(false);   // EC-1: a granted take-off is completed

    tickN(f.controller, 10);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_does_not_time_out_too_early() {
    Fixture f;
    goToDeparture(f);

    tickN(f.controller, DEPARTURE_TIMEOUT_TICKS - 1);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_timeout_starts_on_entry() {
    Fixture f;
    goToTakeoffPrep(f);
    f.bb.setDoorState(DoorState::OPENING);
    tickN(f.controller, 100);   // 10 s in TAKEOFF_PREP: they must not count
    f.bb.setDoorState(DoorState::OPEN);
    f.controller.tick();        // now in DEPARTURE

    tickN(f.controller, 100);   // 10 s in DEPARTURE: below the 15 s timeout

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DEPARTURE);
}

void test_departure_goes_to_drone_out() {
    Fixture f;
    goToDeparture(f);
    f.bb.setDroneState(DroneState::IN_MISSION);
    f.bb.setDroneDetected(false);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DRONE_OUT);
}


void test_departure_times_out_after_15_seconds() {
    Fixture f;
    goToDeparture(f);

    tickN(f.controller, DEPARTURE_TIMEOUT_TICKS);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::ALARM);
}

void test_departure_alarm_when_drone_goes_offline() {
    Fixture f;
    goToDeparture(f);
    f.bb.setDroneOnline(false);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::ALARM);
}

// --- enable when the outbox exists ------------------------------------------
// test_departure_sends_granted_on_entry: after goToDeparture, the outbox
// contains one GRANTED message with reqId 42.

// ---------------------------------------------------------------------------
// DroneOutState
// ---------------------------------------------------------------------------

void test_drone_out_closes_the_door() {
    Fixture f;

    goToDroneOut(f);

    TEST_ASSERT_TRUE(f.bb.getDoorCommand() == DoorCommand::CLOSE_DOOR);
}

void test_drone_out_publishes_its_state() {
    Fixture f;

    goToDroneOut(f);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DRONE_OUT);
}

void test_drone_out_stays_without_requests() {
    Fixture f;
    goToDroneOut(f);

    tickN(f.controller, 10);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DRONE_OUT);
}

void test_drone_out_has_no_timeout() {
    Fixture f;
    goToDroneOut(f);

    tickN(f.controller, 6000);   // 10 minutes: a mission can last long

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DRONE_OUT);
}

void test_drone_out_ignores_drone_offline() {
    Fixture f;
    goToDroneOut(f);
    f.bb.setDroneOnline(false);   // out of Wi-Fi range during the mission

    tickN(f.controller, 10);

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DRONE_OUT);
}

void test_drone_out_ignores_takeoff_request() {
    Fixture f;
    goToDroneOut(f);
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 43);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::DRONE_OUT);
}

void test_drone_out_consumes_the_request() {
    Fixture f;
    goToDroneOut(f);
    postRequest(f.bb, RequestType::TAKEOFF_REQ, 43);

    f.controller.tick();

    TEST_ASSERT_FALSE(f.bb.request().isPending());
}

void test_drone_out_emergency_sets_the_alarm_cause() {
    Fixture f;
    goToDroneOut(f);
    f.bb.emergencyClose().post(true);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.controller.getAlarmCause() == AlarmCause::EMERGENCY_CLOSE);
}

void test_drone_out_consumes_the_emergency() {
    Fixture f;
    goToDroneOut(f);
    f.bb.emergencyClose().post(true);

    f.controller.tick();

    TEST_ASSERT_FALSE(f.bb.emergencyClose().isPending());
}

void test_drone_out_emergency_has_priority_over_landing() {
    Fixture f;
    goToDroneOut(f);
    f.bb.emergencyClose().post(true);
    postRequest(f.bb, RequestType::LANDING_REQ, 43);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.controller.getAlarmCause() == AlarmCause::EMERGENCY_CLOSE);
    TEST_ASSERT_TRUE(f.bb.request().isPending());   // the landing was not handled
}

// --- enable when AlarmState exists ------------------------------------------

void test_drone_out_emergency_goes_to_alarm() {
    Fixture f;
    goToDroneOut(f);
    f.bb.emergencyClose().post(true);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::ALARM);
}

// --- enable when AuthenticatingState exists ---------------------------------

void test_drone_out_landing_goes_to_authenticating() {
    Fixture f;
    goToDroneOut(f);
    postRequest(f.bb, RequestType::LANDING_REQ, 43);

    f.controller.tick();

    TEST_ASSERT_TRUE(f.bb.getHangarState() == HangarState::AUTHENTICATING);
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

    // TakeOffPrepState
    RUN_TEST(test_takeoff_prep_opens_the_door);
    RUN_TEST(test_takeoff_prep_publishes_its_state);
    RUN_TEST(test_takeoff_prep_waits_while_door_is_opening);
    RUN_TEST(test_takeoff_prep_goes_to_departure_when_door_is_open);
    RUN_TEST(test_takeoff_prep_ignores_bad_weather);
    RUN_TEST(test_takeoff_prep_ignores_new_requests);

    // DepartureState
    RUN_TEST(test_departure_keeps_the_door_open);
    RUN_TEST(test_departure_publishes_its_state);
    RUN_TEST(test_departure_waits_while_drone_is_leaving);
    RUN_TEST(test_departure_needs_drone_state_and_sensor);
    RUN_TEST(test_departure_needs_sensor_and_drone_state);
    RUN_TEST(test_departure_ignores_bad_weather);
    RUN_TEST(test_departure_does_not_time_out_too_early);
    RUN_TEST(test_departure_timeout_starts_on_entry);
    RUN_TEST(test_departure_goes_to_drone_out);

    // enable when AlarmState exists
    // RUN_TEST(test_departure_times_out_after_15_seconds);
    // RUN_TEST(test_departure_alarm_when_drone_goes_offline);

    // DroneOutState

    RUN_TEST(test_drone_out_closes_the_door);
    RUN_TEST(test_drone_out_publishes_its_state);
    RUN_TEST(test_drone_out_stays_without_requests);
    RUN_TEST(test_drone_out_has_no_timeout);
    RUN_TEST(test_drone_out_ignores_drone_offline);
    RUN_TEST(test_drone_out_ignores_takeoff_request);
    RUN_TEST(test_drone_out_consumes_the_request);
    RUN_TEST(test_drone_out_emergency_sets_the_alarm_cause);
    RUN_TEST(test_drone_out_consumes_the_emergency);
    RUN_TEST(test_drone_out_emergency_has_priority_over_landing);

    // enable when AlarmState exists
    // RUN_TEST(test_drone_out_emergency_goes_to_alarm);

    // enable when AuthenticatingState exists
    // RUN_TEST(test_drone_out_landing_goes_to_authenticating);


    return UNITY_END();
}