#pragma once
#include <stdint.h>
#include <math.h>
namespace gopher {
struct FlyPoint { float x,y; };
inline uint32_t flyHash(uint32_t value) {
  value^=value>>16; value*=0x7feb352du;
  value^=value>>15; value*=0x846ca68bu;
  return value^(value>>16);
}
struct FlySwarm {
  uint32_t seed=1,started=0;
  void begin(uint32_t now) { started=now; seed=flyHash(now^0x5be831cdu); }
  FlyPoint waypoint(unsigned fly,uint32_t node) const {
    uint32_t hash=flyHash(seed^(fly+1)*0x9e3779b9u^node*0x85ebca6bu);
    // Each fly offers a timing window, with independent routes and phases.
    if((node+fly)%3==1) return {142+float(hash%37),84+float((hash>>8)%33)};
    float x=40+float(hash%241),y=58+float((hash>>8)%99);
    if((x-160)*(x-160)+(y-100)*(y-100)<72*72)
      x=(hash&1 ? 40 : 240)+float((hash>>24)%40);
    return {x,y};
  }
  FlyPoint position(unsigned fly,uint32_t now) const {
    uint32_t hash=flyHash(seed^(fly+1)*0xc2b2ae35u);
    uint32_t tempo=1000+hash%701;
    uint32_t passed=uint32_t(now-started)+(hash>>12)%tempo,node=passed/tempo;
    float t=float(passed%tempo)/tempo,u=t*t*(3-2*t),bend=16*t*t*(1-t)*(1-t);
    FlyPoint a=waypoint(fly,node),b=waypoint(fly,node+1);
    uint32_t curve=flyHash(hash^node*0x27d4eb2du);
    float x=a.x+(b.x-a.x)*u+bend*(int(curve%41)-20);
    float y=a.y+(b.y-a.y)*u+bend*(int((curve>>8)%29)-14);
    return {fmaxf(28,fminf(292,x)),fmaxf(58,fminf(160,y))};
  }
  static float accuracyAt(FlyPoint point) {
    float dx=point.x-160,dy=point.y-100;
    return fmaxf(0,1-sqrtf(dx*dx+dy*dy)/64);
  }
  float accuracy(unsigned count,uint32_t now) const {
    float best=0;
    for(unsigned fly=0;fly<count && fly<3;++fly) best=fmaxf(best,accuracyAt(position(fly,now)));
    return best;
  }
};
}
