#pragma once
#include "Model.h"
#include "Sensors.h"
#include "FlyMotion.h"
#include "LetterCatch.h"
#include <math.h>
namespace gopher {
// Wio Terminal held with its screen up: lowering the right edge makes Y negative.
inline float balanceTilt(const Motion& acceleration) { return -acceleration.y; }
struct Balance {
  float angle=0, velocity=0, seconds=0, filteredTilt=0;
  bool fallen=false;
  void update(float tilt,float dt) {
    if(fallen || seconds>=BalanceGoalSeconds) return;
    dt=fminf(fmaxf(dt,0),0.25f);
    tilt=fmaxf(-1,fminf(1,tilt));
    float target=fabsf(tilt)<=0.06f ? 0 : copysignf((fabsf(tilt)-0.06f)/0.94f,tilt);
    while(dt>0 && !done()) {
      float step=fminf(fminf(dt,0.02f),BalanceGoalSeconds-seconds);
      seconds+=step; dt-=step;
      filteredTilt+=(target-filteredTilt)*(1-expf(-6*step));
      float progress=seconds/BalanceGoalSeconds;
      float phase=seconds*0.9f+seconds*seconds*0.01f;
      float wind=(sinf(phase)+0.55f*sinf(phase*2))*(0.09f+progress*0.7f)*(1.4f+progress*0.4f);
      velocity+=(angle*(0.25f+progress*0.5f)+wind+filteredTilt*(0.3f+progress*0.7f))*step;
      velocity*=expf(-1.8f*step);
      angle+=velocity*step;
      fallen=seconds<BalanceGoalSeconds && fabsf(angle)>1.0f;
    }
  }
  bool done() const { return fallen || seconds>=BalanceGoalSeconds; }
  bool cleared() const { return !fallen && seconds>=BalanceGoalSeconds; }
  unsigned remaining() const { return unsigned(ceilf(fmaxf(0,BalanceGoalSeconds-seconds))); }
};
// A sustained envelope above the countdown's ambient floor is needed; a
// single sharp spike is not a blow. Real microphone tuning is still required.
struct Breath {
  float ambient=12;
  uint32_t loudSince=0;
  bool loud=false;
  void calibrate(float peakToPeak) { ambient+=0.06f*(peakToPeak-ambient); }
  bool sample(float peakToPeak,uint32_t now) {
    float threshold=fmaxf(100,ambient*3.0f);
    if(peakToPeak<threshold) { loud=false; return false; }
    if(!loud) { loud=true; loudSince=now; }
    return elapsed(now,loudSince,120);
  }
};
enum class Round : uint8_t { None, BalanceCountdown, Balance, DebugCountdown, Debug, Result, Pet, Feed, Snack, Clean, Refuse, Evolution, CatchCountdown=13, Catch, CatchResult };
constexpr uint32_t CleanDuration=3200;
constexpr uint32_t CleanHopDuration=480,CleanHopCount=3,CleanCheerDuration=CleanHopDuration*CleanHopCount+160;
constexpr uint32_t BalanceClearDuration=4000;
inline int cleaningMopX(uint32_t elapsed) { return -48+int((elapsed>CleanDuration ? CleanDuration : elapsed)*400/CleanDuration); }
struct Activity {
  Round round=Round::None;
  uint32_t started=0, updated=0;
  Balance balance;
  Breath breath;
  FlySwarm flies;
  LetterCatch letters;
  uint32_t catchPreviousBest=0;
  bool catchRecord=false;
  float center=0;
  uint16_t samples=0;
  uint16_t cleanedPoop=0;
  uint32_t cleanedAfter=0;
  unsigned result=0;
  bool balanceResult=false,balanceCleared=false,debugTimedOut=false;
  void start(Round kind,uint32_t now) { *this=Activity(); round=kind; started=updated=now; flies.begin(now); }
  void startCatch(const Model& m,uint32_t now) {
    start(Round::CatchCountdown,now);
    letters.begin(uint32_t(m.id)^uint32_t(m.id>>32)^m.now^now^0xa2b7d143u);
    catchPreviousBest=m.catchBest;
  }
  void finishCatch(Model& m,uint32_t now) {
    if(round!=Round::Catch) return;
    catchRecord=letters.score>m.catchBest;
    if(catchRecord) m.catchBest=letters.score;
    m.playedCatch(letters.score);
    round=Round::CatchResult; started=updated=now;
  }
  uint32_t duration() const { return round==Round::Result && balanceCleared ? BalanceClearDuration : round==Round::Result && !balanceResult ? 2800 : round==Round::Clean ? CleanDuration+(cleanedPoop ? CleanCheerDuration : 0) : round==Round::Evolution ? 3500 : 2200; }
  void finishDebug(Model& m,float accuracy,uint32_t now,bool timedOut=false) {
    if(round!=Round::Debug) return;
    result=m.debugHit(m.sleeping() || !m.alive() || timedOut ? 0 : accuracy);
    debugTimedOut=timedOut; balanceResult=false; round=Round::Result; started=updated=now;
  }
  void finishBalance(Model& m,uint32_t now,bool eligible=true) {
    if(round!=Round::Balance) return;
    balanceCleared=eligible && m.canSocialize() && balance.cleared();
    m.played(balanceCleared ? BalanceGoalMillis : 0); result=balance.remaining();
    balanceResult=true; round=Round::Result; started=updated=now;
  }
  int balanceClearJump(uint32_t now) const {
    uint32_t passed=uint32_t(now-started);
    if(!balanceCleared || round!=Round::Result || passed>=4*480) return 0;
    unsigned phase=passed%480;
    return int(4*phase*(480-phase)*22/(480*480));
  }
  bool cleanCelebrating(uint32_t now) const {
    uint32_t passed=uint32_t(now-started);
    return round==Round::Clean && cleanedPoop && passed>=CleanDuration && passed<duration();
  }
  int cleanJump(uint32_t now,int scale) const {
    uint32_t passed=uint32_t(now-started);
    if(!cleanCelebrating(now) || passed>=CleanDuration+CleanHopDuration*CleanHopCount) return 0;
    uint32_t phase=(passed-CleanDuration)%CleanHopDuration;
    return int(4*phase*(CleanHopDuration-phase)*unsigned(10+5*scale)/(CleanHopDuration*CleanHopDuration));
  }
  bool catching() const { return round==Round::CatchCountdown || round==Round::Catch || round==Round::CatchResult; }
  bool catchActive() const { return catching() && round!=Round::CatchResult; }
  bool game() const { return round==Round::Balance || round==Round::BalanceCountdown || catching(); }
  bool debugging() const { return round==Round::Debug || round==Round::DebugCountdown; }
  bool locksOrientation() const { return game() || debugging() || round==Round::Result; }
  bool counting() const { return round==Round::BalanceCountdown || round==Round::DebugCountdown || round==Round::CatchCountdown; }
};
}
