//
// Created by Eduard on 24/11/2026.
//

#ifndef DRONE_IN_A_BOX_SECRETS_EXAMPLE_H
#define DRONE_IN_A_BOX_SECRETS_EXAMPLE_H
#include <cstdint>

#include "CardId.h"
static const CardId AUTHORIZED_CARDS[] = {
    { { 0x00, 0x00, 0x00, 0x00 }, 4 } //example
};
static const int AUTHORIZED_CARDS_COUNT = sizeof(AUTHORIZED_CARDS) / sizeof(AUTHORIZED_CARDS[0]);

// --- Wi-Fi (2.4 GHz only) ---------------------------------------------------
static const char* const WIFI_SSID = "your-network-name";
static const char* const WIFI_PASSWORD = "your-wifi-password";

// --- MQTT broker --------------------------------------------------------------
static const char* const MQTT_HOST = "192.168.1.100";   // IPv4 of the PC running Docker (ipconfig)
static const uint16_t MQTT_PORT = 1883;

// Broker authentication: leave empty while Mosquitto has allow_anonymous true
static const char* const MQTT_USER = "";
static const char* const MQTT_PASSWORD = "";

#endif //DRONE_IN_A_BOX_SECRETS_EXAMPLE_H
