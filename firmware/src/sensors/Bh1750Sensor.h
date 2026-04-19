#pragma once

#include <Arduino.h>

class Bh1750Sensor {
 public:
  bool begin();
  void tick();
  float lux() const { return lux_; }
  bool ok() const { return ok_; }

 private:
  float lux_ = NAN;
  bool ok_ = false;
  bool started_ = false;
};
