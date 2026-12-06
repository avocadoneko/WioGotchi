#include <TFT_eSPI.h>
#include "Accelerometer.h"
#include "MotionBus.h"
#include "Hardware.h"
#include "SdBackup.h"
#include "Bluetooth.h"
#include "Render.h"
#include "Backlight.h"
#include "Audio.h"
#include "Orientation.h"
#include "RotationAnimation.h"

using namespace gopher;
TFT_eSPI lcd;
TFT_eSprite screen(&lcd);
uint8_t* screenPixels=nullptr;
Orientation orientation;
Model model;
Ui ui;
Social social;
Activity activity;
Clock gameClock;
FlashBackend primaryFlash;
Journal<FlashBackend> journal(primaryFlash,QuickLifecycle ? ReviewSaveBase : NormalSaveBase);
SdBackup sdBackup;
Bluetooth radio;
Accelerometer<MotionBus> accelerometer;
Backlight backlight;
Audio audio;
DisplayIdle idle;
Button keys[4];
CenterButton center;
const uint8_t pins[]={WIO_5S_LEFT,WIO_5S_RIGHT,WIO_5S_UP,WIO_5S_DOWN};
const Key actions[]={Key::Left,Key::Right,Key::Up,Key::Down};
uint32_t frameAt=0,sensorAt=0,ambientAt=0,saveAt=0,beatAt=0;
uint32_t sensorRetryAt=0;
uint32_t rotationActivityAt=0;
uint32_t observedGeneration=0;
Stage advertisedStage=Stage::Waiting;
bool ready=false,storageReady=false,restoredFromSave=false;

void TC1_Handler() { backlight.interrupt(); }

void present(uint32_t ms) {
  if(orientation.turning) {
    RotationFrame frame(orientation.progress(ms),orientation.inverted);
    uint8_t row[RotationFrame::Width];
    lcd.startWrite();
    for(int y=0;y<RotationFrame::Height;++y) {
      frame.row(screenPixels,y,row); lcd.pushImage(0,y,RotationFrame::Width,1,row);
    }
    lcd.endWrite();
  } else {
    render(screen,model,ui,social,activity,ms); screen.pushSprite(0,0);
  }
}
float gameTilt() { return orientation.horizontal(balanceTilt(ui.sensors.motion)); }

void backupStatus() {
  ui.sdAvailable=sdBackup.mounted(); ui.sdBackupOk=sdBackup.ok(); ui.sdBackupError=sdBackup.failed();
}
void saveGame() {
  ui.saveError=!storageReady || !journal.save(model);
  sdBackup.save(model); backupStatus();
  if(!ui.saveError) ui.dirty=false;
  saveAt=millis();
}
void finishDebug(float accuracy,uint32_t ms,bool timedOut=false) {
  activity.finishDebug(model,accuracy,ms,timedOut);
  if(model.settings.sound) audio.play(activity.result ? Sound::Catch : Sound::Miss,ms);
  ui.dirty=true;
}
void finishBalance(uint32_t ms,bool eligible) {
  activity.finishBalance(model,ms,eligible);
  if(activity.balanceCleared && model.settings.sound) audio.play(Sound::Clear,ms);
  ui.dirty=true;
}
void runActivity(uint32_t ms) {
  if(activity.round==Round::None) return;
  if(orientation.turning && (activity.game() || activity.debugging())) {
    uint32_t paused=uint32_t(ms-rotationActivityAt); rotationActivityAt=ms;
    activity.started+=paused; activity.updated=ms;
    activity.flies.started+=paused; activity.breath.loud=false;
    return;
  }
  if(activity.round==Round::CatchResult) {
    if(!model.canSocialize()) { activity=Activity(); ui.home(); }
    return;
  }
  if(activity.counting()) {
    if((activity.round==Round::BalanceCountdown || activity.round==Round::CatchCountdown) && ui.sensorOk && elapsed(ms,activity.started,2500)) { activity.center+=gameTilt(); ++activity.samples; }
    if(activity.round==Round::DebugCountdown) activity.breath.calibrate(microphoneEnvelope());
    if(elapsed(ms,activity.started,3000)) {
      bool debugging=activity.round==Round::DebugCountdown;
      bool catching=activity.round==Round::CatchCountdown;
      if(debugging && model.startDebug()!=Result::Ok) { activity=Activity(); ui.home(); return; }
      // Reserve the retry time before the attempt so a reboot cannot retry it.
      if(debugging) { saveGame(); ms=millis(); }
      if(!debugging && activity.samples) activity.center/=activity.samples;
      activity.round=debugging ? Round::Debug : catching ? Round::Catch : Round::Balance; activity.started=activity.updated=ms;
    }
  } else if(activity.round==Round::Catch) {
    if(!ui.sensorOk || !model.canSocialize() || social.phase!=VisitPhase::Idle) {
      activity.finishCatch(model,ms); ui.dirty=true; saveGame(); activity=Activity(); ui.home(); return;
    }
    float dt=float(uint32_t(ms-activity.updated))/1000; activity.updated=ms;
    uint32_t previous=activity.letters.score;
    activity.letters.update((gameTilt()-activity.center)*1.8f,dt);
    if(activity.letters.failed) {
      activity.finishCatch(model,ms); ui.dirty=true; saveGame();
      if(model.settings.sound) audio.play(activity.catchRecord ? Sound::Clear : Sound::Miss,millis());
    } else if(previous!=activity.letters.score && model.settings.sound) {
      audio.play(activity.letters.mask ? Sound::Catch : Sound::Finish,ms);
    }
  } else if(activity.round==Round::Balance) {
    if(!ui.sensorOk || !model.canSocialize()) { finishBalance(ms,false); return; }
    float dt=float(uint32_t(ms-activity.updated))/1000; activity.updated=ms;
    activity.balance.update((gameTilt()-activity.center)*1.8f,dt);
    if(activity.balance.done()) finishBalance(ms,true);
  } else if(activity.round==Round::Debug) {
    bool timedOut=elapsed(ms,activity.started,10000);
    if(!model.alive() || model.sleeping() || timedOut) { finishDebug(0,ms,timedOut); return; }
    if(activity.breath.sample(microphoneEnvelope(),ms)) finishDebug(activity.flies.accuracy(model.pet.bugs,activity.breath.loudSince),ms);
  } else if(elapsed(ms,activity.started,activity.duration())) { activity=Activity(); ui.home(); }
}
void handleIntent(uint32_t ms) {
  Intent intent=ui.intent; ui.intent=Intent::None;
  if(intent==Intent::None) return;
  if(intent==Intent::Radio) {
    if(!social.enabled && social.phase!=VisitPhase::Idle) { radio.send(social.packet(model,MessageKind::Leave)); social.end(model); }
    bool requested=social.enabled;
    social.enabled=radio.setEnabled(requested,model);
    if(requested && !social.enabled) {
      ui.scanning=false;
      if(ui.page==Page::Peers) ui.scanFailed=true;
      else ui.say("つうしん できないよ",ms);
    }
    if(ui.page==Page::Peers && social.enabled) intent=Intent::Scan;
  }
  if(intent==Intent::Scan) {
    ui.scanning=radio.beginScan(model.id,ms);
    ui.scanFailed=!ui.scanning;
  } else if(intent==Intent::Invite) {
    if(!radio.connect(ui.chosenPeer) || !radio.send(social.packet(model,MessageKind::Invite))) {
      social.end(model); radio.disconnect(); radio.advertise(model); ui.home(); ui.say("つながらなかったよ",ms);
    }
  } else if(intent==Intent::Accept) radio.send(social.packet(model,MessageKind::Accept));
  else if(intent==Intent::Reject || intent==Intent::Leave) {
    radio.send(social.packet(model,intent==Intent::Reject ? MessageKind::Reject : MessageKind::Leave));
    social.end(model); radio.disconnect(); radio.advertise(model); ui.home(); ui.dirty=true;
  }
}
void updateScan(uint32_t ms) {
  if(ui.page!=Page::Peers) {
    radio.cancelScan();
    ui.scanning=false;
    return;
  }
  if(!ui.scanning) return;
  ScanResult result=radio.pollScan(ui.peers,ui.peerCount,ms);
  if(result==ScanResult::Pending) return;
  ui.scanning=false;
  ui.scanFailed=result==ScanResult::Failed;
}
void updateSocial(uint32_t ms) {
  if(!social.enabled) return;
  VisitPhase old=social.phase;
  Message incoming;
  while(radio.receive(incoming)) {
    if(incoming.kind==MessageKind::Invite && activity.round!=Round::None) continue;
    bool previouslyIdle=social.phase==VisitPhase::Idle;
    if(!social.receive(model,incoming)) continue;
    if(incoming.kind==MessageKind::Accept) radio.send(social.packet(model,MessageKind::Ready));
    if(previouslyIdle && social.phase==VisitPhase::Incoming) { ui.openVisitDialog(Page::Incoming); idle.notify(ms); }
  }
  Message goodbye=social.packet(model,MessageKind::Leave);
  bool recorded=social.recorded;
  social.tick(model);
  if(!recorded && social.recorded) ui.dirty=true;
  if(radio.lost() && social.phase!=VisitPhase::Idle) {
    if(social.phase==VisitPhase::Outgoing) ui.say("つながらなかったよ",ms);
    social.end(model);
  }
  if(old!=VisitPhase::Idle && social.phase==VisitPhase::Idle) { radio.send(goodbye); radio.disconnect(); radio.advertise(model); ui.home(); ui.dirty=true; }
  if(social.phase!=VisitPhase::Idle && radio.linked() && elapsed(ms,beatAt,1000)) { beatAt=ms; radio.send(social.packet(model,MessageKind::Beat)); }
  ui.syncVisit(social);
  if(advertisedStage!=model.pet.stage || observedGeneration!=model.generation) {
    advertisedStage=model.pet.stage; observedGeneration=model.generation; radio.advertise(model);
  }
}
void input(uint32_t ms) {
  static Page centerPage=Page::Home;
  if(centerPage!=ui.page) center.cancel();
  centerPage=ui.page;
  CenterAction centerAction=center.update(digitalRead(WIO_5S_PRESS)==LOW,ms,ui.canGoBack(model,social));
  bool presses[4],down=center.down();
  for(unsigned i=0;i<4;++i) {
    presses[i]=keys[i].update(digitalRead(pins[i])==LOW,ms,ui.page==Page::Clock);
    down|=keys[i].stable || keys[i].raw;
  }
  bool wasAsleep=idle.asleep;
  if(activity.catchActive()) idle.notify(ms);
  bool allow=idle.update(ms,down,model.settings.autoOff && model.settings.configured && !ui.clockRequired && !activity.catchActive());
  bool orientationAllows=orientation.allowInput(down);
  allow=allow && orientationAllows;
  if(wasAsleep && !idle.asleep) {
    if(activity.round==Round::CatchResult) activity=Activity();
    if(ui.clockRequired) ui.openClock(model,ui.clock.timestamp());
    else { ui.home(); model.discoverEgg(); }
  }
  bool pressed=false;
  for(unsigned i=0;i<4;++i) if(presses[i]) {
    Key action=actions[orientation.direction(i)];
    bool enabled=ui.keyEnabled(action,social);
    pressed|=allow && enabled;
    if(allow && enabled) ui.key(action,model,social,activity,ms);
  }
  if(!allow || centerPage!=ui.page) center.cancel();
  else if(centerAction!=CenterAction::None) {
    Key action=centerAction==CenterAction::Back ? Key::Back : Key::Confirm;
    if(ui.keyEnabled(action,social)) { pressed=true; ui.key(action,model,social,activity,ms); }
  }
  audio.enabled=model.settings.sound;
  if(pressed) audio.play(Sound::Click,ms);
}
void notifications(uint32_t ms) {
  if(ui.clockRequired || model.sleeping() || social.phase!=VisitPhase::Idle || activity.round!=Round::None || !model.settings.configured || ui.page==Page::Sprites) return;
  uint8_t events=model.takeEvents();
  if((events&Found) && (!model.alive() || model.pet.bugs)) {
    model.pendingEvents|=Found; events&=uint8_t(~Found);
  }
  if(!events) return;
  if(idle.asleep) ui.home();
  idle.notify(ms); ui.dirty=true;
  if(events&(Evolved|Hatched)) { activity.start(Round::Evolution,ms); ui.page=Page::Activity; }
  if(events&Died) { activity=Activity(); ui.home(); }
  if(events&Found) {
    if(events&(Evolved|Hatched|Died)) model.pendingEvents|=Found;
    else {
      ui.home();
      ui.foundItem=model.souvenirs.last; ui.foundCount=model.souvenirs.unannounced; ui.foundAt=ms;
      model.souvenirs.unannounced=0;
    }
  }
  if(model.settings.sound && audibleEvent(events)) audio.play(events&Died ? Sound::Sleep : events&(Evolved|Hatched) ? Sound::Grow : events&Found ? Sound::Catch : Sound::Start,ms);
}
void updateRoomMotion(uint32_t ms) {
  bool visible=ui.page==Page::Home || ui.page==Page::Status;
  bool finding=ui.foundCount && !elapsed(ms,ui.foundAt,4000);
  ui.roomMotion.update(model,ms,!visible || finding || idle.asleep || activity.round!=Round::None || social.phase!=VisitPhase::Idle);
}
void diagnostics() {
  if(!Serial.available()) return;
  char command=Serial.read();
#ifdef GOPHER_HARDWARE_TEST
  // Exercise the normal UI paths from the two-device hardware test harness.
  if(command>='0' && command<='5') {
    Key key=Key(command-'0');
    uint32_t ms=millis();
    idle.notify(ms);
    if(ui.keyEnabled(key,social)) ui.key(key,model,social,activity,ms);
  }
#endif
  if(command=='G') {
    bool granted=!ui.clockRequired && activity.round==Round::None && adminGrantSouvenirs(model);
    if(granted) { ui.dirty=true; saveGame(); }
    Serial.print("{\"souvenirsGranted\":"); Serial.print(granted ? "true" : "false"); Serial.println("}");
  }
  // Explicit owner maintenance; the admin screens themselves remain read-only.
  if(command=='M') {
    bool cleared=!ui.clockRequired && activity.round==Round::None && adminClearMovement(model);
    if(cleared) {
      ui.sensors.motion.resetActivity(); ui.sensors.motion.takeActivityMinutes();
      ui.dirty=true; saveGame();
    }
    Serial.print("{\"movementCleared\":"); Serial.print(cleared ? "true" : "false"); Serial.println("}");
  }
  if(command=='S') {
    Serial.print("{\"game\":\"gopher-v2\",\"stage\":"); Serial.print(unsigned(model.pet.stage));
    Serial.print(",\"generation\":"); Serial.print(model.generation);
    Serial.print(",\"quickLifecycle\":"); Serial.print(QuickLifecycle ? "true" : "false");
    Serial.print(",\"form\":"); Serial.print(unsigned(model.pet.form));
    Serial.print(",\"clock\":"); Serial.print(model.now);
    Serial.print(",\"clockNeedsInput\":"); Serial.print(ui.clockRequired ? "true" : "false");
    Serial.print(",\"health\":"); Serial.print(model.pet.health);
    Serial.print(",\"food\":"); Serial.print(model.pet.food);
    Serial.print(",\"joy\":"); Serial.print(model.pet.joy);
    Serial.print(",\"poop\":"); Serial.print(model.pet.poop);
    Serial.print(",\"schema\":"); Serial.print(model.schema);
    Serial.print(",\"catchBest\":"); Serial.print(model.catchBest);
    Serial.print(",\"page\":"); Serial.print(unsigned(ui.page));
    Serial.print(",\"scanning\":"); Serial.print(ui.scanning ? "true" : "false");
    Serial.print(",\"scanFailed\":"); Serial.print(ui.scanFailed ? "true" : "false");
    Serial.print(",\"peerCount\":"); Serial.print(ui.peerCount);
    Serial.print(",\"radioStackFreeBytes\":"); Serial.print(radio.stackHeadroom());
    Serial.print(",\"radioLink\":\""); Serial.print(radio.linkStatus()); Serial.print('"');
    Serial.print(",\"radioOperation\":\""); Serial.print(radio.operation()); Serial.print('"');
    Serial.print(",\"radioFailureStep\":"); Serial.print(radio.failureStep());
    Serial.print(",\"radioScanCause\":"); Serial.print(radio.scanCause());
    Serial.print(",\"radioConnection\":"); Serial.print(radio.connectionId());
    Serial.print(",\"radioClient\":"); Serial.print(radio.clientId());
    Serial.print(",\"radioConnected\":"); Serial.print(radio.isConnected() ? "true" : "false");
    Serial.print(",\"radioEnabled\":"); Serial.print(social.enabled ? "true" : "false");
    Serial.print(",\"visitPhase\":"); Serial.print(unsigned(social.phase));
    Serial.print(",\"round\":"); Serial.print(unsigned(activity.round));
    Serial.print(",\"catchScore\":"); Serial.print(activity.letters.score);
    Serial.print(",\"catchPlayer\":"); Serial.print(activity.letters.player,2);
    Serial.print(",\"bugs\":"); Serial.print(model.pet.bugs);
    Serial.print(",\"illnessRiskMinutes\":"); Serial.print(model.pet.risk);
    Serial.print(",\"bugGrowthMinutes\":"); Serial.print(model.pet.bugMinutes);
    Serial.print(",\"displayAsleep\":"); Serial.print(idle.asleep ? "true" : "false");
    Serial.print(",\"displayInverted\":"); Serial.print(orientation.inverted ? "true" : "false");
    Serial.print(",\"displayRotating\":"); Serial.print(orientation.turning ? "true" : "false");
    Serial.print(",\"brightness\":"); Serial.print(backlight.brightness());
    Serial.print(",\"storageOk\":"); Serial.print(storageReady && !ui.saveError ? "true" : "false");
    Serial.print(",\"flashReady\":"); Serial.print(storageReady ? "true" : "false");
    Serial.print(",\"restoredFromSave\":"); Serial.print(restoredFromSave ? "true" : "false");
    Serial.print(",\"saveError\":"); Serial.print(unsigned(journal.error()));
    Serial.print(",\"flashError\":"); Serial.print(primaryFlash.error());
    Serial.print(",\"saveRegion\":"); Serial.print(journal.region());
    Serial.print(",\"sdMounted\":"); Serial.print(sdBackup.mounted() ? "true" : "false");
    Serial.print(",\"sdBackupOk\":"); Serial.print(sdBackup.ok() ? "true" : "false");
    Serial.print(",\"restoredFromSD\":"); Serial.print(sdBackup.restored ? "true" : "false");
    Serial.print(",\"sdError\":"); Serial.print(sdBackup.error());
    Serial.print(",\"sdRevision\":"); Serial.print(sdBackup.revision());
    Serial.print(",\"sdDirectory\":\""); Serial.print(sdBackup.directory()); Serial.print('"');
    Serial.print(",\"sensorOk\":"); Serial.print(ui.sensorOk ? "true" : "false");
    Serial.print(",\"accelX\":"); Serial.print(ui.sensors.motion.x,4);
    Serial.print(",\"accelY\":"); Serial.print(ui.sensors.motion.y,4);
    Serial.print(",\"accelZ\":"); Serial.print(ui.sensors.motion.z,4);
    Serial.print(",\"motionDelta\":"); Serial.print(ui.sensors.motion.delta,4);
    Serial.print(",\"motionSamples\":"); Serial.print(ui.sensors.motion.movingSamples);
    Serial.print(",\"lastMotionSamples\":"); Serial.print(ui.sensors.motion.lastMinuteSamples);
    Serial.print(",\"lastMinuteMoving\":"); Serial.print(ui.sensors.motion.lastMinuteMoving ? "true" : "false");
    Serial.print(",\"continuousMotionMillis\":"); Serial.print(ui.sensors.motion.activityMillis);
    Serial.print(",\"movementMinutes\":[");
    for(unsigned i=0;i<4;++i) { if(i) Serial.print(','); Serial.print(model.pet.traits.movement[i]); }
    Serial.print(']');
    Serial.print(",\"lightRaw\":"); Serial.print(ui.sensors.lightRaw);
    Serial.print(",\"soundRaw\":"); Serial.print(ui.sensors.soundRaw);
    Serial.print(",\"lightLevel\":"); Serial.print(Sensors::percent(ui.sensors.lightLevel));
    Serial.print(",\"soundLevel\":"); Serial.print(Sensors::percent(ui.sensors.soundLevel));
    Serial.print(",\"roomX\":"); Serial.print(ui.roomMotion.x);
    Serial.print(",\"roomY\":"); Serial.print(ui.roomMotion.feet);
    Serial.print(",\"roomMoving\":"); Serial.print(ui.roomMotion.walking ? "true" : "false");
    Serial.print(",\"adminEnabled\":"); Serial.print(adminEnabled(model) ? "true" : "false");
    Serial.print(",\"souvenirCounts\":[");
    for(unsigned i=0;i<SouvenirCount;++i) { if(i) Serial.print(','); Serial.print(model.souvenirs.counts[i]); }
    Serial.print("],\"souvenirDisplay\":[");
    for(unsigned i=0;i<SouvenirSlots;++i) { if(i) Serial.print(','); Serial.print(model.souvenirs.displayed[i]); }
    Serial.print("],\"souvenirWalked\":"); Serial.print(model.souvenirs.walked);
    Serial.print(",\"souvenirTarget\":"); Serial.print(model.souvenirs.target);
    Serial.print(",\"souvenirsToday\":"); Serial.print(model.souvenirs.today);
    Serial.print(",\"frame\":"); Serial.print(ui.frame); Serial.println("}");
  }
  if(QuickLifecycle && command>='0' && command<='9') {
    ui.page=Page::Sprites; ui.cursor=command-'0'; ui.field=0;
    idle.notify(millis()); frameAt=millis()-80;
  }
  if(QuickLifecycle && command=='J' && ui.page==Page::Sprites) {
    ui.field=(ui.field+1)%5; idle.notify(millis()); frameAt=millis()-80;
  }
  if(QuickLifecycle && (command=='C' || (command=='N' && ui.page==Page::Credits))) {
    ui.cursor=command=='C' ? 0 : (ui.cursor+1)%int(CreditsPages); ui.page=Page::Credits;
    idle.notify(millis()); frameAt=millis()-80;
  }
  if(QuickLifecycle && command=='X') {
    ui.home(); ui.boot(model); idle.notify(millis()); frameAt=millis()-80;
  }
  if(QuickLifecycle && command=='W') saveGame();
  if(QuickLifecycle && command=='R') {
    uint32_t born=model.pet.born,since=model.pet.since;
    restartLifeStage(model,model.now,NormalTimings);
    Journal<FlashBackend> normalSave(primaryFlash,NormalSaveBase);
    bool copied=storageReady && normalSave.save(model);
    model.pet.born=born; model.pet.since=since;
    Serial.print("{\"normalCopyOk\":"); Serial.print(copied ? "true" : "false");
    Serial.print(",\"generation\":"); Serial.print(model.generation);
    Serial.print(",\"saveError\":"); Serial.print(unsigned(normalSave.error())); Serial.println("}");
  }
  if(command=='P') {
    Serial.print("P6\n320 240\n255\n"); uint8_t row[320*3];
    for(int y=0;y<240;++y) {
      for(int x=0;x<320;++x) { uint16_t color=screen.readPixel(x,y); row[x*3]=((color>>11)&31)*255/31; row[x*3+1]=((color>>5)&63)*255/63; row[x*3+2]=(color&31)*255/31; }
      Serial.write(row,sizeof(row));
    }
  }
}
void setup() {
  Serial.begin(115200); analogReadResolution(12); pinMode(WIO_MIC,INPUT); pinMode(WIO_LIGHT,INPUT);
  for(auto pin:pins) pinMode(pin,INPUT_PULLUP);
  pinMode(WIO_5S_PRESS,INPUT_PULLUP);
  lcd.begin(); lcd.setRotation(orientation.lcdRotation()); backlight.begin(); audio.begin();
  screen.setColorDepth(8); screenPixels=static_cast<uint8_t*>(screen.createSprite(320,240)); ready=screenPixels!=nullptr;
  if(!ready) { lcd.fillScreen(TFT_BLACK); lcd.setTextColor(TFT_WHITE); lcd.drawString("Not enough memory",10,100,2); return; }
  storageReady=primaryFlash.begin();
  bool loaded=storageReady && journal.load(model);
  sdBackup.begin(deviceIdentity(),QuickLifecycle,millis());
  if(!loaded) loaded=sdBackup.load(model);
  if(!loaded && storageReady && QuickLifecycle) {
    Journal<FlashBackend> normalSave(primaryFlash,NormalSaveBase);
    loaded=normalSave.load(model);
  }
  restoredFromSave=loaded; backupStatus();
  if(!loaded) model.reset();
  uint32_t now=gameClock.begin(loaded ? model.now : 0);
  if(!loaded) model.begin(now,analogRead(WIO_LIGHT)^micros(),deviceIdentity());
  // Restart only the current review interval; normal restarts keep elapsed age.
  if(QuickLifecycle && loaded) restartLifeStage(model,now,ReviewTimings);
  if(loaded && gameClock.resumed) model.advance(now,false,false,activeTimings());
  ui.sensorOk=accelerometer.begin();
  ui.boot(model,!loaded || !gameClock.resumed,now); ui.dirty=true; idle.begin(millis()); saveAt=millis();
  if(model.settings.configured && !ui.clockRequired) model.discoverEgg();
  updateRoomMotion(millis());
  present(millis());
}
void loop() {
  if(!ready) { delay(100); return; }
  uint32_t ms=millis();
  audio.enabled=model.settings.sound; audio.update(ms);
  if(!audio.enabled) audio.stop();
  if(ui.finishStatus(ms)) frameAt=ms-80;
  input(ms);
  if(activity.locksOrientation()) orientation.hold();
  if(ui.clockApply) {
    uint32_t target=ui.clock.timestamp(); model.setClock(target,activeTimings()); gameClock.set(target);
    ui.clockApply=ui.clockRequired=false; ui.dirty=true; ui.sensors.motion.minute();
  }
  if(elapsed(ms,sensorAt,40)) {
    sensorAt=ms;
    if(ui.sensorOk) {
      float x,y,z;
      if(accelerometer.sample(x,y,z)) {
        bool wasTurning=orientation.turning;
        orientation.sample(x,y,z,ms,activity.locksOrientation());
        if(!wasTurning && orientation.turning) rotationActivityAt=ms;
        bool measuring=!activity.game() && !activity.debugging();
        bool growing=!ui.clockRequired && model.alive() && !model.sleeping() && social.phase!=VisitPhase::Visiting;
        ui.sensors.sampleMotion(x,y,z,measuring,ms,growing);
      } else { ui.sensorOk=false; sensorRetryAt=ms; ui.sensors.motion.resetActivity(); orientation.resetCandidate(); }
    } else if(elapsed(ms,sensorRetryAt,5000)) { sensorRetryAt=ms; ui.sensorOk=accelerometer.begin(); }
  }
  if(elapsed(ms,ambientAt,200)) {
    ambientAt=ms; ui.sensors.sampleAmbient(analogRead(WIO_LIGHT),unsigned(microphoneEnvelope()));
  }
  uint32_t now=gameClock.now();
  bool moving=!ui.clockRequired && now/60!=model.now/60 ? ui.sensors.motion.minute() : false;
  unsigned activeMinutes=ui.sensors.motion.takeActivityMinutes();
  if(!ui.clockRequired) {
    model.advance(now,moving,social.phase==VisitPhase::Visiting,activeTimings());
    model.recordActivity(activeMinutes,social.phase==VisitPhase::Visiting);
    if(activeMinutes && model.alive() && !model.sleeping() && social.phase!=VisitPhase::Visiting) {
      model.collectSouvenirs(activeMinutes); ui.dirty=true;
    }
  }
  if(!idle.asleep && ui.page==Page::Home && model.settings.configured) model.discoverEgg();
  runActivity(ms); handleIntent(ms); updateSocial(ms); notifications(ms); updateScan(ms);
  uint8_t brightness=idle.asleep ? 0 : model.settings.brightness;
  if(backlight.brightness()!=brightness) backlight.setBrightness(brightness);
  sdBackup.poll(ms,activity.round==Round::None && !orientation.turning); backupStatus(); ms=millis();
  bool canSave=!orientation.turning && (activity.round==Round::None || activity.round==Round::CatchCountdown || activity.round==Round::CatchResult);
  if(!ui.clockRequired && (ui.dirty || sdBackup.needed() || elapsed(ms,saveAt,300000)) && canSave && elapsed(ms,saveAt,ui.saveError ? 30000 : 1000)) saveGame();
  if(orientation.finish(ms,idle.asleep)) {
    lcd.setRotation(orientation.lcdRotation()); activity.center=-activity.center; frameAt=ms-80;
  }
  if(elapsed(ms,frameAt,orientation.turning || ui.statusSliding(ms) || ui.menuSliding(ms) ? 33 : 80)) {
    frameAt=ms; ++ui.frame; updateRoomMotion(ms); if(!idle.asleep) present(ms);
  }
  diagnostics(); delay(2);
}
