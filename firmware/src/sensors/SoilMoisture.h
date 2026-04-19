#pragma once

#include <Arduino.h>

class SoilMoisture {
 public:
  void begin(int analogPin, uint16_t adcAir, uint16_t adcWater);
  void setCalibration(uint16_t adcAir, uint16_t adcWater);
  void tick();

  float percent() const { return ema_percent_; }
  int raw() const { return last_raw_; }
  bool ok() const { return cal_ok_; }

 private:
  int pin_ = 34;
  uint16_t air_ = 3200;
  uint16_t water_ = 1200;
  int last_raw_ = 0;
  float ema_percent_ = 0;
  bool cal_ok_ = false;
};
