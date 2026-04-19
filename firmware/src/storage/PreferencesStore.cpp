#include "PreferencesStore.h"

#include <Preferences.h>
#include <string.h>

static Preferences prefs;

void PreferencesStore::begin() {
  if (opened_) return;
  prefs.begin("sprout", false);
  opened_ = true;
  soil_adc_air_ = prefs.getUShort("adcAir", 0);
  soil_adc_water_ = prefs.getUShort("adcWet", 0);
  soil_min_pct_ = prefs.getFloat("soilMin", 0);
  {
    String dev = prefs.getString("devId", "sprout-001");
    strncpy(device_id_, dev.c_str(), sizeof(device_id_) - 1);
    device_id_[sizeof(device_id_) - 1] = '\0';
  }
  if (soil_adc_air_ == 0 || soil_adc_water_ == 0) {
    soil_adc_air_ = 3200;
    soil_adc_water_ = 1200;
  }
  if (soil_min_pct_ <= 0.0f || soil_min_pct_ > 95.0f) {
    soil_min_pct_ = 35.0f;
  }
}

void PreferencesStore::setSoilCalibration(uint16_t airAdc, uint16_t waterAdc) {
  begin();
  soil_adc_air_ = airAdc;
  soil_adc_water_ = waterAdc;
  prefs.putUShort("adcAir", airAdc);
  prefs.putUShort("adcWet", waterAdc);
}

void PreferencesStore::setSoilMoistureMinPct(float v) {
  begin();
  soil_min_pct_ = constrain(v, 5.0f, 90.0f);
  prefs.putFloat("soilMin", soil_min_pct_);
}

void PreferencesStore::setDeviceId(const char *id) {
  begin();
  if (!id) return;
  strncpy(device_id_, id, sizeof(device_id_) - 1);
  device_id_[sizeof(device_id_) - 1] = '\0';
  prefs.putString("devId", device_id_);
}
