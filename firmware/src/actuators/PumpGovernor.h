#pragma once

#include <Arduino.h>

#include "../sensors/SoilMoisture.h"

struct WaterDecision {
  bool allowed = false;
  String reason;
};

class PumpGovernor {
 public:
  void begin(int relayPin, bool activeHigh, SoilMoisture *soil);
  void tick(uint32_t now_ms);

  WaterDecision canWater(uint32_t now_ms, uint32_t requested_pulse_ms) const;
  bool startWater(uint32_t now_ms, uint32_t pulse_ms, const char *reason);
  void abortWater(const char *reason);

  bool relayOn() const { return relay_on_; }
  uint32_t lastWaterStartMs() const { return last_start_ms_; }
  uint32_t lastWaterDurationMs() const { return last_duration_ms_; }
  const char *lastWaterReason() const { return last_reason_; }
  uint32_t waterEventsToday(uint32_t now_ms) const {
    return countWatersSince(now_ms, 86400000UL);
  }
  uint32_t failedSanityCount() const { return failed_sanity_; }

 private:
  void pushCompletedWaterEvent(uint32_t t);
  void finalizeAfterSanity(uint32_t now_ms, bool sanity_ok);
  uint32_t countWatersSince(uint32_t now_ms, uint32_t window_ms) const;

  int relay_pin_ = -1;
  bool active_high_ = true;
  SoilMoisture *soil_ = nullptr;

  bool relay_on_ = false;
  uint32_t pulse_deadline_ms_ = 0;
  uint32_t sanity_check_at_ms_ = 0;
  float soil_before_percent_ = NAN;

  static constexpr size_t kMaxEvents = 24;
  uint32_t event_times_[kMaxEvents] = {0};
  uint8_t event_count_ = 0;

  uint32_t last_start_ms_ = 0;
  uint32_t last_duration_ms_ = 0;
  const char *last_reason_ = nullptr;
  uint32_t failed_sanity_ = 0;

  static constexpr uint32_t kMinIntervalMs = 30UL * 60UL * 1000UL;
  static constexpr uint32_t kMaxPerRollingHour = 3;
  static constexpr uint32_t kMaxPerRollingDay = 8;
  static constexpr uint32_t kMaxPulseMs = 5000;
  static constexpr uint32_t kMinPulseMs = 200;
  static constexpr float kMinMoistureDeltaAfterWater = 0.8f;  // percent points
};
