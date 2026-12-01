#pragma once

#include <cstdint>
#include <cstdio>
#include <time.h>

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

inline unsigned long millis() { return fake.now; }
inline time_t fakeTime(time_t*) { return fake.epoch; }
#define time fakeTime
inline void configTime(long, int, const char*, const char*) { ++fake.timeRequests; }

struct SerialFixture {
    void println(const char*) {}
    template<class... Args>
    void printf(const char*, Args...) {}
};
inline SerialFixture Serial;
