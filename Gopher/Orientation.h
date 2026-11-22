#pragma once
#include <stdint.h>
#include <math.h>
namespace gopher {
// X follows the screen's vertical axis; positive X is the normal upright pose.
// Sideways/uncertain poses retain the current orientation. Flat always means normal.
struct Orientation {
  static constexpr uint32_t DwellMillis=320, AnimationMillis=600, SampleGapMillis=160;
  bool inverted=false, target=false, turning=false;
  bool candidate=false, tracking=false, waitingForRelease=false;
  uint32_t candidateAt=0, sampledAt=0, started=0;

  void resetCandidate() { tracking=false; }
  void hold() { resetCandidate(); turning=false; target=inverted; }
  void sample(float x,float y,float z,uint32_t now,bool locked=false) {
    if(locked) { hold(); return; }
    if(turning) { resetCandidate(); return; }
    float magnitude=x*x+y*y+z*z;
    if(!isfinite(magnitude) || magnitude<0.64f || magnitude>1.44f) { resetCandidate(); return; }
    bool next=inverted;
    if(fabsf(z)>0.85f && fabsf(x)<0.30f && fabsf(y)<0.30f) next=false;
    else if(fabsf(x)>0.55f && fabsf(x)>fabsf(y)*1.25f && fabsf(z)<0.75f) next=x<0;
    else { resetCandidate(); return; }
    if(next==inverted) { resetCandidate(); return; }
    if(!tracking || next!=candidate || uint32_t(now-sampledAt)>SampleGapMillis) {
      tracking=true; candidate=next; candidateAt=now;
    }
    sampledAt=now;
    if(uint32_t(now-candidateAt)>=DwellMillis) {
      target=next; turning=true; started=now; waitingForRelease=true; resetCandidate();
    }
  }
  float progress(uint32_t now) const {
    return fminf(1,float(uint32_t(now-started))/AnimationMillis);
  }
  // Sleeping displays can adopt the pose without spending time drawing an animation.
  bool finish(uint32_t now,bool asleep=false) {
    if(!turning || (!asleep && uint32_t(now-started)<AnimationMillis)) return false;
    inverted=target; turning=false; return true;
  }
  unsigned direction(unsigned physical) const { return inverted && physical<4 ? physical^1u : physical; }
  float horizontal(float value) const { return inverted ? -value : value; }
  unsigned lcdRotation() const { return inverted ? 1 : 3; }
  bool allowInput(bool down) {
    if(turning) return false;
    if(waitingForRelease) { if(!down) waitingForRelease=false; return false; }
    return true;
  }
};
}
