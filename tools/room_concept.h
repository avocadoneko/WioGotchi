#pragma once
#include "../Gopher/Render.h"

// Review-only room concept. Not included by the firmware.
namespace gopher { namespace room_concept {
struct Palette {
  bool night,sunset;
  uint16_t wall,panel,floor,seam,ink,blue,light,cream,rose,mint,wood,glow;
  explicit Palette(unsigned hour):night(skyPeriod(hour)==SkyPeriod::Night),sunset(skyPeriod(hour)==SkyPeriod::Sunset) {
    wall=night ? rgb(69,96,151) : sunset ? rgb(250,205,169) : Paper;
    panel=night ? rgb(63,88,132) : rgb(184,216,255);
    floor=night ? rgb(104,121,151) : sunset ? rgb(235,193,140) : rgb(246,221,177);
    seam=night ? rgb(88,105,140) : rgb(215,188,153);
    ink=night ? rgb(36,69,111) : rgb(63,105,148);
    blue=night ? rgb(92,145,186) : rgb(146,194,231);
    light=night ? rgb(126,170,204) : rgb(189,222,246);
    cream=night ? rgb(221,201,139) : rgb(255,240,180);
    rose=night ? rgb(185,146,161) : rgb(247,185,170);
    mint=night ? rgb(112,158,151) : rgb(167,220,190);
    wood=night ? rgb(151,159,169) : rgb(255,236,183);
    glow=rgb(112,139,167);
  }
};
template<class C> void line(C& c,int x,int y,int endX,int endY,uint16_t color,int size=1) {
  int dx=abs(endX-x),dy=-abs(endY-y),sx=x<endX ? 1 : -1,sy=y<endY ? 1 : -1,error=dx+dy;
  for(;;) {
    c.fillRect(x,y,size,size,color);
    if(x==endX && y==endY) break;
    int twice=2*error;
    if(twice>=dy) { error+=dy; x+=sx; }
    if(twice<=dx) { error+=dx; y+=sy; }
  }
}
inline int archInset(int row,int width) {
  float radius=width*.5f,dy=radius-row-.5f;
  return dy>0 ? int(ceilf(radius-sqrtf(fmaxf(0,radius*radius-dy*dy)))) : 0;
}
template<class C> void arch(C& c,int x,int y,int width,int height,uint16_t color) {
  for(int row=0;row<height;++row) {
    int inset=archInset(row,width);
    c.fillRect(x+inset,y+row,width-inset*2,1,color);
  }
}
template<class C> struct WindowClip {
  C& canvas; int x,y,width,height;
  WindowClip(C& target,int xx,int yy,int w,int h):canvas(target),x(xx),y(yy),width(w),height(h) {}
  void fillRect(int xx,int yy,int w,int h,uint16_t color) {
    int top=yy>y ? yy : y,bottom=yy+h<y+height ? yy+h : y+height;
    for(int row=top;row<bottom;++row) {
      int inset=archInset(row-y,width),left=xx>x+inset ? xx : x+inset;
      int right=xx+w<x+width-inset ? xx+w : x+width-inset;
      if(right>left) canvas.fillRect(left,row,right-left,1,color);
    }
  }
};
template<class C> void window(C& c,const Palette& p) {
  arch(c,18,27,72,84,p.ink); arch(c,20,29,68,80,White);
  WindowClip<C> glass(c,23,32,62,74);
  glass.fillRect(23,32,62,74,p.night ? rgb(22,46,97) : rgb(174,220,246));
  if(p.sunset) sunsetSky(glass,23,32,62,74);
  else picture(glass,p.night ? Illustration::Moon : Illustration::Sun,57,41,25);
  if(p.night) {
    glass.fillRect(33,61,2,2,Paper); glass.fillRect(68,85,2,2,Paper); glass.fillRect(38,95,1,1,White);
  } else if(!p.sunset) {
    picture(glass,Illustration::Cloud,26,77,27); picture(glass,Illustration::Cloud,57,64,26);
  }
  glass.fillRect(53,32,3,74,White); glass.fillRect(23,77,62,3,White);
  c.fillRect(14,111,80,5,p.ink); c.fillRect(16,111,76,3,p.wood);
  c.fillRect(14,62,8,43,p.light); c.fillRect(89,62,8,43,p.light);
  c.fillRect(16,64,2,37,White); c.fillRect(91,64,2,37,White);
  c.fillRect(14,85,8,3,p.rose); c.fillRect(89,85,8,3,p.rose);
  c.fillTriangle(14,104,22,100,22,109,p.light); c.fillTriangle(89,100,97,104,89,109,p.light);
}
template<class C> void clock(C& c,const Palette& p,unsigned hour,unsigned minute) {
  constexpr int x=152,y=25;
  c.fillCircle(x+1,y+2,14,p.blue); c.fillCircle(x,y,14,p.ink);
  c.fillCircle(x,y,12,p.cream); c.fillCircle(x,y,10,p.night ? Paper : White);
  for(int i=-1;i<=1;i+=2) {
    c.fillRect(x+i*8,y,2,1,p.ink); c.fillRect(x,y+i*8,1,2,p.ink);
  }
  float shortHand=(float(hour%12)+float(minute)/60)*6.2831853f/12-1.5707963f;
  float longHand=float(minute)*6.2831853f/60-1.5707963f;
  line(c,x,y,x+int(lroundf(cosf(shortHand)*5)),y+int(lroundf(sinf(shortHand)*5)),p.ink,2);
  line(c,x,y,x+int(lroundf(cosf(longHand)*8)),y+int(lroundf(sinf(longHand)*8)),p.ink);
  c.fillRect(x,y,2,2,p.rose);
}
template<class C> void shelf(C& c,const Palette& p) {
  c.fillRect(109,77,94,6,p.ink); c.fillRect(111,78,90,3,p.wood);
  c.fillRect(117,83,4,5,p.ink); c.fillRect(190,83,4,5,p.ink);
  const uint16_t books[]={p.rose,p.light,p.mint,p.cream};
  for(int i=0;i<4;++i) {
    int x=115+i*8,top=55+(i%2)*4;
    c.fillRect(x,top,7,77-top,p.ink); c.fillRect(x+1,top+1,5,76-top,books[i]);
    c.fillRect(x+2,top+4,3,1,White); c.fillRect(x+2,73,3,1,White);
  }
  c.fillRect(151,71,17,6,p.ink); c.fillRect(152,72,15,3,p.rose);
  c.fillRect(152,66,14,5,p.ink); c.fillRect(153,67,12,2,p.cream);
  c.fillRect(177,66,13,11,p.ink); c.fillRect(178,67,11,8,p.rose);
  c.fillRect(181,58,3,9,p.ink); c.fillRect(177,56,6,5,p.mint);
  c.fillRect(184,53,5,7,p.mint); c.fillRect(174,60,7,4,p.mint);
  c.fillRect(183,58,8,5,p.mint); c.fillRect(179,56,2,3,White);
}
template<class C> void lamps(C& c,const Palette& p) {
  if(p.night) { c.fillCircle(269,29,20,p.glow); c.fillCircle(220,110,19,p.glow); }
  c.fillRect(268,0,2,20,p.ink); c.fillRect(264,17,10,3,p.ink);
  c.fillTriangle(269,19,256,34,282,34,p.ink);
  c.fillTriangle(269,21,259,32,279,32,p.cream);
  c.fillRect(256,34,27,3,p.ink); c.fillRect(258,34,23,2,p.cream);
  c.fillRect(267,37,4,2,Gold);
  c.fillRect(219,117,3,57,p.ink); c.fillRect(220,119,1,53,p.wood);
  c.fillRect(210,173,21,4,p.ink); c.fillRect(212,173,17,2,p.wood);
  c.fillTriangle(215,99,208,117,233,117,p.ink);
  c.fillTriangle(225,99,208,117,233,117,p.ink);
  c.fillRect(215,99,11,3,p.ink); c.fillRect(216,101,9,3,p.cream);
  c.fillTriangle(217,102,211,115,230,115,p.cream);
  c.fillTriangle(224,102,211,115,230,115,p.cream);
  c.fillRect(209,116,23,3,p.ink); c.fillRect(211,116,19,2,p.cream);
}
template<class C> void sofa(C& c,const Palette& p) {
  c.fillRoundRect(151,132,74,38,7,p.ink); c.fillRoundRect(153,134,70,32,5,p.blue);
  c.fillRect(158,137,60,2,p.light);
  c.fillRoundRect(158,145,28,19,4,p.ink); c.fillRoundRect(160,146,25,15,3,p.light);
  c.fillRoundRect(188,145,28,19,4,p.ink); c.fillRoundRect(190,146,24,15,3,p.light);
  c.fillRoundRect(161,140,14,15,3,p.rose); c.fillRect(163,142,2,8,White);
  c.fillRoundRect(201,140,14,15,3,p.mint); c.fillRect(203,142,2,8,White);
  c.fillRect(157,163,61,10,p.ink); c.fillRect(159,164,57,6,p.blue);
  c.fillRoundRect(149,145,10,27,4,p.ink); c.fillRoundRect(151,147,6,21,2,p.light);
  c.fillRoundRect(217,145,10,27,4,p.ink); c.fillRoundRect(219,147,6,21,2,p.light);
  c.fillRect(157,173,4,5,p.ink); c.fillRect(215,173,4,5,p.ink);
}
template<class C> void bed(C& c,const Palette& p) {
  c.fillRect(8,164,8,36,p.ink); c.fillRect(10,166,4,30,p.wood);
  c.fillRect(16,174,124,21,p.ink); c.fillRect(18,176,120,16,p.light);
  c.fillRoundRect(24,178,29,11,3,White); c.fillRect(27,180,22,1,Paper);
  for(int x=65;x<131;x+=16) c.fillRect(x,181,3,3,White);
  c.fillRect(16,194,124,7,p.ink); c.fillRect(18,195,120,3,p.wood);
  c.fillRect(140,170,8,31,p.ink); c.fillRect(142,173,4,25,p.wood);
  c.fillRect(22,201,6,3,p.ink); c.fillRect(132,201,6,3,p.ink);
}
template<class C> void room(C& c,unsigned hour,unsigned minute=0) {
  Palette p(hour);
  c.fillRect(0,0,320,212,p.wall); c.fillRect(0,128,320,47,p.panel);
  c.fillRect(0,128,320,2,p.light);
  for(int x=8;x<320;x+=32) c.fillRect(x,132,1,41,p.blue);
  c.fillRect(0,175,320,37,p.floor); c.fillRect(0,173,320,4,p.ink);
  for(int y=190;y<212;y+=14) c.fillRect(0,y,320,1,p.seam);
  for(int x=35;x<320;x+=62) c.fillRect(x,177,1,13,p.seam);
  if(p.sunset) {
    c.fillTriangle(23,106,85,106,219,173,p.cream); c.fillTriangle(23,106,219,173,110,173,p.cream);
    c.fillTriangle(110,177,219,177,295,211,rgb(255,205,114));
  }
  c.fillRoundRect(105,184,185,25,11,p.ink); c.fillRoundRect(107,186,181,21,10,p.light);
  c.fillRoundRect(111,188,173,17,8,p.blue);
  for(int x=126;x<278;x+=24) c.fillRect(x,191,3,2,White);
  window(c,p); clock(c,p,hour,minute); shelf(c,p); lamps(c,p); sofa(c,p);
  c.fillRect(238,123,67,5,p.ink); c.fillRect(240,123,63,2,p.wood);
  c.fillRect(244,128,4,46,p.ink); c.fillRect(294,128,4,46,p.ink);
  picture(c,Illustration::Pc,238,64,68); bed(c,p);
}
template<class C> void character(C& c,unsigned hour,bool adult=false) {
  Stage stage=adult ? Stage::Adult : Stage::Baby;
  Palette p(hour); const unsigned frame=0;
  if(hour>=23 || hour<7) {
    RoomPose pose=sleepingPose(stage); pose.y-=sleepBreath(frame);
    gopherArt(c,pose.x,pose.y,pose.scale,stage,Form::Osha,0,frame,true,false,false,true);
    sleepingZs(c,pose.x+50*pose.scale-17,pose.y-4,frame,p.night);
  } else {
    RoomMotion motion; RoomPose pose=motion.pose(stage,frame);
    int center=pose.x+25*pose.scale,feet=pose.y+50*pose.scale;
    c.fillRoundRect(center-18,feet-2,36,4,2,p.ink);
    gopherArt(c,pose.x,pose.y,pose.scale,stage,Form::Osha,0,frame);
  }
}
} }
