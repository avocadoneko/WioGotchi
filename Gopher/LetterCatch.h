#pragma once
#include "Model.h"
#include <math.h>
namespace gopher {
constexpr unsigned CatchDropCount=8;
constexpr int CatchHeadY=143;
constexpr float CatchRadius=32,CatchTop=CatchHeadY-3,CatchBottom=CatchHeadY+25;
static const char CatchWord[]="GOPHER";
inline bool catchContact(float x,float previousY,float nextY,float previousPlayer,float nextPlayer) {
  // Intersect both movements over the same time interval. This also catches
  // a sideways slide after the letter has passed the very top of the head.
  float enter=0,leave=1;
  auto clip=[&](float from,float to,float low,float high) {
    float delta=to-from;
    if(fabsf(delta)<.000001f) return from>=low && from<=high;
    float a=(low-from)/delta,b=(high-from)/delta;
    if(a>b) { float swap=a; a=b; b=swap; }
    enter=fmaxf(enter,a); leave=fminf(leave,b);
    return enter<=leave;
  };
  return clip(x-previousPlayer,x-nextPlayer,-CatchRadius,CatchRadius)
    && clip(previousY,nextY,CatchTop,CatchBottom);
}
inline uint8_t catchLetterBit(char letter) {
  const char* at=strchr(CatchWord,letter);
  return at && letter ? uint8_t(1u<<unsigned(at-CatchWord)) : 0;
}
struct CatchDrop {
  float x=0,y=64;
  char letter='G';
  bool active=false;
};
struct LetterCatch {
  CatchDrop drops[CatchDropCount];
  float seconds=0,player=160,filteredTilt=0,nextDrop=.25f;
  float lastCatch=-10,lastPoint=-10,completedAt=-10;
  uint32_t score=0,randomState=1;
  uint8_t mask=0;
  char caught=0;
  bool failed=false;
  void begin(uint32_t seed) { *this=LetterCatch(); randomState=seed ? seed : 1; }
  uint32_t random() { uint32_t x=randomState; x^=x<<13; x^=x>>17; x^=x<<5; return randomState=x ? x : 1; }
  float speed() const { return 43+seconds*3.3f; }
  float interval() const { return fmaxf(.14f,1.12f-seconds*.023f); }
  void spawn() {
    for(CatchDrop& drop:drops) if(!drop.active) {
      char letter;
      if(random()%4) {
        uint8_t available[6]; unsigned count=0;
        for(unsigned i=0;i<6;++i) if(!(mask&(1u<<i))) available[count++]=uint8_t(i);
        letter=CatchWord[count && random()%10<7 ? available[random()%count] : random()%6];
      } else {
        static const char decoys[]="ABCDFIJKLMNQSTUVWXYZ";
        letter=decoys[random()%(sizeof(decoys)-1)];
      }
      drop.x=32+float(random()%257); drop.y=64; drop.letter=letter; drop.active=true;
      return;
    }
  }
  void collect(char letter) {
    if(failed) return;
    caught=letter; lastCatch=seconds;
    uint8_t flag=catchLetterBit(letter);
    if(!flag) { failed=true; return; }
    if(mask&flag) return;
    mask|=flag; if(score<0xffffffffu) ++score; lastPoint=seconds;
    if(mask==63) { mask=0; completedAt=seconds; }
  }
  void update(float tilt,float dt) {
    if(failed || !isfinite(tilt) || !isfinite(dt)) return;
    dt=fmaxf(0,fminf(.25f,dt)); tilt=fmaxf(-1,fminf(1,tilt));
    float target=fabsf(tilt)<.06f ? 0 : copysignf((fabsf(tilt)-.06f)/.94f,tilt);
    while(dt>0 && !failed) {
      float step=fminf(.02f,dt); dt-=step; seconds+=step;
      float previousPlayer=player;
      filteredTilt+=(target-filteredTilt)*(1-expf(-12*step));
      player=fmaxf(50,fminf(270,player+filteredTilt*260*step));
      if(seconds>=nextDrop) { spawn(); nextDrop=seconds+interval(); }
      for(CatchDrop& drop:drops) if(drop.active) {
        float previous=drop.y; drop.y+=speed()*step;
        if(catchContact(drop.x,previous,drop.y,previousPlayer,player)) {
          drop.active=false; collect(drop.letter);
          if(failed) break;
        } else if(drop.y>218) drop.active=false;
      }
    }
  }
};
}
