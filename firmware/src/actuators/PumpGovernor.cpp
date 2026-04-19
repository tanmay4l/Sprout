#include "PumpGovernor.h"

#include <string.h>

void PumpGovernor::begin(int relayPin, bool activeHigh, SoilMoisture *soil) {
  relay_pin_ = relayPin;
  active_high_ = activeHigh;
  soil_ = soil;
  if (relay_pin_ >= 0) {
    pinMode(relay_pin_, OUTPUT);
    digitalWrite(relay_pin_, active_high_ ? LOW : HIGH);
  }
  relay_on_ = false;
  memset(event_times_, 0, sizeof(event_times_));
  event_count_ = 0;
}

void PumpGovernor::pushCompletedWaterEvent(uint32_t t) {
  if (event_count_ < kMaxEvents) {
    event_times_[event_count_++] = t;
    return;
  }
  memmove(&event_times_[0], &event_times_[1], sizeof(uint32_t) * (kMaxEvents - 1));
  event_times_[kMaxEvents - 1] = t;
}

uint32_t PumpGovernor::countWatersSince(uint32_t now_ms, uint32_t window_ms) const {
  uint32_t c = 0;
  for (uint8_t i = 0; i < event_count_; i++) {
    const uint32_t t = event_times_[i];
    if (t != 0 && now_ms - t <= window_ms) c++;
  }
  return c;
}

WaterDecision PumpGovernor::canWater(uint32_t now_ms, uint32_t requested_pulse_ms) const {
  WaterDecision d;
  if (relay_pin_ < 0) {
    d.reason = "relay_not_configured";
    return d;
  }
  if (relay_on_) {
    d.reason = "pump_busy";
    return d;
  }
  if (sanity_check_at_ms_ != 0 && now_ms < sanity_check_at_ms_) {
    d.reason = "sanity_pending";
    return d;
  }
  if (requested_pulse_ms < kMinPulseMs || requested_pulse_ms > kMaxPulseMs) {
    d.reason = "bad_pulse_ms";
    return d;
  }
  if (last_start_ms_ != 0 && (now_ms - last_start_ms_) < kMinIntervalMs) {
    d.reason = "min_interval";
    return d;
  }
  if (countWatersSince(now_ms, 3600000UL) >= kMaxPerRollingHour) {
    d.reason = "max_per_hour";
    return d;
  }
  if (countWatersSince(now_ms, 86400000UL) >= kMaxPerRollingDay) {
    d.reason = "max_per_day";
    return d;
  }
  d.allowed = true;
  d.reason = "ok";
  return d;
}

bool PumpGovernor::startWater(uint32_t now_ms, uint32_t pulse_ms, const char *reason) {
  auto d = canWater(now_ms, pulse_ms);
  if (!d.allowed) return false;
  if (soil_) soil_before_percent_ = soil_->percent();
  relay_on_ = true;
  if (relay_pin_ >= 0) {
    digitalWrite(relay_pin_, active_high_ ? HIGH : LOW);
  }
  pulse_deadline_ms_ = now_ms + pulse_ms;
  sanity_check_at_ms_ = pulse_deadline_ms_ + 15000UL;
  last_start_ms_ = now_ms;
  last_reason_ = reason;
  last_duration_ms_ = 0;
  return true;
}

void PumpGovernor::abortWater(const char * /*reason*/) {
  if (relay_on_ && relay_pin_ >= 0) {
    digitalWrite(relay_pin_, active_high_ ? LOW : HIGH);
    relay_on_ = false;
  }
  pulse_deadline_ms_ = 0;
  sanity_check_at_ms_ = 0;
  soil_before_percent_ = NAN;
}

void PumpGovernor::finalizeAfterSanity(uint32_t now_ms, bool sanity_ok) {
  if (!sanity_ok) {
    failed_sanity_++;
    last_duration_ms_ = 0;
    return;
  }
  if (last_start_ms_ != 0) {
    last_duration_ms_ = now_ms - last_start_ms_;
  }
  pushCompletedWaterEvent(now_ms);
}

void PumpGovernor::tick(uint32_t now_ms) {
  if (relay_on_ && pulse_deadline_ms_ != 0 && now_ms >= pulse_deadline_ms_) {
    if (relay_pin_ >= 0) digitalWrite(relay_pin_, active_high_ ? LOW : HIGH);
    relay_on_ = false;
    pulse_deadline_ms_ = 0;
  }

  if (!relay_on_ && sanity_check_at_ms_ != 0 && now_ms >= sanity_check_at_ms_) {
    bool ok = true;
    if (soil_ && soil_->ok()) {
      float after = soil_->percent();
      if (!isnan(soil_before_percent_) && !isnan(after)) {
        if (after + 0.05f < soil_before_percent_ + kMinMoistureDeltaAfterWater) {
          ok = false;
        }
      }
    }
    finalizeAfterSanity(now_ms, ok);
    sanity_check_at_ms_ = 0;
    soil_before_percent_ = NAN;
  }
}
