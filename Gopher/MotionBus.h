#pragma once
#include <Arduino.h>
namespace gopher {
// The board's Wire.begin()/SERCOM waits have no deadline. Use the internal
// sensor's dedicated pins with bounded, open-drain transfers so an interrupted
// transaction cannot prevent either boot or the game loop from completing.
class MotionBus {
  static void low(unsigned pin) { digitalWrite(pin,LOW); pinMode(pin,OUTPUT); }
  static void release(unsigned pin) { pinMode(pin,INPUT_PULLUP); }
  static void pause() { delayMicroseconds(5); }
  static bool highClock() {
    release(PIN_WIRE1_SCL); uint32_t since=micros();
    while(!digitalRead(PIN_WIRE1_SCL)) if(uint32_t(micros()-since)>=2000) return false;
    pause(); return true;
  }
  static bool start() {
    release(PIN_WIRE1_SDA);
    if(!highClock() || !digitalRead(PIN_WIRE1_SDA)) return false;
    low(PIN_WIRE1_SDA); pause(); low(PIN_WIRE1_SCL); pause(); return true;
  }
  static bool stop() {
    low(PIN_WIRE1_SDA); pause(); bool ok=highClock();
    release(PIN_WIRE1_SDA); pause(); return ok;
  }
  static bool send(uint8_t value) {
    for(unsigned bit=0;bit<8;++bit,value<<=1) {
      if(value&0x80) release(PIN_WIRE1_SDA); else low(PIN_WIRE1_SDA);
      pause(); if(!highClock()) return false; low(PIN_WIRE1_SCL); pause();
    }
    release(PIN_WIRE1_SDA); pause(); if(!highClock()) return false;
    bool ack=!digitalRead(PIN_WIRE1_SDA); low(PIN_WIRE1_SCL); pause(); return ack;
  }
  static bool receive(uint8_t& value,bool last) {
    value=0; release(PIN_WIRE1_SDA);
    for(unsigned bit=0;bit<8;++bit) {
      if(!highClock()) return false;
      value=uint8_t((value<<1) | unsigned(digitalRead(PIN_WIRE1_SDA)!=0));
      low(PIN_WIRE1_SCL); pause();
    }
    if(last) release(PIN_WIRE1_SDA); else low(PIN_WIRE1_SDA);
    pause(); if(!highClock()) return false;
    low(PIN_WIRE1_SCL); pause(); release(PIN_WIRE1_SDA); return true;
  }
public:
  bool recover() {
    release(PIN_WIRE1_SDA);
    for(unsigned i=0;i<9;++i) { low(PIN_WIRE1_SCL); pause(); if(!highClock()) { release(PIN_WIRE1_SDA); return false; } }
    low(PIN_WIRE1_SCL); return stop() && digitalRead(PIN_WIRE1_SDA);
  }
  bool write(uint8_t reg,uint8_t value) {
    bool ok=start() && send(0x30) && send(reg) && send(value);
    bool stopped=stop(); return ok && stopped;
  }
  bool read(uint8_t reg,uint8_t* bytes,unsigned count) {
    bool ok=count && start() && send(0x30) && send(reg) && start() && send(0x31);
    for(unsigned i=0;ok && i<count;++i) ok=receive(bytes[i],i+1==count);
    bool stopped=stop(); return ok && stopped;
  }
};
}
