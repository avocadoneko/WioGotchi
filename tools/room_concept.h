#pragma once
#include "../Gopher/Render.h"

// Review-only room concept. Not included by the firmware.
namespace gopher { namespace room_concept {
struct Palette {
  bool night,sunset;
  uint16_t wall,floor,seam,ink,blue,light,cream,rose,mint,wood,glow;
  explicit Palette(unsigned hour):night(skyPeriod(hour)==SkyPeriod::Night),sunset(skyPeriod(hour)==SkyPeriod::Sunset) {
    wall=night ? rgb(69,96,151) : sunset ? rgb(250,205,169) : Paper;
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
enum class PcMode { Coding,Sleeping,Away };
template<class C> struct PcCaseCanvas {
  C& canvas; uint16_t outline;
  PcCaseCanvas(C& target,uint16_t color):canvas(target),outline(color) {}
  void fillRect(int x,int y,int width,int height,uint16_t color) {
    canvas.fillRect(x,y,width,height,color==Ink ? outline : color);
  }
};
template<class C> struct PcScreenCanvas {
  C& canvas;
  explicit PcScreenCanvas(C& target):canvas(target) {}
  void fillRect(int x,int y,int width,int height,uint16_t color) {
    int left=x<0 ? 0 : x,top=y<0 ? 0 : y;
    int right=x+width>20 ? 20 : x+width,bottom=y+height>11 ? 11 : y+height;
    if(right>left && bottom>top)
      canvas.fillRect(238+(6+left)*68/32,64+(6+top)*68/32,
        (6+right)*68/32-(6+left)*68/32,(6+bottom)*68/32-(6+top)*68/32,color);
  }
};
template<class C> void desktop(C& c,const Palette& p,PcMode mode,uint32_t frame) {
  PcCaseCanvas<C> shell(c,p.ink);
  picture(shell,Illustration::Pc,238,64,68);
  PcScreenCanvas<C> screen(c);
  if(mode==PcMode::Sleeping) {
    screen.fillRect(0,0,20,11,rgb(8,16,32));
    c.fillRect(238+25*68/32,64+19*68/32,26*68/32-25*68/32,20*68/32-19*68/32,rgb(72,110,100));
  } else if(mode==PcMode::Away) {
    screen.fillRect(0,0,20,11,rgb(92,153,211));
    auto cloud=[&](int x,int y) {
      screen.fillRect(x+2,y,3,1,White); screen.fillRect(x+1,y+1,5,1,White);
      screen.fillRect(x,y+2,8,1,White); screen.fillRect(x+1,y+3,6,1,Paper);
    };
    cloud(20-int((frame%144)*32/144),1);
    cloud(20-int(((frame+72)%144)*32/144),6);
  } else {
    screen.fillRect(0,0,20,11,rgb(24,58,91));
    unsigned step=(frame/4)%36,row=step/12;
    const uint16_t colors[]={rgb(153,218,187),Paper,Gold};
    for(unsigned line=0;line<=row;++line) {
      unsigned visible=line<row ? 12 : step%12;
      int indent=line==1 ? 3 : 1;
      for(unsigned col=0;col<visible;++col)
        if(col!=3 && col!=8) screen.fillRect(indent+int(col),1+int(line)*3,1,1,colors[line]);
    }
    if((frame/6)%2==0) screen.fillRect((row==1 ? 3 : 1)+int(step%12),2+int(row)*3,2,1,White);
  }
}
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
  if(p.night) { c.fillCircle(269,29,20,p.glow); c.fillCircle(137,110,19,p.glow); }
  c.fillRect(268,0,2,20,p.ink); c.fillRect(264,17,10,3,p.ink);
  c.fillTriangle(269,19,256,34,282,34,p.ink);
  c.fillTriangle(269,21,259,32,279,32,p.cream);
  c.fillRect(256,34,27,3,p.ink); c.fillRect(258,34,23,2,p.cream);
  c.fillRect(267,37,4,2,Gold);
  c.fillRect(136,117,3,57,p.ink); c.fillRect(137,119,1,53,p.wood);
  c.fillRect(127,173,21,4,p.ink); c.fillRect(129,173,17,2,p.wood);
  c.fillTriangle(132,99,125,117,150,117,p.ink);
  c.fillTriangle(142,99,125,117,150,117,p.ink);
  c.fillRect(132,99,11,3,p.ink); c.fillRect(133,101,9,3,p.cream);
  c.fillTriangle(134,102,128,115,147,115,p.cream);
  c.fillTriangle(141,102,128,115,147,115,p.cream);
  c.fillRect(126,116,23,3,p.ink); c.fillRect(128,116,19,2,p.cream);
}
template<class C> void sofa(C& c,const Palette& p) {
  // A single upholstered silhouette, with low arms and a continuous seat.
  static const int inset[]={8,5,4,3,3,3,3,3,3,3,3,1,0,0,0,0,0,0,0,0,1,2,3};
  constexpr int x=147,y=126,rows=sizeof(inset)/sizeof(inset[0]);
  auto inside=[&](int xx,int yy) { return yy>=0 && yy<rows && xx>=inset[yy] && xx<40-inset[yy]; };
  auto pixel=[&](int xx,int yy,uint16_t color) { c.fillRect(x+xx*2,y+yy*2,2,2,color); };
  for(int row=0;row<rows;++row) for(int col=inset[row];col<40-inset[row];++col) {
    bool edge=!inside(col-1,row) || !inside(col+1,row) || !inside(col,row-1) || !inside(col,row+1);
    bool arm=row>=12 && row<=19 && (col<=5 || col>=34);
    uint16_t color=row<=2 || arm || (row>=17 && row<=19) ? p.light : p.blue;
    pixel(col,row,edge ? p.ink : color);
  }
  for(int row=4;row<16;++row) pixel(20,row,p.light);
  for(int col=7;col<33;++col) pixel(col,17,p.cream);
  for(int row=14;row<=18;++row) { pixel(6,row,p.blue); pixel(33,row,p.blue); }
  for(int col=7;col<33;++col) pixel(col,20,p.blue);
  // A small tilted cushion, without a separate dark frame.
  static const int pillowLeft[]={2,1,0,0,1,1,2};
  static const int pillowRight[]={5,7,7,8,8,7,5};
  for(int row=0;row<7;++row) for(int col=pillowLeft[row];col<=pillowRight[row];++col)
    pixel(8+col,10+row,p.rose);
  pixel(10,12,White); pixel(10,13,White); pixel(11,14,White);
  c.fillRect(158,172,4,5,p.ink); c.fillRect(212,172,4,5,p.ink);
  c.fillRect(159,172,2,3,p.wood); c.fillRect(213,172,2,3,p.wood);
}
template<class C> void bed(C& c,const Palette& p) {
  c.fillRect(8,164,8,36,p.ink); c.fillRect(10,166,4,30,p.wood);
  c.fillRect(16,174,88,21,p.ink); c.fillRect(18,176,84,16,p.light);
  // The raised top overlaps a shaded side, with a small cast shadow below.
  c.fillRoundRect(26,184,26,5,2,p.blue);
  static const int pillowInset[]={6,3,1,0,0,0,0,0,0,0,1,1,2,3,5,8};
  for(int row=0;row<16;++row) {
    int inset=pillowInset[row];
    uint16_t color=row>=14 ? p.light : row>=10 ? Paper : White;
    c.fillRect(23+inset,172+row,28-inset*2,1,color);
  }
  c.fillRect(24,180,2,3,Paper); c.fillRect(48,180,2,3,Paper);
  for(int x=62;x<95;x+=16) c.fillRect(x,181,3,3,White);
  c.fillRect(16,194,88,7,p.ink); c.fillRect(18,195,84,3,p.wood);
  c.fillRect(104,170,8,31,p.ink); c.fillRect(106,173,4,25,p.wood);
  c.fillRect(22,201,6,3,p.ink); c.fillRect(96,201,6,3,p.ink);
}
template<class C> void rug(C& c,const Palette& p) {
  // A woven rectangular rug in floor perspective, with a soft blue hem.
  const uint16_t fabric=p.night ? rgb(185,190,180) : White;
  for(int row=0;row<27;++row) {
    int inset=5-row/6;
    c.fillRect(125+inset,180+row,136-inset*2,1,p.light);
    if(row>=2 && row<25) c.fillRect(128+inset,180+row,130-inset*2,1,fabric);
    if(row==5 || row==21) c.fillRect(132+inset,180+row,122-inset*2,1,p.blue);
  }
  for(int x=131;x<258;x+=7) c.fillRect(x,207,2,2,fabric);
}
template<class C> void room(C& c,unsigned hour,unsigned minute=0,PcMode mode=PcMode::Coding,uint32_t frame=60) {
  Palette p(hour);
  c.fillRect(0,0,320,212,p.wall);
  c.fillRect(0,175,320,37,p.floor); c.fillRect(0,172,320,3,p.light);
  for(int y=190;y<212;y+=14) c.fillRect(0,y,320,1,p.seam);
  for(int x=35;x<320;x+=62) c.fillRect(x,177,1,13,p.seam);
  if(p.sunset) {
    c.fillTriangle(23,106,85,106,219,173,p.cream); c.fillTriangle(23,106,219,173,110,173,p.cream);
    c.fillTriangle(110,177,219,177,295,211,rgb(255,205,114));
  }
  rug(c,p);
  window(c,p); clock(c,p,hour,minute); shelf(c,p); lamps(c,p); sofa(c,p);
  c.fillRect(238,123,67,5,p.ink); c.fillRect(240,123,63,2,p.wood);
  c.fillRect(244,128,4,46,p.ink); c.fillRect(294,128,4,46,p.ink);
  desktop(c,p,mode,frame); bed(c,p);
}
template<class C> void awayNote(C& c) {
  c.fillRect(111,92,100,30,rgb(145,183,221));
  c.fillRect(109,90,100,30,Blue); c.fillRect(111,92,96,26,White);
  c.fillRect(151,87,16,7,Gold); text(c,"いってきます",117,97);
}
// Use one uniform pixel transform for the body, accessories and eyes.
template<class C> struct CharacterCanvas {
  C& canvas; int x,y,numerator;
  CharacterCanvas(C& target,int xx,int yy,bool adult):canvas(target),x(xx),y(yy),numerator(adult ? 19 : 20) {}
  int coordinate(int value) const { return value*numerator/20; }
  void fillRect(int xx,int yy,int width,int height,uint16_t color) {
    int left=coordinate(xx),top=coordinate(yy);
    canvas.fillRect(x+left,y+top,coordinate(xx+width)-left,coordinate(yy+height)-top,color);
  }
};
template<class C> void character(C& c,unsigned hour,bool adult=false) {
  Stage stage=adult ? Stage::Adult : Stage::Baby;
  Palette p(hour); const unsigned frame=0;
  if(hour>=23 || hour<7) {
    RoomPose pose=sleepingPose(stage); pose.y-=sleepBreath(frame);
    int extent=50*pose.scale*(adult ? 19 : 20)/20;
    int inset=(50*pose.scale-extent)/2;
    pose.x-=20; pose.y+=adult ? inset : 0;
    CharacterCanvas<C> body(c,pose.x,pose.y,adult);
    gopherArt(body,0,0,pose.scale,stage,Form::Osha,0,frame,true,false,false,true);
    sleepingZs(c,pose.x+extent-17,pose.y-4,frame,p.night);
  } else {
    RoomMotion motion; RoomPose pose=motion.pose(stage,frame);
    int center=pose.x+25*pose.scale,feet=pose.y+50*pose.scale;
    c.fillRoundRect(center-18,feet-2,36,4,2,p.ink);
    int extent=50*pose.scale*(adult ? 19 : 20)/20;
    CharacterCanvas<C> body(c,center-extent/2,feet-extent,adult);
    gopherArt(body,0,0,pose.scale,stage,Form::Osha,0,frame);
  }
}
} }
