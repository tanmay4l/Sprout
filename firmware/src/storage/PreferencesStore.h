#pragma once

#include <Arduino.h>

class PreferencesStore {
 public:
  void begin();
  uint16_t soilAdcAir() const { return soil_adc_air_; }
  uint16_t soilAdcWater() const { return soil_adc_water_; }
  float soilMoistureMinPct() const { return soil_min_pct_; }
  const char *deviceId() const { return device_id_; }

  void setSoilCalibration(uint16_t airAdc, uint16_t waterAdc);
  void setSoilMoistureMinPct(float v);
  void setDeviceId(const char *id);

 private:
  bool opened_ = false;
  uint16_t soil_adc_air_ = 0;
  uint16_t soil_adc_water_ = 0;
  float soil_min_pct_ = 0;
  char device_id_[32] = "sprout-001";
};
