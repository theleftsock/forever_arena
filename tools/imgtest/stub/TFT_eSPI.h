#pragma once
#include <cstdint>
#define TFT_BLACK 0
struct TFT_eSPI { uint16_t fb[240*240]; int wx,wy,ww,wh,pos;
  void startWrite(){} void endWrite(){}
  void setAddrWindow(int x,int y,int w,int h){wx=x;wy=y;ww=w;wh=h;pos=0;}
  void pushPixels(const void* d, uint32_t n){ const uint8_t* b=(const uint8_t*)d; for(uint32_t i=0;i<n;i++,pos++){ int x=wx+pos%ww,y=wy+pos/ww; if(x<240&&y<240&&x>=0&&y>=0) fb[y*240+x]=(b[2*i]<<8)|b[2*i+1]; } }
  void fillScreen(uint16_t c){ for(auto& p:fb) p=c; } };
