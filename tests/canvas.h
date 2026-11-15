#pragma once
#include <stdint.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
struct Canvas {
  uint16_t pixels[240][320]={};
  static uint16_t displayColor(uint16_t c) {
    // Match TFT_eSprite's 16-to-8 conversion and RGB332 readPixel expansion.
    uint16_t packed=((c&0xe000)>>8)|((c&0x0700)>>6)|((c&0x0018)>>3);
    const uint8_t blue[]={0,11,21,31};
    return ((packed&0xe0)<<8)|((packed&0xc0)<<5)|((packed&0x1c)<<6)|((packed&0x1c)<<3)|blue[packed&3];
  }
  void drawPixel(int x,int y,uint16_t c) { if(x>=0 && x<320 && y>=0 && y<240) pixels[y][x]=displayColor(c); }
  void fillRect(int x,int y,int w,int h,uint16_t c) {
    for(int yy=std::max(0,y); yy<std::min(240,y+h); ++yy)
      for(int xx=std::max(0,x); xx<std::min(320,x+w); ++xx) drawPixel(xx,yy,c);
  }
  void fillCircle(int x,int y,int r,uint16_t c) {
    for(int yy=-r;yy<=r;++yy) for(int xx=-r;xx<=r;++xx) if(xx*xx+yy*yy<=r*r) drawPixel(x+xx,y+yy,c);
  }
  void fillRoundRect(int x,int y,int w,int h,int r,uint16_t c) {
    fillRect(x+r,y,w-2*r,h,c); fillRect(x,y+r,w,h-2*r,c);
    fillCircle(x+r,y+r,r,c); fillCircle(x+w-r-1,y+r,r,c);
    fillCircle(x+r,y+h-r-1,r,c); fillCircle(x+w-r-1,y+h-r-1,r,c);
  }
  void fillTriangle(int ax,int ay,int bx,int by,int cx,int cy,uint16_t c) {
    auto edge=[](int x,int y,int a,int b,int d,int e){return (x-d)*(b-e)-(a-d)*(y-e);};
    for(int y=std::min({ay,by,cy});y<=std::max({ay,by,cy});++y)
      for(int x=std::min({ax,bx,cx});x<=std::max({ax,bx,cx});++x) {
        int a=edge(x,y,ax,ay,bx,by), b=edge(x,y,bx,by,cx,cy), d=edge(x,y,cx,cy,ax,ay);
        if((a>=0 && b>=0 && d>=0)||(a<=0 && b<=0 && d<=0)) drawPixel(x,y,c);
      }
  }
  void save(const char* path) {
    std::ofstream f(path,std::ios::binary); f<<"P6\n320 240\n255\n";
    for(auto& row:pixels) for(auto c:row) { char b[]={char(((c>>11)&31)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)}; f.write(b,3); }
  }
};
