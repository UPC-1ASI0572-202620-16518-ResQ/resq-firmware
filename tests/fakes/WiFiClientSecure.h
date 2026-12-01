#pragma once
#include "Arduino.h"

class WiFiClientSecure {
public:
    void setCACert(const char* pem) { fake.caConfigured = pem && *pem; }
    void setHandshakeTimeout(unsigned long timeout) { fake.handshakeTimeout = timeout; }
    int connect(const char* host, uint16_t port, int32_t) {
        ++fake.tlsAttempts;
        fake.host = host;
        fake.port = port;
        return fake.socketOpen = fake.tlsAccepts;
    }
    int lastError(char*, size_t) { return -1; }
    void stop() { fake.socketOpen = false; }
};
