#include <cassert>
#include "ResQMonitorDevice.h"

#undef time

namespace {
constexpr ResQPinMap pinMap{34, 4, 33, 23, 22, 2, 27, 0, 21, 19, 25};
constexpr CloudCredentials offline{"", "", 0, "", "", "", "", ThingSpeakTransport::MQTT};

struct DeviceFixture {
    explicit DeviceFixture(LabRoute route)
        : device(pinMap, route, {true, true, true}, offline) {
        fake = {};
        WiFi = {};
        pins[pinMap.bootButtonPin] = HIGH;
        pins[pinMap.motionPin] = LOW;
        gasAdc = 450;
        dhtTemperature = 24.0f;
        dhtHumidity = 50.0f;
        device.begin();
    }

    void tick(unsigned long elapsed = 0) {
        fake.now += elapsed;
        device.update();
    }

    void setButton(int state) {
        pins[pinMap.bootButtonPin] = state;
        tick();
        tick(35);
    }

    void shortPress() {
        setButton(LOW);
        setButton(HIGH);
        tick(421);
    }

    void doublePress() {
        setButton(LOW);
        setButton(HIGH);
        tick(100);
        setButton(LOW);
        setButton(HIGH);
    }

    void longPress() {
        setButton(LOW);
        tick(1600);
        setButton(HIGH);
    }

    ResQMonitorDevice device;
};

void briefSensorGapsDoNotTakeBackTheScreen() {
    DeviceFixture fixture(LabRoute::ROUTE_3_REAL_WITH_ALARM);
    fixture.tick(120000);

    pins[pinMap.motionPin] = HIGH;
    fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA" && pins[pinMap.buzzerPin] == HIGH);
    fixture.shortPress();
    fixture.shortPress();
    assert(oledFrame[0] == "RED / NUBE");
    for (int i = 0; i < 3; ++i) fixture.tick(2000);

    // The PIR latch expires, then movement resumes before a stable clear period.
    pins[pinMap.motionPin] = LOW;
    fixture.tick(5000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.buzzerPin] == LOW);
    pins[pinMap.motionPin] = HIGH;
    fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE");
    assert(pins[pinMap.buzzerPin] == HIGH);

    // Overlapping environmental alarms keep their outputs during manual navigation.
    gasAdc = 3000;
    dhtTemperature = 55.0f;
    dhtHumidity = 97.0f;
    fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.redLedPin] == HIGH);
    fixture.shortPress();
    assert(oledFrame[0] == "DIAGNOSTICO" && pins[pinMap.boardLedPin] == HIGH);
    fixture.shortPress();
    assert(oledFrame[0] == "RESQ");
    fixture.shortPress();
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.redLedPin] == HIGH);

    gasAdc = 450;
    dhtTemperature = 24.0f;
    dhtHumidity = 50.0f;
    pins[pinMap.motionPin] = LOW;
    fixture.tick(5000);
    assert(pins[pinMap.buzzerPin] == LOW && pins[pinMap.greenLedPin] == HIGH);
    dhtTemperature = NAN;
    fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.buzzerPin] == LOW);

    dhtTemperature = 24.0f;
    fixture.tick(2000);
    for (int i = 0; i < 3; ++i) fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.greenLedPin] == HIGH);
    gasAdc = 3000;
    fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA" && pins[pinMap.buzzerPin] == HIGH);
}

void persistentAlertKeepsTheChosenPage() {
    DeviceFixture fixture(LabRoute::ROUTE_3_REAL_WITH_ALARM);
    assert(oledFrame[0] == "RESQ"); // An initial DHT sample has not arrived yet.
    fixture.tick(120000);
    fixture.shortPress();
    assert(oledFrame[0] == "RED / NUBE" && oledFrame[2] == "WiFi: SIN RED" && oledFrame[3] == "RSSI: 0 dBm");
    fixture.shortPress();
    assert(oledFrame[0] == "DIAGNOSTICO");
    fixture.shortPress();
    assert(oledFrame[0] == "RESQ");

    gasAdc = 3000;
    fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA" && oledFrame[2] == "ALERTA GAS");
    assert(pins[pinMap.redLedPin] == HIGH && pins[pinMap.greenLedPin] == LOW);
    assert(pins[pinMap.buzzerPin] == HIGH);
    fixture.tick(220);
    assert(pins[pinMap.buzzerPin] == LOW);
    fixture.tick(200);
    assert(pins[pinMap.buzzerPin] == HIGH);

    fixture.shortPress();
    assert(oledFrame[0] == "RESQ");
    fixture.shortPress();
    assert(oledFrame[0] == "RED / NUBE");
    for (int i = 0; i < 3; ++i) fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.redLedPin] == HIGH);
    dhtTemperature = 55.0f;
    pins[pinMap.motionPin] = HIGH;
    fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.boardLedPin] == HIGH);
    fixture.tick(250);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.yellowLedPin] == HIGH);
    fixture.doublePress();
    assert(oledFrame[0] == "MENU DEMO" && pins[pinMap.redLedPin] == HIGH);
    fixture.doublePress();
    assert(oledFrame[0] == "RED / NUBE");

    gasAdc = 450; // Temperature still keeps the same episode active.
    fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE");
    dhtTemperature = 24.0f;
    pins[pinMap.motionPin] = LOW;
    fixture.tick(5000);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.buzzerPin] == LOW);
    assert(pins[pinMap.greenLedPin] == HIGH);
    for (int i = 0; i < 3; ++i) fixture.tick(2000);
    fixture.shortPress();
    assert(oledFrame[0] == "DIAGNOSTICO");

    gasAdc = 3000;
    fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA");
    gasAdc = 450;
    fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA" && oledFrame[2] == "VERIFICANDO CIERRE");
    assert(pins[pinMap.buzzerPin] == LOW && pins[pinMap.greenLedPin] == HIGH);
    for (int i = 0; i < 2; ++i) fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA" && oledFrame[2] == "VERIFICANDO CIERRE");
    fixture.tick(2000);
    assert(oledFrame[0] == "ALERTA" && oledFrame[2] == "ALERTA FINALIZADA");
    fixture.shortPress();
    assert(oledFrame[0] == "RESQ");
}

void manualSelectionWinsOverAlertDetectedByThePress() {
    DeviceFixture fixture(LabRoute::ROUTE_3_REAL_WITH_ALARM);
    fixture.tick(120000);
    fixture.setButton(LOW);
    fixture.setButton(HIGH);
    gasAdc = 3000;
    fixture.tick(421);
    assert(oledFrame[0] == "RED / NUBE" && pins[pinMap.buzzerPin] == HIGH);
    fixture.tick(2000);
    assert(oledFrame[0] == "RED / NUBE");
    fixture.shortPress();
    assert(oledFrame[0] == "DIAGNOSTICO");
    fixture.shortPress();
    assert(oledFrame[0] == "RESQ"); // The normal cycle stays at three pages.
}

void demoGesturesContinueToWork() {
    DeviceFixture fixture(LabRoute::ROUTE_1_SIMULATED);
    fixture.doublePress();
    assert(oledFrame[0] == "MENU DEMO" && oledFrame[2] == "Prueba: GAS");
    fixture.shortPress();
    assert(oledFrame[2] == "Prueba: TEMPERATURA");
    fixture.longPress();
    assert(oledFrame[0] == "ALERTA" && oledFrame[1] == "DEMO");
    fixture.shortPress();
    assert(oledFrame[0] == "MODO DEMO");
    fixture.shortPress();
    assert(oledFrame[0] == "RED / NUBE" && oledFrame[1] == "DEMO");
    fixture.longPress();
    assert(oledFrame[0] == "RED / NUBE" && oledFrame[1] != "DEMO");
    fixture.doublePress();
    assert(oledFrame[0] == "MENU DEMO");
    fixture.doublePress();
    assert(oledFrame[0] == "RED / NUBE");
}

void wifiRetryIsIndependentOfTelemetry() {
    fake = {};
    WiFi = {};
    WiFiConnection configured("fixture-network", "fixture-key");
    assert(!configured.begin() && WiFi.begins == 1 && !WiFi.autoReconnect);
    fake.wifi = WL_NO_SSID_AVAIL;
    fake.now = 24999;
    configured.poll();
    assert(WiFi.begins == 1 && WiFi.disconnects == 0);
    fake.now = 25000;
    configured.poll();
    assert(WiFi.begins == 2 && WiFi.disconnects == 0);
    fake.wifi = WL_CONNECTED;
    configured.poll();
    assert(configured.getRssiDbm() == -60);
    fake.wifi = WL_DISCONNECTED;
    fake.now = 26000;
    configured.poll();
    fake.now = 50999;
    configured.poll();
    assert(configured.getRssiDbm() == 0 && WiFi.begins == 2);
    fake.now = 51000;
    configured.poll();
    assert(WiFi.begins == 3 && WiFi.disconnects == 0);

    WiFiConnection missing("", "");
    assert(!missing.begin());
    fake.now += 50000;
    missing.poll();
    assert(WiFi.begins == 3 && fake.tlsAttempts == 0 && fake.mqttAttempts == 0);
}

void wifiPreservesAssociationWhileWaitingForIp() {
    fake = {};
    WiFi = {};
    fake.wifi = WL_DISCONNECTED;
    WiFiConnection configured("fixture-network", "fixture-key");
    assert(!configured.begin());

    // The AP can associate just as the original retry timer expires.
    fake.now = 24999;
    fake.wifi = WL_IDLE_STATUS;
    WiFi.STA.associated = true;
    configured.poll();
    fake.now = 25000;
    configured.poll();
    assert(WiFi.begins == 1 && WiFi.disconnects == 0);

    // Protect the link even when the status event has not caught up with it.
    fake.now = 51000;
    fake.wifi = WL_DISCONNECTED;
    configured.poll();
    assert(WiFi.begins == 1 && WiFi.disconnects == 0);

    fake.wifi = WL_CONNECTED;
    configured.poll();
    assert(configured.getRssiDbm() == -60);

    // A lost IPv4 lease does not mean that the station left the AP.
    fake.now = 52000;
    fake.wifi = WL_IDLE_STATUS;
    configured.poll();
    fake.now = 77000;
    configured.poll();
    assert(WiFi.begins == 1 && WiFi.disconnects == 0);

    // An actual disconnection still permits recovery.
    fake.wifi = WL_DISCONNECTED;
    WiFi.STA.associated = false;
    fake.now = 102000;
    configured.poll();
    assert(WiFi.begins == 2 && WiFi.disconnects == 0);
}

void wifiEventsReportStagesAndCodesWithoutCredentials() {
    fake = {};
    WiFi = {};
    Serial.output.clear();
    WiFiConnection configured("fixture-network", "fixture-key");
    configured.begin();
    assert(WiFi.callback);

    WiFi.callback(ARDUINO_EVENT_WIFI_STA_START, {});
    fake.now = 100;
    WiFi.callback(ARDUINO_EVENT_WIFI_STA_CONNECTED, {});
    fake.now = 500;
    WiFi.callback(ARDUINO_EVENT_WIFI_STA_GOT_IP, {});
    fake.now = 600;
    WiFi.callback(ARDUINO_EVENT_WIFI_STA_LOST_IP, {});
    fake.now = 700;
    WiFi.callback(ARDUINO_EVENT_WIFI_STA_DISCONNECTED, {{201}});
    WiFi.callback(ARDUINO_EVENT_OTHER, {});

    assert(Serial.output.find("t=0ms STA_START") != std::string::npos);
    assert(Serial.output.find("t=100ms STA_CONNECTED (esperando IP)") != std::string::npos);
    assert(Serial.output.find("t=500ms STA_GOT_IP") != std::string::npos);
    assert(Serial.output.find("t=600ms STA_LOST_IP") != std::string::npos);
    assert(Serial.output.find("t=700ms STA_DISCONNECTED reason=201") != std::string::npos);
    assert(Serial.output.find("fixture-network") == std::string::npos);
    assert(Serial.output.find("fixture-key") == std::string::npos);
    assert(WiFi.begins == 1 && WiFi.disconnects == 0);
}
}

int main() {
    briefSensorGapsDoNotTakeBackTheScreen();
    persistentAlertKeepsTheChosenPage();
    manualSelectionWinsOverAlertDetectedByThePress();
    demoGesturesContinueToWork();
    wifiPreservesAssociationWhileWaitingForIp();
    wifiRetryIsIndependentOfTelemetry();
    wifiEventsReportStagesAndCodesWithoutCredentials();
    std::puts("PASS: OLED navigation, persistent and overlapping alerts, GPIO output, BOOT gestures, offline/demo, Wi-Fi retries and event diagnostics");
}
