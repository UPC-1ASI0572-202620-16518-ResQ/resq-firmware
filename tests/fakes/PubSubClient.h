#pragma once
#include "WiFiClientSecure.h"

constexpr int MQTT_VERSION_3_1_1 = 4;
constexpr int MQTT_VERSION = MQTT_VERSION_3_1_1;
constexpr int MQTT_CONNECT_BAD_CREDENTIALS = 4;
constexpr int MQTT_CONNECT_UNAUTHORIZED = 5;

class PubSubClient {
public:
    explicit PubSubClient(WiFiClientSecure&) {}
    PubSubClient& setServer(const char*, uint16_t) { return *this; }
    PubSubClient& setKeepAlive(uint16_t value) { fake.keepAlive = value; return *this; }
    PubSubClient& setSocketTimeout(uint16_t value) { fake.socketTimeout = value; return *this; }
    bool setBufferSize(uint16_t value) { fake.buffer = value; return true; }
    bool connect(const char*, const char*, const char*, const char*, uint8_t, bool, const char*, bool clean) {
        ++fake.mqttAttempts;
        fake.cleanSession = clean;
        return fake.socketOpen && fake.brokerAccepts;
    }
    bool connected() const { return fake.socketOpen && fake.brokerAccepts; }
    bool loop() { ++fake.loops; return connected() && fake.loopSucceeds; }
    int state() const { return MQTT_CONNECT_UNAUTHORIZED; }
    bool publish(const char* topic, const char* payload, bool retained) {
        ++fake.publishes;
        fake.retained = retained;
        std::snprintf(fake.topic, sizeof(fake.topic), "%s", topic);
        std::snprintf(fake.payload, sizeof(fake.payload), "%s", payload);
        return fake.writeSucceeds;
    }
};
