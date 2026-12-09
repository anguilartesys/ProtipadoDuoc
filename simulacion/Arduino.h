#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <ctime>
#include <sys/time.h>
typedef uint8_t byte;
#define HEX 16
#define PROGMEM
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT 0
using std::min; using std::max;
#define constrain(a,l,h) ((a)<(l)?(l):((a)>(h)?(h):(a)))
class String {
 public:
  std::string s;
  String() {}
  String(const char* c) : s(c) {}
  String(const std::string& c) : s(c) {}
  String(char c) : s(1, c) {}
  String(int v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(uint32_t v, int base) { char b[16]; snprintf(b, 16, base == 16 ? "%x" : "%u", v); s = b; }
  String(float v, int d) { char b[32]; snprintf(b, 32, "%.*f", d, (double)v); s = b; }
  String(double v, int d) { char b[32]; snprintf(b, 32, "%.*f", d, v); s = b; }
  int indexOf(const char* t) const { size_t p = s.find(t); return p == std::string::npos ? -1 : (int)p; }
  int indexOf(char c) const { auto p = s.find(c); return p == std::string::npos ? -1 : (int)p; }
  String substring(int a) const { return s.substr(a); }
  String substring(int a, int b) const { return s.substr(a, b - a); }
  bool endsWith(const String& x) const { return s.size() >= x.s.size() && s.compare(s.size() - x.s.size(), x.s.size(), x.s) == 0; }
  bool startsWith(const String& x) const { return s.rfind(x.s, 0) == 0; }
  void replace(const char* a, const char* b) { size_t p = 0, n = strlen(a); while ((p = s.find(a, p)) != std::string::npos) { s.replace(p, n, b); p += strlen(b); } }
  void remove(size_t i) { s.erase(i); }
  unsigned length() const { return s.size(); }
  long toInt() const { return atol(s.c_str()); }
  const char* c_str() const { return s.c_str(); }
  bool operator==(const String& o) const { return s == o.s; }
  bool operator!=(const String& o) const { return s != o.s; }
  bool operator==(const char* o) const { return s == o; }
  bool operator!=(const char* o) const { return s != o; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  friend String operator+(const String& a, const String& b) { return a.s + b.s; }
  friend String operator+(const String& a, const char* b) { return a.s + b; }
  friend String operator+(const char* a, const String& b) { return a + b.s; }
  friend String operator+(const String& a, int b) { return a.s + std::to_string(b); }
  friend String operator+(const String& a, long b) { return a.s + std::to_string(b); }
  friend String operator+(const String& a, unsigned long b) { return a.s + std::to_string(b); }
};
unsigned long millis(); void delay(unsigned long); void delayMicroseconds(unsigned);
void pinMode(int, int); void digitalWrite(int, int); int digitalRead(int);
unsigned long pulseIn(int, int, unsigned long);
uint32_t analogReadMilliVolts(int);
long random(long); long random(long, long); void randomSeed(unsigned long); uint32_t esp_random();
inline void configTzTime(const char*, const char*) {}
struct EspT { uint64_t getEfuseMac() { return 0xabcdef; } };
extern EspT ESP;
struct SerialT { void begin(int) {} void println(const String&) {} } ;
extern SerialT Serial;
