#pragma once
#include "Arduino.h"
struct IPAddress { String toString() const { return "192.168.4.1"; } };
#define WIFI_AP 2
#define WIFI_AP_STA 3
#define WL_CONNECTED 3
struct WiFiT { int estado = 0; void mode(int) {} bool softAP(const char*, const char*) { return true; } IPAddress softAPIP() { return {}; }
  void begin(const char*, const char*) {} void disconnect() {} int status() { return estado; } };
extern WiFiT WiFi;
struct WiFiClient {};
