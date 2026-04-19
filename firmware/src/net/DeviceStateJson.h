#pragma once

#include <ArduinoJson.h>

class AppContext;

// Fills the same JSON shape as GET /api/v1/state (updates auto mood LEDs).
void sproutFillStateJson(AppContext *ctx, JsonDocument &doc);
