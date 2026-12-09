#pragma once
#include "Arduino.h"
struct Preferences { bool begin(const char*, bool) { return true; } void putBool(const char*, bool) {} bool getBool(const char*, bool d) { return d; }
  void putInt(const char*, int) {} int getInt(const char*, int d) { return d; }
  void putUInt(const char*, uint32_t) {} uint32_t getUInt(const char*, uint32_t d) { return d; }
  void putString(const char*, const String&) {} String getString(const char*, const String& d) { return d; }
  size_t putBytes(const char*, const void*, size_t n) { return n; } size_t getBytes(const char*, void*, size_t) { return 0; } };
