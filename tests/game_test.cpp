#include "../NekoPocket/Game.h"
#include "../NekoPocket/Save.h"
#include "../NekoPocket/Tilt.h"
#include <cassert>
#include <cstdio>
int main() {
  using namespace neko;
  Pet p;
  assert(p.feed() && p.food==97); assert(!p.feed());
  p.sleep(); assert(!p.feed() && !p.pet() && !p.canPlay());
  p.energy=0;
  for(int i=0;i<250;++i) p.tick();
  assert(p.energy==100); p.sleep(); assert(p.canPlay());
  p.played(10); assert(p.joy<=100 && p.bond<=100);
  for(int i=0;i<20000;++i) p.tick();
  assert(p.food==0 && p.energy==0 && p.joy==0 && p.growth<=600);
  uint32_t stalled=p.growth; p.tick(); assert(p.growth==stalled);
  p=Pet();
  for(int i=0;i<119;++i) p.tick(); assert(p.stage()==0);
  p.tick(); assert(p.stage()==1);
  for(int i=0;i<480;++i) { p.food=75; p.energy=80; p.joy=70; p.tick(); }
  assert(p.stage()==2 && p.growth==600);
  Save good; good.pet=p; good.sequence=42; good.crc=checksum(good); assert(valid(good));
  // Every single bit corruption of a save must be rejected.
  for(size_t i=0;i<sizeof(Save);++i) for(int b=0;b<8;++b) {
    Save damaged=good; reinterpret_cast<uint8_t*>(&damaged)[i]^=1<<b; assert(!valid(damaged));
  }
  Save bad=good; bad.pet.food=200; bad.crc=checksum(bad); assert(!valid(bad));
  assert(newer(0,0xffffffff) && !newer(0xffffffff,0));
  Button button;
  assert(!button.update(true,10)); assert(!button.update(false,20));
  assert(!button.update(true,25)); assert(!button.update(true,54));
  assert(button.update(true,55)); assert(!button.update(true,200));
  assert(!button.update(false,210)); assert(!button.update(false,240));
  assert(!button.stable); assert(elapsed(20,0xfffffff0,36));
  assert(!elapsed(19,0xfffffff0,36));
  // A tap acts only after release; a hold fires once without also acting as a tap.
  HoldButton up;
  assert(up.update(true,10)==Press::None);
  assert(up.update(true,40)==Press::None);
  assert(up.update(false,100)==Press::None);
  assert(up.update(false,130)==Press::Tap);
  assert(up.update(false,200)==Press::None);
  assert(up.update(true,300)==Press::None);
  assert(up.update(true,330)==Press::None);
  assert(up.update(true,1329)==Press::None);
  assert(up.update(true,1330)==Press::Hold);
  assert(up.update(true,4000)==Press::None);
  assert(up.update(false,4010)==Press::None);
  assert(up.update(false,4040)==Press::None);
  // Ignore chatter and preserve hold timing across the millis() wraparound.
  up=HoldButton();
  assert(up.update(true,10)==Press::None);
  assert(up.update(false,20)==Press::None);
  assert(up.update(false,50)==Press::None);
  assert(up.update(true,0xffffff00)==Press::None);
  assert(up.update(true,0xffffff1e)==Press::None);
  assert(up.update(true,0x305)==Press::None);
  assert(up.update(true,0x306)==Press::Hold);
  assert(up.update(false,0x310)==Press::None);
  assert(up.update(false,0x32e)==Press::None);
  // Calibrate on either axis and either mounting direction; tilting right must
  // always choose the right lane, and a neutral/noisy grip must stay centered.
  for(int axis=0;axis<2;++axis) for(int sign=-1;sign<=1;sign+=2) {
    Tilt t;
    for(int i=0;i<15;++i) assert(t.update(0.05f,-0.03f));
    assert(t.phase==1);
    for(int i=0;i<20;++i) assert(t.update(0.06f,-0.02f));
    assert(t.phase==1);
    float dx=axis==0 ? sign*0.4f : 0, dy=axis==1 ? sign*0.4f : 0;
    for(int i=0;i<4;++i) assert(t.update(0.05f+dx,-0.03f+dy));
    assert(t.phase==2);
    for(int i=0;i<10;++i) t.update(0.05f+dx,-0.03f+dy);
    assert(t.lane==2);
    for(int i=0;i<20;++i) t.update(0.05f,-0.03f);
    assert(t.lane==1);
    for(int i=0;i<10;++i) t.update(0.05f-dx,-0.03f-dy);
    assert(t.lane==0);
    assert(!t.update(NAN,0) && !t.update(0,INFINITY) && !t.update(4,0));
    t.reset(); assert(t.phase==0 && t.lane==1);
  }
  puts("PASS: care, sleep, bounds, growth, corrupted saves, wraparound, debounce, tap/hold separation, tilt calibration/direction/noise/invalid samples");
}
