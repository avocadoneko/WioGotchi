#pragma once
#include "Model.h"
namespace gopher {
// Real-day game by default. Enable only for one-minute hardware reviews.
constexpr bool QuickLifecycle=false;
constexpr uint32_t NormalSaveBase=4*1024*1024-8*32768;
constexpr uint32_t ReviewSaveBase=NormalSaveBase-8*32768;
inline const LifeTimings& activeTimings() { return QuickLifecycle ? ReviewTimings : NormalTimings; }
// Start a full interval when entering review mode or copying its save back.
inline void restartLifeStage(Model& model,uint32_t now,const LifeTimings& timing) {
  model.now=now; model.lastMinute=now/60;
  if(model.pet.stage==Stage::Egg || model.pet.stage==Stage::Waiting) model.pet.since=now;
  if(model.pet.stage==Stage::Baby) model.pet.born=now;
  if(model.pet.stage==Stage::Adult) model.pet.born=now-timing.baby;
}
}
