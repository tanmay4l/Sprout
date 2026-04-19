#pragma once

#include <Arduino.h>

class Dht22Sensor {
 public:
  void begin(int pin);
  void tick();
  float temperatureC() const { return temp_c_; }
  float humidityPct() const { return hum_pct_; }
  bool ok() const { return ok_; }

 private:
  int pin_ = 4;
  float temp_c_ = NAN;
  float hum_pct_ = NAN;
  bool ok_ = false;
  uint32_t last_read_ms_ = 0;
};
