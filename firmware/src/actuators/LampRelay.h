#pragma once

#include <Arduino.h>

// Desk lamp profile: simple relay toggle for bulb (no pump governor).
class LampRelay {
 public:
  void begin(int pin, bool activeHigh);
  void set(bool on);
  bool on() const { return on_; }

 private:
  int pin_ = -1;
  bool active_high_ = true;
  bool on_ = false;
};
