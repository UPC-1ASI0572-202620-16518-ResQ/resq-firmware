#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <time.h>
#include <utility>

constexpr int WL_CONNECTED = 3;

struct NetworkFixture {
    unsigned long now = 0;
    time_t epoch = 0;
    int wifi = 0;
    bool caConfigured = false;
    bool tlsAccepts = false;
    bool socketOpen = false;
    bool brokerAccepts = false;
    bool writeSucceeds = true;
    bool loopSucceeds = true;
    bool cleanSession = false;
    bool retained = true;
    uint16_t port = 0, buffer = 0, keepAlive = 0, socketTimeout = 0;
    unsigned long handshakeTimeout = 0;
    unsigned timeRequests = 0, tlsAttempts = 0, mqttAttempts = 0, loops = 0, publishes = 0;
    const char* host = nullptr;
    char topic[40]{}, payload[256]{};
};
inline NetworkFixture fake;

constexpr int LOW = 0, HIGH = 1, INPUT = 0, OUTPUT = 1, INPUT_PULLUP = 2, ADC_11db = 3;
inline int pins[40]{};
inline int gasAdc = 600;
inline void pinMode(int, int) {}
inline void analogReadResolution(int) {}
inline void analogSetPinAttenuation(int, int) {}
inline int analogRead(int) { return gasAdc; }
inline int digitalRead(int pin) { return pins[pin]; }
inline void digitalWrite(int pin, int value) { pins[pin] = value; }
inline int constrain(int value, int low, int high) { return value < low ? low : value > high ? high : value; }
inline int esp_random() { return 0; }
inline void randomSeed(unsigned long) {}
inline long random(long, long) { return 0; }

class String : public std::string {
public:
    using std::string::string;
    explicit String(std::string text = {}) : std::string(std::move(text)) {}
    void trim() {} // Tests feed canonical commands.
    void toUpperCase() {}
    bool isEmpty() const { return empty(); }
    bool startsWith(const char* prefix) const { return rfind(prefix, 0) == 0; }
    bool equals(const char* text) const { return *this == text; }
    String substring(size_t offset) const { return String(substr(offset)); }
    float toFloat() const { return std::strtof(c_str(), nullptr); }
};

inline unsigned long millis() { return fake.now; }
inline time_t fakeTime(time_t*) { return fake.epoch; }
#define time fakeTime
inline void configTime(long, int, const char*, const char*) { ++fake.timeRequests; }

struct SerialFixture {
    std::string input, output;
    bool available() const { return !input.empty(); }
    String readStringUntil(char) { return String(std::exchange(input, {})); }
    void println(const char*) {}
    template<class... Args>
    void printf(const char* format, Args... args) {
        char line[160];
        std::snprintf(line, sizeof(line), format, args...);
        output += line;
    }
};
inline SerialFixture Serial;
