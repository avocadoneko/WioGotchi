#pragma once
#include <stdint.h>
#include <math.h>
namespace gopher {
constexpr unsigned MovingSamplesPerMinute=25;
constexpr float MotionThreshold=0.10f;
struct Motion {
  float x=0,y=0,z=0,delta=0;
  bool initialized=false,lastMinuteMoving=false;
  uint16_t movingSamples=0,lastMinuteSamples=0;
  void sample(float a,float b,float c,bool eligible=true) {
    if(!isfinite(a)||!isfinite(b)||!isfinite(c)) return;
    delta=initialized ? fabsf(a-x)+fabsf(b-y)+fabsf(c-z) : 0;
    if(eligible && delta>MotionThreshold && movingSamples<65535) ++movingSamples;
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
  void sampleMotion(float x,float y,float z,bool eligible=true) {
    if(!isfinite(x)||!isfinite(y)||!isfinite(z)) return;
    motion.sample(x,y,z,eligible);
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
