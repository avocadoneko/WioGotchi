#pragma once
#include "Journal.h"
#include <stdio.h>
namespace gopher {
// Map journal slots to separate files, without erasing filesystem sectors.
template<class Store> class FileSlots {
  Store& store;
  typename Store::File file;
  char folder[40]={}, prefix='N';
  int active=-1;
  bool missing=false, foreign=false, writing=false;
  void close() {
    if(file) { if(writing) file.flush(); file.close(); }
    active=-1; missing=foreign=writing=false;
  }
  void path(unsigned slot,char* value,size_t size) const { snprintf(value,size,"%s/%c%u.SAV",folder,prefix,slot); }
  bool seek(uint32_t offset) {
    // Seeed File::seek returns FatFs's result code (zero means success).
    file.seek(offset); return file.position()==offset;
  }
  bool openRead(unsigned slot) {
    if(active==int(slot) && !writing) return !foreign;
    close(); active=int(slot);
    char name[52]; path(slot,name,sizeof(name));
    missing=!store.exists(name);
    if(missing) return true;
    file=store.open(name,"r");
    if(!file || file.isDirectory()) { foreign=true; return false; }
    SaveHeader h={};
    foreign=file.size()>JournalSlotSize || file.size()<sizeof(h) || file.read(&h,sizeof(h))!=sizeof(h)
      || h.magic!=JournalMagic || h.version!=2 || !supportedSaveSize(h.size);
    return !foreign;
  }
public:
  explicit FileSlots(Store& backend):store(backend) {}
  ~FileSlots() { close(); }
  void finish() { close(); }
  const char* directory() const { return folder; }
  bool begin(uint64_t device,bool review) {
    close(); prefix=review ? 'T' : 'N';
    snprintf(folder,sizeof(folder),"/WIOGOTCH/%08lx/%08lx",(unsigned long)(device>>32),(unsigned long)(device&0xffffffffu));
    if(!store.mount()) return false;
    char parent[24]; snprintf(parent,sizeof(parent),"/WIOGOTCH/%08lx",(unsigned long)(device>>32));
    const char* directories[]={"/WIOGOTCH",parent,folder};
    for(const char* name:directories) if(!store.exists(name) && !store.mkdir(name)) { store.unmount(); return false; }
    return true;
  }
  void end() { close(); store.unmount(); }
  bool read(uint32_t address,void* data,size_t count) {
    unsigned slot=address/JournalSlotSize; uint32_t offset=address%JournalSlotSize;
    if(slot>=JournalSlots || count>JournalSlotSize-offset || !openRead(slot)) return false;
    if(missing) { memset(data,255,count); return true; }
    uint32_t size=file.size();
    size_t available=offset>=size ? 0 : size-offset;
    if(available>count) available=count;
    if(available && (!seek(offset) || file.read(data,available)!=available)) return false;
    if(count>available) memset(static_cast<uint8_t*>(data)+available,255,count-available);
    return true;
  }
  bool erase(uint32_t address,size_t count) {
    unsigned slot=address/JournalSlotSize;
    if(slot>=JournalSlots || address%JournalSlotSize || count!=JournalSlotSize || !openRead(slot)) return false;
    bool create=missing;
    close(); char name[52]; path(slot,name,sizeof(name));
    file=store.open(name,create ? "wx" : "w"); active=int(slot); writing=true;
    return bool(file);
  }
  bool write(uint32_t address,const void* data,size_t count) {
    unsigned slot=address/JournalSlotSize; uint32_t offset=address%JournalSlotSize;
    return slot<JournalSlots && count<=JournalSlotSize-offset && active==int(slot) && writing
      && file && seek(offset) && file.write(static_cast<const uint8_t*>(data),count)==count;
  }
};
}
