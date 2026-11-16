#pragma once
#include <Arduino.h>
#include <RTC_SAMD51.h>
#include <sfud.h>
#include "Journal.h"
#include "ClockEditor.h"
namespace gopher {
class FlashBackend {
  const sfud_flash* device=nullptr;
  sfud_err result=SFUD_SUCCESS;
public:
  unsigned error() const { return unsigned(result); }
  bool begin() {
    result=sfud_init();
    if(result!=SFUD_SUCCESS) return false;
    device=sfud_get_device_table();
    if(!device || device->chip.capacity<4*1024*1024) return false;
    // The vendor default waits only 100 ms. A 32 KiB journal erase can take
    // longer; allow up to 5 seconds before treating the device as unresponsive.
    sfud_get_device(0)->retry.times=50000;
#ifdef SFUD_USING_QSPI
    // The Seeed QSPI transport supports dual data lines, not the default SPI
    // read format. Match the vendor's FlashRead / filesystem initialization.
    result=sfud_qspi_fast_read_enable(sfud_get_device(0),2);
    if(result!=SFUD_SUCCESS) return false;
#endif
    uint8_t probe=0;
    return read(device->chip.capacity-1,&probe,1);
  }
  bool read(uint32_t address,void* data,size_t count) { return device && (result=sfud_read(device,address,count,static_cast<uint8_t*>(data)))==SFUD_SUCCESS; }
  bool write(uint32_t address,const void* data,size_t count) { return device && (result=sfud_write(device,address,count,static_cast<const uint8_t*>(data)))==SFUD_SUCCESS; }
  bool erase(uint32_t address,size_t count) {
    if(!device || address%4096 || count%4096) return false;
    // The vendor HAL sets INSTRADDR only for 0x20 / 0xd8 erases. SFDP may
    // choose 0x52 for a 32 KiB slot, which leaves the address unchanged.
    // Force supported 4 KiB sector commands at each exact target address.
    for(size_t offset=0;offset<count;offset+=4096) {
      result=sfud_erase(device,address+offset,4096);
      if(result!=SFUD_SUCCESS) return false;
    }
    return true;
  }
};
class Clock {
  RTC_SAMD51 rtc;
public:
  bool resumed=false;
  uint32_t begin(uint32_t saved=0) {
    rtc.begin(); uint32_t current=rtc.now().unixtime();
    uint32_t compiled=DateTime(__DATE__,__TIME__).unixtime();
    resumed=validClock(current) && (!saved || current>=saved);
    // Leave an invalid RTC invalid until the player confirms the time.
    return resumed ? current : saved>compiled ? saved : compiled;
  }
  void set(uint32_t stamp) { rtc.adjust(DateTime(stamp)); resumed=true; }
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
