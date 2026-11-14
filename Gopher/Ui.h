#pragma once
#include "Activities.h"
#include "Social.h"
namespace gopher {
enum class Page : uint8_t { Home, Menu, Status, Settings, Name, Sleep, Memories, MemoryFriends, Friends, Peers, Target, Incoming, Visit, Activity };
enum class Key : uint8_t { Left, Right, Up, Down, Confirm, Back, Menu };
enum class Intent : uint8_t { None, Radio, Scan, Invite, Accept, Reject, Leave };
constexpr unsigned MenuCount=12;
inline const char* menuName(unsigned n) {
  static const char* names[]={"ごはん","おやつ","そうじ","なでる","あそぶ","デバッグ","おでかけ","じょうたい","おもいで","ともだち","せってい","みおくる"};
  return names[n%MenuCount];
}
struct Ui {
  Page page=Page::Home;
  int cursor=0, field=0, memory=0;
  uint32_t frame=0, toastAt=0;
  const char* toast=nullptr;
  char name[17]="gopher";
  uint16_t bed=23*60, wake=7*60;
  bool newGeneration=false, dirty=false, saveError=false, sensorOk=true, scanning=false;
  Intent intent=Intent::None;
  Profile peers[8];
  uint8_t peerCount=0;
  unsigned chosenPeer=0;
  bool go=true;
  void home() { page=Page::Home; cursor=0; }
  void say(const char* text,uint32_t now) { toast=text; toastAt=now; }
  void openSleep(const Model& m,bool next=false) { bed=m.settings.bed; wake=m.settings.wake; field=0; newGeneration=next; page=Page::Sleep; }
  void openName(const Model& m) { memcpy(name,m.settings.username,17); field=0; page=Page::Name; }
  void boot(const Model& m) { if(!m.settings.configured) openName(m); }
  void result(Result r,uint32_t now) {
    if(r==Result::Sleeping) say("ねてるよ",now);
    else if(r==Result::Ill) say("バグがいるよ",now);
    else if(r==Result::Cooldown) say("もうすこし まってね",now);
    else if(r!=Result::Ok && r!=Result::Full) say("いまは できないよ",now);
  }
  void key(Key key,Model& m,Social& social,Activity& activity,uint32_t ms) {
    bool confirm=key==Key::Confirm;
    int direction=key==Key::Left || key==Key::Up ? -1 : key==Key::Right || key==Key::Down ? 1 : 0;
    if(page==Page::Name) {
      if(key==Key::Left || key==Key::Right) field=(field+(key==Key::Left ? 15 : 1))%16;
      if(key==Key::Up || key==Key::Down) {
        unsigned length=strlen(name);
        while(length<unsigned(field)) name[length++]='_';
        if(!name[field]) { name[field]='a'; name[field+1]=0; }
        else name[field]=char(33+(name[field]-33+(key==Key::Up ? 1 : 93))%94);
      }
      if(key==Key::Back && name[field]) memmove(name+field,name+field+1,strlen(name+field));
      if(confirm && validName(name)) {
        memcpy(m.settings.username,name,17); dirty=true;
        if(!m.settings.configured) openSleep(m); else { page=Page::Settings; cursor=0; intent=Intent::Radio; }
      }
      if(key==Key::Menu && m.settings.configured) home();
      return;
    }
    if(page==Page::Sleep) {
      if(key==Key::Left || key==Key::Right) field=1-field;
      if(key==Key::Up || key==Key::Down) {
        int step=key==Key::Up ? 15 : -15;
        if(!field) { int offset=(bed+1440-1200)%1440; offset=(offset+step+315)%315; bed=(1200+offset)%1440; }
        else wake=240+(int(wake)-240+step+315)%315;
      }
      if(confirm) {
        SleepError error=sleepError(bed,wake);
        if(error!=SleepError::None) say(sleepErrorText(error),ms);
        else {
          m.setSleep(bed,wake); m.settings.configured=1;
          if(newGeneration) m.nextGeneration();
          newGeneration=false; dirty=true; home(); m.discoverEgg();
        }
      }
      if(key==Key::Back && m.settings.configured) { newGeneration=false; home(); }
      return;
    }
    if(page==Page::Activity) {
      if(key==Key::Back || key==Key::Menu) {
        if(activity.round==Round::Debug) m.debugHit(0);
        if(activity.round==Round::Balance) m.played(uint32_t(activity.balance.seconds*1000));
        activity=Activity(); home(); dirty=true;
      }
      return;
    }
    if(page==Page::Incoming) {
      if(confirm && social.accept(m)) { intent=Intent::Accept; page=Page::Visit; }
      if(key==Key::Back || key==Key::Menu) { intent=Intent::Reject; home(); }
      return;
    }
    if(page==Page::Visit) { if(key==Key::Back || confirm || key==Key::Menu) intent=Intent::Leave; return; }
    if(key==Key::Back || key==Key::Menu) {
      if(page==Page::Home) { page=Page::Menu; cursor=0; }
      else if(page==Page::MemoryFriends) page=Page::Memories;
      else home();
      return;
    }
    if(page==Page::Home) {
      if(confirm || direction) { page=Page::Menu; cursor=0; }
      return;
    }
    if(page==Page::Menu) {
      unsigned count=m.pet.stage==Stage::Angel && !m.sleeping() ? MenuCount : MenuCount-1;
      if(direction) cursor=(cursor+direction+int(count))%count;
      if(!confirm) return;
      if(cursor<4) {
        Result r=m.care(Care(cursor)); result(r,ms);
        if(r==Result::Ok || r==Result::Full) {
          activity.start(r==Result::Full ? Round::Refuse : cursor==3 ? Round::Pet : cursor==2 ? Round::Clean : cursor==1 ? Round::Snack : Round::Feed,ms);
          page=Page::Activity; dirty=true;
        }
      } else if(cursor==4) {
        if(!m.canSocialize()) { result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms); return; }
        if(!sensorOk) { say("センサーを たしかめてね",ms); return; }
        activity.start(Round::BalanceCountdown,ms); page=Page::Activity;
      } else if(cursor==5) {
        if(!m.alive() || !m.pet.bugs) { say("バグは いないよ",ms); return; }
        if(m.sleeping()) { result(Result::Sleeping,ms); return; }
        if(m.now<m.pet.nextDebug) { result(Result::Cooldown,ms); return; }
        activity.start(Round::DebugCountdown,ms); page=Page::Activity;
      } else if(cursor==6) {
        if(!m.canSocialize()) { result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms); return; }
        if(!social.enabled) { social.enabled=true; intent=Intent::Radio; }
        else intent=Intent::Scan;
        page=Page::Peers; cursor=0; scanning=true;
      } else if(cursor==7) page=Page::Status;
      else if(cursor==8) { page=Page::Memories; memory=m.memoryCount ? m.memoryCount-1 : 0; }
      else if(cursor==9) { page=Page::Friends; cursor=0; }
      else if(cursor==10) { page=Page::Settings; cursor=0; }
      else openSleep(m,true);
      return;
    }
    if(page==Page::Settings) {
      if(direction) cursor=(cursor+direction+6)%6;
      if(!confirm) return;
      if(cursor==0) openName(m);
      if(cursor==1) say("つぎのせだいで",ms);
      if(cursor==2) m.settings.sound=!m.settings.sound;
      if(cursor==3) m.settings.autoOff=!m.settings.autoOff;
      if(cursor==4) { const uint8_t levels[]={100,60,30,10}; unsigned i=0; while(i<3 && levels[i]!=m.settings.brightness) ++i; m.settings.brightness=levels[(i+1)%4]; }
      if(cursor==5) { social.enabled=!social.enabled; intent=Intent::Radio; }
      dirty=true; return;
    }
    if(page==Page::Memories) {
      if(direction && m.memoryCount) memory=(memory+direction+m.memoryCount)%m.memoryCount;
      if(confirm && m.memoryCount) { page=Page::MemoryFriends; cursor=0; }
    } else if(page==Page::Friends || page==Page::MemoryFriends) {
      if(direction && m.friendCount) cursor=(cursor+direction+m.friendCount)%m.friendCount;
    } else if(page==Page::Peers) {
      if(direction && peerCount) cursor=(cursor+direction+peerCount)%peerCount;
      if(confirm && peerCount) { chosenPeer=cursor; go=true; page=Page::Target; }
      if(confirm && !peerCount) { intent=Intent::Scan; scanning=true; }
    } else if(page==Page::Target) {
      if(direction) go=!go;
      if(confirm && social.invite(m,peers[chosenPeer],go,m.random())) { intent=Intent::Invite; page=Page::Visit; }
    }
  }
};
}
