#include "../NekoPocket/DisplayIdle.h"
#include <cassert>
#include <cstdio>

int main() {
  using namespace neko;
  DisplayIdle display;
  display.begin(100);
  assert(display.update(60099,false) && !display.asleep);
  assert(!display.update(60100,false) && display.asleep);
  assert(!display.update(65000,false) && display.asleep);

  // The wake press, long hold, other simultaneous buttons, and final release
  // cannot perform game actions. The next distinct press works normally.
  assert(!display.update(65010,true) && !display.asleep);
  assert(display.waitingForRelease);
  assert(!display.update(67010,true));
  assert(!display.update(68000,true));
  assert(!display.update(68030,false));
  assert(!display.waitingForRelease);
  assert(display.update(68040,true));
  assert(display.update(68070,false));
  assert(display.update(128039,false));
  assert(!display.update(128040,false) && display.asleep);

  // An input at the exact deadline keeps the display on. A held button is
  // still activity, including holds longer than the timeout.
  display.begin(0);
  assert(display.update(60000,true) && !display.asleep);
  assert(display.update(120001,true) && !display.asleep);
  assert(display.update(120031,false));
  assert(display.update(180000,false));
  assert(!display.update(180001,false) && display.asleep);

  // The one-minute deadline also works across millis() rollover.
  display.begin(0xfffffff0);
  assert(display.update(uint32_t(0xfffffff0+59999u),false));
  assert(!display.update(uint32_t(0xfffffff0+60000u),false) && display.asleep);
  assert(!display.update(uint32_t(0xfffffff0+60001u),true) && !display.asleep);
  display.begin(123);
  assert(!display.asleep && !display.waitingForRelease && display.lastActivity==123);
  puts("PASS: one-minute idle timeout, activity reset, wake-only input, held buttons, rollover");
}
