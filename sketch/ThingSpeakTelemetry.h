#pragma once

#include <cstdio>
#include "SafetyStatusRecord.h"

enum class ThingSpeakTransport { MQTT, HTTP };

constexpr ThingSpeakTransport selectThingSpeakTransport(bool useHttp) {
    return useHttp ? ThingSpeakTransport::HTTP : ThingSpeakTransport::MQTT;
}

inline bool hasThingSpeakCredentials(ThingSpeakTransport transport, const char* writeApiKey,
                                      const char* clientId, const char* username, const char* password) {
    return transport == ThingSpeakTransport::HTTP ? writeApiKey && *writeApiKey
        : clientId && *clientId && username && *username && password && *password;
}

inline bool formatThingSpeakTopic(char* output, size_t size, unsigned long channelId) {
    if (channelId == 0) return false;
    const int length = snprintf(output, size, "channels/%lu/publish", channelId);
    return length > 0 && static_cast<size_t>(length) < size;
}

inline bool formatThingSpeakStatus(char* output, size_t size, const SafetyStatusRecord& record) {
    const char* source = record.getSourceLabel();
    const char* status = record.hasStatusMessage() ? record.getStatusMessage() : "";
    const int length = snprintf(output, size, "%s%s%s", source ? source : "",
        source && *status ? ": " : "", status);
    return length >= 0 && static_cast<size_t>(length) < size;
}

inline bool formatThingSpeakPayload(char* output, size_t size, const SafetyStatusRecord& record) {
    if (!record.hasValidMeasurements()) return false;
    const int length = snprintf(output, size,
        "field1=%d&field2=%.2f&field3=%d&field4=%d&field5=%d&field6=%.2f",
        record.getGasRawLevel(), record.getTemperatureCelsius(), record.getRssiDbm(),
        record.getAlarmFlag(), record.getMotionFlag(), record.getHumidityPercent());
    if (length < 0 || static_cast<size_t>(length) >= size) return false;
    char status[48];
    if (!formatThingSpeakStatus(status, sizeof(status), record)) return false;
    if (!*status) return true;

    const int suffix = snprintf(output + length, size - length, "&status=");
    if (suffix < 0 || static_cast<size_t>(suffix) >= size - length) return false;
    size_t offset = length + suffix;
    for (const unsigned char* c = reinterpret_cast<const unsigned char*>(status); *c; ++c) {
        const int written = ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') ||
            (*c >= '0' && *c <= '9') || *c == '-' || *c == '_' || *c == '.' || *c == '~')
            ? snprintf(output + offset, size - offset, "%c", *c)
            : snprintf(output + offset, size - offset, "%%%02X", static_cast<unsigned int>(*c));
        if (written < 0 || static_cast<size_t>(written) >= size - offset) return false;
        offset += written;
    }
    return true;
}
