#pragma once
#include "Activities.h"
#include "Social.h"
#include "NameEditor.h"
#include "Credits.h"
#include "Development.h"
#include "RoomMotion.h"
#include "ClockEditor.h"
#include "Admin.h"
namespace gopher {
enum class Page : uint8_t { Home, Menu, Status, Settings, Name, Sleep, Memories, MemoryFriends, Friends, Peers, Target, Incoming, Visit, Activity, Prologue, SleepPromise, Credits, Sprites, Sensors, Clock, VisitFarewell, Admin, Souvenirs, SouvenirSlot, Games };
enum class Key : uint8_t { Left, Right, Up, Down, Confirm, Back, Menu, Middle };
enum class MenuTab : uint8_t { Care, Other };
enum class Intent : uint8_t { None, Radio, Scan, Invite, Accept, Reject, Leave };
constexpr unsigned MenuCount=15, CreditsItem=12, AdminItem=13, SouvenirItem=14, MenuColumns=3;
constexpr unsigned PreviewForms=10;
constexpr int SensorsSetting=6,ClockSetting=7,SpritesSetting=8,SettingsCount=QuickLifecycle ? 9 : 8;
inline Stage previewStage(unsigned row) { return row==9 ? Stage::Angel : row ? Stage::Adult : Stage::Baby; }
inline Form previewForm(unsigned row) { return row && row<9 ? Form(row-1) : Form::Maru; }
inline const char* previewName(unsigned row) { return row==9 ? "てんし" : row ? formName(previewForm(row)) : "ベビゴーファー"; }
inline bool hasFarewell(const Model& m) { return m.pet.stage==Stage::Angel && !m.sleeping(); }
inline unsigned menuCount(const Model& m,MenuTab tab) {
  (void)m; (void)tab; return 6;
}
inline unsigned settingsCount(const Model& m) { return SettingsCount+unsigned(adminEnabled(m)); }
// Each menu page fits one grid; status keeps its dedicated room shortcut.
inline unsigned menuItem(unsigned position,MenuTab tab,bool farewell=false,bool admin=false) {
  if(tab==MenuTab::Care) { static const unsigned items[]={2,0,1,3,4,5}; return items[position]; }
  (void)farewell; (void)admin;
  // Farewell stays on Home; owner diagnostics live in Settings.
  static const unsigned items[]={6,8,9,10,SouvenirItem,CreditsItem}; return items[position];
}
inline const char* menuName(unsigned n) {
  static const char* names[]={"ごはん","おやつ","そうじ","なでる","あそぶ","たいじ","おでかけ","じょうたい","おもいで","ともだち","せってい","みおくる","クレジット","かんり","おたから"};
  return names[n%MenuCount];
}
inline const char* menuName(unsigned n,const Social& social) {
  return n==6 && social.phase==VisitPhase::Visiting ? (social.guest ? "かえる" : "またね") : menuName(n);
}
struct Ui {
  Page page=Page::Home;
  MenuTab menu=MenuTab::Care;
  int cursor=0, field=0, memory=0;
  uint32_t frame=0, toastAt=0;
  uint32_t foundAt=0;
  uint8_t foundItem=NoSouvenir,foundCount=0,souvenirItem=0,souvenirSlot=0;
  bool souvenirRemove=false;
  const char* toast=nullptr;
  NameEditor name;
  RoomMotion roomMotion;
  Sensors sensors;
  ClockEditor clock;
  AdminState admin;
  bool clockRequired=false,clockApply=false;
  Page clockReturn=Page::Home;
  uint16_t bed=23*60, wake=7*60;
  bool newGeneration=false, dirty=false, saveError=false, sensorOk=true, scanning=false;
  bool sdAvailable=false, sdBackupOk=false, sdBackupError=false;
  Intent intent=Intent::None;
  Profile peers[8];
  uint8_t peerCount=0;
  unsigned chosenPeer=0;
  unsigned prologue=0;
  bool go=true;
  void home() { page=Page::Home; cursor=0; }
  void syncVisit(const Social& social) {
    if(social.phase==VisitPhase::Visiting && page==Page::Home) page=Page::Visit;
    if(social.phase!=VisitPhase::Visiting && page==Page::VisitFarewell) home();
  }
  void openMenu(MenuTab tab) {
    if(page!=Page::Menu || menu!=tab) cursor=0;
    menu=tab; page=Page::Menu;
  }
  void say(const char* text,uint32_t now) { toast=text; toastAt=now; }
  void openSleep(const Model& m,bool next=false) { bed=m.settings.bed; wake=m.settings.wake; field=0; newGeneration=next; page=Page::Sleep; }
  void openName(const Model& m) { name.begin(m.settings.username); page=Page::Name; }
  void openClock(const Model& m,uint32_t candidate=0) {
    clock.begin(candidate ? candidate : m.now);
    clockReturn=!m.settings.configured ? Page::SleepPromise : clockRequired ? Page::Home : Page::Settings;
    page=Page::Clock;
  }
  void boot(const Model& m,bool needsClock=false,uint32_t candidate=0) {
    clockRequired=needsClock; clock.begin(candidate ? candidate : m.now);
    if(!m.settings.configured) { page=Page::Prologue; prologue=0; }
    else if(clockRequired) openClock(m,candidate);
  }
  void result(Result r,uint32_t now) {
    if(r==Result::Sleeping) say("ねてるよ",now);
    else if(r==Result::Ill) say("バグがいるよ",now);
    else if(r==Result::Cooldown) say("もうすこし まってね",now);
    else if(r!=Result::Ok && r!=Result::Full) say("いまは できないよ",now);
  }
  bool keyEnabled(Key key,const Social& social) const {
    if(key==Key::Confirm) return false;
    if(page==Page::Home) return key==Key::Middle || key==Key::Menu;
    if(page==Page::Status) return key==Key::Back;
    if(page==Page::Menu) return key!=Key::Menu;
    if(page==Page::Prologue || page==Page::SleepPromise || page==Page::Incoming || page==Page::SouvenirSlot || page==Page::Sleep)
      return key!=Key::Menu;
    if(page==Page::Games && key==Key::Menu) return false;
    if(page==Page::Visit && social.phase==VisitPhase::Visiting)
      return key==Key::Menu || (key==Key::Back && !social.guest);
    if(page==Page::VisitFarewell) return key==Key::Back || key==Key::Middle;
    return true;
  }
  void key(Key key,Model& m,Social& social,Activity& activity,uint32_t ms) {
    if(!keyEnabled(key,social)) return;
    if(page==Page::Admin) {
      if(!adminEnabled(m)) { home(); return; }
      if(key==Key::Back) {
        if(admin.view==AdminView::Scores) { page=Page::Settings; cursor=SettingsCount; }
        else admin.view=AdminView::Scores;
      } else if(key==Key::Menu) {
        admin.view=admin.view==AdminView::Forecast ? AdminView::Records : AdminView::Forecast;
      } else if(key==Key::Middle) {
        if(admin.view==AdminView::Scores) admin.view=AdminView::Records;
        else if(admin.view==AdminView::Records) admin.recordPage=(admin.recordPage+1)%AdminRecordPages;
        else admin.action=(admin.action+1)%ForecastActions;
      } else {
        int direction=key==Key::Left || key==Key::Up ? -1 : key==Key::Right || key==Key::Down ? 1 : 0;
        if(admin.view==AdminView::Records) admin.recordPage=unsigned((int(admin.recordPage)+direction+AdminRecordPages)%AdminRecordPages);
        else if(admin.view==AdminView::Forecast && (key==Key::Left || key==Key::Right))
          admin.action=unsigned((int(admin.action)+direction+ForecastActions)%ForecastActions);
        else admin.form=unsigned((int(admin.form)+direction+8)%8);
      }
      return;
    }
    if(page==Page::Souvenirs) {
      if(key==Key::Back) { openMenu(MenuTab::Other); cursor=4; }
      else if(key==Key::Menu) { home(); syncVisit(social); }
      else if(key==Key::Left || key==Key::Right || key==Key::Up || key==Key::Down) {
        int position=int(souvenirPosition(souvenirItem));
        if(key==Key::Left || key==Key::Right) position=(position+(key==Key::Left ? -1 : 1)+SouvenirCount)%SouvenirCount;
        if(key==Key::Up && position>=4) position-=4;
        if(key==Key::Down && position+4<int(SouvenirCount)) position+=4;
        souvenirItem=SouvenirOrder[position];
      }
      else if(key==Key::Middle) {
        if(!m.souvenirs.counts[souvenirItem]) say("まだ もってないよ",ms);
        else { souvenirSlot=0; souvenirRemove=false; page=Page::SouvenirSlot; }
      }
      return;
    }
    if(page==Page::SouvenirSlot) {
      if(key==Key::Back) page=Page::Souvenirs;
      else if(key==Key::Left || key==Key::Right) {
        souvenirSlot=uint8_t((int(souvenirSlot)+(key==Key::Left ? -1 : 1)+SouvenirSlots)%SouvenirSlots);
        souvenirRemove=false;
      } else if((key==Key::Up || key==Key::Down) && m.souvenirs.displayed[souvenirSlot]!=NoSouvenir) souvenirRemove=!souvenirRemove;
      else if(key==Key::Middle) {
        unsigned kind=souvenirRemove ? NoSouvenir : souvenirItem;
        if(m.souvenirs.place(souvenirSlot,kind)) { dirty=true; page=Page::Souvenirs; }
        else say("かざるぶんが ないよ",ms);
      }
      return;
    }
    if(page==Page::Home) {
      if(hasFarewell(m)) {
        if(key==Key::Middle) openSleep(m,true);
        return;
      }
      if(key==Key::Middle) page=Page::Status;
      else if(key==Key::Menu) openMenu(MenuTab::Care);
      return;
    }
    if(page==Page::Status) {
      if(key==Key::Back) home();
      return;
    }
    if(page==Page::Menu) {
      if(key==Key::Back) { home(); syncVisit(social); return; }
    }
    if(page==Page::Visit && social.phase==VisitPhase::Visiting) {
      if(key==Key::Menu) openMenu(MenuTab::Other);
      else if(key==Key::Back && !social.guest) page=Page::VisitFarewell;
      return;
    }
    if(page==Page::VisitFarewell) {
      if(social.phase!=VisitPhase::Visiting) { home(); return; }
      if(key==Key::Back) page=Page::Visit;
      else if(key==Key::Middle) intent=Intent::Leave;
      return;
    }
    // Only the labelled top middle button confirms; joystick presses are disabled.
    if(key==Key::Middle) key=Key::Confirm;
    bool confirm=key==Key::Confirm;
    int direction=key==Key::Left || key==Key::Up ? -1 : key==Key::Right || key==Key::Down ? 1 : 0;
    if(page==Page::Prologue) {
      if(key==Key::Back && prologue) --prologue;
      if(confirm && prologue==2) openName(m);
      else if(confirm) ++prologue;
      return;
    }
    if(page==Page::SleepPromise) {
      if(confirm) page=Page::Sleep;
      if(key==Key::Back) openName(m);
      return;
    }
    if(page==Page::Name) {
      name.move(key==Key::Left ? -1 : key==Key::Right ? 1 : 0,
        key==Key::Up ? -1 : key==Key::Down ? 1 : 0);
      if(key==Key::Back) {
        if(m.settings.configured) { page=Page::Settings; cursor=0; }
        else { page=Page::Prologue; prologue=2; }
        return;
      }
      if(key==Key::Menu) name.erase();
      if(confirm) {
        if(name.focus==NameFocus::Text) name.focus=NameFocus::Keys;
        else if(name.focus==NameFocus::Tabs) {
          if(name.group<4) name.focus=NameFocus::Keys;
        } else if(!name.insert()) say("16もじまでだよ",ms);
      }
      if(confirm && name.focus==NameFocus::Tabs && name.group==4) {
        if(!validName(name.value)) say("なまえを いれてね",ms);
        else {
          memcpy(m.settings.username,name.value,17); dirty=true;
          if(!m.settings.configured) {
            openSleep(m); page=Page::SleepPromise;
            if(clockRequired) openClock(m,clock.timestamp());
          }
          else { page=Page::Settings; cursor=0; intent=Intent::Radio; }
        }
      }
      return;
    }
    if(page==Page::Clock) {
      if(key==Key::Left || key==Key::Right) clock.move(key==Key::Left ? -1 : 1);
      if(key==Key::Up || key==Key::Down) clock.adjust(key==Key::Up ? 1 : -1);
      if(confirm) { clockApply=true; page=clockReturn; if(page==Page::Settings) cursor=ClockSetting; }
      else if(key==Key::Back && (!clockRequired || !m.settings.configured)) {
        if(!m.settings.configured) openName(m);
        else { page=Page::Settings; cursor=ClockSetting; }
      } else if(key==Key::Menu && !clockRequired) home();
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
      if(key==Key::Back) {
        if(m.settings.configured) { newGeneration=false; home(); }
        else page=Page::SleepPromise;
      }
      return;
    }
    if(page==Page::Activity) {
      if(activity.catching()) {
        if(key==Key::Back) {
          activity.finishCatch(m,ms); activity=Activity(); page=Page::Games; cursor=1; dirty=true;
        } else if(confirm && activity.round==Round::CatchResult) {
          if(!m.canSocialize()) result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms);
          else if(!sensorOk) say("センサーを たしかめてね",ms);
          else activity.startCatch(m,ms);
        }
        return;
      }
      if(key==Key::Back || key==Key::Menu) {
        if(activity.round==Round::Debug) m.debugHit(0);
        if(activity.round==Round::Balance) m.played(0);
        bool balance=activity.game() || activity.balanceResult;
        bool debugging=activity.debugging() || activity.round==Round::Result;
        Round previous=activity.round;
        activity=Activity(); home(); dirty=true;
        if(key==Key::Back) {
          if(balance) { page=Page::Games; cursor=0; }
          else if(previous!=Round::Evolution) {
            openMenu(MenuTab::Care);
            cursor=debugging ? 5 : previous==Round::Pet ? 3 : previous==Round::Snack ? 2 : previous==Round::Feed ? 1 : 0;
          }
        }
      }
      return;
    }
    if(page==Page::Games) {
      if(key==Key::Back) { openMenu(MenuTab::Care); cursor=4; }
      else if(direction) cursor=1-cursor;
      else if(confirm) {
        if(!m.canSocialize()) { result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms); return; }
        if(!sensorOk) { say("センサーを たしかめてね",ms); return; }
        if(cursor) activity.startCatch(m,ms);
        else activity.start(Round::BalanceCountdown,ms);
        page=Page::Activity;
      }
      return;
    }
    if(page==Page::Incoming) {
      if(confirm && social.accept(m)) { intent=Intent::Accept; page=Page::Visit; }
      if(key==Key::Back || key==Key::Menu) { intent=Intent::Reject; home(); }
      return;
    }
    if(page==Page::Visit) { if(key==Key::Back) intent=Intent::Leave; return; }
    if(page==Page::Credits) {
      if(key==Key::Back) { openMenu(MenuTab::Other); cursor=int(menuCount(m,menu))-1; }
      else if(key==Key::Menu) home();
      else if(direction || confirm) cursor=(cursor+(direction ? direction : 1)+int(CreditsPages))%int(CreditsPages);
      return;
    }
    if(page==Page::Sprites) {
      if(key==Key::Back) { page=Page::Settings; cursor=SpritesSetting; }
      else if(key==Key::Menu) home();
      else if(direction) cursor=(cursor+direction+int(PreviewForms))%int(PreviewForms);
      else if(confirm) field=(field+1)%5;
      return;
    }
    if(page==Page::Sensors) {
      if(key==Key::Back) { page=Page::Settings; cursor=SensorsSetting; }
      else if(key==Key::Menu) home();
      else if(direction || confirm) field=1-field;
      return;
    }
    if(key==Key::Back || key==Key::Menu) {
      if(page==Page::MemoryFriends) page=Page::Memories;
      else if(key==Key::Menu) home();
      else if(page==Page::Target) { page=Page::Peers; cursor=int(chosenPeer); }
      else if(page==Page::Settings || page==Page::Memories || page==Page::Friends || page==Page::Peers) {
        Page previous=page; openMenu(MenuTab::Other);
        cursor=previous==Page::Settings ? 3 : previous==Page::Memories ? 1 : previous==Page::Friends ? 2 : 0;
      } else home();
      return;
    }
    if(page==Page::Menu) {
      unsigned count=menuCount(m,menu);
      if(key==Key::Up || key==Key::Down) {
        int next=cursor+(key==Key::Up ? -int(MenuColumns) : int(MenuColumns));
        if(next>=0 && next<int(count)) cursor=next;
      } else if(key==Key::Left || key==Key::Right) {
        int column=cursor%int(MenuColumns),row=cursor/int(MenuColumns);
        int next=column+direction;
        if(next<0 || next>=int(MenuColumns)) {
          if(social.phase!=VisitPhase::Visiting) menu=menu==MenuTab::Care ? MenuTab::Other : MenuTab::Care;
          next=(next+int(MenuColumns))%int(MenuColumns);
        }
        cursor=row*int(MenuColumns)+next;
      }
      if(!confirm) return;
      unsigned item=menuItem(unsigned(cursor),menu,hasFarewell(m),adminEnabled(m));
      if(item<4) {
        uint16_t poop=m.pet.poop; uint32_t cleanedAfter=m.pet.lastCare[unsigned(Care::Clean)];
        Result r=m.care(Care(item)); result(r,ms);
        if(r==Result::Ok || r==Result::Full) {
          activity.start(r==Result::Full ? Round::Refuse : item==3 ? Round::Pet : item==2 ? Round::Clean : item==1 ? Round::Snack : Round::Feed,ms);
          if(item==2) { activity.cleanedPoop=poop; activity.cleanedAfter=cleanedAfter; }
          page=Page::Activity; dirty=true;
        }
      } else if(item==4) {
        if(!m.canSocialize()) { result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms); return; }
        if(!sensorOk) { say("センサーを たしかめてね",ms); return; }
        page=Page::Games; cursor=0;
      } else if(item==5) {
        if(!m.alive() || !m.pet.bugs) { say("バグは いないよ",ms); return; }
        if(m.sleeping()) { result(Result::Sleeping,ms); return; }
        if(m.now<m.pet.nextDebug) { result(Result::Cooldown,ms); return; }
        activity.start(Round::DebugCountdown,ms); page=Page::Activity;
      } else if(item==6) {
        if(social.phase==VisitPhase::Visiting) {
          if(social.guest) intent=Intent::Leave;
          else page=Page::VisitFarewell;
          return;
        }
        if(!m.canSocialize()) { result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms); return; }
        if(!social.enabled) { social.enabled=true; intent=Intent::Radio; }
        else intent=Intent::Scan;
        page=Page::Peers; cursor=0; scanning=true;
      } else if(item==8) { page=Page::Memories; memory=m.memoryCount ? m.memoryCount-1 : 0; }
      else if(item==9) { page=Page::Friends; cursor=0; }
      else if(item==10) { page=Page::Settings; cursor=0; }
      else if(item==CreditsItem) { page=Page::Credits; cursor=0; }
      else if(item==SouvenirItem) { page=Page::Souvenirs; souvenirItem=0; }
      else if(item==AdminItem && adminEnabled(m)) { page=Page::Admin; admin=AdminState(); }
      else openSleep(m,true);
      return;
    }
    if(page==Page::Settings) {
      if(cursor>=int(settingsCount(m))) cursor=int(settingsCount(m))-1;
      if(direction) cursor=(cursor+direction+int(settingsCount(m)))%int(settingsCount(m));
      if(!confirm) return;
      if(cursor==SettingsCount && adminEnabled(m)) { page=Page::Admin; admin=AdminState(); return; }
      if(cursor==SensorsSetting) { page=Page::Sensors; field=0; return; }
      if(cursor==ClockSetting) {
        if(social.phase==VisitPhase::Visiting) say("こうりゅうの あとで",ms);
        else openClock(m);
        return;
      }
      if(cursor==SpritesSetting && QuickLifecycle) { page=Page::Sprites; cursor=field=0; return; }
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
