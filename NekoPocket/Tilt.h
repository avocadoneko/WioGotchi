#pragma once
#include <math.h>
#include <stdint.h>

namespace neko {
// Learn the direction from an actual right tilt, independent of sensor mounting.
struct Tilt {
  uint8_t phase=0, samples=0, rightSamples=0;
  float centerX=0, centerY=0, rightX=0, rightY=0, filtered=0;
  int lane=1;
  void reset() { *this=Tilt(); }
  bool update(float x,float y) {
    if(!isfinite(x) || !isfinite(y) || fabsf(x)>2.1f || fabsf(y)>2.1f) return false;
    if(phase==0) {
      centerX+=x; centerY+=y;
      if(++samples==15) { centerX/=15; centerY/=15; phase=1; }
      return true;
    }
    float dx=x-centerX, dy=y-centerY;
    if(phase==1) {
      if(dx*dx+dy*dy<0.05f) { rightSamples=0; rightX=rightY=0; return true; }
      if(rightSamples && dx*rightX+dy*rightY<0) { rightSamples=0; rightX=rightY=0; }
      rightX+=dx; rightY+=dy;
      if(++rightSamples==4) {
        float length=sqrtf(rightX*rightX+rightY*rightY);
        rightX/=length; rightY/=length; phase=2; filtered=0;
      }
      return true;
    }
    filtered+=0.35f*(dx*rightX+dy*rightY-filtered);
    if(filtered>0.18f) lane=2;
    else if(filtered< -0.18f) lane=0;
    else if(fabsf(filtered)<0.10f) lane=1;
    return true;
  }
};
}
