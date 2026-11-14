#pragma once
#include "Game.h"
#include "Font.h"
#include <stdio.h>

namespace neko {
constexpr uint16_t rgb(int r, int g, int b) { return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); }
constexpr uint16_t ink=rgb(67,61,59), cream=rgb(255,248,229), peach=rgb(245,211,188),
  green=rgb(65,121,109), pale=rgb(224,234,211), orange=rgb(222,151,86), white=rgb(255,255,247),
  pink=rgb(238,156,147), night=rgb(44,60,77), muted=rgb(135,126,113);
template<class C> void text(C& c, const char* s, int x, int y, uint16_t color=ink) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
  while (*p) {
    uint32_t cp = *p++;
    if (cp >= 0xe0 && cp < 0xf0) { cp = ((cp & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
    else if (cp >= 0xc0 && cp < 0xe0) { cp = ((cp & 31) << 6) | (*p++ & 63); }
    int advance=cp<128 ? 8 : 14;
    for (unsigned i=0; i<glyphCount; ++i) if (glyphs[i].code == cp) {
      for (int yy=0; yy<16; ++yy) for (int xx=0; xx<14; ++xx)
        if (glyphs[i].rows[yy] & (1u << (13-xx))) {
          c.drawPixel(x+xx,y+yy,color);
          // Wide Latin glyphs such as W must not overlap the next letter.
          if(cp<128 && advance<xx+2) advance=xx+2;
        }
      break;
    }
    x += advance;
  }
}
template<class C> void heart(C& c, int x, int y, uint16_t col) {
  c.fillCircle(x+3,y+3,3,col); c.fillCircle(x+9,y+3,3,col);
  c.fillTriangle(x,y+4,x+12,y+4,x+6,y+11,col);
}
template<class C> void cat(C& c, int x, int y, int stage, bool sleeping, bool happy, uint32_t frame, float scale=0) {
  // Hand-drawn pixel character, enlarged as it grows.
  float k=scale>0 ? scale : stage == 2 ? 2.5f : stage == 1 ? 2.2f : 1.9f;
  auto r=[&](int a,int b,int w,int h,uint16_t col) { c.fillRect(x+a*k,y+b*k,w*k,h*k,col); };
  r(-17,10,5,11,ink); r(-20,7,5,5,ink); r(-19,9,3,3,orange); r(-16,12,3,8,orange);
  r(-12,5,24,22,ink); r(-10,5,20,21,orange); r(-8,12,16,13,cream);
  r(-14,-10,28,20,ink); r(-11,-13,22,24,ink);
  r(-13,-18,3,10,ink); r(-10,-15,3,5,ink); r(10,-18,3,10,ink); r(7,-15,3,5,ink);
  r(-11,-11,22,20,orange); r(-12,-8,24,14,orange);
  r(-11,-15,2,5,pink); r(10,-15,2,5,pink);
  r(-2,-11,3,5,ink); r(-8,-10,2,3,ink); r(6,-10,2,3,ink);
  r(-8,2,16,7,cream); r(-9,0,3,2,pink); r(7,0,3,2,pink);
  bool closed = sleeping || happy || frame % 55 < 3;
  r(-7,-3,closed ? 4 : 2,closed ? 1 : 4,ink);
  r(5,-3,closed ? 4 : 2,closed ? 1 : 4,ink);
  r(-1,1,2,1,pink); r(0,2,1,2,ink); r(-2,4,2,1,ink); r(1,4,2,1,ink);
  r(-11,25,8,3,ink); r(4,25,8,3,ink); r(-10,25,6,1,cream); r(5,25,6,1,cream);
  r(-12,7,24,2,green); r(-1,9,3,3,peach);
  if (sleeping) text(c,"z Z",x+28,y-42,green);
  if (happy) heart(c,x+30,y-45,pink);
}
template<class C> void meter(C& c, const char* label, int y, int value, uint16_t col) {
  text(c,label,222,y,muted); c.fillRoundRect(222,y+18,82,5,2,peach);
  if (value) c.fillRoundRect(222,y+18,value*82/100,5,2,col);
}
struct View {
  const char* message = "よろしくにゃ！";
  uint32_t frame = 0;
  bool happy = false, sd = false, saving = false, saveError = false, game = false;
  bool sound=true, tilt=false;
  uint8_t tiltPhase=2;
  int lane=1, target=1, drop=0, score=0, remaining=12;
};
template<class C> void render(C& c, const Pet& p, const View& v) {
  c.fillRect(0,0,320,240,cream);
  c.fillRect(0,0,320,27,green);
  text(c,"WioGotchi",12,5,white);
  text(c,v.sound ? "ON" : "--",193,5,white);
  text(c,v.saveError ? "保存エラー" : v.sd ? (v.saving ? "保存中" : "SD OK") : "SDなし",230,5,white);
  const char* stages[]={"こねこ", "わかねこ", "おとなねこ"};
  text(c,stages[p.stage()],12,32,green);
  char buf[32]; snprintf(buf,sizeof(buf),"%lum",(unsigned long)(p.seconds/60)); text(c,buf,160,32,muted);
  c.fillRoundRect(10,54,198,135,9,p.sleeping ? night : peach);
  if (v.game) {
    text(c,"おさかなキャッチ",22,61,ink);
    for (int i=0;i<3;++i) c.fillRect(33+i*57,91,1,87,cream);
    int fx=43+v.target*57, fy=87+v.drop*55/100;
    c.fillRoundRect(fx-8,fy,17,9,3,green); c.fillTriangle(fx+7,fy+4,fx+14,fy-2,fx+14,fy+10,green);
    cat(c,43+v.lane*57,151,0,false,false,v.frame,1.1f);
  } else {
    // A sunny window, plant and striped rug.
    c.fillRoundRect(23,65,51,44,4,cream);
    c.fillRect(28,70,41,34,p.sleeping ? green : pale);
    c.fillCircle(57,79,7,p.sleeping ? cream : orange);
    c.fillRect(47,70,3,34,cream); c.fillRect(28,86,41,3,cream);
    c.fillRect(173,100,3,27,green); c.fillCircle(167,104,7,green); c.fillCircle(180,96,7,green);
    c.fillRoundRect(163,121,24,17,3,orange);
    c.fillRoundRect(26,166,162,13,6,p.sleeping ? green : pale);
    for(int i=0;i<6;++i) c.fillRect(43+i*24,168,2,9,cream);
    int bob = !p.sleeping && v.frame%20<10 ? 1 : 0;
    cat(c,106,111+bob,p.stage(),p.sleeping,v.happy,v.frame);
  }
  meter(c,"まんぷく",58,p.food,orange); meter(c,"ごきげん",93,p.joy,pink); meter(c,"げんき",128,p.energy,green);
  heart(c,222,165,pink); snprintf(buf,sizeof(buf),"%d",p.bond); text(c,buf,239,163,ink);
  if (v.game) {
    if(v.tilt && v.tiltPhase<2) text(c,v.tiltPhase==0 ? "まっすぐ持ってね" : "右に傾けてね",20,193,green);
    else { snprintf(buf,sizeof(buf),"あと%d秒  %d匹",v.remaining,v.score); text(c,buf,20,193,green); }
  } else text(c,v.message,14,193,ink);
  c.fillRect(0,215,320,25,green);
  if(v.game) text(c,v.tilt ? "傾けて移動 / Bでおわる" : "左右で移動 / Bでおわる",16,220,white);
  else {
    text(c,"C ごはん",13,220,white); text(c,"B あそぶ",119,220,white);
    text(c,p.sleeping ? "A おきる" : "A ねる",225,220,white);
  }
}
}
