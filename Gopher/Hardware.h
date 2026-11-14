#pragma once
#include <Arduino.h>
#include <RTC_SAMD51.h>
#include <sfud.h>
#include "Journal.h"
namespace gopher {
class FlashBackend {
  const sfud_flash* device=nullptr;
public:
  bool begin() { if(sfud_init()!=SFUD_SUCCESS) return false; device=sfud_get_device_table(); return device && device->chip.capacity>=4*1024*1024; }
  bool read(uint32_t address,void* data,size_t count) { return device && sfud_read(device,address,count,static_cast<uint8_t*>(data))==SFUD_SUCCESS; }
  bool write(uint32_t address,const void* data,size_t count) { return device && sfud_write(device,address,count,static_cast<const uint8_t*>(data))==SFUD_SUCCESS; }
  bool erase(uint32_t address,size_t count) { return device && sfud_erase(device,address,count)==SFUD_SUCCESS; }
};
class Clock {
  RTC_SAMD51 rtc;
public:
  bool resumed=false;
  uint32_t begin(uint32_t saved=0) {
    rtc.begin(); uint32_t current=rtc.now().unixtime();
    uint32_t compiled=DateTime(__DATE__,__TIME__).unixtime();
    resumed=current>=compiled && current>=saved;
    if(!resumed) { current=saved ? saved : compiled; rtc.adjust(DateTime(current)); }
    return current;
  }
  uint32_t now() { return rtc.now().unixtime(); }
};
inline uint64_t deviceIdentity() {
  uint32_t a=*reinterpret_cast<const uint32_t*>(0x008061fc),b=*reinterpret_cast<const uint32_t*>(0x00806010);
  return (uint64_t(a)<<32)|b;
}
inline float microphoneEnvelope() {
  unsigned low=4095,high=0;
  for(unsigned i=0;i<48;++i) { unsigned value=analogRead(WIO_MIC); if(value<low) low=value; if(value>high) high=value; }
  return float(high-low);
}
}
