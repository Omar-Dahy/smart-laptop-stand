#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ===== LED Configuration =====
#define NUM_LEDS 43
#define DEFAULT_BRIGHTNESS 40

// ===== Audio Configuration =====
#define LOOP_THRESHOLD 0

// ===== WiFi Configuration =====
#define WIFI_SSID "REPLACE_WITH_WIFI_SSID"
#define WIFI_PASSWORD "REPLACE_WITH_WIFI_PASSWORD"

// ===== File Management =====
#define MAX_FILES 50

// ===== Fan Configuration =====
#define FAN_PWM_FREQ 25000      // 25 kHz
#define FAN_PWM_RESOLUTION 8    // 8-bit PWM

// ===== UI Configuration =====
#define BLINK_INTERVAL 200      // milliseconds

#endif // CONFIG_H
