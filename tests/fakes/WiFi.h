#pragma once
#include "Arduino.h"

struct WiFiFixture {
    int status() const { return fake.wifi; }
};
inline WiFiFixture WiFi;
