//
// Created by Eduard on 15/12/2026.
//

#include "WifiMqttClient.h"

#include <string.h>
#include "codec/Envelope.h"
#include "codec/MessageCodec.h"
#include "mqtt/Topics.h"

static const char* const CLIENT_ID = "dib-hangar";   // fixed: used by the broker ACL and the LWT

WifiMqttClient* WifiMqttClient::instance = nullptr;

WifiMqttClient::WifiMqttClient(const char* ssid, const char* wifiPassword,
                               const char* host, uint16_t port,
                               const char* mqttUser, const char* mqttPassword)
    : ssid(ssid), wifiPassword(wifiPassword),
      host(host), port(port),
      mqttUser(mqttUser), mqttPassword(mqttPassword),
      client(wifiClient) {}


// Setup

// Builds the STATUS message of the protocol: {"v":1,"type":"STATUS","src":"hangar",...}
static void buildStatus(bool online, char* buffer, size_t size) {
    Envelope env;
    env.type = MessageType::STATUS;
    env.src = MessageSrc::HANGAR;
    env.ts = millis();
    env.status.online = online;
    MessageCodec::encode(env, buffer, size);
}

void WifiMqttClient::begin() {
    instance = this;

    client.setServer(host, port);
    client.setCallback(onMessage);
    client.setBufferSize(MQTT_BUFFER_SIZE);
    client.setSocketTimeout(2);              // seconds to wait for the broker's answer (default 15)
    wifiClient.setTimeout(2000);             // ms for the TCP connection

    buildStatus(false, offlineMessage, sizeof offlineMessage);

    WiFi.mode(WIFI_STA);
    startWifi();
}

// Connection state machine

void WifiMqttClient::update() {
    bool wifiUp = WiFi.status() == WL_CONNECTED;

    // Wi-Fi lost: start again from the beginning, whatever we were doing
    if (!wifiUp && state != State::WIFI_CONNECTING) {
        Serial.println("[mqtt] Wi-Fi lost");
        startWifi();
        return;
    }

    switch (state) {
        case State::WIFI_CONNECTING:
            if (wifiUp) {
                Serial.print("[mqtt] Wi-Fi connected, IP ");
                Serial.println(WiFi.localIP());
                goTo(State::MQTT_CONNECTING);
            } else if (timeInState() >= WIFI_RETRY_MS) {
                Serial.println("[mqtt] Wi-Fi still not connected, retrying");
                startWifi();
            }
            break;

        case State::MQTT_CONNECTING:
            tryMqttConnect();                // one attempt, then CONNECTED or WAIT_RETRY
            break;

        case State::WAIT_RETRY:
            if (timeInState() >= MQTT_RETRY_MS) {
                goTo(State::MQTT_CONNECTING);
            }
            break;

        case State::CONNECTED:
            if (!client.connected()) {
                Serial.print("[mqtt] broker connection lost, state ");
                Serial.println(client.state());
                goTo(State::MQTT_CONNECTING);
            } else {
                client.loop();               // receives messages, keeps the connection alive
            }
            break;
    }
}

void WifiMqttClient::startWifi() {
    Serial.print("[mqtt] connecting to Wi-Fi ");
    Serial.println(ssid);
    WiFi.disconnect();
    WiFi.beginNoBlock(ssid, wifiPassword);   // returns at once, unlike WiFi.begin()
    goTo(State::WIFI_CONNECTING);
}

void WifiMqttClient::tryMqttConnect() {
    Serial.print("[mqtt] connecting to broker ");
    Serial.print(host);
    Serial.print(":");
    Serial.println(port);

    // empty user = no authentication
    const char* user = (mqttUser != nullptr && mqttUser[0] != '\0') ? mqttUser : nullptr;
    const char* password = (user != nullptr) ? mqttPassword : nullptr;

    // Last Will: the broker publishes "offline" (retained) if we disappear
    bool ok = client.connect(CLIENT_ID, user, password,
                             TOPIC_HANGAR_STATUS, 1, true, offlineMessage);
    if (!ok) {
        Serial.print("[mqtt] failed, state ");
        Serial.print(client.state());
        Serial.println(", retry in 5 s");
        goTo(State::WAIT_RETRY);
        return;
    }

    Serial.println("[mqtt] connected");
    buildStatus(true, onlineMessage, sizeof onlineMessage);
    client.publish(TOPIC_HANGAR_STATUS, onlineMessage, true);
    subscribeAll();                          // after every reconnection: the broker forgot them
    goTo(State::CONNECTED);
}

void WifiMqttClient::subscribeAll() {
    client.subscribe(TOPIC_DRONE_REQUEST, 1);
    client.subscribe(TOPIC_DRONE_STATE, 1);
    client.subscribe(TOPIC_DRONE_STATUS, 1);
    client.subscribe(TOPIC_CMD_HANGAR, 1);
}

void WifiMqttClient::goTo(State next) {
    state = next;
    stateSince = millis();
}

// IMqttClient

bool WifiMqttClient::isConnected() const {
    return state == State::CONNECTED;
}

bool WifiMqttClient::publish(const char* topic, const char* payload, bool retained) {
    if (!isConnected()) {
        return false;
    }
    return client.publish(topic, payload, retained);
}

bool WifiMqttClient::popIncoming(IncomingMessage& out) {
    return inbox.pop(out);
}

// Receiving

void WifiMqttClient::onMessage(char* topic, uint8_t* payload, unsigned int length) {
    if (instance != nullptr) {
        instance->storeMessage(topic, payload, length);
    }
}

// Called from inside client.loop(): only copy, no processing here
void WifiMqttClient::storeMessage(const char* topic, const uint8_t* payload, unsigned int length) {
    if (length > IncomingMessage::PAYLOAD_SIZE || strlen(topic) >= IncomingMessage::TOPIC_SIZE) {
        droppedIncoming++;
        return;
    }

    IncomingMessage message;
    strncpy(message.topic, topic, IncomingMessage::TOPIC_SIZE - 1);
    message.topic[IncomingMessage::TOPIC_SIZE - 1] = '\0';
    memcpy(message.payload, payload, length);   // NOT '\0'-terminated
    message.length = length;

    if (!inbox.push(message)) {
        droppedIncoming++;                       // CommTask is not keeping up
    }
}

