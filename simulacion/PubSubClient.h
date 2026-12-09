#pragma once
#include "Arduino.h"
#include "WiFi.h"
struct PubSubClient { PubSubClient(WiFiClient&) {} bool connected() { return false; } bool publish(const char*, const char*, bool = false) { return true; }
  void setServer(const char*, int) {} bool connect(const char*, const char*, int, bool, const char*) { return false; } bool subscribe(const char*) { return true; }
  void loop() {} void disconnect() {} void setBufferSize(int) {} void setCallback(void (*)(char*, byte*, unsigned int)) {} };
