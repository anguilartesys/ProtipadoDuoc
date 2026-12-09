#pragma once
#include "Arduino.h"
struct HTTPClient { void setTimeout(int) {} void begin(const String&) {} void addHeader(const char*, const String&) {} int POST(const String&) { return 201; } void end() {} };
