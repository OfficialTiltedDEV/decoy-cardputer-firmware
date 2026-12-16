// Minimal Arduino String for the host preview.
#pragma once
#include <string>
#include <cstdio>
#include <cctype>
class String : public std::string {
 public:
  String() {}
  String(const char* s) : std::string(s ? s : "") {}
  String(const std::string& s) : std::string(s) {}
  explicit String(char c) : std::string(1, c) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(unsigned v) : std::string(std::to_string(v)) {}
  String(long v) : std::string(std::to_string(v)) {}
  String(unsigned long v) : std::string(std::to_string(v)) {}
  String(double v, int dec) { char b[32]; snprintf(b, sizeof b, "%.*f", dec, v); assign(b); }
  operator const char*() const { return c_str(); }
  unsigned length() const { return size(); }
  void remove(unsigned i) { if (i < size()) erase(i); }
  void remove(unsigned i, unsigned n) { if (i < size()) erase(i, n); }
  String substring(unsigned a) const { return a < size() ? String(substr(a)) : String(); }
  String substring(unsigned a, unsigned b) const { return a < size() ? String(substr(a, b - a)) : String(); }
  int lastIndexOf(char c) const { auto p = rfind(c); return p == npos ? -1 : (int)p; }
  void toLowerCase() { for (auto& c : *this) c = tolower(c); }
  void toUpperCase() { for (auto& c : *this) c = toupper(c); }
  String& operator+=(const String& o) { append(o); return *this; }
  String& operator+=(const char* o) { append(o); return *this; }
  String& operator+=(char c) { push_back(c); return *this; }
};
inline String operator+(const String& a, const String& b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const String& a, const char* b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const char* a, const String& b) { return String(a + static_cast<const std::string&>(b)); }
inline String operator+(const String& a, char b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const String& a, int b) { return a + String(b); }
inline String operator+(const String& a, unsigned b) { return a + String(b); }
inline String operator+(const String& a, long b) { return a + String(b); }
inline String operator+(const String& a, unsigned long b) { return a + String(b); }
