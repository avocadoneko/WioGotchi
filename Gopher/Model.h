#pragma once
#include "Input.h"
#include "Souvenirs.h"
#include "ClockEditor.h"
#include <new>
#include <stddef.h>
#include <string.h>
namespace gopher {
constexpr uint32_t Minute=60, Hour=3600, Day=86400;
constexpr uint32_t DebugCooldown=10*Minute;
constexpr unsigned IllnessRiskMinutes=240, BugGrowthMinutes=60;
constexpr unsigned BalanceGoalSeconds=15;
constexpr uint32_t BalanceGoalMillis=BalanceGoalSeconds*1000u;
struct LifeTimings { uint32_t egg,baby,adult; };
constexpr LifeTimings NormalTimings={600,3*Day,3*Day};
constexpr LifeTimings ReviewTimings={60,60,60};
constexpr unsigned FriendLimit=64, HistoryLimit=128;
enum class Stage : uint8_t { Waiting, Egg, Baby, Adult, Angel };
enum class Form : uint8_t { Maru, Yaruki, Happy, Dere, Osha, Uto, Bosa, Dragon };
enum class Cause : uint8_t { None, Age, Hunger, Bugs, Dirty, Lonely, Snacks };
enum class Care : uint8_t { Meal, Snack, Clean, Pet };
enum class Result : uint8_t { Ok, Full, Sleeping, Ill, Unavailable, Cooldown, Capacity };
enum Event : uint8_t { Need=1, Danger=2, Evolved=4, Died=8, Hatched=16, Pooped=32, Found=64 };
inline bool audibleEvent(uint8_t events) { return (events&(Need|Danger|Evolved|Died|Hatched|Found))!=0; }
constexpr size_t LegacyModelSize=20808;
inline const char* formName(Form form) {
  static const char* names[]={"まるゴーファー","やるきゴーファー","ハッピーゴーファー","でれゴーファー","おしゃゴーファー","うとゴーファー","ぼさゴーファー","ドラゴーファー"};
  return names[unsigned(form)<8 ? unsigned(form) : 0];
}
inline const char* causeName(Cause cause) {
  static const char* names[]={"","じゅみょう","ごはんぶそく","バグ","そうじぶそく","さみしさ","おやつのたべすぎ"};
  return names[unsigned(cause)<7 ? unsigned(cause) : 0];
}
struct Settings {
  char username[17]="gopher";
  uint16_t bed=23*60, wake=7*60;
  uint8_t sound=1, autoOff=1, brightness=100, configured=0;
};
enum class SleepError : uint8_t { None, BedLate, WakeLate, TooShort, TooLong, Early };
inline SleepError sleepError(uint16_t bed,uint16_t wake) {
  if(bed>=1440 || (bed>60 && bed<20*60)) return bed<12*60 ? SleepError::BedLate : SleepError::Early;
  if(wake>9*60) return SleepError::WakeLate;
  if(wake<4*60) return SleepError::Early;
  unsigned span=(wake+1440-bed)%1440;
  return span<360 ? SleepError::TooShort : span>720 ? SleepError::TooLong : SleepError::None;
}
inline const char* sleepErrorText(SleepError error) {
  switch(error) {
    case SleepError::BedLate: return "寝るのが遅すぎるよ！";
    case SleepError::WakeLate: return "起きるのが遅いよ！";
    case SleepError::TooShort: return "ねるじかんが みじかいよ";
    case SleepError::TooLong: return "ねるじかんが ながいよ";
    case SleepError::Early: return "じかんを たしかめてね";
    default: return "";
  }
}
inline bool validName(const char* name) {
  unsigned n=0;
  while(n<17 && name[n]) { if(name[n]<33 || name[n]>126) return false; ++n; }
  return n>0 && n<=16;
}
inline unsigned level(int value) { return unsigned((clamp(value,0,10000)+1249)/1250); }
struct Friend {
  uint64_t id=0;
  char name[17]={};
  uint32_t total=0, lastEvolutionDay=0xffffffffu;
};
struct Tendencies {
  uint32_t awake=0, healthy=0, cheerful=0, rested=0, neglected=0, buggy=0;
  uint16_t movement[4]={}, pets=0, plays=0, excessSnacks=0, socialDays=0, outings=0;
};
struct Pet {
  Stage stage=Stage::Egg;
  Form form=Form::Maru;
  uint8_t color=0, bugs=0;
  uint16_t poop=0;
  uint8_t eggFound=0;
  uint32_t since=0, born=0, ageAtDeath=0, awake=0, poopSince=0, poopAt=0;
  uint32_t nextDebug=0, outings=0;
  int32_t food=4000, health=10000, bond=0, joy=4000;
  uint16_t risk=0, sleepMinutes=0, sleepMoving=0, bugMinutes=0;
  uint32_t lastCare[4]={}, lastPlay=0;
  Tendencies traits;
  uint16_t visits[FriendLimit]={};
};
struct EvolutionScores {
  uint32_t points[7]={},weights[7]={},total=0,movement=0;
  unsigned activeDays=0,people=0,dragonPercent=3;
  uint16_t chance(unsigned form) const {
    if(form==unsigned(Form::Dragon)) return uint16_t(dragonPercent*100);
    return form<7 && total ? uint16_t(uint64_t((100-dragonPercent)*100)*weights[form]/total) : 0;
  }
};
inline EvolutionScores evolutionScores(const Pet& pet,unsigned friendCount) {
  EvolutionScores result; const Tendencies& t=pet.traits;
  for(unsigned i=0;i<4;++i) { result.movement+=t.movement[i]; result.activeDays+=t.movement[i]>0; }
  for(unsigned i=0;i<friendCount && i<FriendLimit;++i) result.people+=pet.visits[i]>0;
  result.dragonPercent=t.healthy*2>=t.awake && result.activeDays>=2 ? 12 : 3;
  const uint32_t points[]={1u+t.excessSnacks*12u,1u+result.movement*2u,
    1u+t.plays*5u+t.cheerful/120u,1u+unsigned(pet.bond)/200u+t.pets*3u,
    1u+result.people*12u+t.socialDays*5u+t.outings*2u,1u+t.rested/45u,1u+t.neglected/30u+t.buggy/60u};
  memcpy(result.points,points,sizeof(points)); memcpy(result.weights,points,sizeof(points));
  uint32_t ranked[7]; memcpy(ranked,points,sizeof(points));
  for(unsigned i=0;i<3;++i) for(unsigned j=i+1;j<7;++j)
    if(ranked[j]>ranked[i]) { uint32_t swap=ranked[i]; ranked[i]=ranked[j]; ranked[j]=swap; }
  for(auto& weight:result.weights) {
    if(weight<ranked[2] || weight*2<ranked[0]) weight=0;
    result.total+=weight;
  }
  return result;
}
struct Memory {
  uint32_t generation=0, lived=0;
  Stage stage=Stage::Baby;
  Form form=Form::Maru;
  uint8_t color=0;
  Cause cause=Cause::None;
  uint16_t visits[FriendLimit]={};
};
struct Model {
  uint32_t schema=7, now=0, generation=1, randomState=1, lastMinute=0;
  uint64_t id=0;
  Settings settings;
  Pet pet;
  Friend friends[FriendLimit];
  Memory memories[HistoryLimit];
  uint16_t memoryCount=0, friendCount=0;
  uint8_t pendingEvents=0, needNotified=0, dangerNotified=0, wasSleeping=0;
  alignas(8) Souvenirs souvenirs;
  uint32_t catchBest=0; // Reuse the four tail-padding bytes in schema 6.
  // Construct in place: a temporary Model exceeds rpcUnified's 20 KB task stack.
  void reset() { this->~Model(); new (this) Model(); }
  uint32_t random() { uint32_t x=randomState; x^=x<<13; x^=x>>17; x^=x<<5; return randomState=x ? x : 1; }
  void begin(uint32_t timestamp,uint32_t seed,uint64_t device) {
    now=timestamp; lastMinute=now/60; randomState=seed ? seed : 1; id=device;
    pet.since=now;
    souvenirs.seed(device,seed);
  }
  bool sleeping() const {
    unsigned minute=(now/60)%1440;
    return settings.bed>=1200 ? minute>=settings.bed || minute<settings.wake : minute>=settings.bed && minute<settings.wake;
  }
  bool alive() const { return pet.stage==Stage::Baby || pet.stage==Stage::Adult; }
  bool canSocialize() const { return settings.configured && alive() && !sleeping() && !pet.bugs; }
  uint32_t age() const { return alive() ? now-pet.born : pet.ageAtDeath; }
  void discoverEgg() { if(pet.stage==Stage::Egg && !pet.eggFound) { pet.eggFound=1; pet.since=now; } }
  bool setSleep(uint16_t bed,uint16_t wake) {
    if(alive() || sleepError(bed,wake)!=SleepError::None) return false;
    settings.bed=bed; settings.wake=wake; return true;
  }
  void nextGeneration() {
    if(pet.stage!=Stage::Angel) return;
    ++generation; pet=Pet(); discoverEgg();
    needNotified=dangerNotified=0;
  }
  uint16_t potency(uint32_t previous) const { return !previous || now-previous>=1800 ? 100 : now-previous>=300 ? 50 : 20; }
  Result care(Care action) {
    if(!alive()) return Result::Unavailable;
    if(sleeping()) return Result::Sleeping;
    if(pet.bugs && (action==Care::Meal || action==Care::Snack)) return Result::Ill;
    unsigned index=unsigned(action);
    unsigned power=potency(pet.lastCare[index]);
    if(action==Care::Meal) {
      if(pet.food>=9500) return Result::Full;
      pet.food=clamp(pet.food+4000,0,10000);
      if(!pet.poop) pet.health=clamp(pet.health+int(300*power/100),0,10000);
    } else if(action==Care::Snack) {
      if(pet.food>=9000) {
        pet.health=clamp(pet.health-400,0,10000); pet.risk=uint16_t(clamp(pet.risk+20,0,60000));
        if(power>=50) ++pet.traits.excessSnacks;
        if(!pet.health) die(Cause::Snacks);
      }
      pet.food=clamp(pet.food+800,0,10000); pet.joy=clamp(pet.joy+int(1800*power/100),0,10000);
    } else if(action==Care::Clean) {
      if(!pet.poop) return Result::Unavailable;
      pet.poop=0; pet.poopSince=pet.awake; pet.health=clamp(pet.health+300,0,10000);
    } else {
      pet.bond=clamp(pet.bond+int(300*power/100),0,10000);
      pet.joy=clamp(pet.joy+int(600*power/100),0,10000);
      if(power>=50) ++pet.traits.pets;
    }
    pet.lastCare[index]=now; return Result::Ok;
  }
  Result played(uint32_t milliseconds) {
    if(!canSocialize()) return pet.bugs ? Result::Ill : Result::Unavailable;
    pet.food=clamp(pet.food-300,0,10000);
    if(milliseconds<BalanceGoalMillis) return Result::Ok;
    unsigned power=potency(pet.lastPlay);
    pet.joy=clamp(pet.joy+int(5000*power/100),0,10000);
    pet.bond=clamp(pet.bond+int(250*power/100),0,10000);
    if(power>=50) ++pet.traits.plays;
    pet.lastPlay=now; return Result::Ok;
  }
  Result playedCatch(uint32_t score) {
    if(!canSocialize()) return pet.bugs ? Result::Ill : Result::Unavailable;
    pet.food=clamp(pet.food-300,0,10000);
    unsigned sets=score/6>4 ? 4 : unsigned(score/6);
    if(!sets) return Result::Ok;
    unsigned power=potency(pet.lastPlay);
    pet.joy=clamp(pet.joy+int(sets*1250*power/100),0,10000);
    pet.bond=clamp(pet.bond+int(sets*60*power/100),0,10000);
    if(power>=50) ++pet.traits.plays;
    pet.lastPlay=now; return Result::Ok;
  }
  Result startDebug() {
    if(!alive() || !pet.bugs) return Result::Unavailable;
    if(sleeping()) return Result::Sleeping;
    if(now<pet.nextDebug) return Result::Cooldown;
    pet.nextDebug=now+DebugCooldown; return Result::Ok;
  }
  unsigned debugHit(float accuracy) {
    pet.nextDebug=now+DebugCooldown;
    if(!pet.bugs || accuracy<0.35f) return 0;
    unsigned count=accuracy>0.8f && random()%100<35 ? 2 : 1;
    count=count>pet.bugs ? pet.bugs : count;
    pet.bugs-=count; pet.bugMinutes=0;
    if(!pet.bugs) pet.risk=0;
    return count;
  }
  void recordActivity(unsigned minutes,bool visiting=false) {
    if(pet.stage!=Stage::Baby || sleeping() || visiting || !minutes) return;
    unsigned day=(now-pet.born)/Day;
    if(day<4) {
      unsigned previous=pet.traits.movement[day];
      pet.traits.movement[day]=uint16_t(minutes>=65535-previous ? 65535 : previous+minutes);
    }
  }
  bool collectSouvenirs(unsigned minutes,bool visiting=false) {
    if(!alive() || sleeping() || visiting || !minutes) return false;
    ClockEditor date; date.begin(now);
    bool found=souvenirs.walk(minutes,now/Day,date.month)>0;
    if(found) pendingEvents|=Found;
    return found;
  }
  Form evolve() {
    const EvolutionScores scores=evolutionScores(pet,friendCount);
    // Rarity is a tuning target, not a deterministic ten-generation guarantee.
    if(random()%100<scores.dragonPercent) return Form::Dragon;
    // Care narrows the candidates before luck chooses one. Equal tendencies
    // remain tied; there is no default adult form.
    uint32_t choice=random()%scores.total;
    for(unsigned i=0;i<7;++i) { if(choice<scores.weights[i]) return Form(i); choice-=scores.weights[i]; }
    return Form::Dere;
  }
  void die(Cause cause) {
    if(!alive()) return;
    Memory record; record.generation=generation; record.lived=now-pet.born;
    record.stage=pet.stage; record.form=pet.form; record.color=pet.color; record.cause=cause;
    memcpy(record.visits,pet.visits,sizeof(record.visits));
    if(memoryCount==HistoryLimit) { memmove(memories,memories+1,sizeof(Memory)*(HistoryLimit-1)); --memoryCount; }
    memories[memoryCount++]=record;
    pet.ageAtDeath=record.lived; pet.stage=Stage::Angel; pet.since=now;
    pendingEvents|=Died;
  }
  void updateIllness(bool neglected) {
    if(pet.bugs) {
      pet.risk=0;
      if(pet.bugs<3 && ++pet.bugMinutes>=BugGrowthMinutes) { ++pet.bugs; pet.bugMinutes=0; }
      return;
    }
    pet.bugMinutes=0;
    if(neglected) { if(pet.risk<60000) ++pet.risk; }
    else pet.risk=pet.risk>2 ? pet.risk-2 : 0;
    if(pet.risk>=IllnessRiskMinutes) { pet.bugs=1; pet.risk=0; }
  }
  void minute(bool moving,bool visiting) {
    if(!alive()) return;
    bool asleep=sleeping();
    if(asleep) { ++pet.sleepMinutes; pet.sleepMoving+=moving; wasSleeping=1; return; }
    if(wasSleeping) {
      unsigned still=pet.sleepMinutes-pet.sleepMoving;
      unsigned recovery=(pet.sleepMinutes+still*3u)*6u/4u;
      pet.health=clamp(pet.health+int(recovery),0,10000);
      if(pet.stage==Stage::Baby) pet.traits.rested+=still;
      pet.sleepMinutes=pet.sleepMoving=0; wasSleeping=0;
    }
    if(visiting) return;
    ++pet.awake;
    pet.food=clamp(pet.food-(pet.stage==Stage::Baby ? 42 : 28),0,10000);
    pet.joy=clamp(pet.joy-(pet.stage==Stage::Baby ? 42 : 28),0,10000);
    if(pet.awake-pet.poopAt>=(pet.stage==Stage::Baby ? 10u : 30u)) {
      if(!pet.poop) pet.poopSince=pet.awake;
      ++pet.poop;
      pet.poopAt=pet.awake;
    }
    bool hungry=pet.food<2500, sad=pet.joy<2500, dirty=pet.poop && pet.awake-pet.poopSince>=240;
    unsigned pressures=unsigned(hungry)+unsigned(sad)+unsigned(dirty)+unsigned(pet.bugs>0);
    updateIllness(hungry || sad || dirty);
    int loss=pet.bugs ? 20 : hungry ? 16 : sad || dirty ? 12 : 0;
    if(pressures>=2) loss+=6;
    if(loss) pet.health=clamp(pet.health-loss,0,10000);
    else if(pet.food>=2500 && pet.joy>=2500 && !pet.poop) pet.health=clamp(pet.health+3,0,10000);
    if(pet.stage==Stage::Baby) {
      auto& t=pet.traits; ++t.awake; t.healthy+=pet.health>=7000; t.cheerful+=pet.joy>=7000;
      t.neglected+=bool(hungry || sad || dirty); t.buggy+=pet.bugs>0;
    }
    if(pet.health==0) die(pet.bugs ? Cause::Bugs : hungry ? Cause::Hunger : dirty ? Cause::Dirty : Cause::Lonely);
    uint8_t need=(pet.food<5000 ? 1 : 0)|(pet.joy<5000 ? 2 : 0)|(pet.poop ? 4 : 0)|(pet.bugs ? 8 : 0);
    bool danger=pet.health<2500;
    uint8_t fresh=need & ~needNotified;
    if(fresh & 8u) pendingEvents|=Need;
    if(fresh & 4u) pendingEvents|=Pooped;
    needNotified=need;
    if(danger && !dangerNotified) { pendingEvents|=Danger; dangerNotified=1; }
    if(!danger) dangerNotified=0;
  }
  void advance(uint32_t target,bool moving=false,bool visiting=false,const LifeTimings& timing=NormalTimings) {
    if(target<now) return;
    while(lastMinute<target/60) {
      if(pet.stage==Stage::Angel || (pet.stage==Stage::Egg && !pet.eggFound)) { lastMinute=target/60; break; }
      now=++lastMinute*60; lifecycle(timing); minute(moving,visiting);
    }
    now=target; lifecycle(timing);
  }
  void setClock(uint32_t target,const LifeTimings& timing=NormalTimings) {
    souvenirs.moveClock(now,target);
    if(target>=now) { advance(target,false,false,timing); return; }
    // A backwards clock correction keeps elapsed ages and care cooldowns.
    int64_t delta=int64_t(target)-now;
    auto shifted=[&](uint32_t stamp) -> uint32_t {
      if(!stamp) return 0;
      int64_t value=int64_t(stamp)+delta;
      return value<1 ? 1u : value>0xffffffffLL ? 0xffffffffu : uint32_t(value);
    };
    pet.since=shifted(pet.since); pet.born=shifted(pet.born);
    pet.nextDebug=shifted(pet.nextDebug); pet.lastPlay=shifted(pet.lastPlay);
    for(uint32_t& stamp:pet.lastCare) stamp=shifted(stamp);
    for(unsigned i=0;i<friendCount;++i) if(friends[i].lastEvolutionDay!=0xffffffffu) {
      int64_t day=int64_t(friends[i].lastEvolutionDay)+int64_t(target/Day)-now/Day;
      friends[i].lastEvolutionDay=day<0 ? 0 : uint32_t(day);
    }
    now=target; lastMinute=target/60;
  }
  void lifecycle(const LifeTimings& timing=NormalTimings) {
    // Keep the old stage value readable, but remove the delay from older saves.
    if(pet.stage==Stage::Waiting) { pet=Pet(); discoverEgg(); }
    if(pet.stage==Stage::Egg && pet.eggFound && now-pet.since>=timing.egg) {
      pet.stage=Stage::Baby; pet.born=pet.since+timing.egg;
      unsigned roll=random()%100; pet.color=roll<60 ? 0 : 1+(roll-60)/8;
      pendingEvents|=Hatched;
    }
    if(pet.stage==Stage::Baby && now-pet.born>=timing.baby) {
      pet.form=evolve(); pet.stage=Stage::Adult; pendingEvents|=Evolved;
    }
    if(pet.stage==Stage::Adult && now-pet.born>=timing.baby+timing.adult) die(Cause::Age);
  }
  uint8_t takeEvents() {
    if(sleeping()) return 0;
    uint8_t value=pendingEvents; pendingEvents=0;
    // Older saves may contain a hunger or mood alert in the shared Need bit.
    if(!pet.bugs) value&=uint8_t(~Need);
    return value;
  }
  int friendIndex(uint64_t peer,const char* name) {
    if(!peer || peer==id || !validName(name)) return -1;
    for(unsigned i=0;i<friendCount;++i) if(friends[i].id==peer) {
      strncpy(friends[i].name,name,16); friends[i].name[16]=0; return int(i);
    }
    if(friendCount==FriendLimit) return -1;
    unsigned i=friendCount++; friends[i].id=peer;
    strncpy(friends[i].name,name,16); friends[i].name[16]=0;
    return int(i);
  }
  bool recordVisit(uint64_t peer,const char* name,bool outgoing=false) {
    if(!alive()) return false;
    int index=friendIndex(peer,name); if(index<0) return false;
    Friend& entry=friends[index]; ++entry.total;
    if(outgoing) ++pet.outings;
    if(pet.visits[index]<65535) ++pet.visits[index];
    if(entry.lastEvolutionDay!=now/Day) {
      entry.lastEvolutionDay=now/Day;
      if(pet.stage==Stage::Baby) { ++pet.traits.socialDays; if(outgoing) ++pet.traits.outings; }
    }
    return true;
  }
  bool restoreSave() {
    if(schema==2) {
      // v2 stored one-byte poop/egg flags at offsets 4/5, with padding at 6/7.
      // Reuse that padding for a wider count without moving the remaining save.
      const uint8_t* flags=reinterpret_cast<const uint8_t*>(&pet);
      uint8_t oldPoop=flags[4], oldFound=flags[5];
      if(oldPoop>3 || oldFound>1) return false;
      pet.poop=oldPoop; pet.eggFound=oldFound; schema=3;
    }
    if(schema==3) {
      // v3 reserved 30 minutes; keep the previous attempt's time when upgrading.
      if(pet.nextDebug) pet.nextDebug=pet.nextDebug>20*Minute ? pet.nextDebug-20*Minute : 0;
      schema=4;
    }
    if(schema==4) {
      // v4 left these two bytes as padding; start a full growth interval.
      pet.bugMinutes=0;
      if(pet.bugs) pet.risk=0;
      else if(pet.risk>=IllnessRiskMinutes) pet.risk=IllnessRiskMinutes-1;
      schema=5;
    }
    if(schema==5) { souvenirs=Souvenirs(); souvenirs.seed(id,randomState); schema=6; }
    if(schema==6) { catchBest=0; schema=7; }
    if(souvenirs.unannounced) pendingEvents|=Found;
    return valid();
  }
  bool valid() const {
    if(!(schema==7 && souvenirs.valid() && randomState && unsigned(pet.stage)<=4 && unsigned(pet.form)<8 && pet.color<6
      && pet.bugs<=3 && pet.bugMinutes<BugGrowthMinutes && pet.eggFound<=1 && pet.food>=0 && pet.food<=10000 && pet.health>=0 && pet.health<=10000
      && pet.bond>=0 && pet.bond<=10000 && pet.joy>=0 && pet.joy<=10000 && memoryCount<=HistoryLimit
      && friendCount<=FriendLimit && validName(settings.username) && sleepError(settings.bed,settings.wake)==SleepError::None
      && (settings.brightness==100 || settings.brightness==60 || settings.brightness==30 || settings.brightness==10)
      && settings.sound<=1 && settings.autoOff<=1 && settings.configured<=1 && pet.sleepMoving<=pet.sleepMinutes)) return false;
    for(unsigned i=0;i<friendCount;++i) if(!friends[i].id || !validName(friends[i].name)) return false;
    for(unsigned i=0;i<memoryCount;++i) {
      const Memory& m=memories[i];
      if((m.stage!=Stage::Baby && m.stage!=Stage::Adult) || unsigned(m.form)>7 || m.color>5
          || unsigned(m.cause)<1 || unsigned(m.cause)>6) return false;
    }
    return true;
  }
};
static_assert(offsetof(Pet,poop)==4 && offsetof(Pet,eggFound)==6 && offsetof(Pet,since)==8
  && offsetof(Pet,bugMinutes)==62 && offsetof(Pet,lastCare)==64
  && sizeof(Pet)==256 && offsetof(Model,souvenirs)==LegacyModelSize,"Keep the v2-v5 save prefix for migration");
static_assert(offsetof(Model,catchBest)==20852 && sizeof(Model)==20856,"Keep schema 6 layout and reuse its tail padding");
inline bool supportedSaveSize(uint32_t size) { return size==sizeof(Model) || size==LegacyModelSize; }
}
