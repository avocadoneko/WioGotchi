#pragma once
#include <stdint.h>
#include <math.h>
namespace gopher {
constexpr unsigned MovingSamplesPerMinute=25;
constexpr float MotionThreshold=0.10f;
constexpr uint32_t ActivityMinuteMillis=60000,MotionGapMillis=1500;
struct Motion {
  float x=0,y=0,z=0,delta=0;
  bool initialized=false,lastMinuteMoving=false;
  uint16_t movingSamples=0,lastMinuteSamples=0;
  uint32_t activitySince=0,lastShake=0,activityMillis=0,creditedMinutes=0;
  uint16_t pendingMinutes=0;
  bool trackingActivity=false;
  void resetActivity() { trackingActivity=false; activityMillis=creditedMinutes=0; }
  unsigned takeActivityMinutes() { unsigned minutes=pendingMinutes; pendingMinutes=0; return minutes; }
  void sample(float a,float b,float c,bool eligible=true,uint32_t now=0,bool activityEligible=true) {
    if(!isfinite(a)||!isfinite(b)||!isfinite(c)) return;
    delta=initialized ? fabsf(a-x)+fabsf(b-y)+fabsf(c-z) : 0;
    if(eligible && delta>MotionThreshold && movingSamples<65535) ++movingSamples;
    if(!eligible || !activityEligible || (trackingActivity && uint32_t(now-lastShake)>MotionGapMillis)) resetActivity();
    if(eligible && activityEligible && delta>MotionThreshold) {
      if(!trackingActivity) { trackingActivity=true; activitySince=now; }
      lastShake=now;
    }
    if(trackingActivity) {
      activityMillis=uint32_t(now-activitySince);
      uint32_t minutes=activityMillis/ActivityMinuteMillis;
      uint32_t pending=uint32_t(pendingMinutes)+minutes-creditedMinutes;
      pendingMinutes=uint16_t(pending>65535 ? 65535 : pending); creditedMinutes=minutes;
    }
    // Keep tracking the baseline during games, without counting their motion.
    x=a; y=b; z=c; initialized=true;
  }
  bool minute() {
    lastMinuteSamples=movingSamples; movingSamples=0;
    return lastMinuteMoving=lastMinuteSamples>=MovingSamplesPerMinute;
  }
};
struct Sensors {
  Motion motion;
  uint16_t lightRaw=0,soundRaw=0;
  float motionLevel=0,lightLevel=0,soundLevel=0;
  bool ambientReady=false;
  static unsigned percent(float value) { return unsigned(fmaxf(0,fminf(100,value))); }
  void sampleMotion(float x,float y,float z,bool eligible=true,uint32_t now=0,bool activityEligible=true) {
    if(!isfinite(x)||!isfinite(y)||!isfinite(z)) return;
    motion.sample(x,y,z,eligible,now,activityEligible);
    float signal=motion.delta>MotionThreshold ? fminf(100,motion.delta*200) : 0;
    motionLevel=fmaxf(signal,motionLevel*0.84f);
    if(motionLevel<1) motionLevel=0;
  }
  void sampleAmbient(unsigned light,unsigned sound) {
    lightRaw=uint16_t(light>4095 ? 4095 : light);
    soundRaw=uint16_t(sound>4095 ? 4095 : sound);
    float nextLight=float(lightRaw)*100/4095;
    lightLevel=ambientReady ? lightLevel+(nextLight-lightLevel)*0.25f : nextLight;
    soundLevel=fmaxf(fminf(100,float(soundRaw)*100/1024),soundLevel*0.70f);
    ambientReady=true;
  }
};
}
