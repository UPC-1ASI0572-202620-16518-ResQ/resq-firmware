#pragma once
#include "Arduino.h"

using wl_status_t = int;
constexpr wl_status_t WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL = 1, WL_DISCONNECTED = 6;
constexpr int WIFI_STA = 1, WIFI_POWER_19_5dBm = 78;

enum arduino_event_id_t {
    ARDUINO_EVENT_WIFI_STA_START,
    ARDUINO_EVENT_WIFI_STA_CONNECTED,
    ARDUINO_EVENT_WIFI_STA_GOT_IP,
    ARDUINO_EVENT_WIFI_STA_LOST_IP,
    ARDUINO_EVENT_WIFI_STA_DISCONNECTED,
    ARDUINO_EVENT_OTHER
};
struct arduino_event_info_t {
    struct Disconnected { uint8_t reason; } wifi_sta_disconnected;
};
using WifiCallback = void (*)(arduino_event_id_t, arduino_event_info_t);

struct FakeIp {
    String toString() const { return String("127.0.0.1"); }
};

struct WiFiFixture {
    unsigned begins = 0, disconnects = 0;
    bool autoReconnect = true;
    WifiCallback callback = nullptr;
    void onEvent(WifiCallback handler) { callback = handler; }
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
