#include "SoilMoisture.h"

void SoilMoisture::begin(int analogPin, uint16_t adcAir, uint16_t adcWater) {
  pin_ = analogPin;
  air_ = adcAir;
  water_ = adcWater;
  cal_ok_ = (air_ > water_);
  ema_percent_ = 50.0f;
}

void SoilMoisture::setCalibration(uint16_t adcAir, uint16_t adcWater) {
  air_ = adcAir;
  water_ = adcWater;
  cal_ok_ = (air_ > water_);
}

void SoilMoisture::tick() {
  if (pin_ < 0) return;
  last_raw_ = analogRead(pin_);
  if (!cal_ok_) {
    ema_percent_ = NAN;
    return;
  }
  float span = static_cast<float>(air_ - water_);
  if (span <= 1.0f) {
    ema_percent_ = NAN;
    return;
  }
  float t = (static_cast<float>(air_) - static_cast<float>(last_raw_)) / span;
  t = constrain(t, 0.0f, 1.0f);
  float inst = t * 100.0f;
  if (isnan(ema_percent_)) {
    ema_percent_ = inst;
  } else {
    constexpr float alpha = 0.15f;
    ema_percent_ = alpha * inst + (1.0f - alpha) * ema_percent_;
  }
}
