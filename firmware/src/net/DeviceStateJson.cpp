#include "DeviceStateJson.h"

#include "../app/AppContext.h"
#include "../config.h"
#include "../actuators/MoodLed.h"

static const char *kMoodToStr(MoodLabel m) {
  switch (m) {
    case MoodLabel::Happy:
      return "happy";
    case MoodLabel::Thirsty:
      return "thirsty";
    case MoodLabel::Stressed:
      return "stressed";
  }
  return "happy";
}

static void appendFaults(AppContext *ctx, JsonArray faults) {
  if (!ctx->isLampProfile() && !ctx->soil.ok()) faults.add("soil_calibration_invalid");
  if (!ctx->bh.ok()) faults.add("bh1750");
  if (!ctx->dht.ok()) faults.add("dht22");
  if (!ctx->isLampProfile() && ctx->pump.failedSanityCount() >= 3) {
    faults.add("pump_sanity_repeated");
  }
}

static MoodLabel computeAutoMood(AppContext *ctx) {
  if (ctx->isLampProfile()) {
    if (!ctx->bh.ok()) return MoodLabel::Stressed;
    return MoodLabel::Happy;
  }
  if (ctx->pump.failedSanityCount() >= 3) return MoodLabel::Stressed;
  if (!ctx->soil.ok() || !ctx->bh.ok() || !ctx->dht.ok()) return MoodLabel::Stressed;
  if (ctx->soil.percent() < ctx->prefs.soilMoistureMinPct()) return MoodLabel::Thirsty;
  return MoodLabel::Happy;
}

static void appendRecommendations(AppContext *ctx, JsonArray recs, float luxWeeklyPct) {
  if (!ctx->isLampProfile() && ctx->soil.ok() &&
      ctx->soil.percent() < ctx->prefs.soilMoistureMinPct()) {
    JsonObject r = recs.add<JsonObject>();
    r["id"] = "water_or_check_reservoir";
    r["severity"] = "warn";
    r["message"] = "Soil is under the configured minimum moisture.";
  }
  if (ctx->lux.weeklyAvgLux() > 10.0f && luxWeeklyPct < 60.0f) {
    JsonObject r = recs.add<JsonObject>();
    r["id"] = "move_for_more_light";
    r["severity"] = "info";
    r["message"] = String("Light has averaged about ") + String(luxWeeklyPct, 0) +
                   String("% of this week's soft target — consider moving closer to the window.");
  }
  if (ctx->pump.failedSanityCount() >= 2) {
    JsonObject r = recs.add<JsonObject>();
    r["id"] = "pump_check";
    r["severity"] = "critical";
    r["message"] = "Watering pulses are not increasing soil moisture as expected.";
  }
}

void sproutFillStateJson(AppContext *ctx, JsonDocument &doc) {
  const uint32_t now = millis();

  doc["schema_version"] = 1;
  doc["profile"] = DEVICE_PROFILE;
  doc["device_id"] = ctx->prefs.deviceId();
  doc["uptime_ms"] = now - ctx->boot_ms;

  JsonObject sensors = doc["sensors"].to<JsonObject>();
  if (ctx->soil.ok()) sensors["soil_moisture_percent"] = ctx->soil.percent();
  sensors["soil_raw"] = ctx->soil.raw();
  if (ctx->bh.ok()) sensors["lux"] = ctx->bh.lux();
  if (ctx->dht.ok()) sensors["temperature_c"] = ctx->dht.temperatureC();
  if (ctx->dht.ok()) sensors["humidity_percent"] = ctx->dht.humidityPct();
  JsonArray faults = sensors["sensor_faults"].to<JsonArray>();
  appendFaults(ctx, faults);

  JsonObject targets = doc["targets"].to<JsonObject>();
  targets["soil_moisture_percent_min"] = ctx->prefs.soilMoistureMinPct();
  targets["lux_daily_goal"] = LUX_DAILY_GOAL;
  targets["lux_weekly_avg"] = ctx->lux.weeklyAvgLux();
  const float luxPct = ctx->lux.weeklyPercentOfGoal();
  targets["lux_weekly_percent_of_goal"] = luxPct;

  JsonObject actuators = doc["actuators"].to<JsonObject>();
  actuators["pump_enabled"] = !ctx->isLampProfile();
  actuators["relay_on"] = ctx->isLampProfile() ? ctx->lamp.on() : ctx->pump.relayOn();
  if (ctx->pump.lastWaterStartMs() != 0) {
    actuators["last_water_started_ms"] = (uint32_t)ctx->pump.lastWaterStartMs();
  }
  if (ctx->pump.lastWaterDurationMs() != 0) {
    actuators["last_water_duration_ms"] = (uint32_t)ctx->pump.lastWaterDurationMs();
  }
  if (ctx->pump.lastWaterReason()) actuators["last_water_reason"] = ctx->pump.lastWaterReason();
  actuators["water_events_last_24h"] = (int)ctx->pump.waterEventsToday(now);

  JsonObject gov = actuators["governor"].to<JsonObject>();
  gov["min_interval_ms"] = (int)(30UL * 60UL * 1000UL);
  gov["max_pulse_ms"] = 5000;
  gov["min_pulse_ms"] = 200;
  gov["max_per_rolling_hour"] = 3;
  gov["max_per_rolling_day"] = 8;
  gov["failed_sanity_count"] = (int)ctx->pump.failedSanityCount();

  const MoodLabel autoMood = computeAutoMood(ctx);
  ctx->mood.setAutoMood(autoMood);

  JsonObject mood = doc["mood"].to<JsonObject>();
  mood["mode"] = ctx->mood.isOverride(now) ? "override" : "auto";
  mood["label"] = kMoodToStr(ctx->mood.effectiveLabel(now));
  if (ctx->mood.isOverride(now)) {
    mood["override_until_ms"] = (uint32_t)ctx->mood.overrideUntilMs();
  }

  JsonArray recs = doc["recommendations"].to<JsonArray>();
  appendRecommendations(ctx, recs, luxPct);

  String summary;
  if (ctx->isLampProfile()) {
    summary = String("I am a desk lamp on profile ") + DEVICE_PROFILE + ".";
  } else if (!ctx->soil.ok()) {
    summary = "I need soil calibration; I cannot trust moisture percent yet.";
  } else {
    summary = String("Soil moisture is about ") + String(ctx->soil.percent(), 1) +
              String("% (min ") + String(ctx->prefs.soilMoistureMinPct(), 0) + String("%).");
  }
  doc["state_summary"] = summary;
}
