#pragma once
#include <stdint.h>
namespace gopher {
constexpr unsigned SouvenirCount=12,SouvenirSlots=3,SouvenirDailyLimit=3;
constexpr unsigned SouvenirCommonCount=8;
constexpr uint8_t NoSouvenir=255;
// Stable save IDs; the inventory groups eight common items before four seasons.
constexpr uint8_t SouvenirOrder[SouvenirCount]={0,1,2,3,5,7,9,10,4,6,8,11};
inline unsigned souvenirPosition(unsigned kind) {
  for(unsigned i=0;i<SouvenirCount;++i) if(SouvenirOrder[i]==kind) return i;
  return 0;
}
inline const char* souvenirName(unsigned item) {
  static const char* const names[]={"このは","こいし","かにのて","どんぐり","はなびら","ねじ",
    "かいがら","ルビー","もみじ","きばん","ラズベリー","すず"};
  return item<SouvenirCount ? names[item] : "まだ もってないよ";
}
struct Souvenirs {
  uint32_t randomState=0x6d2b79f5u,day=0;
  uint16_t counts[SouvenirCount]={},walked=0;
  uint8_t target=0,today=0,last=NoSouvenir,unannounced=0;
  uint8_t displayed[SouvenirSlots]={NoSouvenir,NoSouvenir,NoSouvenir};
  uint32_t random() { uint32_t x=randomState; x^=x<<13; x^=x>>17; x^=x<<5; return randomState=x ? x : 1; }
  void seed(uint64_t device,uint32_t seedValue) {
    randomState=uint32_t(device)^uint32_t(device>>32)^seedValue^0x6d2b79f5u;
    if(!randomState) randomState=1;
  }
  unsigned used(unsigned kind,int except=-1) const {
    unsigned count=0; for(unsigned i=0;i<SouvenirSlots;++i) count+=int(i)!=except && displayed[i]==kind;
    return count;
  }
  bool place(unsigned slot,unsigned kind) {
    if(slot>=SouvenirSlots || (kind!=NoSouvenir && (kind>=SouvenirCount || !counts[kind]))) return false;
    // With no spare copy, move an existing decoration instead of duplicating it.
    if(kind!=NoSouvenir && counts[kind]<=used(kind,int(slot)))
      for(unsigned i=0;i<SouvenirSlots;++i) if(i!=slot && displayed[i]==kind) { displayed[i]=NoSouvenir; break; }
    displayed[slot]=uint8_t(kind); return true;
  }
  unsigned kinds() const { unsigned count=0; for(auto quantity:counts) count+=quantity>0; return count; }
  uint32_t total() const { uint32_t count=0; for(auto quantity:counts) count+=quantity; return count; }
  uint8_t choose(unsigned month) {
    unsigned season=month>=3 && month<=5 ? 0 : month>=6 && month<=8 ? 1 : month>=9 && month<=11 ? 2 : 3;
    uint8_t pool[SouvenirCommonCount+1];
    for(unsigned i=0;i<SouvenirCommonCount;++i) pool[i]=SouvenirOrder[i];
    pool[SouvenirCommonCount]=SouvenirOrder[SouvenirCommonCount+season];
    // Keep each season's base chance at 20%, with more year-round variety.
    unsigned index=random()%100<80 ? random()%SouvenirCommonCount : SouvenirCommonCount;
    uint8_t fresh[SouvenirCommonCount+1]; unsigned freshCount=0;
    for(uint8_t kind:pool) if(!counts[kind]) fresh[freshCount++]=kind;
    uint8_t chosen=pool[index];
    if(counts[chosen] && freshCount && random()%100<70) chosen=fresh[random()%freshCount];
    if(counts[chosen]==65535) {
      chosen=NoSouvenir; for(uint8_t kind:pool) if(counts[kind]<65535) { chosen=kind; break; }
    }
    return chosen;
  }
  unsigned walk(unsigned minutes,uint32_t currentDay,unsigned month) {
    if(!minutes) return 0;
    if(!target || day!=currentDay) { day=currentDay; today=0; target=uint8_t(5+random()%6); }
    unsigned found=0;
    while(minutes-- && today<SouvenirDailyLimit) {
      if(++walked<target) continue;
      uint8_t kind=choose(month);
      if(kind==NoSouvenir) { walked=target-1; continue; }
      walked=uint16_t(walked-target); ++counts[kind]; last=kind; ++today; ++found;
      if(unannounced<SouvenirDailyLimit) ++unannounced;
      if(!used(kind)) for(unsigned slot=0;slot<SouvenirSlots;++slot) if(displayed[slot]==NoSouvenir) { displayed[slot]=kind; break; }
      target=uint8_t(15+random()%11);
    }
    if(today==SouvenirDailyLimit) walked=0;
    return found;
  }
  void moveClock(uint32_t previous,uint32_t next) {
    if(!day) return;
    int64_t shifted=int64_t(day)+int64_t(next/86400u)-previous/86400u;
    day=shifted<1 ? 1u : uint32_t(shifted);
  }
  bool valid() const {
    if(!randomState || today>SouvenirDailyLimit || unannounced>SouvenirDailyLimit || walked>24
      || (target && (target<5 || target>25)) || (last!=NoSouvenir && last>=SouvenirCount)
      || (unannounced && last==NoSouvenir)) return false;
    for(uint8_t kind:displayed) if(kind!=NoSouvenir && (kind>=SouvenirCount || used(kind)>counts[kind])) return false;
    return true;
  }
};
}
