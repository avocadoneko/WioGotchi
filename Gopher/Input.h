#pragma once
#include <stdint.h>
namespace gopher {
inline bool elapsed(uint32_t now,uint32_t at,uint32_t span) { return uint32_t(now-at)>=span; }
inline int clamp(int value,int low,int high) { return value<low ? low : value>high ? high : value; }
struct Button {
  bool raw=false, stable=false;
  uint32_t changed=0;
  bool update(bool down,uint32_t now) {
    if(down!=raw) { raw=down; changed=now; }
    if(stable!=raw && elapsed(now,changed,30)) { stable=raw; return stable; }
    return false;
  }
};
struct DisplayIdle {
  uint32_t lastActivity=0;
  bool asleep=false, waitingForRelease=false;
  void begin(uint32_t now) { lastActivity=now; asleep=false; waitingForRelease=false; }
  void notify(uint32_t now) { lastActivity=now; asleep=false; }
  bool update(uint32_t now,bool down,bool enabled=true) {
    if(!enabled) asleep=false;
    if(waitingForRelease) { lastActivity=now; if(!down) waitingForRelease=false; return false; }
    if(down) {
      lastActivity=now;
      if(asleep) { asleep=false; waitingForRelease=true; return false; }
    }
    if(enabled && elapsed(now,lastActivity,60000)) asleep=true;
    return !asleep;
  }
};
}
