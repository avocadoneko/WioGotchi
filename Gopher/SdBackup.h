#pragma once
#include <Seeed_Arduino_FS.h>
#include "FileSlots.h"
namespace gopher {
class SdStore {
  bool attempted=false, detectionKnown=false;
  int insertedLevel=0;
public:
  using File=fs::File;
  bool connected() const { return !detectionKnown || digitalRead(SDCARD_DET_PIN)==insertedLevel; }
  bool mount() {
    pinMode(SDCARD_DET_PIN,INPUT_PULLUP);
    if(!connected()) return false;
    if(attempted) SD.end();
    attempted=true;
    bool ok=SD.begin(SDCARD_SS_PIN,SDCARD_SPI,4000000UL);
    if(ok) { insertedLevel=digitalRead(SDCARD_DET_PIN); detectionKnown=true; }
    return ok;
  }
  void unmount() { if(attempted) { SD.end(); attempted=false; } }
  bool exists(const char* path) { return SD.exists(path); }
  bool mkdir(const char* path) { return SD.mkdir(path); }
  File open(const char* path,const char* mode) { return SD.open(path,mode); }
};
class SdBackup {
  SdStore store;
  FileSlots<SdStore> files;
  Journal<FileSlots<SdStore>> journal;
  uint64_t device=0;
  uint32_t attemptedAt=0;
  bool review=false, available=false, verified=false, pending=false, failedWrite=false;
  void mount(uint32_t ms) {
    attemptedAt=ms;
    available=files.begin(device,review);
    if(available) { journal.reset(); verified=false; pending=true; failedWrite=false; }
  }
public:
  bool restored=false;
  SdBackup():files(store),journal(files,0) {}
  void begin(uint64_t id,bool test,uint32_t ms) { device=id; review=test; mount(ms); }
  void poll(uint32_t ms,bool allowMount=true) {
    if(available && !store.connected()) {
      files.end(); available=verified=pending=failedWrite=false; attemptedAt=ms-30000;
    }
    if(allowMount && !available && store.connected() && elapsed(ms,attemptedAt,30000)) mount(ms);
  }
  bool mounted() const { return available; }
  bool ok() const { return verified; }
  bool failed() const { return failedWrite; }
  bool needed() const { return available && pending; }
  unsigned error() const { return unsigned(journal.error()); }
  uint32_t revision() const { return journal.revision(); }
  const char* directory() const { return files.directory(); }
  bool load(Model& model) {
    restored=available && journal.load(model) && model.id==device;
    files.finish(); verified=restored; return restored;
  }
  bool save(const Model& model) {
    poll(millis(),false);
    if(!available) return false;
    verified=journal.save(model); failedWrite=!verified; pending=!verified;
    files.finish();
    if(!verified) { files.end(); available=false; attemptedAt=millis(); }
    return verified;
  }
};
}
