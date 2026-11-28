#include "images.h"
#include <TFT_eSPI.h>
#include <zlib.h>
static TFT_eSPI tft;
TFT_eSPI& displayTft(){ return tft; } void displayReleaseStrip(){} void displayAcquireStrip(){}
static void png(const char* name){ // write 240x240 RGB PNG
  std::string raw; for(int y=0;y<240;y++){ raw+='\0'; for(int x=0;x<240;x++){ uint16_t c=tft.fb[y*240+x]; raw+=(char)((c>>11)<<3); raw+=(char)(((c>>5)&63)<<2); raw+=(char)((c&31)<<3);} }
  uLongf n=compressBound(raw.size()); std::string z(n,0); compress((Bytef*)&z[0],&n,(const Bytef*)raw.data(),raw.size()); z.resize(n);
  FILE* f=fopen(name,"wb"); auto chunk=[&](const char* t,const std::string& d){ uint32_t l=__builtin_bswap32(d.size()); fwrite(&l,4,1,f); std::string td=std::string(t,4)+d; fwrite(td.data(),1,td.size(),f); uint32_t c=__builtin_bswap32(crc32(0,(const Bytef*)td.data(),td.size())); fwrite(&c,4,1,f); };
  fwrite("\x89PNG\r\n\x1a\n",1,8,f); std::string h(13,0); uint32_t w=__builtin_bswap32(240); memcpy(&h[0],&w,4); memcpy(&h[4],&w,4); h[8]=8; h[9]=2; chunk("IHDR",h); chunk("IDAT",z); chunk("IEND",""); fclose(f); }
int main(){ String err;
  for (const char* p : {"/img/bars.jpg","/img/prog.jpg","/img/anim.gif","/img/missing.gif","/x.png"}) {
    tft.fillScreen(0xF81F); bool ok=imageShow(p,err); printf("%-18s %s %s\n",p,ok?"OK":"FAIL",ok?"":err.c_str());
    if(ok && imageIsGif(p)) for(int i=0;i<3;i++) imageLoop();   // frames 1..3
    if(ok){ std::string n=std::string(p+5)+".png"; png(n.c_str()); } imageStop(); }
}
