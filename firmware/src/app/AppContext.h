#pragma once

#include <Arduino.h>

#include "../actuators/LampRelay.h"
#include "../actuators/MoodLed.h"
#include "../actuators/PumpGovernor.h"
#include "../sensors/Bh1750Sensor.h"
#include "../sensors/Dht22Sensor.h"
#include "../sensors/LuxTracker.h"
#include "../sensors/SoilMoisture.h"
#include "../storage/PreferencesStore.h"

struct AppContext {
  PreferencesStore prefs;
  SoilMoisture soil;
  Bh1750Sensor bh;
  Dht22Sensor dht;
  LuxTracker lux;
  PumpGovernor pump;
  LampRelay lamp;
  MoodLed mood;

  uint32_t boot_ms = 0;

  bool isLampProfile() const;
};
