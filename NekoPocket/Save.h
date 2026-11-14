#pragma once
#include "Game.h"
#include <stddef.h>
#include <string.h>

namespace neko {
struct Save {
  uint32_t magic = 0x4e454b4f;
  uint32_t version = 1;
  uint32_t sequence = 0;
  Pet pet;
  uint32_t crc = 0;
};
static_assert(sizeof(Pet) == 20, "Save layout must stay stable");
static_assert(sizeof(Save) == 36, "Save layout must stay stable");
inline uint32_t checksum(const Save& save) {
  uint32_t crc = 0xffffffff;
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&save);
  for (size_t i = 0; i < offsetof(Save, crc); ++i) {
    crc ^= p[i];
    for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xedb88320 & (0u - (crc & 1)));
  }
  return ~crc;
}
inline bool valid(const Save& s) {
  return s.magic == 0x4e454b4f && s.version == 1 && s.crc == checksum(s)
    && s.pet.food <= 100 && s.pet.joy <= 100 && s.pet.energy <= 100
    && s.pet.bond <= 100 && s.pet.sleeping <= 1 && s.pet.growth <= 600;
}
inline bool newer(uint32_t a, uint32_t b) { return int32_t(a - b) > 0; }
}
