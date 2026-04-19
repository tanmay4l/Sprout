#include "LuxTracker.h"

#include <math.h>

static constexpr uint32_t MS_PER_DAY = 86400000UL;

void LuxTracker::begin(float dailyGoalLux) {
  daily_goal_lux_ = dailyGoalLux;
  day_start_ms_ = millis();
  day_index_ = 0;
}

void LuxTracker::rollDayIfNeeded(uint32_t now_ms) {
  if (day_start_ms_ == 0) day_start_ms_ = now_ms;
  while (now_ms - day_start_ms_ >= MS_PER_DAY) {
    // Commit yesterday bucket
    const uint8_t idx = static_cast<uint8_t>(day_index_ % 7);
    buckets_sum_[idx] = day_sum_;
    buckets_count_[idx] = day_count_;
    buckets_max_[idx] = day_max_;
    day_sum_ = 0;
    day_count_ = 0;
    day_max_ = 0;
    day_start_ms_ += MS_PER_DAY;
    day_index_++;

    // Recompute weekly average (mean of daily averages over filled buckets)
    double acc = 0;
    int n = 0;
    for (int i = 0; i < 7; i++) {
      if (buckets_count_[i] > 0) {
        acc += static_cast<double>(buckets_sum_[i]) / static_cast<double>(buckets_count_[i]);
        n++;
      }
    }
    weekly_avg_lux_ = n > 0 ? static_cast<float>(acc / n) : 0.0f;
  }
}

void LuxTracker::recordSample(float lux, uint32_t now_ms) {
  rollDayIfNeeded(now_ms);
  if (isnan(lux) || lux < 0) return;
  day_sum_ += lux;
  day_count_++;
  if (lux > day_max_) day_max_ = lux;
}

float LuxTracker::weeklyPercentOfGoal() const {
  if (daily_goal_lux_ <= 1.0f) return 0;
  float p = (weekly_avg_lux_ / daily_goal_lux_) * 100.0f;
  if (isnan(p) || isinf(p)) return 0;
  return constrain(p, 0.0f, 500.0f);
}
