#include "HttpApi.h"

#include <ArduinoJson.h>
#include <WiFi.h>

#include "../config.h"
#include "DeviceStateJson.h"

static String readJsonBody(WebServer &server) {
  if (server.hasArg("plain")) return server.arg("plain");
  const int len = server.contentLength();
  if (len <= 0 || len >= 4096) return String();

  WiFiClient &client = server.client();
  String acc;
  acc.reserve(len);
  const uint32_t deadline = millis() + 3000;
  while ((int)acc.length() < len && client.connected() && millis() < deadline) {
    int avail = client.available();
    while (avail-- > 0 && (int)acc.length() < len) {
      acc += static_cast<char>(client.read());
    }
    if ((int)acc.length() >= len) break;
    delay(1);
  }
  return acc;
}

static MoodLabel moodFromStr(const String &s) {
  if (s == "thirsty") return MoodLabel::Thirsty;
  if (s == "stressed") return MoodLabel::Stressed;
  return MoodLabel::Happy;
}

void HttpApi::begin(AppContext *ctx, uint16_t port, const char *bearerToken) {
  ctx_ = ctx;
  bearer_ = bearerToken ? bearerToken : "";
  server_.on("/", HTTP_GET, [this]() { routeRoot_(); });
  server_.on("/api/v1/state", HTTP_GET, [this]() { routeState_(); });
  server_.on("/api/v1/health", HTTP_GET, [this]() { routeHealth_(); });
  server_.on("/api/v1/actuate/water", HTTP_POST, [this]() { routeWater_(); });
  server_.on("/api/v1/config/thresholds", HTTP_POST, [this]() { routeThresholds_(); });
  server_.on("/api/v1/config/calibration", HTTP_POST, [this]() { routeCalibration_(); });
  server_.on("/api/v1/actuate/mood", HTTP_POST, [this]() { routeMood_(); });
  server_.on("/api/v1/actuate/lamp", HTTP_POST, [this]() { routeLamp_(); });

  server_.onNotFound([this]() {
    if (server_.method() == HTTP_OPTIONS) {
      sendCorsHeaders_();
      server_.send(204);
      return;
    }
    server_.send(404, "application/json", "{\"error\":\"not_found\"}");
  });

  server_.begin(port);
}

void HttpApi::handleClient() { server_.handleClient(); }

void HttpApi::sendCorsHeaders_() {
  server_.sendHeader("Access-Control-Allow-Origin", "*");
  server_.sendHeader("Access-Control-Allow-Headers", "Authorization, Content-Type");
  server_.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
}

bool HttpApi::ensureBearer_() {
  sendCorsHeaders_();
  if (bearer_.length() == 0) return true;
  const String got = server_.header("Authorization");
  if (got.length() < 8) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return false;
  }
  const String scheme = got.substring(0, 7);
  if (!scheme.equalsIgnoreCase("Bearer ")) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return false;
  }
  const String token = got.substring(7);
  if (token != bearer_) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return false;
  }
  return true;
}

void HttpApi::routeRoot_() {
  sendCorsHeaders_();
  server_.send(200, "application/json", "{\"service\":\"sprout\",\"api\":\"/api/v1\"}");
}

void HttpApi::routeHealth_() {
  if (!ensureBearer_()) return;
  JsonDocument doc(1024);
  doc["schema_version"] = 1;
  doc["profile"] = DEVICE_PROFILE;
  doc["uptime_ms"] = millis() - ctx_->boot_ms;
  doc["heap_free"] = ESP.getFreeHeap();
  doc["wifi_rssi_dbm"] = WiFi.RSSI();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpApi::routeState_() {
  if (!ensureBearer_()) return;
  JsonDocument doc(8192);
  sproutFillStateJson(ctx_, doc);
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpApi::routeWater_() {
  if (!ensureBearer_()) return;
  if (ctx_->isLampProfile()) {
    server_.send(400, "application/json", "{\"error\":\"pump_disabled_for_profile\"}");
    return;
  }
  const String body = readJsonBody(server_);
  if (body.length() == 0) {
    server_.send(400, "application/json", "{\"error\":\"expected_json_body\"}");
    return;
  }
  JsonDocument in(1024);
  DeserializationError err = deserializeJson(in, body);
  if (err) {
    server_.send(400, "application/json", "{\"error\":\"bad_json\"}");
    return;
  }
  const uint32_t ms = in["duration_ms"].isNull() ? AUTO_WATER_PULSE_MS : (uint32_t)in["duration_ms"].as<unsigned long>();
  const uint32_t now = millis();
  WaterDecision d = ctx_->pump.canWater(now, ms);
  if (!d.allowed) {
    JsonDocument errdoc(512);
    errdoc["error"] = "water_denied";
    errdoc["reason"] = d.reason;
    String o;
    serializeJson(errdoc, o);
    server_.send(409, "application/json", o);
    return;
  }
  const bool ok = ctx_->pump.startWater(now, ms, "http");
  JsonDocument out(512);
  out["started"] = ok;
  out["duration_ms"] = (int)ms;
  String s;
  serializeJson(out, s);
  server_.send(200, "application/json", s);
}

void HttpApi::routeThresholds_() {
  if (!ensureBearer_()) return;
  const String body = readJsonBody(server_);
  if (body.length() == 0) {
    server_.send(400, "application/json", "{\"error\":\"expected_json_body\"}");
    return;
  }
  JsonDocument in(1024);
  if (deserializeJson(in, body)) {
    server_.send(400, "application/json", "{\"error\":\"bad_json\"}");
    return;
  }
  if (!in["soil_moisture_percent_min"].isNull()) {
    ctx_->prefs.setSoilMoistureMinPct(in["soil_moisture_percent_min"].as<float>());
  }
  if (!in["device_id"].isNull()) {
    ctx_->prefs.setDeviceId(in["device_id"].as<const char *>());
  }
  server_.send(204);
}

void HttpApi::routeCalibration_() {
  if (!ensureBearer_()) return;
  const String body = readJsonBody(server_);
  if (body.length() == 0) {
    server_.send(400, "application/json", "{\"error\":\"expected_json_body\"}");
    return;
  }
  JsonDocument in(1024);
  if (deserializeJson(in, body)) {
    server_.send(400, "application/json", "{\"error\":\"bad_json\"}");
    return;
  }
  const uint16_t air = (uint16_t)in["soil_adc_air"].as<unsigned int>();
  const uint16_t water = (uint16_t)in["soil_adc_water"].as<unsigned int>();
  ctx_->prefs.setSoilCalibration(air, water);
  ctx_->soil.setCalibration(air, water);
  server_.send(204);
}

void HttpApi::routeMood_() {
  if (!ensureBearer_()) return;
  const String body = readJsonBody(server_);
  if (body.length() == 0) {
    server_.send(400, "application/json", "{\"error\":\"expected_json_body\"}");
    return;
  }
  JsonDocument in(1024);
  if (deserializeJson(in, body)) {
    server_.send(400, "application/json", "{\"error\":\"bad_json\"}");
    return;
  }
  const String label = in["label"] | "happy";
  const uint32_t duration =
      in["override_ms"].isNull() ? MOOD_OVERRIDE_MS : (uint32_t)in["override_ms"].as<unsigned long>();
  ctx_->mood.setOverride(moodFromStr(label), millis(), duration);
  server_.send(204);
}

void HttpApi::routeLamp_() {
  if (!ensureBearer_()) return;
  if (!ctx_->isLampProfile()) {
    server_.send(400, "application/json", "{\"error\":\"lamp_only_profile\"}");
    return;
  }
  const String body = readJsonBody(server_);
  if (body.length() == 0) {
    server_.send(400, "application/json", "{\"error\":\"expected_json_body\"}");
    return;
  }
  JsonDocument in(512);
  if (deserializeJson(in, body)) {
    server_.send(400, "application/json", "{\"error\":\"bad_json\"}");
    return;
  }
  const bool on = in["on"] | false;
  ctx_->lamp.set(on);
  server_.send(200, "application/json", on ? "{\"on\":true}" : "{\"on\":false}");
}
