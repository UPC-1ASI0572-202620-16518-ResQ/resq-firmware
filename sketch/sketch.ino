/**
 * @file sketch.ino
 * @brief ResQ 2.0: monitor real + DEMO + ThingSpeak (Arduino IDE, ESP32 DevKit V1).
 *
 * Board: "DOIT ESP32 DEVKIT V1". Serial Monitor at 115200 baud with "New Line".
 * Credentials go in secrets.h (copy of secrets.example.h, never uploaded to GitHub).
 *
 * Route 3: three real sensors, BOOT navigation, yellow LED and cloud DEMO.
 *
 * @author ResQ IoT development team
 */

#include <Arduino.h>
#include "secrets.h"
#include "ResQMonitorDevice.h"

#ifndef MQTT_CLIENT_ID
#define MQTT_CLIENT_ID ""
#endif
#ifndef MQTT_USERNAME
#define MQTT_USERNAME ""
#endif
#ifndef MQTT_PASSWORD
#define MQTT_PASSWORD ""
#endif
#ifndef RESQ_USE_HTTP
#define RESQ_USE_HTTP 0
#endif

static const char PRODUCT_NAME[] = "ResQ";
static const char TEAM_NAME[] = "Fernando, Gonzalo, Pedro, Fabricio y Eduardo";
static const unsigned long SERIAL_BAUD_RATE = 115200;
static const unsigned long SERIAL_START_DELAY_MS = 500;

// Route 1 = everything simulated (works today, without the sensors).
// Routes 2 and 3 = real sensors: mark below which ones are wired; the rest stay simulated.
static const LabRoute LAB_ROUTE = LabRoute::ROUTE_3_REAL_WITH_ALARM;
static const RealSensorSet REAL_SENSORS = {
    .isGasReal = true,
    .isTemperatureReal = true,
    .isMotionReal = true,
};

// OLED and LEDs: the pins the team already wired. Sensors and buzzer: the Cirkit design.
static const ResQPinMap RESQ_PINS = {
    .gasAnalogPin = 34,
    .temperatureDataPin = 4,
    .motionPin = 33,
    .greenLedPin = 23,
    .redLedPin = 22,
    .boardLedPin = 2,
    .buzzerPin = 27,
    .bootButtonPin = 0,
    .displaySdaPin = 21,
    .displaySclPin = 19,
    .yellowLedPin = 25,
};

static const CloudCredentials CLOUD = {
    .wifiSsid = WIFI_SSID,
    .wifiPassword = WIFI_PASS,
    .channelId = TS_CHANNEL,
    .writeApiKey = TS_WRITE_KEY,
    .mqttClientId = MQTT_CLIENT_ID,
    .mqttUsername = MQTT_USERNAME,
    .mqttPassword = MQTT_PASSWORD,
    .transport = selectThingSpeakTransport(RESQ_USE_HTTP),
};

static ResQMonitorDevice resqMonitor(RESQ_PINS, LAB_ROUTE, REAL_SENSORS, CLOUD);

/** @brief Prints product and team information. */
void printStartupBanner() {
    Serial.println("==========================================");
    Serial.printf("Product: %s - Lab 2 ThingSpeak\n", PRODUCT_NAME);
    Serial.printf("Team:    %s\n", TEAM_NAME);
    Serial.println("==========================================");
}

/** @brief Starts the Serial Monitor and the device. */
void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(SERIAL_START_DELAY_MS);
    printStartupBanner();
    resqMonitor.begin();
}

/** @brief Lets the device do one step; all the logic lives in ResQMonitorDevice. */
void loop() {
    resqMonitor.update();
}
