#include "MoodLed.h"

void MoodLed::begin(int pin, uint16_t count) {
  if (pixels_) {
    delete pixels_;
    pixels_ = nullptr;
  }
  pixels_ = new Adafruit_NeoPixel(count, pin, NEO_GRB + NEO_KHZ800);
  pixels_->begin();
  pixels_->setBrightness(40);
  render(MoodLabel::Happy);
  pixels_->show();
}

void MoodLed::tick(uint32_t now_ms) { render(effectiveLabel(now_ms)); }

void MoodLed::setAutoMood(MoodLabel m) { auto_mood_ = m; }

void MoodLed::setOverride(MoodLabel m, uint32_t now_ms, uint32_t duration_ms) {
  override_mood_ = m;
  override_until_ms_ = now_ms + duration_ms;
}

MoodLabel MoodLed::effectiveLabel(uint32_t now_ms) const {
  if (override_until_ms_ != 0 && now_ms < override_until_ms_) return override_mood_;
  return auto_mood_;
}

bool MoodLed::isOverride(uint32_t now_ms) const {
  return override_until_ms_ != 0 && now_ms < override_until_ms_;
}

void MoodLed::render(MoodLabel m) {
  if (!pixels_) return;
  uint32_t c = 0;
  switch (m) {
    case MoodLabel::Happy:
      c = pixels_->Color(0, 255, 0);
      break;
    case MoodLabel::Thirsty:
      c = pixels_->Color(0, 80, 255);
      break;
    case MoodLabel::Stressed:
      c = pixels_->Color(255, 0, 0);
      break;
  }
  for (int i = 0; i < pixels_->numPixels(); i++) pixels_->setPixelColor(i, c);
  pixels_->show();
}
