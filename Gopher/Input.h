#pragma once
#include <stdint.h>
namespace gopher {
inline bool elapsed(uint32_t now,uint32_t at,uint32_t span) { return uint32_t(now-at)>=span; }
inline int clamp(int value,int low,int high) { return value<low ? low : value>high ? high : value; }
struct Button {
  bool raw=false, stable=false, repeatArmed=false;
  uint32_t changed=0,heldAt=0,repeatedAt=0;
  bool update(bool down,uint32_t now,bool repeat=false) {
    if(!repeat) repeatArmed=false;
    if(down!=raw) { raw=down; changed=now; }
    if(stable!=raw && elapsed(now,changed,30)) {
      stable=raw;
      if(stable) { heldAt=repeatedAt=now; repeatArmed=repeat; return true; }
      repeatArmed=false;
    }
    if(repeatArmed && stable && raw && elapsed(now,heldAt,450) &&
       elapsed(now,repeatedAt,elapsed(now,heldAt,2000) ? 70 : 160)) {
      repeatedAt=now; return true;
    }
    return false;
  }
};
enum class Press : uint8_t { None, Tap, Hold };
struct PressButton {
  Button button;
  bool active=false,held=false;
  Press update(bool down,uint32_t now) {
    bool wasDown=button.stable;
    if(button.update(down,now)) { active=true; held=false; }
    if(active && !held && button.stable && button.raw && elapsed(now,button.heldAt,650)) {
      held=true; return Press::Hold;
    }
    if(wasDown && !button.stable) {
      bool tap=active && !held; active=false;
      return tap ? Press::Tap : Press::None;
    }
    return Press::None;
  }
  void cancel() { active=false; }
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
