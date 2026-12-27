#include <unity.h>
#include "controller/ControllerTask.h"
// ---------------------------------------------------------------------------
// Fixture: a fresh blackboard and controller for every test.
// The controller period is 100 ms, so 10 ticks = 1 s.
// Nobody moves the door here (no DoorTask): the tests set the door state
// by hand, pretending the door has finished moving.
// ---------------------------------------------------------------------------

static const int PERIOD = 100;

struct Fixture {
    HangarBlackBoard bb;
    ControllerTask controller{bb};

    Fixture() {
        controller.init(PERIOD);
        bb.setEnvOk(true);
        bb.setDroneDetected(true);
        bb.setDroneOnline(true);
        bb.setDroneState(DroneState::AT_REST);
    }
};

static Fixture* f = nullptr;

void setUp() { f = new Fixture(); }
void tearDown() { delete f; f = nullptr; }

// --- helpers ---------------------------------------------------------------

static void tickN(int n) {
    for (int i = 0; i < n; i++) f->controller.tick();
}

static int ticksFor(int ms) { return ms / PERIOD; }

static void postRequest(RequestType type, uint32_t reqId) {
    Request r;
    r.type = type;
    r.reqId = reqId;
    f->bb.request().post(r);
}

static void sendAuth(uint32_t reqId, bool valid) {
    AuthResponse response;
    response.reqId = reqId;
    response.valid = valid;
    f->bb.authResponse().post(response);
}

static void pressEmergency() { f->bb.emergencyClose().post(true); }
static void badgeReset() { f->bb.resetFromBadge().post(true); }

static HangarState state() { return f->bb.getHangarState(); }

// takes the oldest message from the outbox; fails the test if there is none
static OutgoingMessage popMessage() {
    OutgoingMessage m;
    TEST_ASSERT_TRUE_MESSAGE(f->bb.outbox().pop(m), "outbox is empty");
    return m;
}

static void clearOutbox() {
    OutgoingMessage m;
    while (f->bb.outbox().pop(m)) {}
}

// --- helpers that bring the controller into a given state ----------------

static void goToTakeoffPrep() {
    postRequest(RequestType::TAKEOFF_REQ, 1);
    tickN(1);
}

static void goToDeparture() {
    goToTakeoffPrep();
    f->bb.setDoorState(DoorState::OPEN);
    tickN(1);
}

static void goToDroneOut() {
    goToDeparture();
    f->bb.setDroneState(DroneState::IN_MISSION);
    f->bb.setDroneDetected(false);
    tickN(1);
    f->bb.setDoorState(DoorState::CLOSED);   // the door closed behind the drone
    clearOutbox();
}

static const uint32_t LANDING_ID = 42;

static void goToAuthenticating() {
    goToDroneOut();
    f->bb.setDroneState(DroneState::RETURNING);
    postRequest(RequestType::LANDING_REQ, LANDING_ID);
    tickN(1);
}

static void goToLandingPrep() {
    goToAuthenticating();
    sendAuth(LANDING_ID, true);
    tickN(1);
}

static void goToLandingWait() {
    goToLandingPrep();
    f->bb.setDoorState(DoorState::OPEN);
    tickN(1);
    f->bb.setDroneState(DroneState::LANDING);
}

static void goToDenyingFromIdle() {
    f->bb.setEnvOk(false);
    postRequest(RequestType::TAKEOFF_REQ, 7);
    tickN(1);
}

static void goToAlarmFromIdle() {
    pressEmergency();
    tickN(1);
}

// ===========================================================================
// IDLE
// ===========================================================================

void test_starts_idle_with_door_closed() {
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_idle_takeoff_goes_to_takeoff_prep() {
    goToTakeoffPrep();
    TEST_ASSERT_EQUAL(HangarState::TAKEOFF_PREP, state());
    TEST_ASSERT_EQUAL(DoorCommand::OPEN_DOOR, f->bb.getDoorCommand());
}

void test_idle_bad_weather_goes_to_denying() {
    f->bb.setEnvOk(false);
    postRequest(RequestType::TAKEOFF_REQ, 5);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DENYING, state());
    TEST_ASSERT_EQUAL(DenyReason::BAD_WEATHER, f->bb.getDenyReason());
}

void test_idle_no_drone_goes_to_denying() {
    f->bb.setDroneDetected(false);
    postRequest(RequestType::TAKEOFF_REQ, 5);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DENYING, state());
    TEST_ASSERT_EQUAL(DenyReason::DRONE_NOT_PRESENT, f->bb.getDenyReason());
}

void test_idle_ignores_landing_request() {
    postRequest(RequestType::LANDING_REQ, 5);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());
}

void test_idle_emergency_goes_to_alarm() {
    goToAlarmFromIdle();
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::EMERGENCY_CLOSE, f->bb.getAlarmCause());
}

// ===========================================================================
// TAKEOFF_PREP / DEPARTURE
// ===========================================================================

void test_takeoff_prep_waits_for_door() {
    goToTakeoffPrep();
    f->bb.setDoorState(DoorState::OPENING);
    tickN(5);
    TEST_ASSERT_EQUAL(HangarState::TAKEOFF_PREP, state());
}

void test_takeoff_prep_emergency_goes_to_alarm() {
    goToTakeoffPrep();
    pressEmergency();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_departure_sends_granted_with_req_id() {
    goToDeparture();
    TEST_ASSERT_EQUAL(HangarState::DEPARTURE, state());
    OutgoingMessage m = popMessage();
    TEST_ASSERT_EQUAL(OutgoingType::GRANTED, m.type);
    TEST_ASSERT_EQUAL_UINT32(1, m.reqId);
}

void test_departure_goes_to_drone_out() {
    goToDroneOut();
    TEST_ASSERT_EQUAL(HangarState::DRONE_OUT, state());
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_departure_needs_both_confirmations() {
    goToDeparture();
    f->bb.setDroneState(DroneState::IN_MISSION);   // the sensor still sees it
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DEPARTURE, state());
}

void test_departure_timeout_boundary() {
    goToDeparture();
    tickN(ticksFor(ControllerTask::DEPARTURE_TIMEOUT_MS) - 1);
    TEST_ASSERT_EQUAL(HangarState::DEPARTURE, state());
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::DEPARTURE_TIMEOUT, f->bb.getAlarmCause());
}

void test_departure_offline_goes_to_alarm() {
    goToDeparture();
    f->bb.setDroneOnline(false);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::DRONE_OFFLINE, f->bb.getAlarmCause());
}

void test_departure_emergency_waits_for_drone_to_leave() {
    goToDeparture();
    pressEmergency();
    tickN(3);
    // the drone may be in the doorway: the door stays open
    TEST_ASSERT_EQUAL(HangarState::DEPARTURE, state());
    TEST_ASSERT_EQUAL(DoorCommand::OPEN_DOOR, f->bb.getDoorCommand());

    f->bb.setDroneState(DroneState::IN_MISSION);
    f->bb.setDroneDetected(false);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::EMERGENCY_CLOSE, f->bb.getAlarmCause());
}

// ===========================================================================
// DRONE_OUT
// ===========================================================================

void test_drone_out_ignores_takeoff_request() {
    goToDroneOut();
    postRequest(RequestType::TAKEOFF_REQ, 9);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DRONE_OUT, state());
}

void test_drone_out_landing_goes_to_authenticating() {
    goToAuthenticating();
    TEST_ASSERT_EQUAL(HangarState::AUTHENTICATING, state());
}

void test_drone_out_emergency_goes_to_alarm() {
    goToDroneOut();
    pressEmergency();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
}

// ===========================================================================
// AUTHENTICATING
// ===========================================================================

void test_authenticating_sends_challenge_with_req_id() {
    goToAuthenticating();
    OutgoingMessage m = popMessage();
    TEST_ASSERT_EQUAL(OutgoingType::CHALLENGE, m.type);
    TEST_ASSERT_EQUAL_UINT32(LANDING_ID, m.reqId);
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());   // sent only once
}

void test_authenticating_keeps_door_closed() {
    goToAuthenticating();
    tickN(5);
    TEST_ASSERT_EQUAL(HangarState::AUTHENTICATING, state());
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_authenticating_valid_goes_to_landing_prep() {
    goToLandingPrep();
    TEST_ASSERT_EQUAL(HangarState::LANDING_PREP, state());
}

void test_authenticating_invalid_goes_to_denying() {
    goToAuthenticating();
    sendAuth(LANDING_ID, false);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DENYING, state());
    TEST_ASSERT_EQUAL(DenyReason::AUTH_FAILED, f->bb.getDenyReason());
}

void test_authenticating_valid_but_bad_weather_goes_to_denying() {
    goToAuthenticating();
    f->bb.setEnvOk(false);
    sendAuth(LANDING_ID, true);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DENYING, state());
    TEST_ASSERT_EQUAL(DenyReason::BAD_WEATHER, f->bb.getDenyReason());
}

void test_authenticating_ignores_response_with_other_req_id() {
    goToAuthenticating();
    sendAuth(LANDING_ID + 1, true);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::AUTHENTICATING, state());
}

void test_authenticating_timeout_boundary() {
    goToAuthenticating();
    tickN(ticksFor(ControllerTask::AUTH_TIMEOUT_MS) - 1);
    TEST_ASSERT_EQUAL(HangarState::AUTHENTICATING, state());
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DENYING, state());
    TEST_ASSERT_EQUAL(DenyReason::AUTH_TIMEOUT, f->bb.getDenyReason());
}

void test_authenticating_emergency_goes_to_alarm() {
    goToAuthenticating();
    pressEmergency();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::EMERGENCY_CLOSE, f->bb.getAlarmCause());
}

// ===========================================================================
// DENYING
// ===========================================================================

void test_denying_sends_denied_with_reason() {
    goToDenyingFromIdle();
    OutgoingMessage m = popMessage();
    TEST_ASSERT_EQUAL(OutgoingType::DENIED, m.type);
    TEST_ASSERT_EQUAL_UINT32(7, m.reqId);
    TEST_ASSERT_EQUAL(DenyReason::BAD_WEATHER, m.reason);
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());
}

void test_denying_keeps_door_closed() {
    goToDenyingFromIdle();
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_denying_lasts_one_second_then_idle() {
    goToDenyingFromIdle();
    tickN(ticksFor(ControllerTask::DENYING_DURATION_MS) - 1);
    TEST_ASSERT_EQUAL(HangarState::DENYING, state());
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());
    TEST_ASSERT_EQUAL(DenyReason::NONE, f->bb.getDenyReason());
}

void test_denying_returns_to_drone_out_if_drone_outside() {
    goToAuthenticating();
    sendAuth(LANDING_ID, false);
    tickN(1);
    tickN(ticksFor(ControllerTask::DENYING_DURATION_MS));
    TEST_ASSERT_EQUAL(HangarState::DRONE_OUT, state());
}

void test_denying_ignores_requests() {
    goToDenyingFromIdle();
    f->bb.setEnvOk(true);
    postRequest(RequestType::TAKEOFF_REQ, 8);
    tickN(1);
    TEST_ASSERT_FALSE(f->bb.request().isPending());   // consumed and dropped
    tickN(ticksFor(ControllerTask::DENYING_DURATION_MS));
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());    // not TAKEOFF_PREP
}

// ===========================================================================
// LANDING_PREP
// ===========================================================================

void test_landing_prep_opens_door() {
    goToLandingPrep();
    TEST_ASSERT_EQUAL(DoorCommand::OPEN_DOOR, f->bb.getDoorCommand());
}

void test_landing_prep_waits_for_door() {
    goToLandingPrep();
    f->bb.setDoorState(DoorState::OPENING);
    tickN(5);
    TEST_ASSERT_EQUAL(HangarState::LANDING_PREP, state());
}

void test_landing_prep_door_open_goes_to_landing_wait() {
    goToLandingPrep();
    f->bb.setDoorState(DoorState::OPEN);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::LANDING_WAIT, state());
}

void test_landing_prep_does_not_grant_yet() {
    goToLandingPrep();
    popMessage();                                  // the CHALLENGE
    tickN(3);
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());    // GRANTED only with door open
}

void test_landing_prep_emergency_goes_to_alarm() {
    goToLandingPrep();
    pressEmergency();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

// ===========================================================================
// LANDING_WAIT
// ===========================================================================

void test_landing_wait_sends_granted() {
    goToLandingWait();
    TEST_ASSERT_EQUAL(HangarState::LANDING_WAIT, state());
    TEST_ASSERT_EQUAL(OutgoingType::CHALLENGE, popMessage().type);
    OutgoingMessage m = popMessage();
    TEST_ASSERT_EQUAL(OutgoingType::GRANTED, m.type);
    TEST_ASSERT_EQUAL_UINT32(LANDING_ID, m.reqId);
}

void test_landing_wait_keeps_door_open() {
    goToLandingWait();
    tickN(5);
    TEST_ASSERT_EQUAL(DoorCommand::OPEN_DOOR, f->bb.getDoorCommand());
}

void test_landing_wait_landed_goes_to_idle() {
    goToLandingWait();
    f->bb.setDroneState(DroneState::AT_REST);
    f->bb.setDroneDetected(true);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_landing_wait_needs_both_confirmations() {
    goToLandingWait();
    f->bb.setDroneDetected(true);   // seen, but still LANDING
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::LANDING_WAIT, state());
}

void test_landing_wait_timeout_boundary() {
    goToLandingWait();
    tickN(ticksFor(ControllerTask::LANDING_TIMEOUT_MS) - 1);
    TEST_ASSERT_EQUAL(HangarState::LANDING_WAIT, state());
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::LANDING_TIMEOUT, f->bb.getAlarmCause());
}

void test_landing_wait_offline_goes_to_alarm() {
    goToLandingWait();
    f->bb.setDroneOnline(false);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::DRONE_OFFLINE, f->bb.getAlarmCause());
}

void test_landing_wait_emergency_waits_for_drone_to_land() {
    goToLandingWait();
    pressEmergency();
    tickN(3);
    TEST_ASSERT_EQUAL(HangarState::LANDING_WAIT, state());
    TEST_ASSERT_EQUAL(DoorCommand::OPEN_DOOR, f->bb.getDoorCommand());

    f->bb.setDroneState(DroneState::AT_REST);
    f->bb.setDroneDetected(true);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_EQUAL(AlarmCause::EMERGENCY_CLOSE, f->bb.getAlarmCause());
}

// ===========================================================================
// ALARM
// ===========================================================================

void test_alarm_closes_door() {
    goToDeparture();
    f->bb.setDroneOnline(false);
    tickN(1);
    TEST_ASSERT_EQUAL(DoorCommand::CLOSE_DOOR, f->bb.getDoorCommand());
}

void test_alarm_ignores_requests() {
    goToAlarmFromIdle();
    postRequest(RequestType::TAKEOFF_REQ, 3);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_FALSE(f->bb.request().isPending());
    TEST_ASSERT_TRUE(f->bb.outbox().isEmpty());
}

void test_alarm_stays_without_reset() {
    goToAlarmFromIdle();
    tickN(100);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
}

void test_alarm_emergency_reset_goes_to_idle_if_drone_inside() {
    goToAlarmFromIdle();
    badgeReset();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());
    TEST_ASSERT_EQUAL(AlarmCause::NONE, f->bb.getAlarmCause());
}

void test_alarm_emergency_reset_goes_to_drone_out_if_drone_outside() {
    goToDroneOut();
    pressEmergency();
    tickN(1);
    badgeReset();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DRONE_OUT, state());
}

void test_alarm_offline_reset_refused_while_offline() {
    goToDeparture();
    f->bb.setDroneOnline(false);
    tickN(1);
    badgeReset();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());
    TEST_ASSERT_FALSE(f->bb.resetFromBadge().isPending());   // the reset is consumed, not kept
}

void test_alarm_offline_reset_accepted_when_back_online() {
    goToDeparture();
    f->bb.setDroneOnline(false);
    tickN(1);
    f->bb.setDroneOnline(true);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::ALARM, state());   // back online is not enough
    badgeReset();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());     // drone still detected inside
}

void test_alarm_timeout_reset_needs_drone_online() {
    goToLandingWait();
    tickN(ticksFor(ControllerTask::LANDING_TIMEOUT_MS));
    TEST_ASSERT_EQUAL(AlarmCause::LANDING_TIMEOUT, f->bb.getAlarmCause());
    f->bb.setDroneDetected(false);
    badgeReset();
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::DRONE_OUT, state());
}

void test_alarm_cause_cleared_after_reset_and_next_alarm() {
    goToAlarmFromIdle();
    badgeReset();
    tickN(1);
    goToDeparture();
    f->bb.setDroneOnline(false);
    tickN(1);
    TEST_ASSERT_EQUAL(AlarmCause::DRONE_OFFLINE, f->bb.getAlarmCause());
}

// ===========================================================================
// FULL CYCLE
// ===========================================================================

void test_full_mission_cycle() {
    goToLandingWait();
    f->bb.setDroneState(DroneState::AT_REST);
    f->bb.setDroneDetected(true);
    tickN(1);
    f->bb.setDoorState(DoorState::CLOSED);
    tickN(1);
    TEST_ASSERT_EQUAL(HangarState::IDLE, state());
    goToTakeoffPrep();
    TEST_ASSERT_EQUAL(HangarState::TAKEOFF_PREP, state());
}

int main() {
    UNITY_BEGIN();
    // idle
    RUN_TEST(test_starts_idle_with_door_closed);
    RUN_TEST(test_idle_takeoff_goes_to_takeoff_prep);
    RUN_TEST(test_idle_bad_weather_goes_to_denying);
    RUN_TEST(test_idle_no_drone_goes_to_denying);
    RUN_TEST(test_idle_ignores_landing_request);
    RUN_TEST(test_idle_emergency_goes_to_alarm);
    // takeoff prep / departure
    RUN_TEST(test_takeoff_prep_waits_for_door);
    RUN_TEST(test_takeoff_prep_emergency_goes_to_alarm);
    RUN_TEST(test_departure_sends_granted_with_req_id);
    RUN_TEST(test_departure_goes_to_drone_out);
    RUN_TEST(test_departure_needs_both_confirmations);
    RUN_TEST(test_departure_timeout_boundary);
    RUN_TEST(test_departure_offline_goes_to_alarm);
    RUN_TEST(test_departure_emergency_waits_for_drone_to_leave);
    // drone out
    RUN_TEST(test_drone_out_ignores_takeoff_request);
    RUN_TEST(test_drone_out_landing_goes_to_authenticating);
    RUN_TEST(test_drone_out_emergency_goes_to_alarm);
    // authenticating
    RUN_TEST(test_authenticating_sends_challenge_with_req_id);
    RUN_TEST(test_authenticating_keeps_door_closed);
    RUN_TEST(test_authenticating_valid_goes_to_landing_prep);
    RUN_TEST(test_authenticating_invalid_goes_to_denying);
    RUN_TEST(test_authenticating_valid_but_bad_weather_goes_to_denying);
    RUN_TEST(test_authenticating_ignores_response_with_other_req_id);
    RUN_TEST(test_authenticating_timeout_boundary);
    RUN_TEST(test_authenticating_emergency_goes_to_alarm);
    // denying
    RUN_TEST(test_denying_sends_denied_with_reason);
    RUN_TEST(test_denying_keeps_door_closed);
    RUN_TEST(test_denying_lasts_one_second_then_idle);
    RUN_TEST(test_denying_returns_to_drone_out_if_drone_outside);
    RUN_TEST(test_denying_ignores_requests);
    // landing prep
    RUN_TEST(test_landing_prep_opens_door);
    RUN_TEST(test_landing_prep_waits_for_door);
    RUN_TEST(test_landing_prep_door_open_goes_to_landing_wait);
    RUN_TEST(test_landing_prep_does_not_grant_yet);
    RUN_TEST(test_landing_prep_emergency_goes_to_alarm);
    // landing wait
    RUN_TEST(test_landing_wait_sends_granted);
    RUN_TEST(test_landing_wait_keeps_door_open);
    RUN_TEST(test_landing_wait_landed_goes_to_idle);
    RUN_TEST(test_landing_wait_needs_both_confirmations);
    RUN_TEST(test_landing_wait_timeout_boundary);
    RUN_TEST(test_landing_wait_offline_goes_to_alarm);
    RUN_TEST(test_landing_wait_emergency_waits_for_drone_to_land);
    // alarm
    RUN_TEST(test_alarm_closes_door);
    RUN_TEST(test_alarm_ignores_requests);
    RUN_TEST(test_alarm_stays_without_reset);
    RUN_TEST(test_alarm_emergency_reset_goes_to_idle_if_drone_inside);
    RUN_TEST(test_alarm_emergency_reset_goes_to_drone_out_if_drone_outside);
    RUN_TEST(test_alarm_offline_reset_refused_while_offline);
    RUN_TEST(test_alarm_offline_reset_accepted_when_back_online);
    RUN_TEST(test_alarm_timeout_reset_needs_drone_online);
    RUN_TEST(test_alarm_cause_cleared_after_reset_and_next_alarm);
    // full cycle
    RUN_TEST(test_full_mission_cycle);
    return UNITY_END();
}
