#pragma once

/**
 * @file secrets.example.h
 * @brief Example credentials (NO real keys). This copy IS uploaded to GitHub.
 *
 * Copy this file as secrets.h and put the real values there.
 * secrets.h is listed in .gitignore, so it is never uploaded.
 */

#define WIFI_SSID       ""                   // 2.4 GHz network, no login page
#define WIFI_PASS       ""
#define TS_CHANNEL      0UL                  // Authorized ThingSpeak Channel ID
#define MQTT_CLIENT_ID  ""
#define MQTT_USERNAME   ""
#define MQTT_PASSWORD   ""
#define TS_WRITE_KEY    ""                   // Required only for HTTP
// #define RESQ_USE_HTTP 1                   // Explicit recovery mode; default is MQTT
