#include "../NekoPocket/Game.h"
#include "../NekoPocket/Save.h"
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
  puts("PASS: care, sleep, bounds, growth, corrupted saves, wraparound, debounce");
}
