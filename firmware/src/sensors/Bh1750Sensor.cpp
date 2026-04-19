#include "Bh1750Sensor.h"

#include <BH1750.h>
#include <Wire.h>

static BH1750 g_bh1750;

bool Bh1750Sensor::begin() {
  Wire.begin();
  started_ = g_bh1750.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
  ok_ = started_;
  return started_;
}

void Bh1750Sensor::tick() {
  if (!started_) return;
  float v = g_bh1750.readLightLevel();
  if (v < 0) {
    ok_ = false;
    lux_ = NAN;
    return;
  }
  lux_ = v;
  ok_ = true;
}
