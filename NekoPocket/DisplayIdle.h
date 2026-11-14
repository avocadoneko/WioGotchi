#pragma once
#include "Game.h"

namespace neko {
struct DisplayIdle {
  uint32_t lastActivity=0;
  bool asleep=false, waitingForRelease=false;
  void begin(uint32_t now) { lastActivity=now; asleep=false; waitingForRelease=false; }
  // Return whether this scan's button actions may run. A wake press, including
  // its hold and release events, is consumed until all buttons are released.
  bool update(uint32_t now,bool anyDown) {
    if(waitingForRelease) {
      lastActivity=now;
      if(!anyDown) waitingForRelease=false;
      return false;
    }
    if(anyDown) {
      lastActivity=now;
      if(asleep) {
        asleep=false; waitingForRelease=true;
        return false;
      }
    }
    if(elapsed(now,lastActivity,60000)) asleep=true;
    return !asleep;
  }
};
}
