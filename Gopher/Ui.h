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
enum class Key : uint8_t { Left, Right, Up, Down, Confirm, Back };
enum class MenuTab : uint8_t { Care, Other };
enum class Intent : uint8_t { None, Radio, Scan, Invite, Accept, Reject, Leave };
constexpr unsigned MenuCount=15, CreditsItem=12, AdminItem=13, SouvenirItem=14, MenuColumns=3;
constexpr unsigned PreviewForms=10;
constexpr unsigned ProloguePages=2;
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
  Page focusPage=Page::Home;
  bool backFocused=false,statusOpening=false,statusClosing=false,menuAnimating=false;
  uint32_t statusAt=0;
  uint32_t menuAt=0;
  int statusFrom=0,menuDirection=1,previousCursor=0;
  MenuTab previousMenu=MenuTab::Care;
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
  bool newGeneration=false, dirty=false, saveError=false, sensorOk=true;
  bool scanning=false, scanFailed=false;
  bool sdAvailable=false, sdBackupOk=false, sdBackupError=false;
  Intent intent=Intent::None;
  Profile peers[8];
  uint8_t peerCount=0;
  unsigned chosenPeer=0;
  unsigned prologue=0;
  bool go=true;
  void focusContent() { focusPage=page; backFocused=false; }
  void home() { page=Page::Home; cursor=0; statusOpening=statusClosing=menuAnimating=false; focusContent(); }
  void openStatus(uint32_t ms) { page=Page::Status; statusAt=ms; statusOpening=true; statusClosing=false; focusContent(); }
  bool statusSliding(uint32_t ms) const { return page==Page::Status && (statusOpening || statusClosing) && !elapsed(ms,statusAt,260); }
  int statusOffset(uint32_t ms) const {
    if(statusClosing) {
      float progress=fminf(1,float(uint32_t(ms-statusAt))/260);
      return statusFrom-int((92+statusFrom)*progress*progress*progress+.5f);
    }
    if(!statusSliding(ms)) return 0;
    float remaining=1-float(uint32_t(ms-statusAt))/260;
    return -int(92*remaining*remaining*remaining+.5f);
  }
  void closeStatus(uint32_t ms) {
    if(statusClosing) return;
    statusFrom=statusOffset(ms); statusAt=ms; statusClosing=true; statusOpening=false;
  }
  bool finishStatus(uint32_t ms) {
    if(page!=Page::Status || !statusClosing || !elapsed(ms,statusAt,260)) return false;
    home(); return true;
  }
  bool menuSliding(uint32_t ms) const { return page==Page::Menu && menuAnimating && !elapsed(ms,menuAt,260); }
  int menuOffset(uint32_t ms) const {
    if(!menuSliding(ms)) return 0;
    float progress=float(uint32_t(ms-menuAt))/260;
    float eased=progress*progress*(3-2*progress);
    return menuDirection*int(320*(1-eased)+.5f);
  }
  void syncVisit(const Social& social) {
    if(social.phase==VisitPhase::Visiting && page==Page::Home) page=Page::Visit;
    if(social.phase!=VisitPhase::Visiting && page==Page::VisitFarewell) home();
  }
  void openMenu(MenuTab tab) {
    if(page!=Page::Menu || menu!=tab) cursor=0;
    menu=tab; page=Page::Menu; menuAnimating=false; focusContent();
  }
  void startPeerSearch(Social& social) {
    page=Page::Peers; cursor=0; peerCount=0; scanning=true; scanFailed=false;
    intent=social.enabled ? Intent::Scan : Intent::Radio;
    social.enabled=true;
  }
  void openVisitDialog(Page target) {
    page=target; cursor=target==Page::Incoming ? 0 : 1; focusContent();
  }
  void say(const char* text,uint32_t now) { toast=text; toastAt=now; }
  void openSleep(const Model& m,bool next=false) { bed=m.settings.bed; wake=m.settings.wake; field=0; newGeneration=next; page=Page::Sleep; focusContent(); }
  void openName(const Model& m) { name.begin(m.settings.username); page=Page::Name; focusContent(); }
  void openClock(const Model& m,uint32_t candidate=0) {
    clock.begin(candidate ? candidate : m.now);
    clockReturn=!m.settings.configured ? Page::SleepPromise : clockRequired ? Page::Home : Page::Settings;
    page=Page::Clock; focusContent();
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
    if(page==Page::Home) return key==Key::Confirm || key==Key::Down;
    if(page==Page::Status) return key==Key::Up || key==Key::Back;
    if(page==Page::Visit && social.phase==VisitPhase::Visiting)
      return key==Key::Confirm || (!social.guest && (key==Key::Back || key==Key::Up || key==Key::Down || key==Key::Left));
    return true;
  }
  bool hasBack(const Model& m,const Social& social) const {
    if(page==Page::Home || page==Page::Status) return false;
    if(page==Page::Incoming || page==Page::VisitFarewell) return false;
    if(page==Page::Prologue) return false;
    if(page==Page::Name) return m.settings.configured;
    if(page==Page::Clock) return !clockRequired || !m.settings.configured;
    if(page==Page::Visit && social.phase==VisitPhase::Visiting) return !social.guest;
    return true;
  }
  bool backOnLeft() const { return page==Page::Clock || page==Page::SleepPromise || page==Page::Sleep; }
  bool backSelected(const Model& m,const Social& social) const {
    return hasBack(m,social) && focusPage==page && backFocused;
  }
  bool navigateBack(Key& key,const Model& m,const Social& social) {
    if(focusPage!=page) focusContent();
    if(!hasBack(m,social) || key==Key::Back) return false;
    if(backFocused) {
      if(key==Key::Confirm) { backFocused=false; key=Key::Back; return false; }
      if(key==Key::Down || key==(backOnLeft() ? Key::Right : Key::Left)) backFocused=false;
      return true;
    }
    bool enter=false;
    if(page==Page::Clock) enter=key==Key::Left && clock.field==0;
    else if(page==Page::Sleep) enter=key==Key::Left && field==0;
    else if(page==Page::SouvenirSlot) enter=key==Key::Right && souvenirSlot==SouvenirSlots-1;
    else if(key==Key::Up) {
      if(page==Page::Menu) enter=cursor<int(MenuColumns);
      else if(page==Page::Settings || page==Page::Peers || page==Page::Friends || page==Page::MemoryFriends) enter=cursor==0;
      else if(page==Page::Name) enter=name.selection==NameSelection::Tab;
      else if(page==Page::Souvenirs) enter=souvenirPosition(souvenirItem)<4;
      else if(page==Page::Admin) enter=admin.view==AdminView::Scores;
      else enter=true;
    }
    if(enter) { backFocused=true; return true; }
    return false;
  }
  void key(Key key,Model& m,Social& social,Activity& activity,uint32_t ms) {
    if(!keyEnabled(key,social)) return;
    if(navigateBack(key,m,social)) return;
    if(page==Page::Admin) {
      if(!adminEnabled(m)) { home(); return; }
      if(key==Key::Back) {
        if(admin.view==AdminView::Scores) { page=Page::Settings; cursor=SettingsCount; }
        else admin.view=AdminView::Scores;
      } else if(key==Key::Up || key==Key::Down) {
        admin.view=AdminView((int(admin.view)+(key==Key::Up ? 2 : 1))%3);
      } else if(key==Key::Confirm) {
        if(admin.view==AdminView::Scores) admin.view=AdminView::Records;
        else if(admin.view==AdminView::Records) admin.recordPage=(admin.recordPage+1)%AdminRecordPages;
        else admin.action=(admin.action+1)%ForecastActions;
      } else {
        int direction=key==Key::Left ? -1 : 1;
        if(admin.view==AdminView::Records) admin.recordPage=unsigned((int(admin.recordPage)+direction+AdminRecordPages)%AdminRecordPages);
        else admin.form=unsigned((int(admin.form)+direction+8)%8);
      }
      return;
    }
    if(page==Page::Souvenirs) {
      if(key==Key::Back) { openMenu(MenuTab::Other); cursor=4; }
      else if(key==Key::Left || key==Key::Right || key==Key::Up || key==Key::Down) {
        int position=int(souvenirPosition(souvenirItem));
        if(key==Key::Left || key==Key::Right) position=(position+(key==Key::Left ? -1 : 1)+SouvenirCount)%SouvenirCount;
        if(key==Key::Up && position>=4) position-=4;
        if(key==Key::Down && position+4<int(SouvenirCount)) position+=4;
        souvenirItem=SouvenirOrder[position];
      }
      else if(key==Key::Confirm) {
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
      else if(key==Key::Confirm) {
        unsigned kind=souvenirRemove ? NoSouvenir : souvenirItem;
        if(m.souvenirs.place(souvenirSlot,kind)) { dirty=true; page=Page::Souvenirs; }
        else say("かざるぶんが ないよ",ms);
      }
      return;
    }
    if(page==Page::Home) {
      if(hasFarewell(m)) {
        if(key==Key::Confirm) openSleep(m,true);
        return;
      }
      if(key==Key::Down) openStatus(ms);
      else if(key==Key::Confirm) openMenu(MenuTab::Care);
      return;
    }
    if(page==Page::Status) {
      if(key==Key::Up || key==Key::Back) closeStatus(ms);
      return;
    }
    if(page==Page::Menu) {
      if(key==Key::Back) { home(); syncVisit(social); return; }
    }
    if(page==Page::Incoming || page==Page::VisitFarewell) {
      bool incoming=page==Page::Incoming;
      if(!incoming && social.phase!=VisitPhase::Visiting) { home(); return; }
      if(key==Key::Left || key==Key::Up) cursor=0;
      if(key==Key::Right || key==Key::Down) cursor=1;
      bool yes=key==Key::Confirm && cursor==0;
      bool no=key==Key::Back || (key==Key::Confirm && cursor==1);
      if(incoming) {
        if(yes && social.accept(m)) { intent=Intent::Accept; page=Page::Visit; focusContent(); }
        if(no) { intent=Intent::Reject; home(); }
      } else {
        if(yes) intent=Intent::Leave;
        if(no) { page=Page::Visit; focusContent(); }
      }
      return;
    }
    if(page==Page::Visit && social.phase==VisitPhase::Visiting) {
      if(key==Key::Confirm) openMenu(MenuTab::Other);
      else if(key==Key::Back && !social.guest) openVisitDialog(Page::VisitFarewell);
      return;
    }
    bool confirm=key==Key::Confirm;
    int direction=key==Key::Left || key==Key::Up ? -1 : key==Key::Right || key==Key::Down ? 1 : 0;
    if(page==Page::Prologue) {
      if(confirm && prologue+1==ProloguePages) openName(m);
      else if(confirm) ++prologue;
      return;
    }
    if(page==Page::SleepPromise) {
      if(confirm) page=Page::Sleep;
      if(key==Key::Back) openName(m);
      return;
    }
    if(page==Page::Name) {
      if(key==Key::Back) {
        if(m.settings.configured) { page=Page::Settings; cursor=0; }
        return;
      }
      if(!confirm) {
        name.move(key==Key::Left ? -1 : key==Key::Right ? 1 : 0, key==Key::Up ? -1 : key==Key::Down ? 1 : 0);
      } else if(name.selection==NameSelection::Tab) {
        name.move(0,1);
      } else if(name.selection==NameSelection::Letter) {
        if(!name.insert()) say("16もじまでだよ",ms);
        else toast=nullptr;
      } else if(name.selection==NameSelection::Erase) {
        name.erase(); toast=nullptr;
      } else {
        if(!validName(name.value)) say("なまえを いれてね",ms);
        else {
          memcpy(m.settings.username,name.value,17); dirty=true; toast=nullptr;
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
      if(clock.field<ClockEditor::ConfirmField && (key==Key::Up || key==Key::Down)) clock.adjust(key==Key::Up ? 1 : -1);
      if(confirm && clock.field==ClockEditor::ConfirmField) { clockApply=true; page=clockReturn; if(page==Page::Settings) cursor=ClockSetting; }
      else if(key==Key::Back && (!clockRequired || !m.settings.configured)) {
        if(!m.settings.configured) openName(m);
        else { page=Page::Settings; cursor=ClockSetting; }
      }
      return;
    }
    if(page==Page::Sleep) {
      if(key==Key::Left) field=0;
      if(key==Key::Right) field=1;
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
      if(key==Key::Back) {
        if(activity.round==Round::Debug) m.debugHit(0);
        if(activity.round==Round::Balance) m.played(0);
        bool balance=activity.game() || activity.balanceResult;
        bool debugging=activity.debugging() || activity.round==Round::Result;
        Round previous=activity.round;
        activity=Activity(); home(); dirty=true;
        if(balance) { page=Page::Games; cursor=0; }
        else if(previous!=Round::Evolution) {
          openMenu(MenuTab::Care);
          cursor=debugging ? 5 : previous==Round::Pet ? 3 : previous==Round::Snack ? 2 : previous==Round::Feed ? 1 : 0;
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
    if(page==Page::Visit) { if(key==Key::Back) intent=Intent::Leave; return; }
    if(page==Page::Credits) {
      if(key==Key::Back) { openMenu(MenuTab::Other); cursor=int(menuCount(m,menu))-1; }
      else if(direction || confirm) cursor=(cursor+(direction ? direction : 1)+int(CreditsPages))%int(CreditsPages);
      return;
    }
    if(page==Page::Sprites) {
      if(key==Key::Back) { page=Page::Settings; cursor=SpritesSetting; }
      else if(direction) cursor=(cursor+direction+int(PreviewForms))%int(PreviewForms);
      else if(confirm) field=(field+1)%5;
      return;
    }
    if(page==Page::Sensors) {
      if(key==Key::Back) { page=Page::Settings; cursor=SensorsSetting; }
      else if(direction || confirm) field=1-field;
      return;
    }
    if(key==Key::Back) {
      if(page==Page::MemoryFriends) page=Page::Memories;
      else if(page==Page::Target) { page=Page::Peers; cursor=int(chosenPeer); }
      else if(page==Page::Settings || page==Page::Memories || page==Page::Friends || page==Page::Peers) {
        if(page==Page::Peers) scanning=false;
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
          if(social.phase!=VisitPhase::Visiting) {
            previousMenu=menu; previousCursor=cursor; menuDirection=direction; menuAt=ms; menuAnimating=true;
            menu=menu==MenuTab::Care ? MenuTab::Other : MenuTab::Care;
          }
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
          else openVisitDialog(Page::VisitFarewell);
          return;
        }
        if(!m.canSocialize()) { result(m.pet.bugs ? Result::Ill : m.sleeping() ? Result::Sleeping : Result::Unavailable,ms); return; }
        startPeerSearch(social);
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
    } else if(page==Page::Peers && !scanning) {
      if(direction && peerCount) cursor=(cursor+direction+peerCount)%peerCount;
      if(confirm && peerCount) { chosenPeer=cursor; go=true; page=Page::Target; }
      if(confirm && !peerCount) startPeerSearch(social);
    } else if(page==Page::Target) {
      if(direction) go=!go;
      if(confirm && social.invite(m,peers[chosenPeer],go,m.random())) { intent=Intent::Invite; page=Page::Visit; }
    }
  }
};
}
