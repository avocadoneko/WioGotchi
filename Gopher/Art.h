#pragma once
#include "Model.h"
#include "GopherSprites.generated.h"
#include "RaisedHands.h"
#include <math.h>
namespace gopher {
constexpr uint16_t rgb(int r,int g,int b) { return ((r>>3)<<11)|((g>>2)<<5)|(b>>3); }
// Keep the light-blue surfaces distinct after the display's RGB332 conversion.
constexpr uint16_t Ink=rgb(39,66,84), Paper=rgb(216,240,255), Pink=rgb(241,151,164), Blue=rgb(94,169,207), Gold=rgb(250,201,103);
constexpr uint16_t Panel=rgb(184,216,255), Selected=rgb(144,184,240), White=rgb(255,255,255);
// Sprite cells share a foot baseline. Eyes are a separate code-drawn layer so
// every pose keeps the original reference's low, parallel gaze.
inline unsigned gopherPose(unsigned row,uint32_t frame,bool sleeping,bool pleased,bool weak) {
  if(sleeping) return 3;
  if(pleased) return 2;
  if(weak) return 0;
  static const unsigned periods[]={56,72,48,36,80,90,64,84,40};
  unsigned phase=frame%periods[row%9];
  return phase>=periods[row%9]*3/4 ? 1 : 0;
}
inline unsigned gopherRow(Stage stage,Form form) { return stage==Stage::Angel ? 9 : stage==Stage::Baby ? 0 : 1+unsigned(form)%8; }
inline unsigned sickSpritePose(unsigned row) { return row==2 || row==5 || row==6 ? 3 : 0; }
template<class C> void gopherArt(C& canvas,int x,int y,int scale,Stage stage,Form form,unsigned color,uint32_t frame,bool sleeping=false,bool happy=false,bool weak=false,bool lying=false,int poseOverride=-1,bool mirrored=false,bool sick=false,bool handsUp=false) {
  static const uint16_t bodies[]={rgb(100,180,211),rgb(251,214,108),rgb(239,157,183),rgb(238,165,108),rgb(152,194,146),rgb(185,165,213)};
  uint16_t body=bodies[color%6];
  auto shade=[](uint16_t value,int percent) {
    return rgb(int((value>>11)&31)*255/31*percent/100,int((value>>5)&63)*255/63*percent/100,int(value&31)*255/31*percent/100);
  };
  auto lighten=[](uint16_t value) {
    return rgb((int((value>>11)&31)*255/31+255)/2,(int((value>>5)&63)*255/63+255)/2,(int(value&31)*255/31+255)/2);
  };
  if(weak) body=shade(body,80);
  if(sick) body=rgb((int((body>>11)&31)*255/31*2+154)/3,(int((body>>5)&63)*255/63*2+170)/3,(int(body&31)*255/31*2+186)/3);
  // RGB332 needs blue >= 64 to retain a blue channel; a darker navy becomes
  // green on the memory-saving 8-bit framebuffer.
  uint16_t palette[]={0,rgb(8,37,85),body,lighten(body),shade(body,76),White,
    rgb(224,205,190),rgb(155,169,176),rgb(241,127,159),rgb(244,216,99),rgb(244,67,66),
    rgb(242,157,57),rgb(157,111,57),rgb(81,60,44),rgb(23,62,101),rgb(222,235,240),White};
  unsigned row=gopherRow(stage,form);
  if(sick) { palette[5]=rgb(235,240,248); palette[8]=rgb(193,171,178); }
  if(row==9) { palette[2]=rgb(220,236,248); palette[3]=rgb(242,248,255); palette[4]=rgb(188,211,233); }
  unsigned pose=handsUp ? 0 : sick ? sickSpritePose(row) : poseOverride>=0 ? unsigned(poseOverride)%4 : row==9 ? (frame/14)%4 : gopherPose(row,frame,sleeping,happy,weak);
  const GopherSprite& sprite=gopherSprites[row*4+pose];
  auto pixel=[&](int xx,int yy,uint16_t ink) {
    if(sick && yy>=44) yy-=3; // Bend the feet forward, preserving the head and round eyes.
    if(lying) canvas.fillRect(x+yy*scale,y+(49-xx)*scale,scale,scale,ink);
    else canvas.fillRect(x+(mirrored ? 49-xx : xx)*scale,y+yy*scale,scale,scale,ink);
  };
  for(unsigned i=0;i<sprite.count;++i) {
    int at=sprite.runs[i*2],xx=at%50,yy=at/50;
    unsigned packed=sprite.runs[i*2+1],length=packed>>5;
    uint16_t ink=palette[packed&31];
    if(handsUp) {
      for(unsigned step=0;step<length;++step) {
        uint8_t value=raisedHandsPixel(row,xx+int(step),yy,packed&31);
        if(value) pixel(xx+int(step),yy,palette[value]);
      }
    } else if(sick) {
      for(unsigned step=0;step<length;++step) {
        uint16_t shaded=ink;
        for(const SpriteEye& eye:sprite.eyes) if(eye.w && xx+int(step)>=eye.x && xx+int(step)<eye.x+eye.w && yy>=eye.y && yy<eye.y+eye.h*3/5 && (packed&31)==5) shaded=palette[3];
        pixel(xx+int(step),yy,shaded);
      }
    } else if(lying) canvas.fillRect(x+yy*scale,y+(50-xx-int(length))*scale,scale,int(length)*scale,ink);
    else canvas.fillRect(x+(mirrored ? 50-xx-int(length) : xx)*scale,y+yy*scale,int(length)*scale,scale,ink);
  }
  for(unsigned i=0;i<2;++i) {
    const SpriteEye& eye=sprite.eyes[i];
    if(!eye.w) continue;
    int cx=eye.x+eye.w/2,cy=eye.y+eye.h*(sick ? 8 : 7)/10;
    if((pose==2 || handsUp) && row!=3) {
      // Short curved arches, with the outer corner slightly raised.
      int sign=i==0 ? 1 : -1;
      pixel(cx-2*sign,cy,palette[1]); pixel(cx-sign,cy-1,palette[1]);
      pixel(cx,cy-1,palette[1]); pixel(cx+sign,cy,palette[1]);
      pixel(cx+sign,cy+1,palette[1]);
    } else {
      // Each pupil stays centered in its own white, with a small outward bias.
      int diameter=eye.w>=13 && !sick ? 4 : 3;
      int left=cx-diameter/2+(i==0 ? 0 : 1);
      for(int yy=0;yy<diameter;++yy) for(int xx=0;xx<diameter;++xx) {
        int dx=xx*2-diameter+1,dy=yy*2-diameter+1;
        if(dx*dx+dy*dy<=diameter*diameter) pixel(left+xx,cy-1+yy,palette[14]);
      }
    }
  }
  if(handsUp) raisedPalms(row,[&](int xx,int yy,unsigned value) { pixel(xx,yy,palette[value]); });
}
template<class C> void bedArt(C& c,int x,int y,bool night,int width=106,int height=52) {
  int extra=width-106;
  const uint16_t wood=night ? rgb(112,126,148) : rgb(192,151,119);
  const uint16_t quilt=night ? rgb(99,151,181) : rgb(153,213,240);
  auto rect=[&](int xx,int yy,int w,int h,uint16_t color) { c.fillRect(x+xx,y+yy*height/52,w,(yy+h)*height/52-yy*height/52,color); };
  rect(0,0,8,46,Ink); rect(2,3,4,38,wood);
  rect(8,14,96+extra,25,Ink); rect(10,16,90+extra,19,Paper);
  rect(14,18,26,13,Ink); rect(16,19,22,10,White);
  rect(47,17,53+extra,19,quilt); rect(47,17,4,19,White);
  for(int px=59;px<96+extra;px+=15) rect(px,22,3,3,Panel);
  rect(7,36,99+extra,8,Ink); rect(9,38,95+extra,3,wood);
  rect(99+extra,9,7,37,Ink); rect(101+extra,12,3,28,wood);
  rect(13,44,6,8,Ink); rect(91+extra,44,6,8,Ink);
}
template<class C> void sleepingZs(C& c,int x,int y,uint32_t frame,bool night) {
  for(unsigned i=0;i<3;++i) {
    unsigned age=(frame%60+60-i*20)%60;
    if(age>=50) continue;
    int scale=age<20 ? 1 : 2,xx=x+int(age)*2/5,yy=y-int(age)*3/5;
    uint16_t color=age<20 ? (night ? White : Ink) : age<36 ? (night ? Paper : Blue) :
      night ? rgb(145,183,221) : rgb(133,175,205);
    c.fillRect(xx,yy,5*scale,scale,color);
    for(int row=1;row<4;++row) c.fillRect(xx+(4-row)*scale,yy+row*scale,scale,scale,color);
    c.fillRect(xx,yy+4*scale,5*scale,scale,color);
  }
}
template<class C> void sicknessEffects(C& c,int center,int top,int scale,uint32_t frame) {
  const uint16_t faint=rgb(145,171,206),drop=rgb(100,162,216);
  for(int i=0;i<3;++i) {
    int y=top-16+int((frame+unsigned(i)*7)%36)/6;
    c.fillRect(center-9+i*7,y,2,7,faint);
  }
  int x=center+17*scale,y=top+10+int(frame%32)/5;
  c.fillRect(x+2,y,2,3,drop); c.fillRect(x,y+3,6,5,drop); c.fillRect(x+1,y+8,4,1,drop);
  c.fillRect(x+1,y+4,1,3,White);
}
template<class C> void heart(C& c,int x,int y,uint16_t color,int scale=1) {
  c.fillRect(x+scale,y,3*scale,scale,color); c.fillRect(x+5*scale,y,3*scale,scale,color);
  c.fillRect(x,y+scale,9*scale,2*scale,color); c.fillRect(x+scale,y+3*scale,7*scale,scale,color);
  c.fillRect(x+2*scale,y+4*scale,5*scale,scale,color); c.fillRect(x+3*scale,y+5*scale,3*scale,scale,color); c.fillRect(x+4*scale,y+6*scale,scale,scale,color);
}
template<class C> void bug(C& c,int x,int y,int scale=1,uint32_t frame=0) {
  auto rect=[&](int xx,int yy,int w,int h,uint16_t color) { c.fillRect(x+xx*scale,y+yy*scale,w*scale,h*scale,color); };
  const uint16_t wing=rgb(153,204,238),body=rgb(91,109,133),eyes=rgb(241,127,159);
  int flap=(frame/3)%2 ? 3 : 0;
  rect(2,8,4,1,Ink); rect(10,8,4,1,Ink);
  rect(1,11,5,1,Ink); rect(10,11,5,1,Ink);
  rect(3,14,3,1,Ink); rect(10,14,3,1,Ink);
  rect(2,1+flap,4,1,wing); rect(1,2+flap,6,3,wing); rect(2,5+flap,5,2,wing);
  rect(10,1+flap,4,1,wing); rect(9,2+flap,6,3,wing); rect(9,5+flap,5,2,wing);
  rect(2,2+flap,3,2,White); rect(10,2+flap,3,2,White);
  rect(6,6,4,8,Ink); rect(7,8,2,5,body);
  rect(6,9,4,1,body); rect(6,12,4,1,body);
  rect(5,4,6,5,Ink); rect(5,5,2,3,eyes); rect(9,5,2,3,eyes);
  rect(5,5,1,1,White); rect(9,5,1,1,White);
  rect(6,2,1,2,Ink); rect(9,2,1,2,Ink);
}
template<class C> void poopArt(C& c,int x,int bottom) {
  const uint16_t edge=rgb(118,61,26), body=rgb(188,118,70), shadow=rgb(148,83,42), light=rgb(231,165,92);
  c.fillRect(x+7,bottom-14,3,2,edge); c.fillRect(x+5,bottom-12,7,2,edge);
  c.fillRect(x+3,bottom-10,11,3,edge); c.fillRect(x+1,bottom-7,15,2,edge);
  c.fillRect(x,bottom-5,18,4,edge); c.fillRect(x+2,bottom-1,14,1,edge);
  c.fillRect(x+7,bottom-13,2,1,light); c.fillRect(x+6,bottom-11,5,1,body);
  c.fillRect(x+4,bottom-9,9,2,body); c.fillRect(x+2,bottom-6,13,1,body);
  c.fillRect(x+1,bottom-4,16,2,body); c.fillRect(x+3,bottom-2,12,1,shadow);
  c.fillRect(x+5,bottom-9,5,1,light); c.fillRect(x+2,bottom-4,3,1,light);
}
template<class C> void mopArt(C& c,int x,int y,int size=32,bool filled=true) {
  const uint16_t edge=filled ? Ink : rgb(157,179,194);
  auto rect=[&](int xx,int yy,int w,int h,uint16_t color) {
    c.fillRect(x+xx*size/32,y+yy*size/32,(xx+w)*size/32-xx*size/32,(yy+h)*size/32-yy*size/32,color);
  };
  rect(21,2,5,4,edge); rect(19,6,5,4,edge); rect(17,10,5,4,edge);
  rect(15,14,5,4,edge); rect(13,18,5,6,edge);
  uint16_t handle=filled ? Blue : rgb(194,215,225);
  rect(22,3,2,3,handle); rect(20,7,2,3,handle); rect(18,11,2,3,handle);
  rect(16,15,2,3,handle); rect(14,19,2,5,handle);
  rect(5,23,22,4,edge); rect(7,24,18,2,handle);
  rect(4,27,24,3,edge); rect(6,30,20,2,edge);
  rect(5,27,22,2,filled ? White : Paper); rect(7,29,18,2,filled ? White : Paper);
  for(int strand=8;strand<26;strand+=4) rect(strand,27,1,4,filled ? rgb(153,213,240) : rgb(194,215,225));
}
template<class C> void flySwatter(C& c,int x,int y,int size=32,bool filled=true) {
  const uint16_t edge=filled ? Ink : rgb(205,202,187), mesh=filled ? Blue : rgb(205,202,187);
  auto rect=[&](int xx,int yy,int w,int h,uint16_t color) {
    c.fillRect(x+xx*size/32,y+yy*size/32,(xx+w)*size/32-xx*size/32,(yy+h)*size/32-yy*size/32,color);
  };
  rect(6,1,23,18,edge); rect(8,3,19,14,filled ? White : Paper);
  for(int xx=11;xx<27;xx+=5) rect(xx,3,1,14,mesh);
  for(int yy=6;yy<17;yy+=5) rect(8,yy,19,1,mesh);
  rect(15,19,5,3,edge); rect(14,22,7,10,edge);
  rect(16,23,3,6,filled ? Pink : Paper); rect(17,30,1,1,filled ? White : Paper);
}
template<class C> void desktopPc(C& c,int x,int y,int size=32,bool filled=true) {
  auto rect=[&](int xx,int yy,int w,int h,uint16_t color) {
    c.fillRect(x+xx*size/32,y+yy*size/32,(xx+w)*size/32-xx*size/32,(yy+h)*size/32-yy*size/32,filled ? color : rgb(157,179,194));
  };
  const uint16_t shell=rgb(255,221,120),shadow=rgb(215,172,77);
  rect(4,5,26,18,Ink); rect(3,3,26,19,Ink); rect(4,4,24,17,shell);
  rect(4,4,24,1,White); rect(28,5,1,16,shadow);
  rect(5,5,22,13,Ink); rect(6,6,20,11,rgb(24,58,91));
  const uint16_t code=rgb(153,218,187);
  rect(8,8,7,1,code); rect(9,10,11,1,Paper); rect(10,12,6,1,code);
  rect(8,14,5,1,Gold); rect(15,14,1,1,White);
  rect(23,19,3,1,Ink); rect(25,19,1,1,code);
  rect(14,22,4,4,Ink); rect(15,22,2,4,shadow);
  rect(10,26,12,2,Ink); rect(11,26,10,1,shell);
}
template<class C> void copyrightIcon(C& c,int x,int y,int size=32,bool filled=true) {
  uint16_t ink=filled ? Ink : rgb(205,202,187);
  c.fillCircle(x+size/2,y+size/2,13*size/32,ink);
  c.fillCircle(x+size/2,y+size/2,10*size/32,filled ? White : Paper);
  c.fillRect(x+11*size/32,y+10*size/32,9*size/32,3*size/32,ink);
  c.fillRect(x+9*size/32,y+12*size/32,3*size/32,8*size/32,ink);
  c.fillRect(x+11*size/32,y+20*size/32,9*size/32,3*size/32,ink);
}
}
