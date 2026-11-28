#pragma once
#include "Arduino.h"
enum SeekMode { SeekSet=0, SeekCur=1, SeekEnd=2 };
struct File { FILE* f=nullptr;
  explicit operator bool() const { return f!=nullptr; }
  size_t read(uint8_t* b, size_t n){ return fread(b,1,n,f); }
  bool seek(long p, SeekMode m=SeekSet){ return fseek(f,p,m==SeekSet?SEEK_SET:m==SeekCur?SEEK_CUR:SEEK_END)==0; }
  long position(){ return ftell(f); }
  long size(){ long p=ftell(f); fseek(f,0,SEEK_END); long s=ftell(f); fseek(f,p,SEEK_SET); return s; }
  void close(){ if(f) fclose(f); f=nullptr; } };
struct FSs { File open(const String& p, const char* m){ return open(p.c_str(),m);} File open(const char* p, const char*){ File x; std::string q=std::string("files")+p; x.f=fopen(q.c_str(),"rb"); return x; }
  bool exists(const String& p){ File x=open(p,"r"); bool e=(bool)x; x.close(); return e; } };
static FSs LittleFS;
