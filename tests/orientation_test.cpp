#include "../Gopher/Orientation.h"
#include "../Gopher/RotationAnimation.h"
#include "../Gopher/Input.h"
#include "../Gopher/Activities.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace gopher;
static void pose(Orientation& orientation,float x,float y,float z,uint32_t start,uint32_t duration=320) {
  for(uint32_t elapsed=0;elapsed<=duration;elapsed+=40) orientation.sample(x,y,z,start+elapsed);
}
int main() {
  Orientation orientation;
  assert(orientation.lcdRotation()==3 && orientation.allowInput(false));
  pose(orientation,0,0,1,0); assert(!orientation.turning && !orientation.inverted);
  pose(orientation,1,0,0,400); assert(!orientation.turning);
  pose(orientation,-1,0,0,800,280); assert(!orientation.turning);
  orientation.sample(-1,0,0,1120);
  assert(orientation.turning && !orientation.inverted && !orientation.allowInput(false));
  assert(!orientation.finish(1719) && orientation.finish(1720));
  assert(orientation.inverted && orientation.lcdRotation()==1);
  for(unsigned i=0;i<4;++i) assert(orientation.direction(i)==(i^1u));
  for(unsigned i=4;i<8;++i) assert(orientation.direction(i)==i);
  assert(orientation.horizontal(0.6f)==-0.6f);
  // A direction held through the animation cannot repeat under its new meaning.
  Button button;
  assert(!button.update(true,1700,true)); assert(button.update(true,1730,true));
  for(uint32_t ms=1740;ms<2300;ms+=10) {
    bool pressed=button.update(true,ms,true);
    assert(!orientation.allowInput(button.raw || button.stable));
    (void)pressed;
  }
  assert(!button.update(false,2300,true));
  assert(!orientation.allowInput(button.raw || button.stable));
  assert(!button.update(false,2330,true));
  assert(!orientation.allowInput(button.raw || button.stable));
  assert(orientation.allowInput(false));
  pose(orientation,0,1,0,2400,800); assert(orientation.inverted && !orientation.turning);
  pose(orientation,0,0,1,3400); assert(orientation.turning); // Flat restores normal, even after inversion.
  assert(orientation.finish(4320) && !orientation.inverted && orientation.lcdRotation()==3);
  for(unsigned i=0;i<4;++i) assert(orientation.direction(i)==i);
  pose(orientation,0,0,-1,4400); assert(!orientation.turning);

  Orientation noisy;
  for(uint32_t ms=0;ms<2000;ms+=40) {
    noisy.sample(ms%80 ? -1 : 1,0,0,ms); assert(!noisy.turning);
  }
  pose(noisy,-0.5f,0,0.86f,2000); assert(!noisy.turning); // Near-horizontal isn't upside down.
  pose(noisy,-1,0,0,2400,240);
  noisy.sample(NAN,0,0,2680); pose(noisy,-1,0,0,2720,280); assert(!noisy.turning);
  noisy.sample(-1,0,0,3040); assert(noisy.turning);
  // A confirmed rotation finishes before considering another pose.
  pose(noisy,0,0,1,3080); assert(noisy.turning && noisy.target);
  assert(noisy.finish(3640));
  pose(noisy,0,0,1,3680); assert(noisy.turning);
  assert(noisy.finish(4000,true) && !noisy.inverted); // No animation while asleep.
  Orientation shaking;
  pose(shaking,-2,0,0,0,1000); pose(shaking,0,0,0,1100,1000); assert(!shaking.turning);
  pose(shaking,-1,0,0,2200,240); shaking.resetCandidate();
  pose(shaking,-1,0,0,2480,280); assert(!shaking.turning);
  Orientation gap;
  pose(gap,-1,0,0,0,240); gap.sample(-1,0,0,800); assert(!gap.turning);
  pose(gap,-1,0,0,840,280); assert(gap.turning);
  Orientation wrap;
  pose(wrap,-1,0,0,0xffffff00u); assert(wrap.turning);
  assert(!wrap.finish(wrap.started+599) && wrap.finish(wrap.started+600));
  for(Round round:{Round::BalanceCountdown,Round::Balance,Round::DebugCountdown,Round::Debug,
      Round::Result,Round::CatchCountdown,Round::Catch,Round::CatchResult}) {
    Activity activity; activity.start(round,0); assert(activity.locksOrientation());
    for(bool inverted:{false,true}) {
      Orientation fixed; fixed.inverted=inverted;
      for(uint32_t ms=0;ms<=3000;ms+=40) {
        fixed.sample(inverted ? 1 : -1,0,0,ms,activity.locksOrientation());
        assert(!fixed.turning && fixed.inverted==inverted && !fixed.finish(ms));
      }
      fixed.sample(inverted ? 1 : -1,0,0,3040);
      assert(!fixed.turning); // leaving a game requires a fresh orientation dwell
      for(uint32_t ms=3080;ms<=3360;ms+=40) fixed.sample(inverted ? 1 : -1,0,0,ms);
      assert(fixed.turning);
      fixed.hold(); assert(!fixed.turning && fixed.inverted==inverted);
    }
  }
  for(Round round:{Round::None,Round::Pet,Round::Feed,Round::Snack,Round::Clean,Round::Refuse,Round::Evolution}) {
    Activity activity; activity.start(round,0); assert(!activity.locksOrientation());
  }

  std::vector<uint8_t> source(320*240),output(320*240,255);
  for(int y=0;y<240;++y) for(int x=0;x<320;++x) source[y*320+x]=uint8_t(1+(x+y*7)%255);
  auto unchanged=source;
  for(bool returning:{false,true}) {
    RotationFrame initial(0,returning),final(1,returning);
    for(int y=0;y<240;++y) {
      initial.row(source.data(),y,output.data()+y*320);
      for(int x=0;x<320;++x) assert(output[y*320+x]==source[y*320+x]);
      final.row(source.data(),y,output.data()+y*320);
      for(int x=0;x<320;++x) assert(output[y*320+x]==source[(239-y)*320+319-x]);
    }
    float previous=-1;
    for(unsigned step=0;step<=60;++step) {
      RotationFrame frame(float(step)/60,returning);
      float angle=atan2f(fabsf(float(frame.sine)),float(frame.cosine));
      assert(angle>=previous-0.0001f); previous=angle;
      for(int y=0;y<240;++y) frame.row(source.data(),y,output.data()+y*320);
      if(step>0 && step<60) assert(output.front()==0 && output.back()==0);
    }
    RotationFrame middle(0.5f,returning);
    middle.row(source.data(),120,output.data());
    assert(output[0]==0 && output[319]==0 && output[160]!=0);
  }
  assert(source==unchanged);
  std::puts("Orientation detection, input safety and rotation rendering passed");
}
