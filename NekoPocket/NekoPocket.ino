#include <TFT_eSPI.h>
#include <Seeed_FS.h>
#include <LIS3DHTR.h>
#include "SD/Seeed_SD.h"
#include "Game.h"
#include "Save.h"
#include "Render.h"
#include "Tilt.h"
#include "Audio.h"
#include "Backlight.h"
#include "DisplayIdle.h"

TFT_eSPI lcd;
TFT_eSprite screen(&lcd);
neko::Pet pet;
neko::View view;
LIS3DHTR<TwoWire> accelerometer;
neko::Tilt tilt;
neko::Audio audio;
neko::Backlight backlight;
neko::HoldButton upButton;
neko::DisplayIdle displayIdle;
uint8_t brightnessStep=0;
const uint8_t brightnessLevels[]={100,60,30,10};
char brightnessMessage[32];
const uint8_t pins[] = {WIO_KEY_C,WIO_KEY_B,WIO_KEY_A,WIO_5S_LEFT,WIO_5S_RIGHT,WIO_5S_PRESS,WIO_5S_DOWN,WIO_5S_UP};
neko::Button keys[7];
const char* slots[] = {"/neko-pocket-0.sav","/neko-pocket-1.sav"};
uint32_t sequence=0, tickAt=0, frameAt=0, saveAt=0, messageAt=0, happyAt=0, actionAt=0;
uint32_t gameAt=0, dropAt=0;
uint32_t tiltAt=0, calibrationAt=0;
int activeSlot=-1;
bool storageLocked=false, ready=false;
char scoreMessage[64];

void TC1_Handler() { backlight.interrupt(); }

bool readSave(int slot, neko::Save& s) {
  File f=SD.open(slots[slot],FILE_READ);
  if(!f) return false;
  bool ok=f.size()==sizeof(s) && f.read(&s,sizeof(s))==sizeof(s);
  f.close(); return ok && neko::valid(s);
}
void say(const char* message, bool happy=false) {
  view.message=message; messageAt=millis(); view.happy=happy; happyAt=millis();
}
void dimScreen() {
  brightnessStep=(brightnessStep+1)%4;
  backlight.setBrightness(brightnessLevels[brightnessStep]);
  snprintf(brightnessMessage,sizeof(brightnessMessage),"LCD %u%%",backlight.brightness());
  say(brightnessMessage);
}
void loadPet() {
  view.sd=SD.begin(SDCARD_SS_PIN,SDCARD_SPI,4000000UL);
  if(!view.sd) { say("SDなし：保存はできません"); return; }
  neko::Save a,b;
  bool va=readSave(0,a), vb=readSave(1,b);
  if(va || vb) {
    activeSlot=vb && (!va || neko::newer(b.sequence,a.sequence)) ? 1 : 0;
    const neko::Save& s=activeSlot ? b : a; pet=s.pet; sequence=s.sequence;
    say("おかえりにゃ！");
  } else if(SD.exists(slots[0]) || SD.exists(slots[1])) {
    // Preserve unrecognised/corrupt saves for recovery; never erase them automatically.
    storageLocked=true; view.saveError=true; say("保存データを確認してね");
  } else say("はじめましてにゃ！");
}
bool savePet() {
  if(!view.sd || storageLocked) return false;
  view.saving=true;
  if(!displayIdle.asleep) { neko::render(screen,pet,view); screen.pushSprite(0,0); }
  int next=activeSlot==0 ? 1 : 0;
  neko::Save s; s.sequence=sequence+1; s.pet=pet; s.crc=neko::checksum(s);
  File f=SD.open(slots[next],FILE_WRITE);
  bool ok=false;
  if(f) { ok=f.write(reinterpret_cast<const uint8_t*>(&s),sizeof(s))==sizeof(s); f.flush(); f.close(); }
  neko::Save check;
  ok=ok && readSave(next,check) && check.sequence==s.sequence;
  if(ok) { activeSlot=next; sequence=s.sequence; }
  view.saving=false; view.saveError=!ok; saveAt=millis();
  return ok;
}
void finishGame() {
  view.game=false; pet.played(view.score);
  snprintf(scoreMessage,sizeof(scoreMessage),"%d匹！たのしかったにゃ",view.score);
  say(scoreMessage,true);
  audio.play(neko::Sound::Finish,millis());
  savePet();
}
void act(int key, uint32_t now) {
  if(key==7) {
    audio.toggle(); view.sound=audio.enabled;
    if(audio.enabled) audio.play(neko::Sound::Start,now);
    say(audio.enabled ? "音あり：上で音を切る" : "音なし：上で音を出す");
    return;
  }
  if(view.game) {
    if(key==5 && view.tilt) { tilt.reset(); view.tiltPhase=0; calibrationAt=now; }
    if(key==3 && !view.tilt && view.lane>0) --view.lane;
    if(key==4 && !view.tilt && view.lane<2) ++view.lane;
    if(key==1) finishGame();
    return;
  }
  if(key==6) {
    if(!view.sd) say("SDを挿して再起動してね");
    else say(savePet() ? "保存できたにゃ！" : "保存できませんでした");
    return;
  }
  if(!neko::elapsed(now,actionAt,700)) return;
  actionAt=now;
  if(key==0) {
    if(pet.feed()) { say("もぐもぐ。おいしいにゃ！",true); audio.play(neko::Sound::Feed,now); }
    else say(pet.sleeping ? "すやすや。あとでね" : "もうおなかいっぱいにゃ");
  }
  if(key==1) {
    if(pet.canPlay()) {
      view.game=true; view.score=0; view.lane=1; view.target=random(3); view.drop=0;
      view.remaining=12; gameAt=dropAt=now;
      view.tilt=bool(accelerometer); view.tiltPhase=view.tilt ? tilt.phase : 2;
      calibrationAt=now;
      audio.play(neko::Sound::Start,now);
    } else say(pet.sleeping ? "すやすや。あとでね" : "すこしねむりたいにゃ");
  }
  if(key==2) { pet.sleep(); say(pet.sleeping ? "おやすみにゃ…" : "おはようにゃ！"); audio.play(pet.sleeping ? neko::Sound::Sleep : neko::Sound::Wake,now); savePet(); }
  if(key==5) { if(pet.pet()) { say("なでなで。ごろごろ…",true); audio.play(neko::Sound::Pet,now); } else say("すやすや。いいゆめ"); }
}
void handleInput(uint32_t now) {
  bool pressed[7], anyDown=false;
  for(int i=0;i<7;++i) {
    pressed[i]=keys[i].update(digitalRead(pins[i])==LOW,now);
    anyDown=anyDown || keys[i].stable;
  }
  neko::Press up=upButton.update(digitalRead(pins[7])==LOW,now);
  anyDown=anyDown || upButton.button.stable;
  bool wasAsleep=displayIdle.asleep;
  bool allowActions=displayIdle.update(now,anyDown);
  if(wasAsleep!=displayIdle.asleep) {
    if(displayIdle.asleep) backlight.setBrightness(0);
    else {
      neko::render(screen,pet,view); screen.pushSprite(0,0);
      backlight.setBrightness(brightnessLevels[brightnessStep]);
    }
  }
  if(!allowActions) return;
  for(int i=0;i<7;++i) if(pressed[i]) act(i,now);
  if(up==neko::Press::Tap) act(7,now);
  if(up==neko::Press::Hold) dimScreen();
}
void diagnostics() {
  if(!Serial.available()) return;
  char cmd=Serial.read();
  if(cmd=='S') {
    Serial.print("{\"game\":\"wiogotchi-v1\",\"seconds\":"); Serial.print(pet.seconds);
    Serial.print(",\"stage\":"); Serial.print(pet.stage());
    Serial.print(",\"sd\":"); Serial.print(view.sd ? "true" : "false");
    Serial.print(",\"saveError\":"); Serial.print(view.saveError ? "true" : "false");
    Serial.print(",\"brightness\":"); Serial.print(backlight.brightness());
    Serial.print(",\"displayAsleep\":"); Serial.print(displayIdle.asleep ? "true" : "false");
    Serial.print(",\"idleMs\":"); Serial.print(uint32_t(millis()-displayIdle.lastActivity));
    Serial.print(",\"care\":"); Serial.print(pet.care);
    Serial.print(",\"sound\":"); Serial.print(audio.enabled ? "true" : "false");
    Serial.print(",\"frame\":"); Serial.print(view.frame); Serial.println("}");
  }
  if(cmd=='P') {
    Serial.print("P6\n320 240\n255\n");
    uint8_t row[320*3];
    for(int y=0;y<240;++y) {
      for(int x=0;x<320;++x) {
        uint16_t color=screen.readPixel(x,y);
        row[x*3]=((color>>11)&31)*255/31; row[x*3+1]=((color>>5)&63)*255/63; row[x*3+2]=(color&31)*255/31;
      }
      Serial.write(row,sizeof(row));
    }
  }
}
void setup() {
  Serial.begin(115200);
  audio.begin();
  for(auto pin:pins) pinMode(pin,INPUT_PULLUP);
  lcd.begin(); lcd.setRotation(3);
  backlight.begin();
  screen.setColorDepth(8);
  ready=screen.createSprite(320,240)!=nullptr;
  if(!ready) { lcd.fillScreen(TFT_BLACK); lcd.setTextColor(TFT_WHITE); lcd.drawString("Not enough memory",10,100,2); return; }
  randomSeed(analogRead(WIO_LIGHT) ^ micros());
  accelerometer.begin(Wire1);
  if(accelerometer) {
    accelerometer.setOutputDataRate(LIS3DHTR_DATARATE_25HZ);
    accelerometer.setFullScaleRange(LIS3DHTR_RANGE_2G);
  }
  loadPet();
  tickAt=frameAt=saveAt=millis();
  displayIdle.begin(tickAt);
  actionAt=millis()-700;
  neko::render(screen,pet,view); screen.pushSprite(0,0);
}
void loop() {
  if(!ready) { delay(100); return; }
  uint32_t now=millis();
  audio.update(now);
  handleInput(now);
  while(neko::elapsed(now,tickAt,1000)) {
    tickAt+=1000; uint8_t stage=pet.stage(); pet.tick();
    if(stage!=pet.stage()) { say("おおきくなったにゃ！",true); audio.play(neko::Sound::Grow,now); }
  }
  if(view.game) {
    if(view.tilt && neko::elapsed(now,tiltAt,40)) {
      tiltAt=now;
      bool calibrated=tilt.phase==2;
      bool ok=tilt.update(accelerometer.getAccelerationX(),accelerometer.getAccelerationY());
      view.tiltPhase=tilt.phase;
      if(!ok) view.tilt=false;
      if(!calibrated && tilt.phase==2) { gameAt=dropAt=now; audio.play(neko::Sound::Start,now); }
      if(tilt.phase==2) view.lane=tilt.lane;
    }
    if(view.tilt && tilt.phase<2) {
      gameAt=dropAt=now;
      if(neko::elapsed(now,calibrationAt,12000)) { view.tilt=false; say("左右スイッチでも遊べるよ"); }
    }
    uint32_t duration=now-gameAt;
    view.remaining=12-duration/1000;
    if(duration>=12000) finishGame();
    else {
      view.drop=(now-dropAt)*100/1100;
      if(neko::elapsed(now,dropAt,1100)) {
        if(view.lane==view.target) { ++view.score; audio.play(neko::Sound::Catch,now); }
        view.target=random(3); dropAt=now; view.drop=0;
      }
    }
  }
  if(view.happy && neko::elapsed(now,happyAt,2000)) view.happy=false;
  if(!view.game && neko::elapsed(now,messageAt,5500)) {
    const char* controls=pet.seconds%12<6 ? "中央なでる 下保存 上音" : "上1秒：あかるさ";
    view.message=pet.sleeping ? "すやすや…" : pet.food<30 ? "おなかがすいたにゃ" : pet.energy<20 ? "ねむくなってきたにゃ" : controls;
  }
  if(view.sd && !view.game && neko::elapsed(now,saveAt,15000)) savePet();
  if(neko::elapsed(now,frameAt,80)) {
    frameAt=now; ++view.frame;
    if(!displayIdle.asleep) { neko::render(screen,pet,view); screen.pushSprite(0,0); }
  }
  diagnostics();
  delay(2);
}
