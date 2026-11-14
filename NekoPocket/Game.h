#pragma once
#include <stdint.h>

namespace neko {
inline uint8_t clamp(int n) { return n < 0 ? 0 : n > 100 ? 100 : n; }
struct Pet {
  uint32_t seconds = 0;
  uint32_t growth = 0;
  uint32_t care = 0;
  uint8_t food = 75, joy = 70, energy = 80, bond = 0;
  uint8_t sleeping = 0;
  uint8_t reserved[3] = {};
  uint8_t stage() const { return growth >= 600 ? 2 : growth >= 120 ? 1 : 0; }
  void tick() {
    ++seconds;
    if (food > 20 && joy > 20 && energy > 10 && growth < 600) ++growth;
    if (seconds % 20 == 0) food = clamp(food - 1);
    if (seconds % 30 == 0 && !sleeping) joy = clamp(joy - 1);
    if (sleeping && seconds % 2 == 0) energy = clamp(energy + 1);
    if (!sleeping && seconds % 15 == 0) energy = clamp(energy - 1);
  }
  bool feed() {
    if (sleeping || food > 90) return false;
    food = clamp(food + 22); bond = clamp(bond + 2); ++care; return true;
  }
  bool pet() {
    if (sleeping) return false;
    joy = clamp(joy + 4); bond = clamp(bond + 1); ++care; return true;
  }
  bool canPlay() const { return !sleeping && energy >= 12; }
  void played(uint8_t score) {
    energy = clamp(energy - 10); food = clamp(food - 5);
    joy = clamp(joy + 6 + score * 2); bond = clamp(bond + 2 + score); ++care;
  }
  void sleep() { sleeping = !sleeping; ++care; }
};
// Unsigned subtraction stays correct across the millis() wraparound.
inline bool elapsed(uint32_t now, uint32_t start, uint32_t duration) {
  return uint32_t(now - start) >= duration;
}
struct Button {
  bool raw = false, stable = false;
  uint32_t changed = 0;
  bool update(bool down, uint32_t now) {
    if (down != raw) { raw = down; changed = now; }
    if (stable != raw && elapsed(now, changed, 30)) {
      stable = raw; return stable;
    }
    return false;
  }
};
enum class Press { None, Tap, Hold };
struct HoldButton {
  Button button;
  uint32_t pressedAt=0;
  bool held=false;
  Press update(bool down,uint32_t now) {
    bool wasDown=button.stable;
    button.update(down,now);
    if(!wasDown && button.stable) { pressedAt=now; held=false; }
    if(wasDown && !button.stable && !held)
      return elapsed(now,pressedAt,1000) ? Press::Hold : Press::Tap;
    if(button.stable && !held && elapsed(now,pressedAt,1000)) {
      held=true; return Press::Hold;
    }
    return Press::None;
  }
};
}
