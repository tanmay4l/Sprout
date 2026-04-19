#pragma once

#include <WebServer.h>

#include "../app/AppContext.h"

class HttpApi {
 public:
  void begin(AppContext *ctx, uint16_t port, const char *bearerToken);
  void handleClient();

 private:
  bool ensureBearer_();
  void sendCorsHeaders_();
  void routeRoot_();
  void routeState_();
  void routeHealth_();
  void routeWater_();
  void routeThresholds_();
  void routeCalibration_();
  void routeMood_();
  void routeLamp_();

  WebServer server_{80};
  AppContext *ctx_ = nullptr;
  String bearer_;
};
