#ifndef THINGSPEAK_PUBLISHER_H
#define THINGSPEAK_PUBLISHER_H

/**
 * @file ThingSpeakPublisher.h
 * @brief Publishes snapshots on a dedicated task so network operations leave the local loop responsive.
 *
 * Channel fields:
 *   Field 1 Gas MQ-2 (raw) | Field 2 Temperatura (C) | Field 3 RSSI (dBm)
 *   Field 4 Alarma (0/1)   | Field 5 Movimiento (0/1) | Field 6 Humedad (%)
 *
 * @author ResQ IoT development team
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ThingSpeak.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <type_traits>
#include "ThingSpeakMqtt.h"

/**
 * @class ThingSpeakPublisher
 * @brief Fills the channel fields and writes them in a single request.
 */
class ThingSpeakPublisher {
public:
    static constexpr unsigned int FIELD_GAS = 1;
    static constexpr unsigned int FIELD_TEMPERATURE = 2;
    static constexpr unsigned int FIELD_RSSI = 3;
    static constexpr unsigned int FIELD_ALARM = 4;
    static constexpr unsigned int FIELD_MOTION = 5;
    static constexpr unsigned int FIELD_HUMIDITY = 6;
    static constexpr int RESULT_INVALID_SAMPLE = -1000; // local rejection; no request sent
    // Result codes explained in part E of the lab guide
    static constexpr int RESULT_OK = 200;
    static constexpr int RESULT_BAD_API_KEY = 404;
    static constexpr int RESULT_TOO_SOON = -401;
    static constexpr int RESULT_NO_CONNECTION = -301;

    static constexpr int RESULT_MQTT_SUBMITTED = ThingSpeakMqtt::SUBMITTED;
    static constexpr int RESULT_LOCAL_ERROR = -1002;

    ThingSpeakPublisher(unsigned long channelId, const char* writeApiKey,
                        const char* clientId, const char* username, const char* password,
                        ThingSpeakTransport transport)
        : channelId(channelId), writeApiKey(writeApiKey), mqtt(channelId, clientId, username, password),
          transport(transport), configured(channelId != 0 &&
              hasThingSpeakCredentials(transport, writeApiKey, clientId, username, password)) {}

    void begin() {
        static_assert(std::is_trivially_copyable<SafetyStatusRecord>::value, "Queue requires a value snapshot");
        Serial.printf("[%s] Transport selected\n", transportLabel());
        if (!configured) {
            Serial.printf("[%s] Channel or credentials missing; telemetry disabled\n", transportLabel());
            return;
        }
        if (usesMqtt() ? !mqtt.begin() : !ThingSpeak.begin(networkClient)) {
            Serial.printf("[%s] Transport initialization failed\n", transportLabel());
            return;
        }
        samples = xQueueCreate(1, sizeof(SafetyStatusRecord));
        results = xQueueCreate(1, sizeof(int));
        ready = samples && results && xTaskCreate(runTask, "resq-telemetry", 10240, this, 1, nullptr) == pdPASS;
        if (!ready) {
            Serial.printf("[%s] Could not start telemetry task\n", transportLabel());
            if (samples) vQueueDelete(samples);
            if (results) vQueueDelete(results);
        }
    }

    bool submit(const SafetyStatusRecord& record) {
        return ready && xQueueSend(samples, &record, 0) == pdPASS;
    }

    bool receiveResult(int& result) {
        return ready && xQueueReceive(results, &result, 0) == pdPASS;
    }

    const char* transportLabel() const { return usesMqtt() ? "MQTT" : "HTTP"; }

private:
    bool usesMqtt() const { return transport == ThingSpeakTransport::MQTT; }

    static void runTask(void* owner) { static_cast<ThingSpeakPublisher*>(owner)->run(); }

    void run() {
        SafetyStatusRecord sample(0, 0, 0, false, false, 0, nullptr);
        for (;;) {
            if (usesMqtt()) mqtt.poll();
            if (xQueueReceive(samples, &sample, pdMS_TO_TICKS(100)) == pdPASS) {
                const int result = WiFi.status() == WL_CONNECTED
                    ? (usesMqtt() ? mqtt.publish(sample) : publishHttp(sample))
                    : RESULT_NO_CONNECTION;
                xQueueOverwrite(results, &result);
            }
        }
    }

    int publishHttp(const SafetyStatusRecord& record) {
        if (!record.hasValidMeasurements()) return RESULT_INVALID_SAMPLE;
        ThingSpeak.setField(FIELD_GAS, record.getGasRawLevel());
        ThingSpeak.setField(FIELD_TEMPERATURE, record.getTemperatureCelsius());
        ThingSpeak.setField(FIELD_RSSI, record.getRssiDbm());
        ThingSpeak.setField(FIELD_ALARM, record.getAlarmFlag());
        ThingSpeak.setField(FIELD_MOTION, record.getMotionFlag());
        ThingSpeak.setField(FIELD_HUMIDITY, record.getHumidityPercent());
        char status[48];
        if (!formatThingSpeakStatus(status, sizeof(status), record)) return RESULT_LOCAL_ERROR;
        if (*status) ThingSpeak.setStatus(status);
        Serial.println("[HTTP] Publish attempt");
        return ThingSpeak.writeFields(channelId, writeApiKey);
    }

public:
    static const char* describeResult(int resultCode) {
        switch (resultCode) {
            case RESULT_INVALID_SAMPLE: return "muestra invalida: envio omitido";
            case RESULT_OK: return "Write accepted (HTTP 200)";
            case RESULT_MQTT_SUBMITTED: return "Publish submitted (QoS 0)";
            case RESULT_LOCAL_ERROR: return "Local publish error";
            case RESULT_BAD_API_KEY: return "Write API Key incorrecta: revisa secrets.h";
            case RESULT_TOO_SOON: return "enviado antes de 15 s";
            case RESULT_NO_CONNECTION: return "No publish connection";
            default: return "error, revisa Wi-Fi y secrets.h";
        }
    }

private:
    WiFiClient networkClient;
    unsigned long channelId;
    const char* writeApiKey;
    ThingSpeakMqtt mqtt;
    const ThingSpeakTransport transport;
    const bool configured;
    bool ready = false;
    QueueHandle_t samples = nullptr;
    QueueHandle_t results = nullptr;
};

#endif // THINGSPEAK_PUBLISHER_H
