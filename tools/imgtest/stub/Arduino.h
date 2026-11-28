#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <new>
using std::min; using std::max;
struct String {
  std::string s;
  String(){} String(const char* c):s(c?c:""){} String(const std::string& x):s(x){}
  const char* c_str() const { return s.c_str(); }
  unsigned length() const { return s.size(); }
  void toLowerCase(){ for(auto& c:s) c=tolower(c); }
  bool endsWith(const char* e) const { size_t n=strlen(e); return s.size()>=n && s.compare(s.size()-n,n,e)==0; }
  bool startsWith(const char* e) const { return s.rfind(e,0)==0; }
  int indexOf(const char* e) const { auto p=s.find(e); return p==std::string::npos?-1:(int)p; }
  bool operator==(const String& o) const { return s==o.s; }
  String& operator=(const char* c){ s=c; return *this; }
};
inline uint32_t millis(){ static uint32_t t=0; return t+=50; }
