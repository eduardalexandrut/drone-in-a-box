//
// Created by Eduard on 15/12/2026.
//

#ifndef DRONE_IN_A_BOX_WIFIMQTTCLIENT_H
#define DRONE_IN_A_BOX_WIFIMQTTCLIENT_H
#include <cstdint>
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "FixedQueue.h"
#include "mqtt/IMqttClient.h"
#include "mqtt/IncomingMessage.h"

// Real MQTT client: Wi-Fi + PubSubClient.
class WifiMqttClient : public IMqttClient {
public:
    static const int INBOX_SIZE = 8;
    static const uint16_t MQTT_BUFFER_SIZE = 512;        // PubSubClient default is 256
    static const unsigned long WIFI_RETRY_MS = 15000;    // restart the Wi-Fi join after this
    static const unsigned long MQTT_RETRY_MS = 5000;     // wait between broker attempts

    WifiMqttClient(const char* ssid, const char* wifiPassword,
                   const char* host, uint16_t port,
                   const char* mqttUser, const char* mqttPassword);

    // Call once in setup(), after Serial.begin()
    void begin();

    // IMqttClient
    void update() override;
    bool isConnected() const override;
    bool publish(const char* topic, const char* payload, bool retained) override;
    bool popIncoming(IncomingMessage& out) override;

    int getDroppedIncoming() const { return droppedIncoming; }

private:
    enum class State { WIFI_CONNECTING, MQTT_CONNECTING, WAIT_RETRY, CONNECTED };

    void startWifi();
    void tryMqttConnect();
    void subscribeAll();
    void goTo(State next);
    unsigned long timeInState() const { return millis() - stateSince; }

    // PubSubClient calls a plain function, not a method of an object:
    // the static function forwards to the one instance.
    static void onMessage(char* topic, uint8_t* payload, unsigned int length);
    void storeMessage(const char* topic, const uint8_t* payload, unsigned int length);
    static WifiMqttClient* instance;

    const char* ssid;
    const char* wifiPassword;
    const char* host;
    uint16_t port;
    const char* mqttUser;
    const char* mqttPassword;

    WiFiClient wifiClient;
    PubSubClient client;
    FixedQueue<IncomingMessage, INBOX_SIZE> inbox;

    State state = State::WIFI_CONNECTING;
    unsigned long stateSince = 0;
    int droppedIncoming = 0;     // inbox full or payload too long

    // JSON of the hangar's STATUS message (Last Will and "online")
    char offlineMessage[128] = {};
    char onlineMessage[128] = {};
};



#endif //DRONE_IN_A_BOX_WIFIMQTTCLIENT_H
