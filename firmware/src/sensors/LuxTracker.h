#pragma once

#include <Arduino.h>

// Rolling 7-day average lux (one sample bucket per wall-clock day rollover is approximated using millis day index).
class LuxTracker {
 public:
  void begin(float dailyGoalLux);
  void setDailyGoalLux(float g) { daily_goal_lux_ = g; }
  void recordSample(float lux, uint32_t now_ms);
  float weeklyAvgLux() const { return weekly_avg_lux_; }
  float weeklyPercentOfGoal() const;

 private:
  void rollDayIfNeeded(uint32_t now_ms);

  float daily_goal_lux_ = 800.0f;
  uint32_t day_index_ = 0;
  uint32_t day_start_ms_ = 0;
  float day_sum_ = 0;
  uint32_t day_count_ = 0;
  float day_max_ = 0;

  float buckets_sum_[7] = {0};
  uint32_t buckets_count_[7] = {0};
  float buckets_max_[7] = {0};
  float weekly_avg_lux_ = 0;
};
