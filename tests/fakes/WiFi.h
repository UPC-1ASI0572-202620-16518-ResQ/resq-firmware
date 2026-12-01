#pragma once
#include "Arduino.h"

using wl_status_t = int;
constexpr wl_status_t WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL = 1, WL_DISCONNECTED = 6;
constexpr int WIFI_STA = 1, WIFI_POWER_19_5dBm = 78;

struct FakeIp {
    String toString() const { return String("127.0.0.1"); }
};

struct WiFiFixture {
    unsigned begins = 0, disconnects = 0;
    bool autoReconnect = true;
    struct Station {
        bool associated = false;
        bool connected() const { return associated; }
    } STA;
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
