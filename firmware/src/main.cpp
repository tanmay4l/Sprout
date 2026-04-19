#include <WiFi.h>

#include "actuators/PumpGovernor.h"
#include "app/AppContext.h"
#include "secrets.h"
#include "config.h"
#include "net/HttpApi.h"
#include "net/OutboundHub.h"

static AppContext g_ctx;
static HttpApi g_http;

static uint32_t g_last_soil_ms = 0;
static uint32_t g_last_bh_ms = 0;
static uint32_t g_last_dht_ms = 0;
static uint32_t g_last_control_ms = 0;

void setup() {
  Serial.begin(115200);
  delay(200);

  g_ctx.boot_ms = millis();
  g_ctx.prefs.begin();

  g_ctx.soil.begin(PIN_SOIL_ANALOG, g_ctx.prefs.soilAdcAir(), g_ctx.prefs.soilAdcWater());
  g_ctx.bh.begin();
  g_ctx.dht.begin(PIN_DHT);
  g_ctx.lux.begin(LUX_DAILY_GOAL);

  if (g_ctx.isLampProfile()) {
    g_ctx.lamp.begin(PIN_RELAY, true);
    g_ctx.pump.begin(-1, true, &g_ctx.soil);
  } else {
    g_ctx.pump.begin(PIN_RELAY, true, &g_ctx.soil);
    g_ctx.lamp.begin(-1, true);
  }

  g_ctx.mood.begin(PIN_NEOPIXEL, SPROUT_NEOPIXEL_COUNT);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("WiFi connecting");
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi failed — rebooting soon; check secrets.h");
  } else {
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  }

  g_http.begin(&g_ctx, HTTP_PORT, SPROUT_HTTP_BEARER_TOKEN);
  sproutOutboundInit();
}

void loop() {
  const uint32_t now = millis();
  g_http.handleClient();
  sproutOutboundTick(&g_ctx, now);

  if (now - g_last_soil_ms >= SOIL_SAMPLE_MS) {
    g_last_soil_ms = now;
    g_ctx.soil.tick();
  }
  if (now - g_last_bh_ms >= BH_SAMPLE_MS) {
    g_last_bh_ms = now;
    g_ctx.bh.tick();
    if (g_ctx.bh.ok()) {
      g_ctx.lux.recordSample(g_ctx.bh.lux(), now);
    }
  }
  if (now - g_last_dht_ms >= DHT_SAMPLE_MS) {
    g_last_dht_ms = now;
    g_ctx.dht.tick();
  }

  g_ctx.pump.tick(now);
  g_ctx.mood.tick(now);

  if (now - g_last_control_ms >= CONTROL_TICK_MS) {
    g_last_control_ms = now;

    if (!g_ctx.isLampProfile() && g_ctx.soil.ok()) {
      const float minPct = g_ctx.prefs.soilMoistureMinPct();
      const float pct = g_ctx.soil.percent();
      if (!isnan(pct) && pct < minPct) {
        WaterDecision d = g_ctx.pump.canWater(now, AUTO_WATER_PULSE_MS);
        if (d.allowed) {
          g_ctx.pump.startWater(now, AUTO_WATER_PULSE_MS, "auto_soil_low");
        }
      }
    }
  }
}
