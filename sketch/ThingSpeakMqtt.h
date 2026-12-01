#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include "ThingSpeakTelemetry.h"

class ThingSpeakMqtt {
public:
    static constexpr int SUBMITTED = -1001;

    ThingSpeakMqtt(unsigned long channelId, const char* clientId,
                   const char* username, const char* password)
        : channelId(channelId), clientId(clientId), username(username), password(password) {}

    bool begin() {
        static_assert(MQTT_VERSION == MQTT_VERSION_3_1_1, "ThingSpeak requires MQTT 3.1.1");
        tls.setCACert(rootCa);
        tls.setHandshakeTimeout(5);
        mqtt.setServer(broker, port).setKeepAlive(25).setSocketTimeout(4);
        return formatThingSpeakTopic(topic, sizeof(topic), channelId) && mqtt.setBufferSize(512);
    }

    void poll() {
        if (WiFi.status() != WL_CONNECTED) {
            if (connected) {
                Serial.println("[MQTT] Connection lost: Wi-Fi offline");
                tls.stop();
                connected = false;
            }
            clockRequested = false;
            return;
        }
        if (time(nullptr) < 1704067200) { // Reject the ESP32's unset clock before TLS.
            if (!clockRequested) {
                Serial.println("[MQTT] Waiting for network time before TLS");
                configTime(0, 0, "pool.ntp.org", "time.google.com");
                clockRequested = true;
            }
            return;
        }
        if (connected) {
            if (mqtt.loop()) return;
            Serial.println("[MQTT] Connection lost");
            tls.stop();
            connected = false;
        }
        const unsigned long now = millis();
        if (attempted && now - lastAttempt < 10000UL) return;
        attempted = true;
        tls.stop();
        if (tls.connect(broker, port, 4000) != 1) {
            char detail[96];
            Serial.printf("[MQTT] TLS connection failed (code %d)\n", tls.lastError(detail, sizeof(detail)));
        } else if (mqtt.connect(clientId, username, password, nullptr, 0, false, nullptr, true)) {
            connected = true;
            Serial.println(wasConnected ? "[MQTT] Reconnected to ThingSpeak" : "[MQTT] Connected to ThingSpeak");
            wasConnected = true;
        } else {
            const int state = mqtt.state();
            const bool authRejected = state == MQTT_CONNECT_BAD_CREDENTIALS || state == MQTT_CONNECT_UNAUTHORIZED;
            Serial.printf("[MQTT] %s (code %d)\n",
                authRejected ? "Authentication rejected" : "Broker connection failed", state);
        }
        if (!connected) tls.stop();
        lastAttempt = millis();
    }

    int publish(const SafetyStatusRecord& record) {
        if (!connected || !mqtt.connected()) return -301;
        char payload[256];
        if (!formatThingSpeakPayload(payload, sizeof(payload), record)) return -1002;
        Serial.println("[MQTT] Publish attempt");
        return mqtt.publish(topic, payload, false) ? SUBMITTED : -1002; // QoS 0, retain=false.
    }

private:
    static constexpr const char* broker = "mqtt3.thingspeak.com";
    static constexpr uint16_t port = 8883;
    // DigiCert Global Root G2. Verified against the broker's chain using its DNS name.
    static constexpr const char* rootCa = R"pem(-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)pem";
    unsigned long channelId;
    const char* clientId;
    const char* username;
    const char* password;
    WiFiClientSecure tls;
    PubSubClient mqtt{tls};
    char topic[40]{};
    unsigned long lastAttempt = 0;
    bool attempted = false;
    bool connected = false;
    bool wasConnected = false;
    bool clockRequested = false;
};
