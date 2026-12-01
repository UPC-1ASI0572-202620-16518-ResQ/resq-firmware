#include <cassert>
#include <cstring>
#include <limits>
#include "ThingSpeakMqtt.h"
#include "ResQConfig.h"

#undef time

int main() {
    static_assert(ResQConfig::PUBLISH_INTERVAL_MS == 20000UL);
    static_assert(selectThingSpeakTransport(false) == ThingSpeakTransport::MQTT);
    static_assert(selectThingSpeakTransport(true) == ThingSpeakTransport::HTTP);
    assert(hasThingSpeakCredentials(ThingSpeakTransport::MQTT, "", "fixture", "fixture", "fixture"));
    assert(!hasThingSpeakCredentials(ThingSpeakTransport::MQTT, "fixture-http", "fixture", "fixture", ""));
    assert(hasThingSpeakCredentials(ThingSpeakTransport::HTTP, "fixture-http", "", "", ""));
    assert(!hasThingSpeakCredentials(ThingSpeakTransport::HTTP, "", "fixture", "fixture", "fixture"));

    const SafetyStatusRecord record(350, 27.5, -56, true, false, 81, "ALERTA GAS", "DEMO");
    char topic[40];
    char payload[256];
    assert(formatThingSpeakTopic(topic, sizeof(topic), 12345));
    assert(std::strcmp(topic, "channels/12345/publish") == 0);
    assert(!formatThingSpeakTopic(topic, 8, 12345));
    assert(!formatThingSpeakTopic(topic, sizeof(topic), 0));
    assert(formatThingSpeakPayload(payload, sizeof(payload), record));
    constexpr const char* expected =
        "field1=350&field2=27.50&field3=-56&field4=1&field5=0&field6=81.00&status=DEMO%3A%20ALERTA%20GAS";
    assert(std::strcmp(payload, expected) == 0);
    assert(!formatThingSpeakPayload(payload, 20, record));
    assert(!formatThingSpeakPayload(payload, sizeof(payload),
        SafetyStatusRecord(350, std::numeric_limits<float>::quiet_NaN(), -56, false, true, 81, nullptr)));
    assert(!formatThingSpeakPayload(payload, sizeof(payload),
        SafetyStatusRecord(350, 27.5, -56, false, true, 101, nullptr)));
    assert(formatThingSpeakPayload(payload, sizeof(payload),
        SafetyStatusRecord(700, -2.25, -74, false, true, 100, nullptr)));
    assert(std::strcmp(payload, "field1=700&field2=-2.25&field3=-74&field4=0&field5=1&field6=100.00") == 0);

    ThingSpeakMqtt mqtt(12345, "fixture", "fixture", "fixture");
    assert(mqtt.begin());
    assert(fake.caConfigured && fake.buffer == 512 && fake.handshakeTimeout == 5);
    assert(fake.keepAlive == 25 && fake.socketTimeout == 4);
    mqtt.poll();
    assert(fake.tlsAttempts == 0 && mqtt.publish(record) == -301);
    fake.wifi = WL_CONNECTED;
    mqtt.poll();
    mqtt.poll();
    assert(fake.timeRequests == 1 && fake.tlsAttempts == 0);

    fake.epoch = 1800000000;
    mqtt.poll(); // TLS validation fails; credentials never reach MQTT.
    assert(fake.tlsAttempts == 1 && fake.mqttAttempts == 0 && fake.port == 8883);
    assert(std::strcmp(fake.host, "mqtt3.thingspeak.com") == 0);
    fake.now = 9999;
    mqtt.poll();
    assert(fake.tlsAttempts == 1);

    fake.now = 10000;
    fake.tlsAccepts = true;
    mqtt.poll(); // Transport connects, broker rejects authentication.
    assert(fake.tlsAttempts == 2 && fake.mqttAttempts == 1 && !fake.socketOpen);
    assert(mqtt.publish(record) == -301 && fake.publishes == 0);

    fake.now = 20000;
    fake.brokerAccepts = true;
    mqtt.poll();
    mqtt.poll();
    assert(fake.loops == 1 && fake.cleanSession);
    assert(mqtt.publish(record) == ThingSpeakMqtt::SUBMITTED);
    assert(!fake.retained && fake.publishes == 1);
    assert(std::strcmp(fake.topic, "channels/12345/publish") == 0);
    assert(std::strcmp(fake.payload, expected) == 0);

    fake.writeSucceeds = false;
    assert(mqtt.publish(record) == -1002 && fake.publishes == 2);
    fake.wifi = 0;
    mqtt.poll();
    assert(!fake.socketOpen && mqtt.publish(record) == -301);
    fake.wifi = WL_CONNECTED;
    fake.now = 29999;
    mqtt.poll();
    assert(fake.mqttAttempts == 2);
    fake.now = 30000;
    mqtt.poll();
    assert(fake.mqttAttempts == 3 && fake.socketOpen && fake.publishes == 2);
    fake.loopSucceeds = false;
    mqtt.poll();
    assert(!fake.socketOpen && mqtt.publish(record) == -301);

    std::puts("PASS: transport selection, six fields, provenance, invalid samples, MQTT TLS gates and reconnects");
}
