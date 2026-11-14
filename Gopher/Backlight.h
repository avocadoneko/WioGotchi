#pragma once
#include <Arduino.h>

namespace gopher {
// LCD_BACKLIGHT (PC05) has no analogWrite PWM output. Use TC1 interrupts
// for ~1.2 kHz PWM, independently of tone(), which owns TC0 on SAMD51.
class Backlight {
  volatile uint8_t percent=100;
public:
  uint8_t brightness() const { return percent; }
  void begin() {
    pinMode(LCD_BACKLIGHT,OUTPUT);
    digitalWrite(LCD_BACKLIGHT,HIGH);
    NVIC_DisableIRQ(TC1_IRQn);
    MCLK->APBAMASK.bit.TC1_=1;
    // TC0 and TC1 share a clock channel; keep tone()'s GCLK0 source.
    GCLK->PCHCTRL[TC1_GCLK_ID].reg=GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while(!GCLK->PCHCTRL[TC1_GCLK_ID].bit.CHEN);
    TC1->COUNT8.CTRLA.reg=TC_CTRLA_SWRST;
    while(TC1->COUNT8.SYNCBUSY.bit.SWRST || TC1->COUNT8.CTRLA.bit.SWRST);
    TC1->COUNT8.CTRLA.reg=TC_CTRLA_MODE_COUNT8 | TC_CTRLA_PRESCALER_DIV1024;
    TC1->COUNT8.WAVE.reg=TC_WAVE_WAVEGEN_NPWM;
    TC1->COUNT8.PER.reg=99;
    TC1->COUNT8.CC[0].reg=percent;
    while(TC1->COUNT8.SYNCBUSY.reg);
    TC1->COUNT8.INTFLAG.reg=TC_INTFLAG_OVF | TC_INTFLAG_MC0;
    TC1->COUNT8.INTENSET.reg=TC_INTENSET_OVF | TC_INTENSET_MC0;
    NVIC_ClearPendingIRQ(TC1_IRQn);
    NVIC_SetPriority(TC1_IRQn,4);
    TC1->COUNT8.CTRLA.bit.ENABLE=1;
    while(TC1->COUNT8.SYNCBUSY.bit.ENABLE);
    NVIC_EnableIRQ(TC1_IRQn);
  }
  void setBrightness(uint8_t value) {
    NVIC_DisableIRQ(TC1_IRQn);
    percent=value>100 ? 100 : value;
    TC1->COUNT8.CC[0].reg=percent;
    while(TC1->COUNT8.SYNCBUSY.bit.CC0);
    TC1->COUNT8.INTFLAG.reg=TC_INTFLAG_OVF | TC_INTFLAG_MC0;
    NVIC_ClearPendingIRQ(TC1_IRQn);
    digitalWrite(LCD_BACKLIGHT,percent ? HIGH : LOW);
    NVIC_EnableIRQ(TC1_IRQn);
  }
  void interrupt() {
    uint8_t flags=TC1->COUNT8.INTFLAG.reg;
    TC1->COUNT8.INTFLAG.reg=flags;
    if(flags & TC_INTFLAG_OVF) digitalWrite(LCD_BACKLIGHT,percent ? HIGH : LOW);
    if((flags & TC_INTFLAG_MC0) && percent<100) digitalWrite(LCD_BACKLIGHT,LOW);
  }
};
}
