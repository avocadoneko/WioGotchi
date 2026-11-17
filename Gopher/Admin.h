#pragma once
#include "Model.h"
namespace gopher {
inline bool adminEnabled(const Model& m) { return strcmp(m.settings.username,"avocadoneko")==0; }
inline bool adminGrantSouvenirs(Model& m) {
  // Explicit one-time owner setup, never a new-game or boot-time reward.
  if(!adminEnabled(m) || m.souvenirs.total()) return false;
  m.souvenirs.counts[0]=m.souvenirs.counts[1]=1;
  m.souvenirs.place(0,0); m.souvenirs.place(1,1); return true;
}
inline bool adminClearMovement(Model& m) {
  if(!adminEnabled(m)) return false;
  for(unsigned i=0;i<4;++i) m.pet.traits.movement[i]=0;
  return true;
}
enum class AdminView : uint8_t { Scores, Records, Forecast };
enum class ForecastAction : uint8_t { Pet, Play, ExcessSnack, Movement, FirstVisit, VisitDay, Rest, HealthyHour };
constexpr unsigned ForecastActions=8,AdminRecordPages=3;
struct AdminState {
  AdminView view=AdminView::Scores;
  unsigned form=0,action=0,recordPage=0;
};
inline const char* forecastName(unsigned action) {
  static const char* labels[]={"なでる (30ぷんごと)","クリア (30ぷんごと)","まんぷくおやつ (30ぷんごと)","うごきを 1ぷん きろく",
    "あたらしい あいてへ おでかけ","べつのひに おでかけ","しずかに 1じかん ねる","げんきに 1じかん すごす"};
  return labels[action%ForecastActions];
}
struct ForecastResult {
  EvolutionScores scores;
  bool possible=true;
};
inline ForecastResult forecast(const Model& model,unsigned action,unsigned count) {
  // A small, isolated snapshot: never copy Model (20 KB) onto the device stack.
  Pet pet=model.pet; unsigned friends=model.friendCount;
  ForecastResult result;
  for(unsigned i=0;i<count;++i) {
    switch(ForecastAction(action%ForecastActions)) {
      case ForecastAction::Pet:
        ++pet.traits.pets; pet.bond=clamp(pet.bond+300,0,10000); break;
      case ForecastAction::Play:
        if(pet.bugs) { result.possible=false; break; }
        ++pet.traits.plays; pet.bond=clamp(pet.bond+250,0,10000); break;
      case ForecastAction::ExcessSnack:
        if(pet.bugs || pet.health<=400) { result.possible=false; break; }
        ++pet.traits.excessSnacks; pet.health-=400; break;
      case ForecastAction::Movement: {
        unsigned day=model.now>=pet.born ? (model.now-pet.born)/Day : 0;
        if(day>3) day=3;
        if(pet.traits.movement[day]<65535) ++pet.traits.movement[day];
        break;
      }
      case ForecastAction::FirstVisit: {
        if(pet.bugs) { result.possible=false; break; }
        unsigned index=0; while(index<friends && pet.visits[index]) ++index;
        if(index>=FriendLimit) { result.possible=false; break; }
        if(index==friends) ++friends;
        pet.visits[index]=1; ++pet.traits.socialDays; ++pet.traits.outings; break;
      }
      case ForecastAction::VisitDay:
        if(pet.bugs) { result.possible=false; break; }
        { unsigned index=0; while(index<friends && !pet.visits[index]) ++index;
          if(index==friends) { if(!friends) friends=1; pet.visits[0]=1; } }
        ++pet.traits.socialDays; ++pet.traits.outings; break;
      case ForecastAction::Rest: pet.traits.rested+=60; break;
      case ForecastAction::HealthyHour: pet.traits.awake+=60; pet.traits.healthy+=60; break;
    }
    if(!result.possible) break;
  }
  result.scores=evolutionScores(pet,friends);
  return result;
}
}
