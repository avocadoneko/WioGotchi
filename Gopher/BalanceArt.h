#pragma once
#include "Art.h"
#include "Sky.h"
namespace gopher {
struct BalancePoint { int x,y; };
struct BalanceSurface {
  float cosine,sine,player;
  explicit BalanceSurface(float tilt,float control=0) {
    tilt=fmaxf(-1,fminf(1,tilt));
    cosine=cosf(tilt*0.30f); sine=sinf(tilt*0.30f);
    player=fmaxf(-1,fminf(1,control))*50;
  }
  BalancePoint point(float x,float y) const {
    return {int(lroundf(160+x*cosine-y*sine)),int(lroundf(174+x*sine+y*cosine))};
  }
};
template<class C> void balanceRainbow(C& c,uint32_t passed) {
  const uint16_t colors[]={rgb(255,151,183),rgb(255,185,136),rgb(255,220,110),
    rgb(150,218,166),rgb(104,190,235),rgb(140,158,230),rgb(208,168,230)};
  int limit=32+int((passed>800 ? 800 : passed)*256/800);
  auto strip=[&](int x,int y,int width,uint16_t color) {
    int right=x+width<limit ? x+width : limit;
    if(right>x) c.fillRect(x,y,right-x,2,color);
  };
  // Adjacent filled bands share their ellipse edges, with no outline.
  for(int y=52;y<146;y+=2) for(unsigned band=0;band<7;++band) {
    float dy=float(145-y),rx=float(128-band*5),ry=float(94-band*5);
    if(dy>=ry) continue;
    int outer=int(rx*sqrtf(1-dy*dy/(ry*ry))/2)*2;
    rx-=5; ry-=5;
    int inner=dy<ry ? int(rx*sqrtf(1-dy*dy/(ry*ry))/2)*2 : 0;
    strip(160-outer,y,outer-inner,colors[band]);
    strip(160+inner,y,outer-inner,colors[band]);
  }
}
template<class C> void balanceNightSky(C& c,uint32_t frame,bool cleared,uint32_t passed) {
  c.fillRect(0,0,320,212,rgb(16,32,68));
  unsigned extra=cleared ? (passed>800 ? 800 : passed)*32/800 : 0;
  // Fixed positions keep stars still as they brighten, without using game RNG.
  for(unsigned i=0;i<12+extra;++i) {
    int x=12+int(i*73%296),y=48+int((i*47+i*i*13)%110);
    unsigned phase=(frame+i*11)%40;
    uint16_t color=phase<12 ? White : phase<26 ? rgb(255,224,155) : rgb(143,182,222);
    if(cleared && i%5==0 && phase<26) {
      c.fillRect(x,y-4,2,10,color); c.fillRect(x-4,y,10,2,color);
      c.fillRect(x,y,2,2,White);
    } else c.fillRect(x,y,2,2,color);
  }
}
// A small RGB332 tile lets nearest-neighbor rotation preserve the reviewed
// pixels without adding a full-screen buffer. Zero is the transparent color.
struct BalanceSprite {
  uint8_t pixels[50*50]={};
  void fillRect(int x,int y,int w,int h,uint16_t color) {
    uint8_t packed=((color&0xe000)>>8)|((color&0x0700)>>6)|((color&0x0018)>>3);
    for(int yy=y<0 ? 0 : y;yy<y+h && yy<50;++yy)
      for(int xx=x<0 ? 0 : x;xx<x+w && xx<50;++xx) pixels[yy*50+xx]=packed;
  }
  static uint16_t color(uint8_t packed) {
    static const uint8_t blue[]={0,11,21,31};
    return ((packed&0xe0)<<8)|((packed&0xc0)<<5)|((packed&0x1c)<<6)|((packed&0x1c)<<3)|blue[packed&3];
  }
};
template<class C> void balanceArt(C& c,const Model& m,float tilt,uint32_t frame,unsigned pose=0,int hop=0,float control=0,uint32_t fallMs=0) {
  BalanceSurface surface(tilt,control);
  auto triangle=[&](float left,float top,float right,float bottom,uint16_t color) {
    BalancePoint a=surface.point(left,top),b=surface.point(right,top),tip=surface.point(0,bottom);
    c.fillTriangle(a.x,a.y,b.x,b.y,tip.x,tip.y,color);
  };
  triangle(-110,0,110,26,Ink); triangle(-105,2,105,22,Gold);
  BalanceSprite tile;
  // The actual last visible row defines the feet, including the happy pose.
  unsigned row=m.pet.stage==Stage::Baby ? 0 : 1+unsigned(m.pet.form)%8;
  const GopherSprite& sprite=gopherSprites[row*4+pose%4];
  int bottom=int(sprite.runs[(sprite.count-1)*2]/50)+1;
  gopherArt(tile,0,0,1,m.pet.stage,m.pet.form,m.pet.color,frame,false,false,false,false,int(pose%4));
  // Half a pixel of overlap closes rounding gaps along a tilted support edge.
  float left=surface.player-50,top=float(-bottom*2-hop)+0.5f;
  float fall=float(fallMs>600 ? 600 : fallMs)/600;
  left+=(tilt<0 ? -1 : 1)*90*fall; top+=180*fall*fall;
  BalancePoint corners[]={surface.point(left,top),surface.point(left+100,top),
    surface.point(left,top+100),surface.point(left+100,top+100)};
  int minX=319,minY=211,maxX=0,maxY=0;
  for(const BalancePoint& point:corners) {
    minX=point.x<minX ? point.x : minX; maxX=point.x>maxX ? point.x : maxX;
    minY=point.y<minY ? point.y : minY; maxY=point.y>maxY ? point.y : maxY;
  }
  minX=minX<0 ? 0 : minX; minY=minY<0 ? 0 : minY;
  maxX=maxX>319 ? 319 : maxX; maxY=maxY>211 ? 211 : maxY;
  for(int y=minY;y<=maxY;++y) for(int x=minX;x<=maxX;++x) {
    float dx=x+0.5f-160,dy=y+0.5f-174;
    int sx=int(floorf((dx*surface.cosine+dy*surface.sine-left)/2));
    int sy=int(floorf((-dx*surface.sine+dy*surface.cosine-top)/2));
    if(sx<0 || sx>=50 || sy<0 || sy>=50) continue;
    uint8_t pixel=tile.pixels[sy*50+sx];
    if(pixel) c.drawPixel(x,y,BalanceSprite::color(pixel));
  }
}
}
