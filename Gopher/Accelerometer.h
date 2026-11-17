#pragma once
#include <stdint.h>
namespace gopher {
// LIS3DH: 25 Hz, normal mode, +/-2 g. The same 16000-count/g conversion
// as the Seeed driver keeps the motion and balance calibration unchanged.
template<class Bus> class Accelerometer {
  Bus bus;
public:
  bool begin() {
    uint8_t id=0,rate=0,range=0;
    return bus.recover() && bus.read(0x0f,&id,1) && id==0x33
      && bus.write(0x1f,0x80) && bus.write(0x20,0x37) && bus.write(0x23,0x80)
      && bus.read(0x20,&rate,1) && rate==0x37 && bus.read(0x23,&range,1) && range==0x80;
  }
  bool sample(float& x,float& y,float& z) {
    uint8_t bytes[6];
    if(!bus.read(0xa8,bytes,6)) return false;
    x=float(int16_t(uint16_t(bytes[0]) | uint16_t(bytes[1])<<8))/16000;
    y=float(int16_t(uint16_t(bytes[2]) | uint16_t(bytes[3])<<8))/16000;
    z=float(int16_t(uint16_t(bytes[4]) | uint16_t(bytes[5])<<8))/16000;
    return true;
  }
};
}
