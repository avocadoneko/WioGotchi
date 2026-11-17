// Maintenance firmware only. No lifecycle advancement or automatic saving.
// Build with -I<repository>/Gopher and the normal pinned Arduino libraries.
#include <TFT_eSPI.h>
#include <Seeed_Arduino_FS.h>
#include "Hardware.h"
#include "Development.h"
using namespace gopher;
FlashBackend bank;
Model candidate;
Clock savedClock;
TFT_eSPI lcd;
bool flashOk=false,sdOk=false;
uint8_t transfer[512];
constexpr uint32_t RestoreMagic=0x52535436;

bool receive(void* data,size_t count) {
  uint8_t* bytes=static_cast<uint8_t*>(data); uint32_t started=millis(); size_t at=0;
  while(at<count && uint32_t(millis()-started)<10000) {
    if(Serial.available()) bytes[at++]=uint8_t(Serial.read()); else delay(1);
  }
  return at==count;
}
void status() {
  Serial.print("{\"recovery\":true,\"flashOk\":"); Serial.print(flashOk ? "true" : "false");
  Serial.print(",\"sdOk\":"); Serial.print(sdOk ? "true" : "false");
  Serial.print(",\"clock\":"); Serial.print(savedClock.now());
  Serial.print(",\"modelBytes\":"); Serial.print(sizeof(candidate)); Serial.println("}");
}
void dumpFlash() {
  if(!flashOk) { Serial.println("ERROR FLASH"); return; }
  const uint32_t count=16*JournalSlotSize;
  Serial.print("DATA "); Serial.println(count);
  for(uint32_t at=0;at<count;at+=sizeof(transfer)) {
    if(!bank.read(ReviewSaveBase+at,transfer,sizeof(transfer))) { Serial.println("ERROR READ"); return; }
    Serial.write(transfer,sizeof(transfer));
  }
  Serial.println("END");
}
void dumpSd(unsigned index) {
  if(!sdOk) { Serial.println("MISSING"); return; }
  uint64_t id=deviceIdentity(); char path[64];
  snprintf(path,sizeof(path),"/WIOGOTCH/%08lx/%08lx/%c%u.SAV",(unsigned long)(id>>32),(unsigned long)id,index<8 ? 'N' : 'T',index%8);
  auto file=SD.open(path,"r");
  if(!file || file.isDirectory() || file.size()>JournalSlotSize) { Serial.println("MISSING"); return; }
  uint32_t count=file.size(); Serial.print("DATA "); Serial.println(count);
  for(uint32_t at=0;at<count;) {
    size_t part=count-at<sizeof(transfer) ? count-at : sizeof(transfer);
    if(file.read(transfer,part)!=part) { file.close(); Serial.println("ERROR READ"); return; }
    Serial.write(transfer,part); at+=part;
  }
  file.close(); Serial.println("END");
}
void restore() {
  uint32_t header[3];
  if(!receive(header,sizeof(header)) || header[0]!=RestoreMagic || header[1]!=sizeof(candidate)
    || !receive(&candidate,sizeof(candidate)) || header[2]!=~crcUpdate(0xffffffff,&candidate,sizeof(candidate))
    || !candidate.valid() || !validClock(candidate.now) || candidate.id!=deviceIdentity() || !candidate.alive()) {
    Serial.println("{\"restored\":false,\"reason\":\"invalid payload\"}"); return;
  }
  // Change the RTC before allowing the restored save to boot in the game.
  savedClock.set(candidate.now);
  uint32_t clock=savedClock.now(); bool clockOk=clock>=candidate.now && clock-candidate.now<=2;
  Journal<FlashBackend> journal(bank,NormalSaveBase);
  bool ok=flashOk && clockOk && journal.save(candidate);
  Serial.print("{\"restored\":"); Serial.print(ok ? "true" : "false");
  Serial.print(",\"clockOk\":"); Serial.print(clockOk ? "true" : "false");
  Serial.print(",\"revision\":"); Serial.print(journal.revision());
  Serial.print(",\"error\":"); Serial.print(unsigned(journal.error())); Serial.println("}");
  if(ok) { lcd.fillScreen(TFT_NAVY); lcd.drawString("Save restored",20,80,2); lcd.drawString("Waiting for game firmware",20,120,2); }
}
void setup() {
  Serial.begin(115200); lcd.begin(); lcd.setRotation(3);
  pinMode(LCD_BACKLIGHT,OUTPUT); digitalWrite(LCD_BACKLIGHT,HIGH);
  lcd.fillScreen(TFT_NAVY); lcd.setTextColor(TFT_WHITE,TFT_NAVY);
  lcd.drawString("Save recovery",20,80,2); lcd.drawString("Do not unplug",20,120,2);
  flashOk=bank.begin(); savedClock.begin();
  pinMode(SDCARD_DET_PIN,INPUT_PULLUP); sdOk=SD.begin(SDCARD_SS_PIN,SDCARD_SPI,4000000UL);
}
void loop() {
  if(Serial.available()) {
    char command=Serial.read();
    if(command=='S') status();
    else if(command=='F') dumpFlash();
    else if(command>='a' && command<='p') dumpSd(unsigned(command-'a'));
    else if(command=='W') restore();
  }
  delay(2);
}
