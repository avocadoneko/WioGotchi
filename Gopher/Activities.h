#pragma once
#include "Model.h"
#include <math.h>
namespace gopher {
struct Motion {
  float x=0,y=0,z=0;
  bool initialized=false;
  uint16_t movingSamples=0;
  void sample(float a,float b,float c) {
    if(!isfinite(a)||!isfinite(b)||!isfinite(c)) return;
    if(initialized && fabsf(a-x)+fabsf(b-y)+fabsf(c-z)>0.10f && movingSamples<65535) ++movingSamples;
    x=a; y=b; z=c; initialized=true;
  }
  bool minute() { bool value=movingSamples>=25; movingSamples=0; return value; }
};
struct Balance {
  float angle=0.03f, velocity=0, seconds=0;
  bool fallen=false;
  void update(float tilt,float dt) {
    if(fallen || seconds>=20) return;
    dt=fminf(fmaxf(dt,0),0.05f);
    seconds=fminf(20,seconds+dt);
    float wind=(sinf(seconds*2.0f)+0.6f*sinf(seconds*4.7f))*(0.18f+seconds*0.025f);
    velocity+=(angle*1.8f+wind+fmaxf(-1,fminf(1,tilt))*3.4f)*dt;
    velocity*=powf(0.85f,dt);
    angle+=velocity*dt;
    fallen=fabsf(angle)>0.68f;
  }
  bool done() const { return fallen || seconds>=20; }
};
// A sustained envelope above the countdown's ambient floor is needed; a
// single sharp spike is not a blow. Real microphone tuning is still required.
struct Breath {
  float ambient=12;
  uint32_t loudSince=0;
  bool loud=false;
  void calibrate(float peakToPeak) { ambient+=0.06f*(peakToPeak-ambient); }
  bool sample(float peakToPeak,uint32_t now) {
    float threshold=fmaxf(100,ambient*3.0f);
    if(peakToPeak<threshold) { loud=false; return false; }
    if(!loud) { loud=true; loudSince=now; }
    return elapsed(now,loudSince,120);
  }
};
inline float debugAccuracy(float seconds) {
  float phase=fmodf(seconds,2.0f);
  return fmaxf(0,1.0f-fabsf(phase-1.0f)*1.4f);
}
enum class Round : uint8_t { None, BalanceCountdown, Balance, DebugCountdown, Debug, Result, Pet, Feed, Snack, Clean, Refuse, Evolution };
struct Activity {
  Round round=Round::None;
  uint32_t started=0, updated=0;
  Balance balance;
  Breath breath;
  float center=0;
  uint16_t samples=0;
  unsigned result=0;
  bool balanceResult=false;
  void start(Round kind,uint32_t now) { *this=Activity(); round=kind; started=updated=now; }
  bool game() const { return round==Round::Balance || round==Round::BalanceCountdown; }
  bool debugging() const { return round==Round::Debug || round==Round::DebugCountdown; }
  bool counting() const { return round==Round::BalanceCountdown || round==Round::DebugCountdown; }
};
}
