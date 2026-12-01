#pragma once
#include "WiFi.h"

struct FakeThingSpeak {
    bool begin(WiFiClient&) { return false; }
    template<class T> void setField(int, T) {}
    void setStatus(const char*) {}
    int writeFields(unsigned long, const char*) { return 0; }
};
inline FakeThingSpeak ThingSpeak;
