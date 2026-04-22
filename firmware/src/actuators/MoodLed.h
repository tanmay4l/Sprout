#pragma once

#include <Arduino.h>

#include <Adafruit_NeoPixel.h>

enum class MoodLabel : uint8_t { Happy, Thirsty, Stressed };

class MoodLed {
 public:
  void begin(int pin, uint16_t count);
  void tick(uint32_t now_ms);

  void setAutoMood(MoodLabel m);
  void setOverride(MoodLabel m, uint32_t now_ms, uint32_t duration_ms);

  MoodLabel effectiveLabel(uint32_t now_ms) const;
  bool isOverride(uint32_t now_ms) const;
  uint32_t overrideUntilMs() const { return override_until_ms_; }

 private:
  void render(MoodLabel m);

  Adafruit_NeoPixel *pixels_ = nullptr;
  MoodLabel auto_mood_ = MoodLabel::Happy;
  MoodLabel override_mood_ = MoodLabel::Happy;
  MoodLabel last_rendered_ = MoodLabel::Happy;
  bool rendered_once_ = false;
  uint32_t override_until_ms_ = 0;
};
