#include "LampRelay.h"

void LampRelay::begin(int pin, bool activeHigh) {
  pin_ = pin;
  active_high_ = activeHigh;
  if (pin_ < 0) return;
  pinMode(pin_, OUTPUT);
  on_ = false;
  digitalWrite(pin_, active_high_ ? LOW : HIGH);
}

void LampRelay::set(bool on) {
  if (pin_ < 0) return;
  on_ = on;
  const int level =
      active_high_ ? (on ? HIGH : LOW) : (on ? LOW : HIGH);
  digitalWrite(pin_, level);
}
