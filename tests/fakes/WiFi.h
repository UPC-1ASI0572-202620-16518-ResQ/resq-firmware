#pragma once
#include "Arduino.h"

using wl_status_t = int;
constexpr int WIFI_STA = 1, WIFI_POWER_19_5dBm = 78;

struct FakeIp {
    String toString() const { return String("127.0.0.1"); }
};

struct WiFiFixture {
    unsigned begins = 0, disconnects = 0;
    bool autoReconnect = true;
    int status() const { return fake.wifi; }
    void mode(int) {}
    void setAutoReconnect(bool enabled) { autoReconnect = enabled; }
    void setTxPower(int) {}
    void begin(const char*, const char*) { ++begins; }
    void disconnect(bool, bool) { ++disconnects; }
    int RSSI() const { return -60; }
    FakeIp localIP() const { return {}; }
    String macAddress() const { return String("00:00:00:00:00:00"); }
};

class WiFiClient {};
inline WiFiFixture WiFi;
