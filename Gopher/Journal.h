#pragma once
#include "Model.h"
#include <stddef.h>
namespace gopher {
inline uint32_t crcUpdate(uint32_t crc,const void* bytes,size_t size) {
  const uint8_t* p=static_cast<const uint8_t*>(bytes);
  while(size--) { crc^=*p++; for(unsigned bit=0;bit<8;++bit) crc=(crc>>1)^(0xedb88320u&(0u-(crc&1))); }
  return crc;
}
constexpr uint32_t JournalMagic=0x47504832, JournalCommit=0x434f4d32;
constexpr uint32_t JournalSlotSize=32768, JournalSlots=8;
struct SaveHeader { uint32_t magic, version, sequence, size, crc; };
enum class SaveFailure : uint8_t { None, Invalid, NoSpace, Read, Erase, Write, Verify };
template<class Flash> class Journal {
  Flash& flash;
  uint32_t base;
  int current=-1;
  uint32_t sequence=0;
  SaveFailure failure=SaveFailure::None;
  static constexpr uint32_t SlotSize=JournalSlotSize, Slots=JournalSlots;
  bool read(uint32_t address,void* data,size_t size) {
    if(flash.read(address,data,size)) return true;
    failure=SaveFailure::Read; return false;
  }
  bool committed(unsigned slot,SaveHeader& h) {
    uint32_t address=base+slot*SlotSize, commit=0;
    if(!read(address,&h,sizeof(h)) || h.magic!=JournalMagic || h.version!=2 || !supportedSaveSize(h.size)) return false;
    if(!read(address+sizeof(h)+h.size,&commit,4) || commit!=JournalCommit) return false;
    uint8_t data[256]; uint32_t crc=0xffffffff;
    for(uint32_t offset=0;offset<h.size;offset+=sizeof(data)) {
      size_t count=h.size-offset<sizeof(data) ? h.size-offset : sizeof(data);
      if(!read(address+sizeof(h)+offset,data,count)) return false;
      crc=crcUpdate(crc,data,count);
    }
    return ~crc==h.crc;
  }
  bool reusable(unsigned slot) {
    SaveHeader h;
    uint32_t address=base+slot*SlotSize;
    if(!read(address,&h,sizeof(h))) return false;
    if(h.magic==JournalMagic && h.version==2 && supportedSaveSize(h.size)) return true;
    uint8_t bytes[256];
    for(unsigned offset=0;offset<SlotSize;offset+=sizeof(bytes)) {
      if(!read(address+offset,bytes,sizeof(bytes))) return false;
      for(uint8_t value:bytes) if(value!=255) return false;
    }
    return true;
  }
  void scan() {
    for(unsigned slot=0;slot<Slots;++slot) {
      SaveHeader h;
      if(committed(slot,h) && (current<0 || int32_t(h.sequence-sequence)>0)) { current=slot; sequence=h.sequence; }
    }
  }
public:
  static_assert(sizeof(Model)+sizeof(SaveHeader)+4<SlotSize,"Save slot too small");
  Journal(Flash& backend,uint32_t start):flash(backend),base(start) {}
  SaveFailure error() const { return failure; }
  uint32_t region() const { return base; }
  uint32_t revision() const { return sequence; }
  void reset() { current=-1; sequence=0; failure=SaveFailure::None; }
  bool load(Model& model) {
    reset();
    bool rejected[Slots]={};
    for(unsigned attempt=0;attempt<Slots;++attempt) {
      int best=-1; SaveHeader bestHeader={};
      for(unsigned slot=0;slot<Slots;++slot) {
        SaveHeader h;
        if(!rejected[slot] && committed(slot,h) && (best<0 || int32_t(h.sequence-bestHeader.sequence)>0)) { best=slot; bestHeader=h; }
      }
      if(best<0) return false;
      model.reset();
      if(read(base+best*SlotSize+sizeof(SaveHeader),&model,bestHeader.size)
          && (bestHeader.size==sizeof(Model) || model.schema<6) && model.restoreSave()) {
        current=best; sequence=bestHeader.sequence; failure=SaveFailure::None; return true;
      }
      rejected[best]=true;
    }
    return false;
  }
  bool save(const Model& model) {
    failure=SaveFailure::None;
    if(!model.valid()) { failure=SaveFailure::Invalid; return false; }
    if(current<0) scan();
    for(unsigned step=1;step<=Slots;++step) {
      unsigned slot=(current<0 ? step-1 : current+step)%Slots;
      if(int(slot)==current || !reusable(slot)) continue;
      uint32_t address=base+slot*SlotSize;
      SaveHeader h={JournalMagic,2,sequence+1,uint32_t(sizeof(Model)),~crcUpdate(0xffffffff,&model,sizeof(model))};
      if(!flash.erase(address,SlotSize)) { failure=SaveFailure::Erase; return false; }
      if(!flash.write(address,&h,sizeof(h)) || !flash.write(address+sizeof(h),&model,sizeof(model))) { failure=SaveFailure::Write; return false; }
      uint32_t commit=JournalCommit;
      if(!flash.write(address+sizeof(h)+sizeof(model),&commit,4)) { failure=SaveFailure::Write; return false; }
      SaveHeader check;
      if(!committed(slot,check)) { if(failure==SaveFailure::None) failure=SaveFailure::Verify; return false; }
      current=slot; sequence=h.sequence; failure=SaveFailure::None; return true;
    }
    if(failure==SaveFailure::None) failure=SaveFailure::NoSpace;
    return false;
  }
};
}
