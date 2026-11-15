#pragma once
#include "Model.h"
namespace gopher {
// Requested hardware-review build. Set false to return to the real-day game.
constexpr bool QuickLifecycle=true;
constexpr uint32_t NormalSaveBase=4*1024*1024-8*32768;
constexpr uint32_t ReviewSaveBase=NormalSaveBase-8*32768;
inline const LifeTimings& activeTimings() { return QuickLifecycle ? ReviewTimings : NormalTimings; }
}
