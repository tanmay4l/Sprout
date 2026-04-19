#include "Dht22Sensor.h"

#include <DHT.h>

static DHT *g_dht = nullptr;

void Dht22Sensor::begin(int pin) {
  pin_ = pin;
  if (g_dht) {
    delete g_dht;
    g_dht = nullptr;
  }
  g_dht = new DHT(pin_, DHT22);
  g_dht->begin();
}

void Dht22Sensor::tick() {
  if (!g_dht) return;
  const uint32_t now = millis();
  if (now - last_read_ms_ < 2500) return;
  last_read_ms_ = now;
  float h = g_dht->readHumidity();
  float t = g_dht->readTemperature();
  if (isnan(h) || isnan(t)) {
    ok_ = false;
    return;
  }
  hum_pct_ = h;
  temp_c_ = t;
  ok_ = true;
}
