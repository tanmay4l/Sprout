#pragma once

#include <Arduino.h>

class AppContext;

// Start background worker when SPROUT_OUTBOUND_URL is set (safe to call if URL empty — no-op).
void sproutOutboundInit();

// Schedule JSON push on interval. Builds state on the main thread; HTTP runs on a worker task.
void sproutOutboundTick(AppContext *ctx, uint32_t now_ms);
