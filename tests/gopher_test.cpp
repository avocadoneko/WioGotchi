#include "../Gopher/Ui.h"
#include "../Gopher/Journal.h"
#include "../Gopher/FileSlots.h"
#include "../Gopher/Accelerometer.h"
#include "../Gopher/PeerScan.h"
#include "file_store.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace gopher;
static Model baby(uint32_t hour=8) {
  Model m; m.begin(20000*Day+hour*Hour,12345,1); m.settings.configured=1;
  m.pet.stage=Stage::Baby; m.pet.born=m.now; return m;
}
static void careDay(Model& m,unsigned days) {
  uint32_t end=m.now+days*Day;
  while(m.now<end && m.alive()) {
    if(!m.sleeping()) {
      m.care(Care::Meal); m.care(Care::Clean); m.care(Care::Pet); m.played(BalanceGoalMillis);
    }
    m.advance(m.now+Hour,true);
  }
}
struct MemoryFlash {
  std::vector<uint8_t> bytes=std::vector<uint8_t>(8*32768,255);
  int writesLeft=-1;
  bool read(uint32_t at,void* data,size_t n) { if(at+n>bytes.size()) return false; memcpy(data,bytes.data()+at,n); return true; }
  bool erase(uint32_t at,size_t n) { if(at+n>bytes.size()) return false; memset(bytes.data()+at,255,n); return true; }
  bool write(uint32_t at,const void* data,size_t n) {
    if(writesLeft==0) return false;
    if(writesLeft>0) --writesLeft;
    if(at+n>bytes.size()) return false;
    const uint8_t* p=static_cast<const uint8_t*>(data);
    for(size_t i=0;i<n;++i) bytes[at+i]&=p[i]; return true;
  }
};
struct SensorRegisters {
  static uint8_t registers[256];
  static bool connected;
  bool recover() { return connected; }
  bool write(uint8_t reg,uint8_t value) { registers[reg]=value; return connected; }
  bool read(uint8_t reg,uint8_t* bytes,unsigned count) {
    if(!connected) return false;
    for(unsigned i=0;i<count;++i) bytes[i]=registers[(reg&0x7f)+i];
    return true;
  }
};
uint8_t SensorRegisters::registers[256]={};
bool SensorRegisters::connected=true;
static void testPeerAdvertisements() {
  DiscoveredPeers peers;
  const uint64_t self=123, firstId=0x123456789abcdef0ULL;
  PeerAddress first; first.bytes[0]=1;
  auto advertisement=[](uint64_t id) {
    std::vector<uint8_t> bytes={2,1,6,25,0xff,0xff,0xff,'G','P',2};
    for(unsigned i=0;i<8;++i) bytes.push_back(uint8_t(id>>(8*i)));
    bytes.insert(bytes.end(),{uint8_t(Stage::Adult),uint8_t(Form::Happy),4,'g','o','p','h','e','r','0','1'});
    return bytes;
  };
  auto report=[&](const PeerAddress& address,const std::vector<uint8_t>& packet) {
    peers.report(self,address,packet.data(),packet.size());
  };
  report(first,advertisement(self));
  report(first,{3,3,0x0f,0x18});
  auto truncated=advertisement(firstId); truncated.pop_back();
  report(first,truncated);
  auto oversized=advertisement(firstId); oversized.resize(32);
  report(first,oversized);
  assert(peers.count==0);

  report(first,advertisement(firstId));
  assert(peers.count==1 && peers.addresses[0]==first);
  const Profile& p=peers.profiles[0];
  assert(p.id==firstId && p.stage==Stage::Adult && p.form==Form::Happy && p.color==4);
  assert(!strcmp(p.name,"gopher01"));
  const std::vector<uint8_t> response={13,9,'g','o','p','h','e','r','0','1','l','o','n','g'};
  PeerAddress other=first; ++other.bytes[0];
  report(other,response);
  other=first; ++other.type;
  report(other,response);
  assert(!strcmp(p.name,"gopher01"));
  report(first,response);
  report(first,advertisement(firstId));
  assert(peers.count==1 && !strcmp(p.name,"gopher01long"));

  for(unsigned i=2;i<=9;++i) {
    other=PeerAddress(); other.bytes[0]=i;
    report(other,advertisement(i));
  }
  assert(peers.count==8);
  for(unsigned i=1;i<peers.count;++i)
    assert(peers.profiles[i].id==i+1 && peers.addresses[i].bytes[0]==i+1);
}
int main() {
  testPeerAdvertisements();
  {
    Accelerometer<SensorRegisters> sensor;
    assert(!sensor.begin());
    SensorRegisters::registers[0x0f]=0x33; assert(sensor.begin());
    assert(SensorRegisters::registers[0x20]==0x37 && SensorRegisters::registers[0x23]==0x80);
    const uint8_t samples[]={0x80,0x3e,0x80,0xc1,0x40,0x1f};
    memcpy(SensorRegisters::registers+0x28,samples,sizeof(samples));
    float x=0,y=0,z=0; assert(sensor.sample(x,y,z) && x==1 && y==-1 && z==0.5f);
    SensorRegisters::connected=false; assert(!sensor.begin() && !sensor.sample(x,y,z));
    assert(x==1 && y==-1 && z==0.5f); // A failed transfer never injects zero motion.
    SensorRegisters::connected=true; assert(sensor.begin());
  }
  {
    assert(level(-1)==0 && level(0)==0 && level(1)==1 && level(1250)==1 && level(1251)==2);
    assert(level(8750)==7 && level(8751)==8 && level(10000)==8 && level(20000)==8);
    assert(FlySwarm::accuracyAt({160,100})==1 && FlySwarm::accuracyAt({225,100})==0);
    assert(FlySwarm::accuracyAt({201,100})>=.35f && FlySwarm::accuracyAt({203,100})<.35f);
    assert(FlySwarm::accuracyAt({160,112})>.8f && FlySwarm::accuracyAt({160,114})<.8f);
    for(unsigned round=0;round<100;++round) {
      FlySwarm flies; flies.begin(round*173+0xffffe000u);
      FlyPoint initial[3]; bool moved[3]={},target[3]={};
      for(unsigned fly=0;fly<3;++fly) initial[fly]=flies.position(fly,flies.started);
      for(unsigned ms=0;ms<10000;ms+=20) {
        float best=0;
        for(unsigned fly=0;fly<3;++fly) {
          FlyPoint point=flies.position(fly,flies.started+ms);
          assert(point.x>=28 && point.x<=292 && point.y>=58 && point.y<=160);
          moved[fly]|=fabsf(point.x-initial[fly].x)>20 && fabsf(point.y-initial[fly].y)>10;
          target[fly]|=FlySwarm::accuracyAt(point)>=.35f;
          if(ms) {
            FlyPoint previous=flies.position(fly,flies.started+ms-20);
            assert(fabsf(point.x-previous.x)<12 && fabsf(point.y-previous.y)<8);
          }
          best=fmaxf(best,FlySwarm::accuracyAt(point));
        }
        assert(fabsf(flies.accuracy(3,flies.started+ms)-best)<.0001f);
      }
      for(unsigned fly=0;fly<3;++fly) assert(moved[fly] && target[fly]);
      assert(flies.accuracy(0,flies.started)==0);
      FlySwarm other; other.begin(flies.started+1);
      FlyPoint a=flies.position(0,flies.started),b=other.position(0,other.started);
      assert(a.x!=b.x || a.y!=b.y);
    }
    for(unsigned year=2024;year<=2063;++year) for(unsigned month=1;month<=12;++month) {
      ClockEditor editor; unsigned day=monthDays(year,month);
      uint32_t stamp=clockTimestamp(year,month,day,23,59);
      assert(validClock(stamp)); editor.begin(stamp);
      assert(editor.year==year && editor.month==month && editor.day==day && editor.hour==23 && editor.minute==59 && editor.timestamp()==stamp);
    }
    ClockEditor editor; editor.begin(clockTimestamp(2024,2,29)); editor.field=0; editor.adjust(1);
    assert(editor.year==2025 && editor.day==28);
    editor.begin(clockTimestamp(2026,1,31)); editor.field=1; editor.adjust(1);
    assert(editor.month==2 && editor.day==28);
    assert(!validClock(clockTimestamp(2023,12,31)) && !validClock(clockTimestamp(2064,1,1)));
    Model unopened; unopened.begin(clockTimestamp(2026,11,16),1,1);
    unopened.setClock(clockTimestamp(2063,12,31));
    assert(unopened.pet.stage==Stage::Egg && !unopened.pet.eggFound && unopened.lastMinute==unopened.now/60);
    Model m=baby(); m.pet.food=m.pet.joy=10000; uint32_t before=m.now;
    m.setClock(m.now+Hour); assert(m.pet.food==10000-42*60 && m.age()==Hour);
    m.pet.lastPlay=m.now-60; m.pet.lastCare[0]=m.now-30; m.pet.nextDebug=m.now+1800;
    m.friendCount=1; m.friends[0].lastEvolutionDay=m.now/Day;
    uint32_t age=m.age(),oldPlay=m.pet.lastPlay;
    m.setClock(m.now-Hour); assert(m.now==before && m.age()==age && m.pet.lastPlay==oldPlay-Hour);
    assert(m.pet.nextDebug==m.now+1800 && m.pet.lastCare[0]==m.now-30 && m.friends[0].lastEvolutionDay==m.now/Day);
    m.setClock(m.now+10*Day); assert(m.pet.stage==Stage::Angel && m.now==before+10*Day);
    Ui ui; Social social; Activity activity; m=baby();
    ui.boot(m,true,m.now); assert(ui.page==Page::Clock && ui.clockRequired && ui.clock.field==3);
    unsigned year=ui.clock.year,month=ui.clock.month,day=ui.clock.day,hour=ui.clock.hour;
    ui.key(Key::Up,m,social,activity,0);
    assert(ui.clock.hour==(hour+1)%24 && ui.clock.year==year && ui.clock.month==month && ui.clock.day==day);
    ui.key(Key::Back,m,social,activity,0); assert(ui.page==Page::Clock);
    ui.key(Key::Right,m,social,activity,1); assert(ui.clock.field==4);
    uint32_t entered=ui.clock.timestamp();
    ui.key(Key::Confirm,m,social,activity,2); assert(!ui.clockApply && ui.page==Page::Clock);
    ui.key(Key::Right,m,social,activity,2); assert(ui.clock.field==ClockEditor::ConfirmField);
    ui.key(Key::Up,m,social,activity,2); assert(ui.clock.timestamp()==entered);
    ui.key(Key::Confirm,m,social,activity,2);
    assert(ui.clockApply && ui.page==Page::Home && ui.clock.timestamp()==entered);
    ui=Ui(); ui.page=Page::Settings; ui.cursor=ClockSetting;
    ui.key(Key::Confirm,m,social,activity,3); assert(ui.page==Page::Clock && ui.clock.field==3);
    ui.key(Key::Back,m,social,activity,4); assert(ui.page==Page::Settings && !ui.clockApply);
    m.settings.configured=0; ui.boot(m,true,m.now); ui.openName(m);
    ui.name.selection=NameSelection::Confirm;
    ui.key(Key::Confirm,m,social,activity,5); assert(ui.page==Page::Clock && ui.clock.field==3);
    ui.key(Key::Right,m,social,activity,6); ui.key(Key::Right,m,social,activity,6);
    ui.key(Key::Confirm,m,social,activity,6); assert(ui.page==Page::SleepPromise && ui.clockApply);
  }
  {
    Model m=baby(); Ui ui; Social social; Activity activity;
    ui.openClock(m); ui.clock.field=4;
    unsigned minute=ui.clock.minute,presses=0,slow=0,fast=0;
    uint32_t original=m.now; Button up;
    for(uint32_t ms=0;ms<3000;ms+=10) {
      if(up.update(true,ms,ui.page==Page::Clock)) {
        ++presses;
        if(ms>=1000 && ms<2000) ++slow;
        if(ms>=2000) ++fast;
        ui.key(Key::Up,m,social,activity,ms);
      }
      if(ms<480) assert(presses==unsigned(ms>=30)); // tap first, then a deliberate hold
      assert(ui.page==Page::Clock && !ui.clockApply && m.now==original);
    }
    assert(slow>=5 && fast>slow && ui.clock.minute==(minute+presses)%60);
    assert(!up.update(false,3000,true) && !up.update(false,3030,true));
    assert(!up.update(true,3100,true) && up.update(true,3130,true));
    ui.key(Key::Back,m,social,activity,3140); assert(ui.page==Page::Settings);
    assert(!up.update(true,4000,false)); // leaving the clock cancels a held repeat
    ui.openClock(m);
    assert(!up.update(true,5000,true)); // entering while held must wait for a fresh press
    assert(!up.update(false,5010,true) && !up.update(false,5040,true));
    assert(!up.update(true,5100,true) && up.update(true,5130,true));
    Button wrap; uint32_t start=0xffffff00u;
    assert(!wrap.update(true,start,true) && wrap.update(true,start+30,true));
    assert(!wrap.update(true,start+479,true) && wrap.update(true,start+480,true));
    assert(!wrap.update(true,start+481,true)); // no burst after time wraps
  }
  {
    Model m=baby(); m.pet.food=9000; m.pet.joy=1000;
    int bond=m.pet.bond;
    assert(m.played(14999)==Result::Ok && m.pet.joy==1000 && m.pet.bond==bond && !m.pet.lastPlay && !m.pet.traits.plays);
    m.played(BalanceGoalMillis); assert(m.pet.joy==6000 && m.pet.lastPlay==m.now && m.pet.traits.plays==1);
    m.played(BalanceGoalMillis); assert(m.pet.joy==7000 && m.pet.traits.plays==1);
    uint32_t lastClear=m.pet.lastPlay;
    m.now+=60; m.played(1000); assert(m.pet.joy==7000 && m.pet.lastPlay==lastClear);
    m.now=lastClear+1800; m.played(BalanceGoalMillis); assert(m.pet.joy==10000 && m.pet.traits.plays==2);
    m=baby(); m.pet.joy=1000;
    Activity a; a.start(Round::Balance,1000); a.balance.seconds=9.5f; a.balance.fallen=true;
    a.finishBalance(m,11000); assert(!a.balanceCleared && a.result==6 && m.pet.joy==1000 && a.duration()==2200);
    a.start(Round::Balance,12000); a.balance.seconds=15;
    a.finishBalance(m,27000); assert(a.balanceCleared && a.balanceResult && !a.result && m.pet.joy==6000 && a.duration()==4000);
    int food=m.pet.food; a.finishBalance(m,27001); assert(m.pet.joy==6000 && m.pet.food==food);
    for(unsigned hop=0;hop<4;++hop) assert(a.balanceClearJump(27000+hop*480+240)==22);
    assert(!a.balanceClearJump(27000+1920));
    a.start(Round::Balance,28000); a.balance.seconds=15; a.finishBalance(m,43000,false);
    assert(!a.balanceCleared && m.pet.joy==6000);
    a.start(Round::BalanceCountdown,44000); assert(!a.balanceResult && !a.balanceCleared);
    Ui ui; Social social; ui.page=Page::Activity; a.start(Round::Balance,45000); a.balance.seconds=14.9f;
    ui.key(Key::Back,m,social,a,60000); assert(ui.page==Page::Games && ui.cursor==0 && m.pet.joy==6000);
    Balance edge; assert(edge.remaining()==15); edge.seconds=14.99f; edge.angle=.999f; edge.velocity=1;
    assert(edge.remaining()==1); edge.update(1,.01f); assert(edge.cleared() && !edge.remaining());
  }
  {
    auto walk=[](Motion& motion,uint32_t now,unsigned step,bool activityEligible=true) {
      motion.sample((step/10)%2 ? 0 : .25f,0,1,true,now,activityEligible);
    };
    Motion continuous; continuous.sample(0,0,1);
    for(unsigned step=0;step<1500;++step) walk(continuous,40+step*40,step);
    assert(continuous.activityMillis==59960 && !continuous.takeActivityMinutes());
    walk(continuous,60040,1500); assert(continuous.activityMillis==60000 && continuous.takeActivityMinutes()==1);
    assert(!continuous.takeActivityMinutes());
    for(unsigned step=1501;step<=3000;++step) walk(continuous,40+step*40,step);
    assert(continuous.takeActivityMinutes()==1);
    Motion gaps; gaps.sample(0,0,1); gaps.sample(.25f,0,1,true,100);
    gaps.sample(.25f,0,1,true,1600); assert(gaps.trackingActivity && gaps.activityMillis==1500);
    gaps.sample(.25f,0,1,true,1640); assert(!gaps.trackingActivity && !gaps.activityMillis);
    gaps.sample(0,0,1,true,2000); assert(gaps.trackingActivity && !gaps.activityMillis);
    Motion scattered; scattered.sample(0,0,1);
    for(unsigned step=0;step<200;++step) scattered.sample(step%2 ? 0 : .25f,0,1,true,40+step*4000);
    assert(scattered.minute() && !scattered.takeActivityMinutes() && !scattered.activityMillis);
    Motion shortBouts; shortBouts.sample(0,0,1);
    for(unsigned bout=0;bout<4;++bout) {
      for(unsigned step=0;step<750;++step) walk(shortBouts,40+bout*34000+step*40,step);
      shortBouts.sample(shortBouts.x,0,1,true,40+bout*34000+32000);
    }
    assert(!shortBouts.takeActivityMinutes());
    for(bool rawEligible:{false,true}) {
      Motion excluded; excluded.sample(0,0,1);
      for(unsigned step=0;step<2000;++step) excluded.sample(step%2 ? 0 : .25f,0,1,rawEligible,40+step*40,false);
      assert(!excluded.takeActivityMinutes() && !excluded.activityMillis);
      assert(excluded.minute()==rawEligible); // Sleep still measures disturbance; games do not.
    }
    Motion interrupted; interrupted.sample(0,0,1);
    for(unsigned step=0;step<750;++step) walk(interrupted,40+step*40,step);
    interrupted.sample(.25f,0,1,false,30040); assert(!interrupted.activityMillis);
    for(unsigned step=0;step<750;++step) walk(interrupted,31040+step*40,step);
    assert(!interrupted.takeActivityMinutes());
    Motion rollover; uint32_t start=0xffff8000u; rollover.sample(0,0,1,true,start);
    for(unsigned step=0;step<=1500;++step) walk(rollover,start+40+step*40,step);
    assert(rollover.activityMillis==60000 && rollover.takeActivityMinutes()==1);
    Motion stalled; stalled.sample(0,0,1); stalled.sample(.25f,0,1,true,40);
    stalled.sample(0,0,1,true,70000); assert(!stalled.activityMillis && !stalled.takeActivityMinutes());
    Model m=baby(); m.recordActivity(2); assert(m.pet.traits.movement[0]==2);
    m.now+=Day; m.recordActivity(1); assert(m.pet.traits.movement[1]==1);
    m.recordActivity(0xffffffffu); assert(m.pet.traits.movement[1]==65535);
    m.pet.stage=Stage::Adult; m.recordActivity(1); assert(m.pet.traits.movement[1]==65535);
    unsigned eligibleDragons=0,unhealthyDragons=0,oneDayDragons=0;
    for(unsigned seed=1;seed<=10000;++seed) {
      m.randomState=seed*2654435761u; m.pet.traits.awake=1000; m.pet.traits.healthy=500;
      m.pet.traits.movement[0]=m.pet.traits.movement[1]=1;
      eligibleDragons+=m.evolve()==Form::Dragon;
      m.randomState=seed*2654435761u; m.pet.traits.healthy=499;
      unhealthyDragons+=m.evolve()==Form::Dragon;
      m.randomState=seed*2654435761u; m.pet.traits.healthy=500; m.pet.traits.movement[1]=0;
      oneDayDragons+=m.evolve()==Form::Dragon;
    }
    assert(eligibleDragons>1000 && eligibleDragons<1400);
    assert(unhealthyDragons>200 && unhealthyDragons<400 && oneDayDragons==unhealthyDragons);
    for(unsigned seed=1;seed<=300;++seed) {
      Model single=baby(),spread=baby();
      single.randomState=spread.randomState=seed*1234567;
      single.pet.bond=spread.pet.bond=8000;
      single.pet.traits.awake=spread.pet.traits.awake=1000;
      single.pet.traits.movement[0]=30;
      spread.pet.traits.movement[0]=spread.pet.traits.movement[1]=15;
      assert(single.evolve()==spread.evolve()); // Yaruki rewards duration, without a daily 15-minute bonus.
    }
  }
  {
    Motion motion; motion.sample(0,0,1);
    for(unsigned i=0;i<100;++i) motion.sample(0.01f*(i%2),0,1);
    assert(!motion.minute() && !motion.lastMinuteMoving && !motion.lastMinuteSamples);
    for(unsigned i=0;i<24;++i) motion.sample(i%2 ? 0 : 0.25f,0,1);
    assert(motion.movingSamples==24 && !motion.minute() && motion.lastMinuteSamples==24);
    for(unsigned i=0;i<25;++i) motion.sample(i%2 ? 0 : 0.25f,0,1);
    assert(motion.minute() && motion.lastMinuteMoving && motion.lastMinuteSamples==25 && !motion.movingSamples);
    motion.sample(NAN,0,1); assert(isfinite(motion.x) && isfinite(motion.delta));
    for(unsigned i=0;i<100;++i) motion.sample(i%2 ? 0 : 0.5f,0,1,false);
    assert(!motion.minute());
    motion.sample(0,0,1); assert(!motion.movingSamples); // No jump after a game.
    motion.movingSamples=65535; motion.sample(0.5f,0,1); assert(motion.movingSamples==65535);
    Sensors sensors; sensors.sampleMotion(0,0,1); assert(!sensors.motionLevel);
    sensors.sampleMotion(0.5f,0,1); assert(Sensors::percent(sensors.motionLevel)==100);
    sensors.sampleAmbient(4095,4095); assert(sensors.lightLevel==100 && sensors.soundLevel==100);
    for(unsigned i=0;i<40;++i) { sensors.sampleAmbient(0,0); sensors.sampleMotion(0.5f,0,1); }
    assert(Sensors::percent(sensors.lightLevel)==0 && Sensors::percent(sensors.soundLevel)==0 && Sensors::percent(sensors.motionLevel)==0);
    sensors.sampleAmbient(99999,99999); assert(sensors.lightRaw==4095 && sensors.soundRaw==4095);
    Sensors quiet; quiet.sampleMotion(0,0,1);
    for(unsigned i=0;i<100;++i) quiet.sampleMotion(i%2 ? .02f : 0,0,1);
    assert(quiet.motionLevel==0 && !quiet.motion.minute());
    quiet.sampleMotion(.25f,0,1); assert(quiet.motionLevel>=20 && quiet.motion.movingSamples==1);
    Model m=baby(); m.pet.food=m.pet.joy=10000;
    unsigned day=unsigned((m.now-m.pet.born)/Day);
    m.advance(m.now+Minute,true); assert(!m.pet.traits.movement[day]);
    m.recordActivity(1); assert(m.pet.traits.movement[day]==1);
    m.advance(m.now+Minute,false); assert(m.pet.traits.movement[day]==1);
    m.advance(m.now+Minute,true,true); assert(m.pet.traits.movement[day]==1);
    m.recordActivity(1,true); assert(m.pet.traits.movement[day]==1);
    m.now=m.now/Day*Day+23*Hour; m.lastMinute=m.now/Minute;
    m.advance(m.now+Minute,true); assert(m.pet.traits.movement[day]==1 && m.pet.sleepMoving==1);
    m.recordActivity(1); assert(m.pet.traits.movement[day]==1);
    Ui ui; Social social; Activity activity;
    ui.page=Page::Settings; ui.cursor=SensorsSetting;
    ui.key(Key::Confirm,m,social,activity,0); assert(ui.page==Page::Sensors && !ui.field && !ui.dirty);
    ui.key(Key::Confirm,m,social,activity,1); assert(ui.field==1 && !ui.dirty);
    ui.key(Key::Left,m,social,activity,2); assert(!ui.field);
    ui.key(Key::Back,m,social,activity,3); assert(ui.page==Page::Settings && ui.cursor==SensorsSetting);
    ui.key(Key::Confirm,m,social,activity,4);
    for(unsigned i=0;i<3;++i) ui.key(Key::Back,m,social,activity,5+i);
    assert(ui.page==Page::Home && activity.round==Round::None && !ui.dirty);
  }
  {
    for(unsigned minutes:{0u,5u,10u,20u,29u}) {
      Model saved=baby(); uint32_t attempted=saved.now;
      saved.schema=3; saved.pet.nextDebug=attempted+30*Minute; saved.now+=minutes*Minute;
      uint32_t born=saved.pet.born;
      assert(saved.restoreSave() && saved.schema==7 && saved.pet.nextDebug==attempted+DebugCooldown);
      assert(saved.pet.born==born && saved.generation==1 && saved.restoreSave() && saved.pet.nextDebug==attempted+DebugCooldown);
      saved.pet.bugs=3;
      assert(saved.startDebug()==(minutes<10 ? Result::Cooldown : Result::Ok));
    }
    Model m=baby(); m.pet.bugs=3; Activity round;
    round.start(Round::Debug,1000); round.finishDebug(m,0,1500);
    assert(round.round==Round::Result && !round.result && !round.debugTimedOut && round.duration()==2800);
    assert(m.pet.bugs==3 && m.pet.nextDebug==m.now+DebugCooldown);
    round.finishDebug(m,1,1501); assert(m.pet.bugs==3 && !round.result);
    m.now+=DebugCooldown; assert(m.startDebug()==Result::Ok);
    round.start(Round::Debug,2000); round.finishDebug(m,1,12000,true);
    assert(round.debugTimedOut && !round.result && m.pet.bugs==3 && m.pet.nextDebug==m.now+DebugCooldown);
    m.now+=DebugCooldown; round.start(Round::Debug,13000); round.finishDebug(m,.6f,14000);
    assert(round.result==1 && !round.debugTimedOut && m.pet.bugs==2);
    for(unsigned form=0;form<9;++form) {
      Model ill=baby(); ill.pet.bugs=3;
      if(form) { ill.pet.stage=Stage::Adult; ill.pet.form=Form(form-1); }
      RoomMotion resting; resting.update(ill,0); uint32_t state=resting.randomState;
      RoomPose expected=sickPose(ill.pet.stage);
      for(uint32_t ms=80;ms<12000;ms+=80) {
        resting.update(ill,ms); RoomPose actual=resting.pose(ill.pet.stage,ms/80,false);
        assert(!actual.walking && actual.x==expected.x && actual.y==expected.y && actual.scale==expected.scale);
        assert(state==resting.randomState);
      }
      ill.pet.bugs=0; bool walking=false;
      for(uint32_t ms=12000;ms<18000;ms+=80) { resting.update(ill,ms); walking|=resting.walking; }
      assert(walking);
    }
  }
  {
    Model m=baby(); m.pet.food=m.pet.joy=10000;
    uint32_t state=m.randomState; RoomMotion room;
    float leftmost=160,rightmost=160; bool moved=false,rested=false;
    for(uint32_t ms=0;ms<90000;ms+=80) {
      float previous=room.x; room.update(m,ms);
      RoomPose pose=room.pose(m.pet.stage,ms/80);
      assert(pose.x>=0 && pose.x+roomExtent(m.pet.stage)<=320 && pose.y>=0 && pose.y+roomExtent(m.pet.stage)<=212);
      assert(fabsf(room.x-previous)<4);
      leftmost=fminf(leftmost,room.x); rightmost=fmaxf(rightmost,room.x);
      moved|=room.walking; rested|=ms>2000 && !room.walking;
    }
    assert(moved && rested && rightmost-leftmost>100 && m.randomState==state && !m.pet.traits.movement[0]);
    float x=room.x,y=room.feet;
    room.update(m,100000,true); room.update(m,110000,true);
    assert(room.x==x && room.feet==y && !room.walking);
    m.pet.health=1000; room.update(m,110080); assert(room.x==x && !room.walking);
    m.pet.health=10000; m.now=m.now/Day*Day+23*Hour; room.update(m,110160);
    assert(!room.walking && room.pose(Stage::Baby,0).scale==sleepingPose(Stage::Baby).scale);
    m.now+=8*Hour; x=room.x; room.update(m,110240);
    assert(room.x==fmaxf(x,float(roomExtent(m.pet.stage)/2+6)) && !room.walking);
    for(unsigned form=0;form<8;++form) {
      Model adult=baby(); adult.pet.stage=Stage::Adult; adult.pet.form=Form(form); RoomMotion grown;
      for(uint32_t ms=0;ms<30000;ms+=80) {
        grown.update(adult,ms); RoomPose pose=grown.pose(Stage::Adult,ms/80);
        assert(pose.scale==sleepingPose(Stage::Adult).scale && pose.x>=0 && pose.x+roomExtent(Stage::Adult)<=320 && pose.y>=0 && pose.y+roomExtent(Stage::Adult)<=212);
      }
    }
    Ui ui; Social social; Activity activity; m.now=m.now/Day*Day+8*Hour;
    ui.roomMotion=room; RoomPose before=ui.roomMotion.pose(Stage::Baby,0);
    ui.key(Key::Down,m,social,activity,120000); RoomPose after=ui.roomMotion.pose(Stage::Baby,0);
    assert(ui.page==Page::Status && before.x==after.x && before.y==after.y && before.scale==after.scale);
  }
  {
    Model m=baby(); m.pet.food=m.pet.joy=10000;
    m.advance(m.now+10*Minute); uint8_t events=m.takeEvents();
    assert((events&Pooped) && !(events&Need) && !audibleEvent(events));
    DisplayIdle idle; idle.begin(0); idle.update(60000,false); assert(idle.asleep);
    if(events) idle.notify(60001); assert(!idle.asleep);
    m.care(Care::Clean); m.advance(m.now+Minute); m.takeEvents();
    m.pet.food=4000; m.advance(m.now+Minute); events=m.takeEvents();
    assert(!events);
    m.pet.bugs=1; m.advance(m.now+Minute); events=m.takeEvents();
    assert((events&Need) && audibleEvent(events));
    m.advance(m.now+Minute); assert(!m.takeEvents());
    m.pet.health=2400; m.advance(m.now+Minute); events=m.takeEvents();
    assert((events&Danger) && audibleEvent(events));
    m.advance(m.now+Minute); assert(!m.takeEvents());
    assert(audibleEvent(Pooped|Danger) && audibleEvent(Evolved) && audibleEvent(Hatched) && audibleEvent(Died));
  }
  {
    for(unsigned low=1;low<=3;++low) {
      Model m=baby(); m.pet.food=(low&1) ? 5000 : 10000; m.pet.joy=(low&2) ? 5000 : 10000;
      m.advance(m.now+Minute); assert(!m.takeEvents());
      m.advance(m.now+Minute); assert(!m.takeEvents());
      // Do not replay the old shared alert after loading a pre-update save.
      m.pendingEvents=Need; assert(!m.takeEvents());
      m.pendingEvents=Need|Danger; assert(m.takeEvents()==Danger);
    }
    Model hungry=baby(); hungry.pet.food=2000; hungry.pet.joy=10000;
    hungry.advance(hungry.now+Minute);
    assert(hungry.pet.health<10000 && hungry.pet.risk==1 && !hungry.takeEvents());
  }
  {
    Model m=baby(); Ui ui; Social s; Activity a;
    const int up[]={0,1,2,0,1,2};
    const int down[][6]={{3,4,5,3,4,5},{3,4,5,3,4,5}};
    for(MenuTab tab:{MenuTab::Care,MenuTab::Other}) {
      ui.openMenu(tab);
      for(unsigned i=0;i<menuCount(m,tab);++i) {
        ui.openMenu(tab); ui.cursor=int(i); ui.key(Key::Up,m,s,a,0);
        assert(ui.cursor==up[i] && ui.backSelected(m,s)==(i<3));
        ui.openMenu(tab); ui.cursor=int(i); ui.key(Key::Down,m,s,a,1);
        assert(ui.cursor==down[unsigned(tab)][i]);
        assert(ui.page==Page::Menu && a.round==Round::None && !ui.dirty);
      }
    }
    ui.openMenu(MenuTab::Other); ui.cursor=2; ui.key(Key::Down,m,s,a,2);
    assert(ui.cursor==5); // Both tabs have a complete six-item grid.
    m.pet.stage=Stage::Angel; ui.cursor=2; ui.key(Key::Down,m,s,a,3);
    assert(ui.cursor==5); // The sixth item is present during farewell.
    ui.key(Key::Up,m,s,a,4); assert(ui.cursor==2);
    m.pet.stage=Stage::Baby; ui.openMenu(MenuTab::Care);
    ui.key(Key::Down,m,s,a,5); assert(ui.cursor==3);
    ui.key(Key::Confirm,m,s,a,6);
    assert(a.round==Round::Pet && ui.page==Page::Activity && m.pet.bond>0);
  }
  {
    Model m=baby(); assert(m.pet.food==4000 && m.pet.joy==4000);
    m.advance(m.now+9*Minute); assert(!m.pet.poop && m.pet.food==4000-9*42 && m.pet.joy==m.pet.food);
    m.advance(m.now+Minute); assert(m.pet.poop==1);
    m.advance(m.now+30*Minute); assert(m.pet.poop==4 && m.pet.poopSince==10);
    assert(m.care(Care::Clean)==Result::Ok && !m.pet.poop);
    m.pet.poop=255; m.advance(m.now+10*Minute);
    assert(m.pet.poop==256 && m.valid());
    m.die(Cause::Age); m.nextGeneration();
    assert(!m.pet.poop && m.pet.food==4000 && m.pet.joy==4000);
    Model adult=baby(); adult.pet.stage=Stage::Adult; adult.pet.born-=3*Day;
    adult.advance(adult.now+29*Minute); assert(!adult.pet.poop && adult.pet.food==4000-29*28);
    adult.advance(adult.now+Minute); assert(adult.pet.poop==1 && adult.pet.joy==adult.pet.food);
    Model asleep=baby(22); asleep.advance(asleep.now+5*Minute);
    asleep.now=asleep.now/Day*Day+23*Hour; asleep.lastMinute=asleep.now/Minute;
    asleep.advance(asleep.now+8*Hour-Minute); assert(!asleep.pet.poop && asleep.pet.awake==5);
    asleep.advance(asleep.now+5*Minute); assert(asleep.pet.poop==1);
    Model visiting=baby(); visiting.advance(visiting.now+9*Minute);
    visiting.advance(visiting.now+30*Minute,false,true); assert(!visiting.pet.poop);
    visiting.advance(visiting.now+Minute); assert(visiting.pet.poop==1);
  }
  {
    Model m=baby(); m.generation=14; m.pet.bond=1234;
    uint32_t start=m.now+120;
    restartLifeStage(m,start,NormalTimings);
    assert(m.generation==14 && m.pet.bond==1234 && m.pet.born==start);
    m.now=start+NormalTimings.baby-1; m.lifecycle(); assert(m.pet.stage==Stage::Baby);
    m.now=start+NormalTimings.baby; m.lifecycle(); assert(m.pet.stage==Stage::Adult);
    restartLifeStage(m,m.now,NormalTimings); uint32_t adult=m.now;
    m.now=adult+NormalTimings.adult-1; m.lifecycle(); assert(m.pet.stage==Stage::Adult);
    m.now=adult+NormalTimings.adult; m.lifecycle(); assert(m.pet.stage==Stage::Angel);
    m.nextGeneration(); restartLifeStage(m,m.now,NormalTimings); uint32_t egg=m.now;
    m.now=egg+599; m.lifecycle(); assert(m.pet.stage==Stage::Egg);
    m.now=egg+600; m.lifecycle(); assert(m.pet.stage==Stage::Baby);
  }
  {
    Model m; m.begin(20000*Day+12*Hour,1,1); m.settings.configured=1;
    m.discoverEgg(); uint32_t found=m.now;
    m.advance(found+59,false,false,ReviewTimings); assert(m.pet.stage==Stage::Egg);
    m.advance(found+60,false,false,ReviewTimings); assert(m.pet.stage==Stage::Baby);
    m.advance(found+119,false,false,ReviewTimings); assert(m.pet.stage==Stage::Baby);
    m.advance(found+120,false,false,ReviewTimings); assert(m.pet.stage==Stage::Adult);
    m.advance(found+179,false,false,ReviewTimings); assert(m.pet.stage==Stage::Adult);
    m.advance(found+180,false,false,ReviewTimings); assert(m.pet.stage==Stage::Angel);
    m.nextGeneration(); uint32_t left=m.now;
    assert(m.pet.stage==Stage::Egg && m.pet.eggFound && m.pet.since==left);
    m.advance(left+59,false,false,ReviewTimings); assert(m.pet.stage==Stage::Egg);
    m.advance(left+60,false,false,ReviewTimings); assert(m.pet.stage==Stage::Baby && m.generation==2);
    Model legacy=baby(); legacy.pet.stage=Stage::Waiting;
    legacy.advance(legacy.now,false,false,ReviewTimings);
    assert(legacy.pet.stage==Stage::Egg && legacy.pet.eggFound && legacy.pet.since==legacy.now);
  }
  {
    bool available[127]={}; unsigned characters=0;
    for(unsigned group=0;group<NameEditor::TabCount;++group) for(const char* p=NameEditor::letters(group);*p;++p) {
      assert(*p>=33 && *p<=126 && !available[unsigned(*p)]); available[unsigned(*p)]=true; ++characters;
    }
    assert(characters==94);
    NameEditor editor; editor.begin("gopher"); editor.cell=13;
    assert(editor.insert() && !strcmp(editor.value,"gophern"));
    editor.erase(); assert(!strcmp(editor.value,"gopher"));
    editor.begin("abcdefghijklmnop");
    assert(!editor.insert() && strlen(editor.value)==16);
    editor.erase(); assert(strlen(editor.value)==15 && editor.insert());
    editor.begin("gopher"); editor.erase(); assert(!strcmp(editor.value,"gophe"));
    Model m; m.begin(20000*Day+8*Hour,1,1); Ui ui; Social s; Activity a; ui.boot(m);
    assert(ui.page==Page::Prologue && !ui.hasBack(m,s));
    ui.key(Key::Confirm,m,s,a,0); assert(ui.prologue==1 && !ui.hasBack(m,s));
    ui.key(Key::Back,m,s,a,0); assert(ui.prologue==1);
    ui.key(Key::Confirm,m,s,a,0); assert(ui.page==Page::Name && !ui.hasBack(m,s));
    ui.key(Key::Back,m,s,a,0); assert(ui.page==Page::Name);
    for(int step=0;step<4;++step) ui.key(Key::Down,m,s,a,0);
    assert(ui.name.selection==NameSelection::Erase);
    ui.key(Key::Right,m,s,a,0); assert(ui.name.selection==NameSelection::Confirm);
    ui.key(Key::Confirm,m,s,a,0); assert(ui.page==Page::SleepPromise && !strcmp(m.settings.username,"gopher"));
    ui.key(Key::Confirm,m,s,a,0); assert(ui.page==Page::Sleep);
    ui.key(Key::Right,m,s,a,0); ui.key(Key::Right,m,s,a,0); assert(ui.field==1);
    ui.key(Key::Up,m,s,a,0); assert(ui.wake==7*60+15 && ui.bed==23*60);
    ui.key(Key::Left,m,s,a,0); ui.key(Key::Down,m,s,a,0);
    assert(ui.field==0 && ui.bed==23*60-15 && m.settings.bed==23*60);
    ui.key(Key::Back,m,s,a,0); assert(ui.page==Page::SleepPromise);
    ui.key(Key::Confirm,m,s,a,0); ui.key(Key::Confirm,m,s,a,0);
    assert(ui.page==Page::Home && m.settings.configured && m.pet.eggFound);
    m.settings.configured=1; ui.openName(m); ui.name.cell=13; ui.key(Key::Confirm,m,s,a,1);
    assert(!strcmp(ui.name.value,"gophern") && !strcmp(m.settings.username,"gopher"));
    ui.key(Key::Back,m,s,a,1); assert(ui.page==Page::Settings && !strcmp(m.settings.username,"gopher"));
    ui.key(Key::Confirm,m,s,a,2); assert(ui.page==Page::Name);
    for(int step=0;step<4;++step) ui.key(Key::Down,m,s,a,2);
    assert(ui.name.selection==NameSelection::Erase);
    ui.key(Key::Confirm,m,s,a,2); assert(!strcmp(ui.name.value,"gophe"));
    for(int step=0;step<5;++step) ui.key(Key::Confirm,m,s,a,2);
    ui.key(Key::Confirm,m,s,a,2); assert(!*ui.name.value);
    ui.key(Key::Right,m,s,a,2);
    ui.key(Key::Confirm,m,s,a,2); assert(ui.page==Page::Name && !strcmp(m.settings.username,"gopher"));
    ui.key(Key::Up,m,s,a,2); ui.key(Key::Confirm,m,s,a,2);
    ui.key(Key::Down,m,s,a,2); ui.key(Key::Right,m,s,a,2);
    assert(ui.name.selection==NameSelection::Confirm && !strcmp(ui.name.value,"y"));
    ui.key(Key::Confirm,m,s,a,2); assert(ui.page==Page::Settings && !strcmp(m.settings.username,"y"));
    ui.home(); ui.key(Key::Down,m,s,a,3); assert(ui.page==Page::Status);
    ui.key(Key::Right,m,s,a,3); assert(ui.page==Page::Status);
    ui.key(Key::Confirm,m,s,a,3); assert(ui.page==Page::Status);
    ui.key(Key::Back,m,s,a,4); ui.finishStatus(264); assert(ui.page==Page::Home);
    ui.key(Key::Confirm,m,s,a,5); assert(ui.page==Page::Menu && ui.menu==MenuTab::Care);
    ui.key(Key::Left,m,s,a,5); assert(ui.menu==MenuTab::Other && ui.cursor==2);
    assert(menuItem(menuCount(m,ui.menu)-1,ui.menu,hasFarewell(m))==CreditsItem);
    ui.cursor=int(menuCount(m,ui.menu))-1; ui.key(Key::Confirm,m,s,a,6);
    assert(ui.page==Page::Credits && ui.cursor==0);
    ui.key(Key::Left,m,s,a,7); assert(ui.cursor==int(CreditsPages)-1);
    ui.key(Key::Confirm,m,s,a,8); assert(ui.cursor==0);
    ui.key(Key::Back,m,s,a,9); assert(ui.page==Page::Menu && ui.menu==MenuTab::Other && unsigned(ui.cursor)==menuCount(m,ui.menu)-1);
    m.pet.stage=Stage::Angel;
    assert(menuItem(menuCount(m,ui.menu)-1,ui.menu,hasFarewell(m))==CreditsItem);
    assert(menuItem(menuCount(m,ui.menu)-2,ui.menu,hasFarewell(m))==SouvenirItem);
    ui.home(); ui.key(Key::Back,m,s,a,10); assert(ui.page==Page::Home);
    ui.key(Key::Up,m,s,a,10); assert(ui.page==Page::Home);
    ui.key(Key::Confirm,m,s,a,10);
    assert(ui.page==Page::Sleep && ui.newGeneration);
    ui.key(Key::Confirm,m,s,a,11);
    assert(ui.page==Page::Home && m.pet.stage==Stage::Egg && m.pet.eggFound && m.generation==2);
    if(QuickLifecycle) {
      ui.page=Page::Settings; ui.cursor=SpritesSetting; ui.key(Key::Confirm,m,s,a,10);
      assert(ui.page==Page::Sprites && ui.cursor==0 && ui.field==0);
      ui.key(Key::Left,m,s,a,11); assert(ui.cursor==int(PreviewForms)-1);
      ui.key(Key::Confirm,m,s,a,12); assert(ui.field==1);
      ui.key(Key::Back,m,s,a,13); assert(ui.page==Page::Settings && ui.cursor==SpritesSetting);
    }
  }
  {
    Model m=baby(); Ui ui; Social social; Activity activity;
    const Page children[]={Page::Settings,Page::Memories,Page::Friends,Page::Peers};
    const int positions[]={3,1,2,0};
    for(unsigned i=0;i<4;++i) {
      ui.page=children[i]; ui.key(Key::Back,m,social,activity,0);
      assert(ui.page==Page::Menu && ui.menu==MenuTab::Other && ui.cursor==positions[i]);
    }
    ui.page=Page::Target; ui.chosenPeer=2; ui.key(Key::Back,m,social,activity,0);
    assert(ui.page==Page::Peers && ui.cursor==2 && ui.intent==Intent::None);
    ui.page=Page::MemoryFriends; ui.memory=3; ui.key(Key::Back,m,social,activity,0);
    assert(ui.page==Page::Memories && ui.memory==3);
  }
  {
    Model m=baby(); m.pet.poop=2; Ui ui; Social s; Activity a;
    for(Key key:{Key::Back,Key::Left,Key::Right,Key::Up}) {
      assert(!ui.keyEnabled(key,s)); ui.key(key,m,s,a,0); assert(ui.page==Page::Home);
    }
    ui.key(Key::Confirm,m,s,a,0);
    assert(ui.page==Page::Menu && ui.menu==MenuTab::Care && menuCount(m,ui.menu)==6);
    ui.key(Key::Up,m,s,a,1);
    assert(ui.page==Page::Menu && ui.cursor==0 && m.pet.poop==2 && a.round==Round::None);
    // Crossing a row edge changes pages at the same row; moving back is reversible.
    for(MenuTab tab:{MenuTab::Care,MenuTab::Other}) for(int row=0;row<2;++row) {
      ui.openMenu(tab); ui.cursor=row*3;
      bool reachable[2][6]={};
      for(int step=0;step<6;++step) {
        reachable[unsigned(ui.menu)][ui.cursor]=true;
        MenuTab was=ui.menu; int at=ui.cursor;
        ui.key(Key::Right,m,s,a,2); ui.key(Key::Left,m,s,a,3);
        assert(ui.menu==was && ui.cursor==at);
        ui.key(Key::Right,m,s,a,4);
      }
      assert(ui.menu==tab && ui.cursor==row*3);
      for(unsigned page=0;page<2;++page) for(int col=0;col<3;++col) assert(reachable[page][row*3+col]);
    }
    ui.key(Key::Back,m,s,a,5); assert(ui.page==Page::Home);
    ui.key(Key::Confirm,m,s,a,5);
    ui.cursor=0; ui.key(Key::Confirm,m,s,a,6);
    assert(ui.page==Page::Activity && a.round==Round::Clean && !m.pet.poop);
    ui.key(Key::Back,m,s,a,7); ui.key(Key::Back,m,s,a,8);
    ui.key(Key::Confirm,m,s,a,8); ui.key(Key::Left,m,s,a,8);
    assert(ui.page==Page::Menu && ui.menu==MenuTab::Other);
    bool seen[MenuCount]={};
    for(MenuTab tab:{MenuTab::Care,MenuTab::Other}) {
      assert(menuCount(m,tab)<=6);
      for(unsigned i=0;i<menuCount(m,tab);++i) {
        unsigned item=menuItem(i,tab,hasFarewell(m));
        assert(item<MenuCount && item!=7 && item!=11 && !seen[item]); seen[item]=true;
      }
    }
    for(unsigned i=0;i<MenuCount;++i) assert(seen[i]==(i!=7 && i!=11 && i!=AdminItem));
    ui.cursor=int(menuCount(m,ui.menu))-1; ui.key(Key::Right,m,s,a,9);
    assert(ui.cursor==3 && ui.menu==MenuTab::Care);
    ui.key(Key::Back,m,s,a,10); assert(ui.page==Page::Home);
    ui.key(Key::Down,m,s,a,10); assert(ui.page==Page::Status);
    ui.key(Key::Back,m,s,a,10); ui.finishStatus(270); assert(ui.page==Page::Home);
    m.pet.stage=Stage::Angel; ui.openMenu(MenuTab::Other);
    assert(menuCount(m,ui.menu)==6);
    ui.home(); ui.key(Key::Confirm,m,s,a,12);
    assert(ui.page==Page::Sleep && ui.newGeneration);
  }
  {
    Model m=baby(); m.pet.bond=9999; m.friendCount=2; m.memoryCount=3;
    m.reset(); assert(m.valid() && !m.friendCount && !m.memoryCount && !m.pet.bond && !m.id);
    assert(m.pet.stage==Stage::Egg && !m.settings.configured);
  }
  assert(sleepError(20*60,4*60)==SleepError::None);
  assert(sleepError(60,7*60)==SleepError::None);
  assert(sleepError(20*60,8*60)==SleepError::None);
  assert(sleepError(60,4*60)==SleepError::TooShort);
  assert(sleepError(20*60,9*60)==SleepError::TooLong);
  assert(sleepError(2*60,8*60)==SleepError::BedLate);
  assert(sleepError(23*60,10*60)==SleepError::WakeLate);
  assert(sleepError(19*60,8*60)==SleepError::Early);
  assert(validName("avocadoneko-1") && !validName("") && !validName("bad name") && !validName("abcdefghijklmnopq"));
  char unterminated[17]; memset(unterminated,'x',sizeof(unterminated)); assert(!validName(unterminated));
  {
    Model m; m.begin(20000*Day+8*Hour,12,1); m.settings.configured=1;
    m.advance(m.now+Hour); assert(m.pet.stage==Stage::Egg);
    m.discoverEgg(); m.advance(m.now+599); assert(m.pet.stage==Stage::Egg);
    m.advance(m.now+1); assert(m.pet.stage==Stage::Baby);
    unsigned color=m.pet.color; careDay(m,3); assert(m.pet.stage==Stage::Adult && m.pet.color==color);
    assert(!m.setSleep(22*60,7*60));
    careDay(m,3); assert(m.pet.stage==Stage::Angel && m.memoryCount==1 && m.memories[0].cause==Cause::Age);
    assert(m.setSleep(22*60,7*60)); m.nextGeneration(); uint32_t left=m.now;
    assert(m.pet.stage==Stage::Egg && m.pet.eggFound && m.memoryCount==1);
    m.advance(left+599); assert(m.pet.stage==Stage::Egg);
    m.advance(left+600); assert(m.pet.stage==Stage::Baby && m.generation==2);
  }
  {
    Model m=baby(); m.pet.food=m.pet.joy=10000; uint32_t started=m.now;
    while(m.alive() && m.now-started<16*Hour) m.advance(m.now+60);
    assert(!m.alive()); uint32_t lived=m.now-started;
    assert(lived>=9*Hour && lived<=14*Hour);
    Model adult=baby(); adult.pet.stage=Stage::Adult; adult.pet.born=adult.now-3*Day;
    adult.pet.food=adult.pet.joy=10000;
    uint32_t a=adult.now;
    while(adult.alive() && adult.now-a<16*Hour) adult.advance(adult.now+60);
    assert(!adult.alive() && adult.now-a>=10*Hour);
  }
  {
    Model quiet=baby(23),moving=quiet; quiet.pet.bugs=moving.pet.bugs=2;
    quiet.pet.health=moving.pet.health=5000;
    quiet.pet.food=moving.pet.food=3000;
    quiet.advance(quiet.now+8*Hour,false); moving.advance(moving.now+8*Hour,true);
    assert(quiet.pet.poop==0 && quiet.pet.food>=2900 && quiet.pet.bugs==2);
    quiet.advance(quiet.now+60); moving.advance(moving.now+60);
    assert(quiet.pet.health>moving.pet.health && quiet.pet.bugs==2);
    assert(quiet.care(Care::Meal)==Result::Ill && quiet.care(Care::Snack)==Result::Ill);
    assert(quiet.care(Care::Pet)==Result::Ok);
    Model sleeping=baby(23); sleeping.pet.poop=1; int bond=sleeping.pet.bond;
    assert(sleeping.care(Care::Clean)==Result::Sleeping);
    sleeping.advance(sleeping.now+Hour); assert(sleeping.pet.poop==1 && sleeping.pet.bond==bond);
    Model visiting=baby(); int food=visiting.pet.food,health=visiting.pet.health;
    visiting.advance(visiting.now+180,false,true);
    assert(visiting.pet.food==food && visiting.pet.health==health && !visiting.pet.poop);
  }
  {
    Model m=baby(); m.pet.food=10000;
    assert(m.care(Care::Meal)==Result::Full && m.care(Care::Snack)==Result::Ok);
    assert(m.pet.food==10000 && m.pet.health<10000);
    for(int i=0;i<12;++i) m.care(Care::Snack);
    m.advance(m.now+60); assert(m.pet.bugs==1);
    assert(m.startDebug()==Result::Ok); m.debugHit(0); assert(m.pet.bugs==1);
    assert(m.startDebug()==Result::Cooldown);
    m.advance(m.now+599); assert(m.startDebug()==Result::Cooldown);
    m.advance(m.now+1); assert(m.startDebug()==Result::Ok); assert(m.debugHit(0.6f)==1 && !m.pet.bugs);
    m.pet.joy=1000; int before=m.pet.bond; m.care(Care::Pet); int gain=m.pet.bond-before;
    before=m.pet.bond; m.care(Care::Pet); assert(m.pet.bond-before<gain);
    m.pet.bugs=1; m.debugHit(0.6f); m.pet.health=2000; m.pet.food=m.pet.joy=8000; m.pet.poop=0;
    m.advance(m.now+60); assert(m.pet.health>2000);
  }
  {
    Model m=baby(); m.pet.food=m.pet.joy=1000;
    m.advance(m.now+239*Minute); assert(!m.pet.bugs && m.pet.risk==239);
    m.advance(m.now+Minute); assert(m.pet.bugs==1 && !m.pet.risk && !m.pet.bugMinutes);
    m.advance(m.now+59*Minute); assert(m.pet.bugs==1 && m.pet.bugMinutes==59);
    m.advance(m.now+Minute); assert(m.pet.bugs==2 && !m.pet.bugMinutes);
    m.advance(m.now+59*Minute); assert(m.pet.bugs==2 && m.pet.bugMinutes==59);
    m.advance(m.now+Minute); assert(m.pet.bugs==3 && !m.pet.bugMinutes);
    m.advance(m.now+30*Minute); assert(m.pet.bugs==3 && !m.pet.bugMinutes);
    Model recovering=baby(); recovering.pet.risk=200; recovering.pet.food=recovering.pet.joy=10000;
    recovering.advance(recovering.now+10*Minute); assert(!recovering.pet.bugs && recovering.pet.risk==180);
    Model healthy=baby(); healthy.pet.food=healthy.pet.joy=10000;
    for(unsigned minute=0;minute<300;++minute) {
      healthy.pet.food=healthy.pet.joy=10000; healthy.pet.poop=0;
      healthy.advance(healthy.now+Minute);
    }
    assert(!healthy.pet.bugs && !healthy.pet.risk);
  }
  {
    Model asleep=baby(23); asleep.pet.bugs=1; asleep.pet.bugMinutes=59;
    asleep.advance(asleep.now+8*Hour-Minute); assert(asleep.pet.bugs==1 && asleep.pet.bugMinutes==59);
    asleep.advance(asleep.now+Minute); assert(asleep.pet.bugs==2 && !asleep.pet.bugMinutes);
    Model visit=baby(); visit.pet.bugs=1; visit.pet.bugMinutes=59;
    visit.advance(visit.now+30*Minute,false,true); assert(visit.pet.bugs==1 && visit.pet.bugMinutes==59);
    Model treated=baby(); treated.pet.bugs=2; treated.pet.bugMinutes=59;
    treated.pet.food=treated.pet.joy=10000;
    assert(treated.debugHit(.6f)==1 && treated.pet.bugs==1 && !treated.pet.bugMinutes);
    treated.advance(treated.now+59*Minute); assert(treated.pet.bugs==1 && treated.pet.bugMinutes==59);
    assert(treated.debugHit(0)==0 && treated.pet.bugMinutes==59);
    treated.advance(treated.now+Minute); assert(treated.pet.bugs==2 && !treated.pet.bugMinutes);
    treated.pet.bugs=1; treated.pet.bugMinutes=50; treated.pet.risk=100;
    assert(treated.debugHit(.6f)==1 && !treated.pet.bugs && !treated.pet.bugMinutes && !treated.pet.risk);
  }
  {
    for(unsigned bugs=0;bugs<=3;++bugs) {
      Model saved=baby(); saved.schema=4; saved.pet.bugs=uint8_t(bugs); saved.pet.bugMinutes=65535;
      saved.pet.risk=119; saved.pet.poop=17; saved.pet.traits.movement[0]=97;
      uint32_t born=saved.pet.born;
      assert(saved.restoreSave() && saved.schema==7 && saved.pet.bugs==bugs && !saved.pet.bugMinutes);
      assert(saved.pet.risk==(bugs ? 0 : 119) && saved.pet.poop==17 && saved.pet.born==born && saved.pet.traits.movement[0]==97);
      if(bugs) saved.pet.bugMinutes=59;
      assert(saved.restoreSave() && saved.pet.bugMinutes==(bugs ? 59 : 0));
    }
    Model high=baby(); high.schema=4; high.pet.risk=60000;
    assert(high.restoreSave() && high.pet.risk==239 && !high.pet.bugs);
    Model invalid=baby(); invalid.pet.bugMinutes=60; assert(!invalid.valid());
    MemoryFlash flash; Model old=baby(); old.schema=4; old.pet.bugs=2; old.pet.bugMinutes=0xbeef;
    SaveHeader header={JournalMagic,2,1,uint32_t(sizeof(Model)),~crcUpdate(0xffffffff,&old,sizeof(old))};
    memcpy(flash.bytes.data(),&header,sizeof(header));
    memcpy(flash.bytes.data()+sizeof(header),&old,sizeof(old));
    uint32_t committed=JournalCommit; memcpy(flash.bytes.data()+sizeof(header)+sizeof(old),&committed,4);
    Journal<MemoryFlash> journal(flash,0); Model loaded;
    assert(journal.load(loaded) && loaded.schema==7 && loaded.pet.bugs==2 && !loaded.pet.bugMinutes);
    loaded.pet.bugMinutes=59; assert(journal.save(loaded));
    Journal<MemoryFlash> reopened(flash,0); Model resumed;
    assert(reopened.load(resumed) && resumed.pet.bugMinutes==59 && resumed.pet.bugs==2);
    resumed.advance(resumed.now+Minute); assert(resumed.pet.bugs==3 && !resumed.pet.bugMinutes);
  }
  {
    for(bool guest:{false,true}) {
      Model m=baby(); Social visiting; visiting.enabled=true; visiting.phase=VisitPhase::Visiting; visiting.guest=guest;
      Activity none; Ui ui; ui.page=Page::Visit;
      for(Key key:{Key::Right}) {
        assert(!ui.keyEnabled(key,visiting));
        ui.key(key,m,visiting,none,0); assert(ui.page==Page::Visit && ui.intent==Intent::None);
      }
      ui.key(Key::Back,m,visiting,none,1);
      assert(ui.page==(guest ? Page::Visit : Page::VisitFarewell) && ui.intent==Intent::None);
      if(!guest) {
        ui.syncVisit(visiting); assert(ui.page==Page::VisitFarewell);
        ui.key(Key::Left,m,visiting,none,2); assert(ui.page==Page::VisitFarewell && ui.intent==Intent::None);
        ui.key(Key::Back,m,visiting,none,3); assert(ui.page==Page::Visit && ui.intent==Intent::None);
      }
      ui.key(Key::Confirm,m,visiting,none,4);
      assert(ui.page==Page::Menu && ui.menu==MenuTab::Other);
      for(Key direction:{Key::Left,Key::Right,Key::Up,Key::Down}) {
        ui.key(direction,m,visiting,none,4);
        assert(ui.page==Page::Menu && ui.menu==MenuTab::Other && ui.intent==Intent::None);
      }
      ui.key(Key::Back,m,visiting,none,5); ui.syncVisit(visiting);
      assert(ui.page==Page::Visit && ui.intent==Intent::None);
      ui.key(Key::Confirm,m,visiting,none,5);
      ui.cursor=1; ui.key(Key::Confirm,m,visiting,none,6); ui.syncVisit(visiting);
      assert(ui.page==Page::Memories);
      ui.key(Key::Back,m,visiting,none,7); ui.key(Key::Back,m,visiting,none,7); ui.syncVisit(visiting);
      assert(ui.page==Page::Visit && ui.intent==Intent::None);
      ui.key(Key::Confirm,m,visiting,none,8); ui.cursor=0;
      assert(!strcmp(menuName(6,visiting),guest ? "かえる" : "またね"));
      ui.key(Key::Confirm,m,visiting,none,9);
      if(guest) assert(ui.intent==Intent::Leave);
      else {
        assert(ui.page==Page::VisitFarewell && ui.cursor==1 && ui.intent==Intent::None);
        ui.key(Key::Left,m,visiting,none,10);
        ui.key(Key::Confirm,m,visiting,none,10); assert(ui.intent==Intent::Leave);
      }
      ui.intent=Intent::None; ui.page=Page::Settings; ui.cursor=ClockSetting;
      ui.key(Key::Confirm,m,visiting,none,11); assert(ui.page==Page::Settings && !ui.clockApply);
      ui.page=Page::VisitFarewell; visiting.phase=VisitPhase::Idle; ui.syncVisit(visiting); assert(ui.page==Page::Home);
    }
    // Connecting and waiting for consent share a 30-second handshake deadline.
    Model pendingModel=baby(), other=baby(); other.id=2;
    Social pending; pending.enabled=true;
    assert(pending.invite(pendingModel,Social::profile(other),true,41));
    pendingModel.now+=14; pending.tick(pendingModel);
    assert(pending.phase==VisitPhase::Outgoing);
    pendingModel.now+=16; pending.tick(pendingModel);
    assert(pending.phase==VisitPhase::Idle);
    assert(pending.invite(pendingModel,Social::profile(other),true,42));
    pending.phase=VisitPhase::Incoming;
    pendingModel.now+=10; pending.tick(pendingModel);
    assert(pending.phase==VisitPhase::Incoming && pending.accept(pendingModel));
    pendingModel.now+=10; pending.tick(pendingModel);
    assert(pending.phase==VisitPhase::Connecting);
    pendingModel.now+=10; pending.tick(pendingModel);
    assert(pending.phase==VisitPhase::Idle);
    Model a=baby(),b=baby(); b.id=2; strcpy(b.settings.username,"friend");
    Social sa,sb; sa.enabled=sb.enabled=true;
    assert(sa.invite(a,Social::profile(b),true,42));
    assert(sb.receive(b,sa.packet(a,MessageKind::Invite)) && sb.phase==VisitPhase::Incoming);
    assert(sb.accept(b)); assert(sa.receive(a,sb.packet(b,MessageKind::Accept)));
    assert(sb.receive(b,sa.packet(a,MessageKind::Ready)));
    assert(sa.phase==VisitPhase::Visiting && sb.phase==VisitPhase::Visiting);
    for(int i=1;i<=30;++i) {
      ++a.now; ++b.now;
      sa.receive(a,sb.packet(b,MessageKind::Beat)); sb.receive(b,sa.packet(a,MessageKind::Beat));
      sa.tick(a); sb.tick(b);
      if(i<30) assert(!sa.recorded);
    }
    assert(sa.recorded && sb.recorded && a.friends[0].total==1 && b.friends[0].total==1);
    assert(a.pet.outings==1 && b.pet.outings==0);
    unsigned joy=a.pet.joy; sa.end(a); sb.end(b); assert(a.pet.joy>=int(joy));
    a.recordVisit(2,"renamed"); assert(a.friendCount==1 && a.friends[0].total==2 && a.pet.traits.socialDays==1);
    a.now+=Day; a.recordVisit(2,"renamed"); assert(a.pet.traits.socialDays==2);
    a.die(Cause::Bugs); assert(a.memories[0].visits[0]==3);
    a.nextGeneration(); assert(a.friends[0].total==3 && a.pet.visits[0]==0);
    b.pet.bugs=1; assert(!sb.accept(b));
    Message packet; packet.profile=Social::profile(b); packet.session=42; packet.host=2; packet.generation=3;
    uint8_t bytes[WireSize]; encode(packet,bytes); Message decoded;
    assert(decode(bytes,WireSize,decoded) && decoded.profile.id==b.id && decoded.generation==3);
    assert(!decode(bytes,WireSize-1,decoded)); bytes[43]=99; assert(!decode(bytes,WireSize,decoded));
  }
  {
    Model a=baby(),b=baby(); b.id=2;
    Social s; s.enabled=true;
    assert(s.invite(a,Social::profile(b),true,43));
    assert(s.receive(a,s.packet(b,MessageKind::Accept)));
    a.now+=29; s.heard=a.now; s.end(a); assert(a.friendCount==0);
    assert(s.invite(a,Social::profile(b),true,44));
    assert(s.receive(a,s.packet(b,MessageKind::Accept)));
    a.now+=30; s.heard=a.now; s.end(a); assert(a.friends[0].total==1);
    assert(s.invite(a,Social::profile(b),true,45));
    assert(s.receive(a,s.packet(b,MessageKind::Accept)));
    a.now+=7; s.tick(a); assert(s.phase==VisitPhase::Idle && a.friends[0].total==1);
    assert(s.invite(a,Social::profile(b),true,46));
    assert(s.receive(a,s.packet(b,MessageKind::Accept)));
    a.now=a.now/Day*Day+23*Hour; s.heard=a.now; s.tick(a);
    assert(s.phase==VisitPhase::Idle);
    Model night=baby(22); night.pet.born=night.now-6*Day+Hour;
    night.pet.stage=Stage::Adult; night.pet.food=night.pet.joy=10000;
    night.advance(night.now+Hour); assert(night.pet.stage==Stage::Angel && night.takeEvents()==0);
    night.advance(night.now+8*Hour); assert(night.takeEvents()&Died);
  }
  {
    // Raw v2 fixtures deliberately contain nonzero padding at the new flag position.
    Model original=baby(); original.generation=14; strcpy(original.settings.username,"saved-player");
    original.pet.bond=4321; original.pet.food=6789; original.pet.joy=7654;
    original.recordVisit(2,"old-friend");
    original.memoryCount=1; original.memories[0].generation=13; original.memories[0].lived=6*Day;
    original.memories[0].stage=Stage::Adult; original.memories[0].form=Form::Happy; original.memories[0].cause=Cause::Age;
    for(unsigned found=0;found<2;++found) {
      MemoryFlash flash;
      std::vector<uint8_t> payload(reinterpret_cast<const uint8_t*>(&original),reinterpret_cast<const uint8_t*>(&original)+LegacyModelSize);
      uint32_t schema=2; memcpy(payload.data(),&schema,sizeof(schema));
      size_t flags=offsetof(Model,pet);
      payload[flags+4]=3; payload[flags+5]=uint8_t(found); payload[flags+6]=0xa5; payload[flags+7]=0x5a;
      SaveHeader header={JournalMagic,2,7,uint32_t(payload.size()),~crcUpdate(0xffffffff,payload.data(),payload.size())};
      uint32_t commit=JournalCommit;
      assert(flash.write(0,&header,sizeof(header)) && flash.write(sizeof(header),payload.data(),payload.size()));
      assert(flash.write(sizeof(header)+payload.size(),&commit,sizeof(commit)));
      auto previous=flash.bytes;
      Model restored; Journal<MemoryFlash> journal(flash,0);
      assert(journal.load(restored) && restored.schema==7 && restored.pet.poop==3 && restored.pet.eggFound==found);
      assert(restored.generation==14 && !strcmp(restored.settings.username,"saved-player"));
      assert(restored.pet.bond==4321 && restored.pet.food==6789 && restored.pet.joy==7654);
      assert(restored.friendCount==1 && restored.friends[0].total==1 && restored.pet.visits[0]==1);
      assert(restored.memoryCount==1 && restored.memories[0].generation==13 && restored.memories[0].lived==6*Day
        && restored.memories[0].form==Form::Happy && restored.memories[0].cause==Cause::Age);
      restored.pet.poop=432; flash.writesLeft=2;
      assert(!journal.save(restored)); // An interrupted upgrade still leaves the v2 save readable.
      Journal<MemoryFlash> interrupted(flash,0); Model recovered;
      assert(interrupted.load(recovered) && recovered.pet.poop==3 && recovered.generation==14);
      flash.writesLeft=-1; assert(interrupted.save(restored));
      Journal<MemoryFlash> reboot(flash,0);
      assert(reboot.load(recovered) && recovered.pet.poop==432 && recovered.valid());
      assert(std::equal(previous.begin(),previous.begin()+32768,flash.bytes.begin()));
      MemoryFiles card; FileSlots<MemoryFiles> slots(card); assert(slots.begin(original.id,false));
      card.files[std::string(slots.directory())+"/N0.SAV"]=std::vector<uint8_t>(previous.begin(),previous.begin()+sizeof(header)+payload.size()+sizeof(commit));
      Journal<FileSlots<MemoryFiles>> sd(slots,0);
      assert(sd.load(recovered) && recovered.pet.poop==3 && recovered.pet.eggFound==found);
      recovered.pet.poop=432; assert(sd.save(recovered));
      Journal<FileSlots<MemoryFiles>> sdReboot(slots,0);
      assert(sdReboot.load(recovered) && recovered.pet.poop==432 && recovered.generation==14);
    }
  }
  {
    Model m=baby(); MemoryFlash flash; Journal<MemoryFlash> journal(flash,0);
    assert(journal.save(m)); m.pet.bond=1234;
    flash.writesLeft=2; assert(!journal.save(m)); assert(journal.error()==SaveFailure::Write);
    Model restored; Journal<MemoryFlash> reboot(flash,0); assert(reboot.load(restored)); assert(restored.pet.bond==0);
    flash.writesLeft=-1; assert(reboot.save(m));
    Journal<MemoryFlash> again(flash,0); assert(again.load(restored) && restored.pet.bond==1234);
    // A complete but corrupted latest payload also falls back to the older slot.
    flash.bytes[32768+sizeof(SaveHeader)+100]^=1;
    Journal<MemoryFlash> corrupt(flash,0); assert(corrupt.load(restored) && restored.pet.bond==0);
    // Preserve foreign flash data instead of formatting it.
    MemoryFlash foreign; memset(foreign.bytes.data(),0x5a,foreign.bytes.size());
    Journal<MemoryFlash> foreignJournal(foreign,0); assert(!foreignJournal.save(m)); assert(foreign.bytes[200]==0x5a);
    assert(foreignJournal.error()==SaveFailure::NoSpace);
  }
  {
    Model m=baby(); MemoryFiles card;
    card.files["/photo.jpg"]={1,2,3,4};
    std::string folder;
    {
      FileSlots<MemoryFiles> slots(card); assert(slots.begin(m.id,true)); folder=slots.directory();
      card.files[folder+"/T0.SAV"]=std::vector<uint8_t>(64,255); // unrecognized files are never replaced
      Journal<FileSlots<MemoryFiles>> journal(slots,0);
      assert(journal.save(m) && journal.error()==SaveFailure::None && journal.revision()==1);
      m.pet.bond=1234; assert(journal.save(m) && journal.revision()==2);
      card.writesLeft=2; m.pet.bond=4321;
      assert(!journal.save(m) && journal.error()==SaveFailure::Write); // power loss before commit
    }
    card.writesLeft=-1;
    {
      FileSlots<MemoryFiles> slots(card); assert(slots.begin(m.id,true));
      Model restored; Journal<FileSlots<MemoryFiles>> journal(slots,0);
      assert(journal.load(restored) && restored.pet.bond==1234);
      assert(journal.error()==SaveFailure::None);
      card.files[folder+"/T2.SAV"][sizeof(SaveHeader)+100]^=1;
      assert(journal.load(restored) && restored.pet.bond==0); // CRC fallback to previous backup
      for(unsigned i=0;i<12;++i) { m.pet.bond=int(i); assert(journal.save(m)); }
    }
    {
      FileSlots<MemoryFiles> slots(card); assert(slots.begin(m.id,true));
      // Startup with a good primary save must still continue the SD sequence.
      Journal<FileSlots<MemoryFiles>> journal(slots,0); m.pet.bond=9876;
      assert(journal.save(m) && journal.revision()>12);
      Model restored; Journal<FileSlots<MemoryFiles>> reboot(slots,0);
      assert(reboot.load(restored) && restored.pet.bond==9876);
    }
    {
      FileSlots<MemoryFiles> normal(card); assert(normal.begin(m.id,false));
      Journal<FileSlots<MemoryFiles>> journal(normal,0); Model restored;
      assert(!journal.load(restored)); assert(journal.save(m));
    }
    {
      FileSlots<MemoryFiles> other(card); assert(other.begin(m.id+1,true));
      assert(folder!=other.directory());
      Journal<FileSlots<MemoryFiles>> journal(other,0); Model restored;
      assert(!journal.load(restored));
    }
    assert(card.files["/photo.jpg"]==std::vector<uint8_t>({1,2,3,4}));
    assert(card.files[folder+"/T0.SAV"]==std::vector<uint8_t>(64,255));
    auto before=card.files;
    card.present=false;
    FileSlots<MemoryFiles> absent(card); assert(!absent.begin(m.id,true));
    assert(card.files==before);
    MemoryFlash flash; Journal<MemoryFlash> primary(flash,0); assert(primary.save(m));
  }
  {
    Model m=baby(); MemoryFiles card; FileSlots<MemoryFiles> slots(card);
    assert(slots.begin(m.id,true));
    std::string name=std::string(slots.directory())+"/T0.SAV";
    card.files[name]={9,8,7}; card.hidden=name; // failed metadata lookup must not truncate an existing file
    Journal<FileSlots<MemoryFiles>> journal(slots,0);
    assert(!journal.save(m)); assert(card.files[name]==std::vector<uint8_t>({9,8,7}));
  }
  {
    DisplayIdle idle; idle.begin(0); assert(idle.update(59999,false));
    assert(!idle.update(60000,false)); assert(!idle.update(60001,true) && !idle.asleep);
    assert(!idle.update(62000,true)); assert(!idle.update(62001,false)); assert(idle.update(62002,true));
    idle.notify(70000); assert(!idle.asleep); assert(!idle.update(130000,false));
    assert(idle.update(130001,false,false));
    DisplayIdle wrap; uint32_t nearWrap=0xfffffff0u; wrap.begin(nearWrap);
    assert(wrap.update(nearWrap+59999,false) && !wrap.update(nearWrap+60000,false));
    Button button; assert(!button.update(true,0)); assert(!button.update(false,10));
    assert(!button.update(true,20)); assert(button.update(true,50)); assert(!button.update(true,51));
    Ui ui; Model m=baby(); Social s; Activity activity;
    ui.page=Page::Menu; ui.cursor=5; m.pet.bugs=3;
    ui.key(Key::Confirm,m,s,activity,1); assert(activity.round==Round::DebugCountdown);
    ui.key(Key::Back,m,s,activity,2); assert(m.pet.nextDebug==0);
    activity.round=Round::Debug; ui.page=Page::Activity;
    ui.key(Key::Back,m,s,activity,3); // interrupted attempts consume the cooldown
    assert(m.pet.nextDebug==m.now+DebugCooldown);
    m.pet.bugs=0; m.pet.poop=2; ui.page=Page::Menu; ui.cursor=0;
    uint32_t cleanedAfter=m.pet.lastCare[unsigned(Care::Clean)];
    ui.key(Key::Confirm,m,s,activity,4); assert(activity.round==Round::Clean && !m.pet.poop);
    assert(activity.cleanedPoop==2 && activity.cleanedAfter==cleanedAfter && activity.started==4);
    assert(activity.duration()==CleanDuration+CleanCheerDuration && cleaningMopX(0)+42<0 && cleaningMopX(CleanDuration)>320);
    assert(!activity.cleanCelebrating(activity.started+CleanDuration-1));
    assert(activity.cleanCelebrating(activity.started+CleanDuration));
    for(unsigned hop=0;hop<3;++hop) {
      uint32_t start=activity.started+CleanDuration+hop*CleanHopDuration;
      assert(activity.cleanJump(start,3)==0 && activity.cleanJump(start+CleanHopDuration/2,3)==25);
    }
    assert(!activity.cleanCelebrating(activity.started+activity.duration()));
    int previous=cleaningMopX(0);
    for(uint32_t ms=80;ms<=CleanDuration;ms+=80) {
      int x=cleaningMopX(ms); assert(x>=previous && x-previous<=10); previous=x;
    }
    assert(cleaningMopX(CleanDuration+1000)==previous);
    activity.cleanedPoop=0;
    assert(activity.duration()==CleanDuration && !activity.cleanCelebrating(activity.started+CleanDuration));
  }
  {
    Breath breath; for(int i=0;i<50;++i) breath.calibrate(15);
    assert(!breath.sample(500,1000)); assert(!breath.sample(10,1020));
    assert(!breath.sample(500,2000)); assert(breath.sample(500,2120));
    Motion tilt; tilt.sample(.15f,.03f,-.99f,false,1000,false); float neutral=balanceTilt(tilt);
    tilt.sample(.19f,-.53f,-.82f,false,1040,false); float right=(balanceTilt(tilt)-neutral)*1.8f;
    assert(right>.9f);
    tilt.sample(.19f,.5f,-.82f,false,1080,false); float left=(balanceTilt(tilt)-neutral)*1.8f;
    assert(left<-.8f);
    tilt.sample(-.8f,.03f,-.9f,false,1120,false); assert(fabsf(balanceTilt(tilt)-neutral)<.0001f);
    Balance toRight,toLeft; toRight.update(right,.2f); toLeft.update(left,.2f);
    assert(toRight.filteredTilt>.5f && toLeft.filteredTilt<-.5f);
    assert(!tilt.movingSamples && !tilt.takeActivityMinutes());
    for(float dt:{0.02f,0.1f}) {
      Balance balance;
      while(!balance.done() && balance.seconds<5) balance.update(0.035f*sinf(balance.seconds*30),dt);
      assert(!balance.fallen); // hand tremor must not end the opening seconds
      while(!balance.done()) balance.update(0,dt);
      assert(balance.fallen && balance.seconds>5 && balance.seconds<15);
      Balance controlled; float input=0; unsigned tick=0;
      while(!controlled.done()) {
        // Give the player 200 ms between corrections rather than perfect reactions.
        if(tick++%unsigned(0.2f/dt)==0) input=-controlled.angle*1.8f-controlled.velocity*0.9f;
        controlled.update(input,dt);
      }
      assert(!controlled.fallen && controlled.seconds==15);
    }
    Balance leaning;
    while(!leaning.done() && leaning.seconds<3) leaning.update(1,0.02f);
    assert(!leaning.fallen);
    while(!leaning.done()) leaning.update(1,0.02f);
    assert(leaning.fallen && leaning.seconds<15);
  }
  {
    unsigned colors[6]={},forms[8]={}; Model m=baby();
    for(unsigned seed=1;seed<=20000;++seed) {
      m.randomState=seed*2654435761u; m.pet=Pet(); m.pet.eggFound=1; m.pet.since=m.now-600; m.lifecycle(); ++colors[m.pet.color];
      m.pet.traits.awake=1000; m.pet.traits.healthy=seed%4 ? 900 : 200;
      m.pet.traits.movement[0]=m.pet.traits.movement[1]=seed%4 ? 60 : 0;
      ++forms[unsigned(m.evolve())];
    }
    assert(colors[0]>11500 && colors[0]<12500);
    for(unsigned i=1;i<6;++i) assert(colors[i]>1300 && colors[i]<1900);
    assert(forms[7]>1600 && forms[7]<2400);
    for(unsigned seed=1;seed<=100;++seed) {
      Model round=baby(); round.randomState=seed*1234567; round.pet.traits.excessSnacks=80;
      Form result=round.evolve(); assert(result==Form::Maru || result==Form::Dragon);
    }
  }
  {
    Model owner=baby(); strcpy(owner.settings.username,"avocadoneko");
    owner.pet.traits.movement[0]=97;
    Model original=owner;
    assert(adminClearMovement(owner));
    for(unsigned minutes:owner.pet.traits.movement) assert(!minutes);
    owner.pet.traits.movement[0]=97;
    assert(!memcmp(&owner,&original,sizeof(Model))); // Maintenance changes only movement records.
    strcpy(owner.settings.username,"friend"); original=owner;
    assert(!adminClearMovement(owner) && !memcmp(&owner,&original,sizeof(Model)));
  }
  {
    Model owner=baby(); strcpy(owner.settings.username,"avocadoneko");
    assert(adminEnabled(owner) && menuCount(owner,MenuTab::Other)==6);
    assert(menuItem(4,MenuTab::Other,false,true)==SouvenirItem && menuItem(5,MenuTab::Other,false,true)==CreditsItem);
    Ui ui; Social social; Activity activity; ui.page=Page::Settings; ui.cursor=SettingsCount;
    uint32_t random=owner.randomState; Pet original=owner.pet;
    ui.key(Key::Confirm,owner,social,activity,0); assert(ui.page==Page::Admin && ui.admin.view==AdminView::Scores);
    ui.key(Key::Down,owner,social,activity,1); ui.key(Key::Down,owner,social,activity,1); assert(ui.admin.view==AdminView::Forecast);
    for(unsigned i=0;i<ForecastActions;++i) { ui.key(Key::Confirm,owner,social,activity,2+i); }
    ui.key(Key::Up,owner,social,activity,20); assert(ui.admin.view==AdminView::Records);
    ui.key(Key::Confirm,owner,social,activity,21); assert(ui.admin.recordPage==1);
    assert(!ui.dirty && owner.randomState==random && !memcmp(&owner.pet,&original,sizeof(Pet)));
    ui.key(Key::Back,owner,social,activity,22); assert(ui.admin.view==AdminView::Scores);
    ui.key(Key::Back,owner,social,activity,23); assert(ui.page==Page::Settings && ui.cursor==SettingsCount);
    owner.pet.stage=Stage::Angel;
    assert(menuCount(owner,MenuTab::Other)==6 && menuItem(5,MenuTab::Other,true,true)==CreditsItem);
    ui.home(); ui.key(Key::Confirm,owner,social,activity,24); assert(ui.page==Page::Sleep && ui.newGeneration);
    for(const char* name:{"gopher","Avocadoneko","avocadoneko2"}) {
      strcpy(owner.settings.username,name); assert(!adminEnabled(owner));
      ui.page=Page::Admin; ui.key(Key::Confirm,owner,social,activity,25); assert(ui.page==Page::Home);
    }
  }
  {
    Model m=baby(); m.pet.bond=800; m.pet.traits.pets=4;
    EvolutionScores scores=evolutionScores(m.pet,m.friendCount);
    assert(scores.points[unsigned(Form::Dere)]==17 && scores.dragonPercent==3);
    Pet original=m.pet; uint32_t random=m.randomState;
    for(unsigned action=0;action<ForecastActions;++action) for(unsigned count:{0u,1u,5u,30u,100u}) {
      forecast(m,action,count);
      assert(m.randomState==random && !memcmp(&m.pet,&original,sizeof(Pet)));
    }
    ForecastResult pats=forecast(m,unsigned(ForecastAction::Pet),2);
    assert(pats.possible && pats.scores.points[unsigned(Form::Dere)]==26);
    m.pet.traits.plays=200; scores=evolutionScores(m.pet,m.friendCount);
    assert(!scores.weights[unsigned(Form::Maru)] && scores.chance(unsigned(Form::Maru))==0);
    assert(scores.chance(unsigned(Form::Happy))==9700 && scores.chance(unsigned(Form::Dragon))==300);
    m.pet.traits.awake=1000; m.pet.traits.healthy=500; m.pet.traits.movement[0]=1;
    m.pet.born=m.now-Day; // Movement recorded on another day unlocks the 12% branch.
    ForecastResult walking=forecast(m,unsigned(ForecastAction::Movement),1);
    assert(walking.scores.activeDays==2 && walking.scores.chance(unsigned(Form::Dragon))==1200);
    m.pet.bugs=1;
    assert(!forecast(m,unsigned(ForecastAction::Play),1).possible && !forecast(m,unsigned(ForecastAction::FirstVisit),1).possible);
    m.pet.bugs=0; m.pet.health=400;
    assert(!forecast(m,unsigned(ForecastAction::ExcessSnack),1).possible);
    m.friendCount=FriendLimit; for(auto& count:m.pet.visits) count=1;
    assert(!forecast(m,unsigned(ForecastAction::FirstVisit),1).possible);
  }
  {
    Model owner=baby(); assert(!adminGrantSouvenirs(owner));
    strcpy(owner.settings.username,"avocadoneko"); Model original=owner;
    assert(adminGrantSouvenirs(owner) && owner.souvenirs.total()==2);
    assert(owner.souvenirs.displayed[0]==0 && owner.souvenirs.displayed[1]==1 && !adminGrantSouvenirs(owner));
    owner.souvenirs=original.souvenirs;
    assert(!memcmp(&owner,&original,sizeof(Model)));
  }
  {
    for(unsigned seed=1;seed<=500;++seed) {
      Souvenirs walking; walking.seed(1234,seed);
      assert(!walking.walk(4,20000,11) && !walking.total());
      assert(walking.walk(6,20000,11)==1 && walking.total()==1);
      walking.walk(50,20000,11); assert(walking.total()==3 && walking.today==3 && walking.valid());
      assert(!walking.walk(600,20000,11) && walking.total()==3);
      walking.walk(10,20001,11); assert(walking.total()==4 && walking.today==1 && walking.valid());
      for(auto count:walking.displayed) assert(count==NoSouvenir || walking.counts[count]);
    }
    for(unsigned month=1;month<=12;++month) {
      Souvenirs bag; bag.seed(1,month);
      for(unsigned day=1;day<40;++day) bag.walk(60,20000+day,month);
      assert(bag.kinds()==9 && bag.total()==117);
      for(unsigned kind:{0u,1u,2u,3u,5u,7u,9u,10u}) assert(bag.counts[kind]);
      unsigned seasonal=month>=3 && month<=5 ? 4 : month>=6 && month<=8 ? 6 : month>=9 && month<=11 ? 8 : 11;
      for(unsigned kind:{4u,6u,8u,11u}) assert(bool(bag.counts[kind])==(kind==seasonal));
      // Disable the undiscovered-item bonus and verify the base seasonal weight.
      for(auto& count:bag.counts) count=1;
      unsigned seasonalDraws=0;
      for(unsigned draw=0;draw<10000;++draw) seasonalDraws+=bag.choose(month)==seasonal;
      assert(seasonalDraws>1800 && seasonalDraws<2200);
    }
    Model m=baby(); uint32_t random=m.randomState;
    m.collectSouvenirs(4); assert(m.souvenirs.walked==4 && !m.souvenirs.total());
    m.now+=Day; m.collectSouvenirs(6); assert(m.souvenirs.total()==1);
    assert(m.randomState==random && m.takeEvents()&Found);
    Souvenirs saved=m.souvenirs; m.die(Cause::Age); m.nextGeneration();
    assert(!memcmp(&saved,&m.souvenirs,sizeof(saved)));
    m=baby(23); assert(!m.collectSouvenirs(60) && !m.souvenirs.total());
    m=baby(); assert(!m.collectSouvenirs(60,true) && !m.souvenirs.total());
    m.pet.stage=Stage::Adult; assert(m.collectSouvenirs(10) && !m.pet.traits.movement[0]);
    Souvenirs bag; bag.counts[8]=1;
    assert(bag.place(0,8) && bag.place(1,8) && bag.displayed[0]==NoSouvenir);
    bag.counts[8]=2; assert(bag.place(0,8) && bag.valid());
    assert(bag.place(0,NoSouvenir) && bag.counts[8]==2 && bag.place(2,8));
    assert(!bag.place(3,8) && !bag.place(0,12));
    for(unsigned kind:{0u,1u,2u,3u,5u,7u,8u,9u,10u}) bag.counts[kind]=65535;
    assert(!bag.walk(60,20000,11) && bag.valid());
    m=baby(); m.collectSouvenirs(60); unsigned quota=m.souvenirs.today;
    m.setClock(m.now-Day); assert(!m.collectSouvenirs(60) && m.souvenirs.today==quota);
    MemoryFlash flash; Journal<MemoryFlash> journal(flash,0); assert(journal.save(m));
    Model restored; assert(journal.load(restored) && !memcmp(&m.souvenirs,&restored.souvenirs,sizeof(Souvenirs)));
    MemoryFiles card; FileSlots<MemoryFiles> slots(card); assert(slots.begin(m.id,false));
    Journal<FileSlots<MemoryFiles>> sd(slots,0); assert(sd.save(m) && sd.load(restored));
    assert(!memcmp(&m.souvenirs,&restored.souvenirs,sizeof(Souvenirs)));
  }
  {
    Model original=baby(); original.generation=15; original.pet.traits.movement[1]=2;
    MemoryFlash flash;
    uint32_t legacySchema=5;
    std::vector<uint8_t> payload(reinterpret_cast<const uint8_t*>(&original),reinterpret_cast<const uint8_t*>(&original)+LegacyModelSize);
    memcpy(payload.data(),&legacySchema,sizeof(legacySchema));
    SaveHeader header={JournalMagic,2,42,uint32_t(payload.size()),~crcUpdate(0xffffffff,payload.data(),payload.size())};
    uint32_t commit=JournalCommit;
    assert(flash.write(0,&header,sizeof(header)) && flash.write(sizeof(header),payload.data(),payload.size())
      && flash.write(sizeof(header)+payload.size(),&commit,sizeof(commit)));
    auto old=flash.bytes;
    Journal<MemoryFlash> journal(flash,0); Model restored;
    assert(journal.load(restored) && restored.schema==7 && restored.generation==15 && restored.pet.traits.movement[1]==2);
    assert(!restored.souvenirs.total() && restored.souvenirs.valid());
    restored.collectSouvenirs(10); flash.writesLeft=2; assert(!journal.save(restored));
    Journal<MemoryFlash> interrupted(flash,0); Model fallback;
    assert(interrupted.load(fallback) && fallback.generation==15 && !fallback.souvenirs.total());
    flash.writesLeft=-1; assert(interrupted.save(restored));
    assert(interrupted.load(fallback) && fallback.souvenirs.total()==1);
    assert(std::equal(old.begin(),old.begin()+JournalSlotSize,flash.bytes.begin()));
    MemoryFiles card; FileSlots<MemoryFiles> slots(card); assert(slots.begin(original.id,false));
    card.files[std::string(slots.directory())+"/N0.SAV"]=std::vector<uint8_t>(old.begin(),old.begin()+sizeof(header)+payload.size()+4);
    Journal<FileSlots<MemoryFiles>> sd(slots,0);
    assert(sd.load(fallback) && fallback.schema==7 && fallback.generation==15 && !fallback.souvenirs.total());
    assert(sd.save(restored) && sd.load(fallback) && fallback.souvenirs.total()==1);
    // A new-schema payload truncated to the old length must not be migrated.
    MemoryFlash truncated; legacySchema=6; memcpy(payload.data(),&legacySchema,sizeof(legacySchema));
    header.crc=~crcUpdate(0xffffffff,payload.data(),payload.size());
    assert(truncated.write(0,&header,sizeof(header)) && truncated.write(sizeof(header),payload.data(),payload.size())
      && truncated.write(sizeof(header)+payload.size(),&commit,sizeof(commit)));
    Journal<MemoryFlash> invalid(truncated,0); assert(!invalid.load(fallback));
  }
  {
    Model m=baby(); Ui ui; Social social; Activity activity;
    ui.openMenu(MenuTab::Other); ui.cursor=4; ui.key(Key::Confirm,m,social,activity,0);
    assert(ui.page==Page::Souvenirs); ui.key(Key::Confirm,m,social,activity,1);
    assert(ui.page==Page::Souvenirs && !ui.dirty);
    m.souvenirs.counts[0]=1; ui.key(Key::Confirm,m,social,activity,2);
    assert(ui.page==Page::SouvenirSlot); ui.key(Key::Right,m,social,activity,3); ui.key(Key::Confirm,m,social,activity,4);
    assert(ui.page==Page::Souvenirs && m.souvenirs.displayed[1]==0 && ui.dirty);
    ui.dirty=false; ui.key(Key::Confirm,m,social,activity,5); ui.key(Key::Confirm,m,social,activity,6);
    assert(ui.page==Page::Souvenirs && ui.dirty && m.souvenirs.displayed[0]==0 && m.souvenirs.displayed[1]==NoSouvenir);
    ui.key(Key::Confirm,m,social,activity,7);
    ui.key(Key::Back,m,social,activity,8); assert(ui.page==Page::Souvenirs);
    ui.key(Key::Confirm,m,social,activity,8);
    assert(ui.page==Page::SouvenirSlot && m.souvenirs.displayed[0]==0);
    ui.key(Key::Down,m,social,activity,8); assert(ui.souvenirRemove);
    ui.key(Key::Confirm,m,social,activity,8);
    assert(ui.page==Page::Souvenirs && m.souvenirs.displayed[0]==NoSouvenir && m.souvenirs.counts[0]==1);
    ui.souvenirItem=0; ui.key(Key::Down,m,social,activity,9); assert(ui.souvenirItem==5);
    ui.key(Key::Right,m,social,activity,10); assert(ui.souvenirItem==7);
    ui.key(Key::Down,m,social,activity,11); assert(ui.souvenirItem==6);
    ui.key(Key::Left,m,social,activity,12); assert(ui.souvenirItem==4);
    ui.key(Key::Up,m,social,activity,13); assert(ui.souvenirItem==5);
    ui.souvenirItem=0; ui.key(Key::Left,m,social,activity,14); assert(ui.souvenirItem==11);
  }
  {
    LetterCatch game; game.begin(123);
    assert(catchContact(160,150,153,100,170));
    assert(catchContact(160,150,153,220,150));
    assert(catchContact(160,130,200,160,160));
    assert(!catchContact(160,143,240,100,160));
    assert(!catchContact(160,170,175,150,160));
    assert(!catchContact(160,120,130,150,160));
    game.collect('O'); game.collect('G'); game.collect('O');
    assert(game.score==2 && game.mask==3 && !game.failed);
    for(char letter:{'P','H','E','R'}) game.collect(letter);
    assert(game.score==6 && !game.mask && !game.failed);
    for(char letter:{'R','H','P','G','E','O'}) game.collect(letter);
    assert(game.score==12 && !game.mask);
    game.collect('P'); game.collect('X'); game.collect('G');
    assert(game.failed && game.score==13 && game.mask==4);
    game.begin(5); game.nextDrop=10000;
    for(unsigned i=0;i<100;++i) game.update(.04f,.02f);
    assert(game.player==160);
    for(unsigned i=0;i<100;++i) game.update(1,.02f);
    assert(game.player==270);
    for(unsigned i=0;i<200;++i) game.update(-1,.02f);
    assert(game.player==50 && game.speed()>43 && game.interval()<1.12f);
    for(char letter:{'G','Q'}) {
      game.begin(7); game.nextDrop=10000; game.seconds=1000;
      game.drops[0].x=160; game.drops[0].y=142; game.drops[0].letter=letter; game.drops[0].active=true;
      game.update(0,.25f); assert(!game.drops[0].active);
      assert(game.failed==(letter=='Q') && game.score==unsigned(letter=='G'));
    }
    game.begin(8); game.nextDrop=10000; game.drops[0].x=32; game.drops[0].y=142;
    game.drops[0].letter='X'; game.drops[0].active=true;
    for(unsigned i=0;i<150;++i) game.update(0,.02f);
    assert(!game.failed && !game.score && !game.drops[0].active);
    for(bool right:{false,true}) {
      game.begin(9); game.nextDrop=10000; game.player=right ? 100 : 220;
      game.drops[0].x=160; game.drops[0].y=148; game.drops[0].letter='G'; game.drops[0].active=true;
      for(unsigned i=0;i<20 && !game.score;++i) game.update(right ? 1 : -1,.02f);
      assert(game.score==1 && !game.failed && !game.drops[0].active);
    }
    unsigned valid=0,decoy=0;
    for(unsigned seed=1;seed<=200;++seed) {
      game.begin(seed);
      for(unsigned i=0;i<CatchDropCount;++i) game.spawn();
      for(const CatchDrop& drop:game.drops) {
        assert(drop.active && drop.x>=32 && drop.x<=288 && drop.letter>='A' && drop.letter<='Z');
        if(catchLetterBit(drop.letter)) ++valid; else ++decoy;
      }
    }
    assert(valid>900 && decoy>200);
  }
  {
    Model m=baby(); m.pet.joy=1000; m.pet.food=10000;
    assert(m.playedCatch(5)==Result::Ok && m.pet.joy==1000 && !m.pet.traits.plays);
    m.playedCatch(6); assert(m.pet.joy==2250 && m.pet.traits.plays==1);
    m.playedCatch(6); assert(m.pet.joy==2500 && m.pet.traits.plays==1);
    m.now+=1800; m.playedCatch(0xffffffffu); assert(m.pet.joy==7500 && m.pet.traits.plays==2);
    int food=m.pet.food; m.pet.bugs=1;
    assert(m.playedCatch(12)==Result::Ill && m.pet.food==food);
    m.pet.bugs=0;
    Activity activity; uint32_t random=m.randomState;
    activity.startCatch(m,1000); assert(activity.round==Round::CatchCountdown && activity.game() && activity.counting());
    activity.round=Round::Catch; activity.letters.score=13;
    activity.finishCatch(m,2000); int joy=m.pet.joy;
    assert(m.catchBest==13 && activity.catchRecord && activity.round==Round::CatchResult);
    activity.finishCatch(m,2001); assert(m.pet.joy==joy && m.catchBest==13 && m.randomState==random);
    activity.startCatch(m,3000); activity.round=Round::Catch; activity.letters.score=12;
    activity.finishCatch(m,4000); assert(m.catchBest==13 && !activity.catchRecord);
    m.die(Cause::Age); m.nextGeneration(); assert(m.catchBest==13);
    m=baby(); Ui ui; Social social;
    ui.openMenu(MenuTab::Care); ui.cursor=4; ui.key(Key::Confirm,m,social,activity,100);
    assert(ui.page==Page::Games && ui.cursor==0);
    ui.key(Key::Right,m,social,activity,101); assert(ui.cursor==1);
    ui.key(Key::Confirm,m,social,activity,102); assert(ui.page==Page::Activity && activity.round==Round::CatchCountdown);
    activity.round=Round::Catch; activity.letters.score=18; activity.finishCatch(m,3000);
    ui.key(Key::Confirm,m,social,activity,4000);
    assert(activity.round==Round::CatchCountdown && activity.counting() && !activity.letters.score && activity.catchPreviousBest==18);
    ui.key(Key::Back,m,social,activity,4001); assert(ui.page==Page::Games && activity.round==Round::None && ui.cursor==1);
    ui.key(Key::Left,m,social,activity,4002); ui.key(Key::Confirm,m,social,activity,4003);
    assert(activity.round==Round::BalanceCountdown);
    ui.page=Page::Games; m.pet.bugs=1; ui.key(Key::Confirm,m,social,activity,4004);
    assert(ui.page==Page::Games); m.pet.bugs=0; ui.sensorOk=false;
    ui.key(Key::Confirm,m,social,activity,4005); assert(ui.page==Page::Games);
  }
  {
    Model original=baby(); original.schema=6; original.catchBest=0xdeadbeefu;
    original.generation=15; original.souvenirs.counts[0]=2; original.souvenirs.displayed[0]=0;
    MemoryFlash flash; SaveHeader header={JournalMagic,2,42,uint32_t(sizeof(Model)),~crcUpdate(0xffffffff,&original,sizeof(original))};
    uint32_t commit=JournalCommit;
    assert(flash.write(0,&header,sizeof(header)) && flash.write(sizeof(header),&original,sizeof(original))
      && flash.write(sizeof(header)+sizeof(original),&commit,4));
    Journal<MemoryFlash> journal(flash,0); Model restored;
    assert(journal.load(restored) && restored.schema==7 && !restored.catchBest && restored.generation==15 && restored.souvenirs.counts[0]==2);
    auto old=flash.bytes; restored.catchBest=24; flash.writesLeft=2; assert(!journal.save(restored));
    Journal<MemoryFlash> interrupted(flash,0); Model fallback;
    assert(interrupted.load(fallback) && !fallback.catchBest && fallback.souvenirs.counts[0]==2);
    flash.writesLeft=-1; assert(interrupted.save(restored) && interrupted.load(fallback) && fallback.catchBest==24);
    MemoryFiles card; FileSlots<MemoryFiles> slots(card); assert(slots.begin(original.id,false));
    card.files[std::string(slots.directory())+"/N0.SAV"]=std::vector<uint8_t>(old.begin(),old.begin()+sizeof(header)+sizeof(Model)+4);
    Journal<FileSlots<MemoryFiles>> sd(slots,0);
    assert(sd.load(fallback) && fallback.schema==7 && !fallback.catchBest && fallback.souvenirs.counts[0]==2);
    assert(sd.save(restored) && sd.load(fallback) && fallback.catchBest==24);
  }
  puts("PASS: lifecycle, care, sleep, disease, evolution, visits, atomic saves, SD backup, input, sensors, probability targets, read-only admin, souvenirs, letter catch and legacy migration");
}
