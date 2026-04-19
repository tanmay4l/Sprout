#include "OutboundHub.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <cstring>

#include <ArduinoJson.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "../app/AppContext.h"
#include "../secrets.h"
#include "../config.h"
#include "DeviceStateJson.h"

static uint32_t s_last_post_ms = 0;
static SemaphoreHandle_t s_mtx = nullptr;
static volatile bool s_outbound_busy = false;
static String s_payload;
static TaskHandle_t s_worker = nullptr;
static bool s_inited = false;

static void configureTlsClient(WiFiClientSecure &client) {
#if SPROUT_OUTBOUND_TLS_INSECURE
  client.setInsecure();
#else
#if defined(SPROUT_OUTBOUND_CA_CERT)
  client.setCACert(SPROUT_OUTBOUND_CA_CERT);
#else
  Serial.println(
      "[outbound] SPROUT_OUTBOUND_TLS_INSECURE=0 but SPROUT_OUTBOUND_CA_CERT missing; using insecure TLS");
  client.setInsecure();
#endif
#endif
}

// Returns HTTP status code, or negative on transport failure.
static int postOutboundJson(const String &urlStr, const String &body) {
  HTTPClient http;
  int code = -1;
  if (urlStr.startsWith("https://")) {
    WiFiClientSecure client;
    configureTlsClient(client);
    if (!http.begin(client, urlStr)) return -2;
  } else {
    WiFiClient client;
    if (!http.begin(client, urlStr)) return -2;
  }

  http.addHeader("Content-Type", "application/json");
  if (strlen(SPROUT_OUTBOUND_TOKEN) > 0) {
    http.addHeader("Authorization", String("Bearer ") + String(SPROUT_OUTBOUND_TOKEN));
  }
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  code = http.POST(body);
  http.end();
  return code;
}

static void outboundWorker(void * /*param*/) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    String local;
    if (s_mtx != nullptr && xSemaphoreTake(s_mtx, pdMS_TO_TICKS(2000)) == pdTRUE) {
      local = s_payload;
      xSemaphoreGive(s_mtx);
    }

    if (local.length() == 0) {
      if (s_mtx != nullptr && xSemaphoreTake(s_mtx, pdMS_TO_TICKS(100)) == pdTRUE) {
        s_outbound_busy = false;
        xSemaphoreGive(s_mtx);
      }
      continue;
    }

    int code = -1;
    if (WiFi.status() == WL_CONNECTED) {
      code = postOutboundJson(String(SPROUT_OUTBOUND_URL), local);
    } else {
      Serial.println("[outbound] WiFi disconnected; skip POST");
    }

    const uint32_t done_ms = millis();
    if (s_mtx != nullptr && xSemaphoreTake(s_mtx, pdMS_TO_TICKS(1000)) == pdTRUE) {
      s_outbound_busy = false;
      s_last_post_ms = done_ms;
      xSemaphoreGive(s_mtx);
    }

    if (code < 200 || code >= 300) {
      Serial.printf("[outbound] POST failed code=%d\n", code);
    }
  }
}

void sproutOutboundInit() {
  if (strlen(SPROUT_OUTBOUND_URL) == 0) return;
  if (s_inited) return;

  s_mtx = xSemaphoreCreateMutex();
  if (s_mtx == nullptr) {
    Serial.println("[outbound] mutex create failed; outbound disabled");
    return;
  }

  constexpr uint32_t kStackBytes = 16384;
  const BaseType_t ok =
      xTaskCreate(outboundWorker, "sproutOut", kStackBytes, nullptr, 0, &s_worker);
  if (ok != pdPASS || s_worker == nullptr) {
    Serial.println("[outbound] task create failed; outbound disabled");
    vSemaphoreDelete(s_mtx);
    s_mtx = nullptr;
    s_worker = nullptr;
    return;
  }

  s_inited = true;
}

void sproutOutboundTick(AppContext *ctx, uint32_t now_ms) {
  if (strlen(SPROUT_OUTBOUND_URL) == 0) return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (s_mtx == nullptr || s_worker == nullptr) return;

  const uint32_t interval =
      SPROUT_OUTBOUND_INTERVAL_MS ? SPROUT_OUTBOUND_INTERVAL_MS : 60000UL;
  if (s_last_post_ms != 0 && (now_ms - s_last_post_ms) < interval) return;

  if (s_outbound_busy) return;

  JsonDocument doc(8192);
  sproutFillStateJson(ctx, doc);
  doc["transport"] = "device_to_server";

  String body;
  serializeJson(doc, body);
  if (body.length() == 0) return;

  if (xSemaphoreTake(s_mtx, pdMS_TO_TICKS(50)) != pdTRUE) return;
  if (s_outbound_busy) {
    xSemaphoreGive(s_mtx);
    return;
  }
  s_outbound_busy = true;
  s_payload = body;
  xSemaphoreGive(s_mtx);

  xTaskNotifyGive(s_worker);
}
