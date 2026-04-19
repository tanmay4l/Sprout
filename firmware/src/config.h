#pragma once

#include <Arduino.h>

// --- Pin defaults (classic ESP32) — adjust per your wiring ---
static constexpr int PIN_SOIL_ANALOG = 34;   // ADC1, input-only GPIO
static constexpr int PIN_DHT = 4;
static constexpr int PIN_RELAY = 5;        // Active-high assumed; invert in PumpGovernor if needed
static constexpr int PIN_NEOPIXEL = 16;
static constexpr int SPROUT_NEOPIXEL_COUNT = 12;

// I2C (BH1750): default Wire pins 21 SDA, 22 SCL on many devkits
static constexpr uint8_t BH1750_I2C_ADDR = 0x23;

// HTTP API
static constexpr uint16_t HTTP_PORT = 80;

// Sensor intervals
static constexpr uint32_t SOIL_SAMPLE_MS = 500;
static constexpr uint32_t DHT_SAMPLE_MS = 4000;
static constexpr uint32_t BH_SAMPLE_MS = 2000;
static constexpr uint32_t CONTROL_TICK_MS = 1000;

// Soil calibration defaults (12-bit ADC typical on ESP32)
static constexpr uint16_t SOIL_ADC_AIR = 3200;
static constexpr uint16_t SOIL_ADC_WATER = 1200;

// Autonomous watering (sprout profile only)
static constexpr float DEFAULT_SOIL_MIN_PERCENT = 35.0f;
static constexpr uint32_t AUTO_WATER_PULSE_MS = 1800;

// Light goals (lux) — soft targets for recommendations
static constexpr float LUX_DAILY_GOAL = 800.0f;

// Mood LED override (HTTP)
static constexpr uint32_t MOOD_OVERRIDE_MS = 120000;

// Device → server push (see secrets.h). 0 = fire as fast as loop allows (not recommended).
#ifndef SPROUT_OUTBOUND_INTERVAL_MS
#define SPROUT_OUTBOUND_INTERVAL_MS 300000UL
#endif

#ifndef WIFI_SSID
#define WIFI_SSID "sprout-setup"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "sprout-setup"
#endif
#ifndef SPROUT_HTTP_BEARER_TOKEN
#define SPROUT_HTTP_BEARER_TOKEN "dev-token-change-me"
#endif
#ifndef SPROUT_OUTBOUND_URL
#define SPROUT_OUTBOUND_URL ""
#endif
#ifndef SPROUT_OUTBOUND_TOKEN
#define SPROUT_OUTBOUND_TOKEN ""
#endif
// 1 = skip TLS cert verification (dev). 0 = call setCACert(SPROUT_OUTBOUND_CA_CERT) — define cert in secrets.
#ifndef SPROUT_OUTBOUND_TLS_INSECURE
#define SPROUT_OUTBOUND_TLS_INSECURE 1
#endif

#if defined(SPROUT_PROFILE_DESK_LAMP)
static constexpr const char *DEVICE_PROFILE = "desk_lamp";
#else
static constexpr const char *DEVICE_PROFILE = "sprout";
#endif
