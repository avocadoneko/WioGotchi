#pragma once
#include "RoomArt.h"
#include "SeasonalRoom.h"
#include "SouvenirArt.h"
#include "BalanceArt.h"
#include "CatchArt.h"
#include "AdminArt.h"
#include "CreatorIcon.generated.h"
#include <stdio.h>
namespace gopher {
template<class C> void room(C& c,unsigned hour,unsigned minute=0,room_art::PcMode mode=room_art::PcMode::Coding,uint32_t frame=0) {
  room_art::drawRoom(c,hour,minute,mode,frame);
}
template<class C> void room(C& c,const Model& model,room_art::PcMode mode,uint32_t frame,const Souvenirs* preview=nullptr,int selected=-1) {
  ClockEditor date; date.begin(model.now);
  seasonal_room::drawRoom(c,date.month,date.day,date.hour,date.minute,mode,frame);
  souvenir_art::windowsill(c,preview ? *preview : model.souvenirs,selected);
}
template<class C> void balanceSky(C& c,SkyPeriod period,uint32_t frame,bool cleared=false,uint32_t passed=0) {
  if(period==SkyPeriod::Night) {
    balanceNightSky(c,frame,cleared,passed);
    picture(c,Illustration::Moon,263,16,36);
    return;
  }
  if(period==SkyPeriod::Sunset) sunsetSky(c,0,0,320,212);
  else c.fillRect(0,0,320,212,rgb(186,218,230));
  if(cleared) {
    balanceRainbow(c,passed);
    picture(c,Illustration::Cloud,8,97,80); picture(c,Illustration::Cloud,232,97,80);
  } else {
    picture(c,Illustration::Cloud,12,23,80); picture(c,Illustration::Cloud,217,41,90);
  }
}
template<class C> void egg(C& c,int x,int y,uint32_t frame) {
  int wiggle=frame%38<4 ? 2 : 0;
  x+=wiggle;
  c.fillCircle(x,y,24,Ink); c.fillCircle(x,y-13,18,Ink);
  c.fillCircle(x,y,21,White); c.fillCircle(x,y-13,15,White);
  heart(c,x-8,y-5,Pink,2);
  c.fillCircle(x-11,y-19,3,Selected); c.fillCircle(x+12,y+12,3,Selected);
  c.fillRect(x+9,y-18,3,9,Gold); c.fillRect(x+6,y-15,9,3,Gold);
  c.fillRect(x-12,y+11,3,9,Gold); c.fillRect(x-15,y+14,9,3,Gold);
}
inline uint32_t placementHash(uint32_t value) {
  value^=value>>16; value*=0x7feb352du; value^=value>>15; value*=0x846ca68bu;
  return value^(value>>16);
}
template<class C> struct FloorClip {
  C& canvas;
  explicit FloorClip(C& target):canvas(target) {}
  void fillRect(int x,int y,int w,int h,uint16_t color) {
    int left=x<0 ? 0 : x,top=y<0 ? 0 : y;
    int right=x+w>320 ? 320 : x+w,bottom=y+h>212 ? 212 : y+h;
    if(right>left && bottom>top) canvas.fillRect(left,top,right-left,bottom-top,color);
  }
};
template<class C> void floorPoop(C& c,const Model& m,unsigned count,uint32_t cleanedAfter,int sweep=-20) {
  // Stable per cleaning cycle: adding a pile does not move the existing ones.
  // Use an independent hash so drawing never changes evolution's random state.
  uint32_t seed=placementHash(uint32_t(m.id)^uint32_t(m.id>>32)^m.generation^m.pet.born^cleanedAfter);
  uint32_t random=seed;
  uint8_t slots[39],ordered[39];
  for(unsigned i=0;i<39;++i) slots[i]=uint8_t(i);
  for(unsigned i=38;i>0;--i) {
    random=placementHash(random+0x9e3779b9u); unsigned at=random%(i+1);
    uint8_t swap=slots[i]; slots[i]=slots[at]; slots[at]=swap;
  }
  unsigned used=0;
  // First piles use the open floor beside Gopher and in front of the bed.
  for(unsigned pass=0;pass<2;++pass) for(uint8_t slot:slots) {
    bool open=slot%13>=10 || (slot/13==2 && slot%13<4);
    if(open==(pass==0)) ordered[used++]=slot;
  }
  const unsigned visible=count<39 ? count : 39;
  FloorClip<C> clipped(c);
  for(unsigned i=0;i<visible;++i) {
    unsigned slot=ordered[i]; uint32_t jitter=placementHash(seed+slot*0x9e3779b9u);
    int x=3+int(slot%13)*24+int(jitter%7), bottom=191+int(slot/13)*8+int((jitter>>8)%5);
    if(x<sweep) x=sweep;
    if(x<320) poopArt(clipped,x,bottom);
  }
  if(count>39 && sweep<0) {
    char total[16]; snprintf(total,sizeof(total),"x%u",count);
    int width=textWidth(total)+10;
    c.fillRoundRect(315-width,188,width,23,3,Paper); text(c,total,320-width,190);
  }
}
template<class C> void floorPoop(C& c,const Model& m) { floorPoop(c,m,m.pet.poop,m.pet.lastCare[unsigned(Care::Clean)]); }
template<class C> void awayNote(C& c) { room_art::awayNote(c); }
inline room_art::PcMode roomPcMode(const Model& model,const Social& social) {
  if(social.phase==VisitPhase::Visiting && social.guest) return room_art::PcMode::Away;
  return model.sleeping() ? room_art::PcMode::Sleeping : room_art::PcMode::Coding;
}
template<class C> void home(C& c,const Model& m,const Ui& ui,const Social& social,const Activity& activity,uint32_t ms,const Souvenirs* preview=nullptr,int selected=-1) {
  room(c,m,roomPcMode(m,social),ui.frame,preview,selected);
  if(social.phase==VisitPhase::Visiting) {
    if(social.guest) { awayNote(c); return; }
    gopherArt(c,60,105,2,m.pet.stage,m.pet.form,m.pet.color,ui.frame,false,ui.frame%60<25);
    gopherArt(c,164,105,2,social.peer.stage,social.peer.form,social.peer.color,ui.frame+18,false,ui.frame%60>=25);
    return;
  }
  if(m.pet.stage==Stage::Waiting) return;
  if(m.pet.stage==Stage::Egg) { egg(c,161,169,ui.frame); return; }
  if(activity.round==Round::Clean) floorPoop(c,m,activity.cleanedPoop,activity.cleanedAfter,cleaningMopX(uint32_t(ms-activity.started))+42);
  else floorPoop(c,m);
  if(m.pet.stage==Stage::Angel && !m.sleeping()) {
    c.fillRoundRect(98,32,207,29,4,Paper); text(c,"おわかれの じかん",108,38);
    gopherArt(c,110,74,2,Stage::Angel,Form::Maru,0,ui.frame);
    return;
  }
  bool sick=m.pet.bugs>0;
  bool finding=ui.page==Page::Home && ui.foundCount && !elapsed(ms,ui.foundAt,4000) && !sick;
  bool celebrating=!sick && activity.cleanCelebrating(ms);
  bool asleep=m.sleeping(), happy=celebrating || activity.round==Round::Pet || activity.round==Round::Feed || activity.round==Round::Snack || (m.pet.joy>7000 && ui.frame%160<30);
  Stage stage=m.pet.stage;
  if(stage==Stage::Angel && m.memoryCount) stage=m.memories[m.memoryCount-1].stage;
  if(asleep) {
    RoomPose pose=sleepingPose(stage);
    pose.y-=sleepBreath(ui.frame);
    room_art::CharacterCanvas<C> body(c,pose.x,pose.y,stage==Stage::Adult);
    gopherArt(body,0,0,pose.scale,stage,m.pet.form,m.pet.color,ui.frame,true,false,false,true);
    sleepingZs(c,pose.x+roomExtent(stage)-17,pose.y-4,ui.frame,skyPeriod((m.now/Hour)%24)==SkyPeriod::Night);
    return;
  }
  RoomPose pose=sick ? sickPose(stage) : ui.roomMotion.pose(stage,ui.frame,m.pet.health>2500,activity.round==Round::None);
  if(celebrating || finding) pose=ui.roomMotion.pose(stage,ui.frame,false,false);
  if(activity.round==Round::Refuse) pose.x+=ui.frame%8<4 ? -4 : 4;
  int center=pose.x+roomExtent(stage)/2,ground=pose.y+roomExtent(stage);
  int jump=sick ? 0 : activity.cleanJump(ms,pose.scale); pose.y-=jump;
  int feet=pose.y+roomExtent(stage),shadow=9*pose.scale-jump/3;
  c.fillRoundRect(center-shadow,ground-2,2*shadow,4,2,(m.now/Hour)%24<6 || (m.now/Hour)%24>=19 ? rgb(72,87,104) : rgb(184,146,113));
  int walkPose=pose.walking ? int((ui.frame/3)%2) : -1;
  room_art::CharacterCanvas<C> body(c,pose.x,pose.y,stage==Stage::Adult);
  gopherArt(body,0,0,pose.scale,stage,m.pet.form,m.pet.color,ui.frame,false,happy,sick || m.pet.health<2500,false,walkPose,finding ? false : pose.left,sick,finding);
  if(finding) {
    const GopherSprite& sprite=gopherSprites[gopherRow(stage,m.pet.form)*4];
    int top=pose.y+body.coordinate(int(sprite.runs[0]/50)*pose.scale);
    souvenir_art::found(c,ui.foundItem,center,top);
  }
  if(sick) {
    const GopherSprite& sprite=gopherSprites[gopherRow(stage,m.pet.form)*4+sickSpritePose(gopherRow(stage,m.pet.form))];
    sicknessEffects(c,center,pose.y+body.coordinate(int(sprite.runs[0]/50)*pose.scale),pose.scale,ui.frame);
  }
  if(celebrating) {
    heart(c,clamp(center-17*pose.scale,0,311),pose.y-6,Pink);
    heart(c,clamp(center+17*pose.scale-9,0,311),pose.y-12,Pink);
  }
  if(activity.round==Round::Pet) {
    picture(c,Illustration::Pet,clamp(center-24+int(sinf(ui.frame*0.2f)*12),0,272),clamp(pose.y-24,3,160),48);
    picture(c,Illustration::Heart,clamp(pose.x+roomExtent(stage)-10,0,288),clamp(pose.y-12,4,170),32);
  }
  if(activity.round==Round::Feed) picture(c,Illustration::Meal,center-20,feet-40,40);
  if(activity.round==Round::Snack) icon(c,1,center-16,feet-34,true,32);
  if(activity.round==Round::Clean) {
    FloorClip<C> clipped(c);
    mopArt(clipped,cleaningMopX(uint32_t(ms-activity.started)),162,48);
  }
  FlySwarm flies; flies.seed=uint32_t(m.id)^m.pet.born^m.generation;
  for(unsigned i=0;i<m.pet.bugs;++i) {
    FlyPoint point=flies.position(i,ui.frame*80);
    int flyX=174+int((point.x-28)*116/264),flyY=45+int((point.y-58)*90/102);
    bug(c,flyX-16,flyY-16,2,ui.frame+i*3);
  }
}
template<class C> void menuGrid(C& c,const Model& m,const Social& social,MenuTab tab,int cursor) {
  unsigned count=menuCount(m,tab);
  for(unsigned j=0;j<count;++j) {
    unsigned item=menuItem(j,tab,hasFarewell(m),adminEnabled(m)); int x=8+int(j%MenuColumns)*105,y=20+int(j/MenuColumns)*91;
    c.fillRoundRect(x,y,96,82,6,int(j)==cursor ? Selected : Panel);
    const char* label=menuName(item,social);
    icon(c,item,x+32,y+10,true,32); text(c,label,x+(96-textWidth(label))/2,y+55,Ink,x+95);
  }
}
template<class C> void visitDialog(C& c,const char* question,int cursor,const char* peer=nullptr) {
  c.fillRoundRect(16,44,288,118,8,Blue);
  c.fillRoundRect(18,46,284,114,6,Paper);
  if(peer) text(c,peer,(320-textWidth(peer))/2,57);
  text(c,question,(320-textWidth(question))/2,peer ? 84 : 74);
  const char* choices[]={"はい","いいえ"};
  for(int i=0;i<2;++i) {
    int x=40+i*132;
    bool selected=cursor==i;
    c.fillRoundRect(x,112,108,36,5,selected ? Ink : Panel);
    if(selected) c.fillRoundRect(x+2,114,104,32,3,Blue);
    text(c,choices[i],x+(108-textWidth(choices[i])*2)/2,118,Ink,x+108,2);
  }
}
inline int sceneInset(Page page,const Model& model,const Activity& activity) {
  switch(page) {
    case Page::Home: case Page::Menu: case Page::Status: case Page::Prologue: case Page::Visit:
    case Page::Incoming: case Page::VisitFarewell: case Page::SouvenirSlot: case Page::Games:
      return 28;
    case Page::Admin:
      return adminEnabled(model) ? 0 : 28;
    case Page::Activity:
      return activity.debugging() || (activity.round==Round::Result && !activity.balanceResult) ? 0 : 28;
    default:
      return 0;
  }
}
template<class C> void renderScene(SceneCanvas<C>& c,const Model& m,const Ui& ui,const Social& social,const Activity& activity,uint32_t ms) {
  c.fillRect(0,0,320,240,Paper);
  char buf[96];
  if(ui.page==Page::Prologue) {
    room(c,m,roomPcMode(m,social),ui.frame);
    if(ui.prologue) egg(c,161,140,ui.frame);
    static const char* lines[ProloguePages]={"あるひ　いえに　かえると","たまごが　ひとつ　ありました"};
    c.fillRoundRect(10,172,300,35,5,Paper); text(c,lines[ui.prologue],22,182);
    for(unsigned i=0;i<ProloguePages;++i) c.fillCircle(285+int(i)*13,14,3,i==ui.prologue ? Blue : Panel);

  } else if(ui.page==Page::SleepPromise) {
    title(c,"ねるじかんは？");
    picture(c,Illustration::Moon,64,45,52); picture(c,Illustration::Sun,201,45,52); egg(c,160,92,ui.frame);
    const char* first="ねるじかん　を　まもって";
    const char* second="けんこうな　まいにちを　おくろう";
    text(c,first,(320-textWidth(first))/2,136);
    text(c,second,(320-textWidth(second))/2,164);

  } else if(ui.page==Page::Games) {
    catch_art::playMenu(c.canvas,m,unsigned(ui.cursor));
  } else if(ui.page==Page::Activity && activity.catching()) {
    catch_art::game(c,m,activity,ui.frame,ms);
  } else if(ui.page==Page::Activity && activity.game()) {
    SkyPeriod period=skyPeriod((m.now/Hour)%24);
    balanceSky(c,period,ui.frame);
    bool counting=activity.round==Round::BalanceCountdown;
    balanceArt(c,m,counting ? 0 : activity.balance.angle,ui.frame,0,0,counting ? 0 : activity.balance.filteredTilt);
    if(activity.round==Round::BalanceCountdown) snprintf(buf,sizeof(buf),"%d",clamp(3-int(uint32_t(ms-activity.started)/1000),1,3));
    else snprintf(buf,sizeof(buf),"あと %u",activity.balance.remaining());
    text(c,buf,(320-textWidth(buf)*2)/2,15,period==SkyPeriod::Night ? White : Ink,320,2);

  } else if(ui.page==Page::Activity && activity.round==Round::Result && activity.balanceResult) {
    SkyPeriod period=skyPeriod((m.now/Hour)%24);
    uint32_t passed=uint32_t(ms-activity.started);
    balanceSky(c,period,ui.frame,activity.balanceCleared,passed);
    uint16_t labelColor=period==SkyPeriod::Night ? White : Ink;
    if(activity.balanceCleared) {
      const uint16_t colors[]={Pink,Gold,Blue,White};
      for(unsigned i=0;period!=SkyPeriod::Night && i<18;++i) {
        int x=int((i*47+5)%308),y=8+int((passed/15+i*31)%190);
        c.fillRect(x,y,3+int(i%2)*2,3+int(i%3),colors[i%4]);
      }
      balanceArt(c,m,0,ui.frame,2,activity.balanceClearJump(ms));
      const char* label=passed<400 ? "0" : "クリア!";
      text(c,label,(320-textWidth(label)*2)/2,10,labelColor,320,2);
    } else {
      balanceArt(c,m,activity.balance.angle,ui.frame,0,0,activity.balance.filteredTilt,activity.balance.fallen ? passed : 0);
      text(c,"ざんねん",104,10,labelColor,320,2);
      snprintf(buf,sizeof(buf),"あと %uびょう",activity.result); text(c,buf,(320-textWidth(buf))/2,50,labelColor);
    }

  } else if(ui.page==Page::Activity && activity.debugging()) {
    c.fillRect(0,0,320,212,Paper); title(c,"たいじ");
    c.fillCircle(160,100,44,White); c.fillCircle(160,100,42,Panel);
    c.fillCircle(160,100,13,rgb(150,218,166));
    float seconds=float(uint32_t(ms-activity.started))/1000;
    for(unsigned i=0;i<m.pet.bugs;++i) {
      FlyPoint point=activity.flies.position(i,ms);
      bug(c,int(point.x)-16,int(point.y)-16,2,ui.frame+i*3);
    }
    if(activity.counting()) { snprintf(buf,sizeof(buf),"%d",clamp(3-int(seconds),1,3)); text(c,buf,152,85,Ink,320,2); }
    else { snprintf(buf,sizeof(buf),"あと %d",clamp(10-int(seconds),0,10)); text(c,buf,240,6,White); }
    const char* instruction="まるに　はいったら　ふきとばせ！";
    text(c,instruction,(320-textWidth(instruction))/2,185);

  } else if(ui.page==Page::Activity && activity.round==Round::Result && !activity.balanceResult) {
    title(c,"たいじ");
    if(!activity.result) snprintf(buf,sizeof(buf),"%s",activity.debugTimedOut ? "じかんぎれ" : "ミス");
    else snprintf(buf,sizeof(buf),"%u%s たいじ！",activity.result,activity.result==1 ? "ぴき" : "ひき");
    text(c,buf,(320-textWidth(buf)*2)/2,104,Ink,320,2);

  } else if(ui.page==Page::VisitFarewell) {
    home(c,m,ui,social,activity,ms);
    visitDialog(c,"かえってもらいますか？",ui.cursor);

  } else if(ui.page==Page::Home || ui.page==Page::Visit || ui.page==Page::Incoming || ui.page==Page::Activity) {
    home(c,m,ui,social,activity,ms);
    if(ui.page==Page::Visit && social.phase!=VisitPhase::Visiting) {
      c.fillRoundRect(22,84,276,60,7,Paper); text(c,"おへんじを まってるよ",38,105);
    }
    if(ui.page==Page::Incoming) {
      visitDialog(c,"いっしょに あそぶ？",ui.cursor,social.peer.name);
    }
    if(ui.page==Page::Activity) {
      float seconds=float(ms-activity.started)/1000;
      if(activity.round==Round::Evolution) {
        if(seconds<1.0f && (ms/160)%2==0) c.fillRect(72,38,180,177,Paper);
        else if(seconds>1.2f) { c.fillRoundRect(14,5,292,26,5,Paper); text(c,m.pet.stage==Stage::Baby ? "ベビゴーファー" : formName(m.pet.form),20,10); }
      }

    }
  } else if(ui.page==Page::Menu) {
    if(ui.menuSliding(ms)) {
      int offset=ui.menuOffset(ms);
      MenuCanvas<SceneCanvas<C>> previous(c,offset-ui.menuDirection*320),next(c,offset);
      menuGrid(previous,m,social,ui.previousMenu,ui.previousCursor);
      menuGrid(next,m,social,ui.menu,ui.cursor);
    } else menuGrid(c,m,social,ui.menu,ui.cursor);
    const char* section=ui.menu==MenuTab::Care ? "おせわ" : "そのた";
    if(social.phase==VisitPhase::Visiting) snprintf(buf,sizeof(buf),"%s",section);
    else snprintf(buf,sizeof(buf),"%s  %u/2",section,ui.menu==MenuTab::Care ? 1 : 2);
    text(c,buf,(320-textWidth(buf))/2,197);
    if(social.phase!=VisitPhase::Visiting) {
      c.fillTriangle(15,204,22,197,22,211,Ink);
      c.fillTriangle(305,204,298,197,298,211,Ink);
    }

  } else if(ui.page==Page::Souvenirs) {
    souvenir_art::inventory(c,m.souvenirs,ui.souvenirItem);
  } else if(ui.page==Page::SouvenirSlot) {
    Souvenirs preview=m.souvenirs; preview.place(ui.souvenirSlot,ui.souvenirRemove ? NoSouvenir : ui.souvenirItem);
    home(c,m,ui,social,activity,ms,&preview,ui.souvenirSlot);
    souvenir_art::placement(c,m.souvenirs,ui.souvenirItem,ui.souvenirRemove);
  } else if(ui.page==Page::Admin) {
    if(adminEnabled(m)) adminScreen(c,m,ui.admin);
    else { home(c,m,ui,social,activity,ms); }
  } else if(ui.page==Page::Status) {
    home(c,m,ui,social,activity,ms);
    StatusCanvas<SceneCanvas<C>> panel(c,ui.statusOffset(ms));
    panel.fillRect(0,0,320,90,Panel); panel.fillRect(0,89,320,3,Blue);
    const char* labels[]={"おなか","けんこう","なつきど","ごきげん"};
    int values[]={m.pet.food,m.pet.health,m.pet.bond,m.pet.joy};
    for(unsigned i=0;i<4;++i) {
      int x=12+int(i%2)*160,y=3+int(i/2)*43;
      text(panel,labels[i],x,y);
      for(unsigned j=0;j<4;++j) {
        unsigned fill=unsigned(clamp(int(level(values[i]))-int(j)*2,0,2));
        statusIcon(panel,i==0 ? Illustration::Meal : i==1 ? Illustration::Status : i==2 ? Illustration::Heart : Illustration::Play,x+int(j)*32,y+16,fill);
      }
    }

  } else if(ui.page==Page::Credits) {
    unsigned page=unsigned(ui.cursor)%CreditsPages;
    title(c,creditTitle(page));
    if(page==0) {
      int x=(320-int(CreatorIconSize))/2;
      for(unsigned i=0;i<CreatorIconRunCount;++i) {
        const uint16_t* run=creatorIconRuns+i*3;
        c.fillRect(x+int(run[0]%CreatorIconSize),33+int(run[0]/CreatorIconSize),run[1],1,run[2]);
      }
      text(c,CreatorName,(320-textWidth(CreatorName)*2)/2,174,Ink,320,2);
    } else for(unsigned i=0;i<8;++i) {
      const char* line=creditLine(page,i);
      text(c,line,(320-textWidth(line))/2,38+int(i)*21);
    }

    snprintf(buf,sizeof(buf),"%u/%u",unsigned(ui.cursor)+1,CreditsPages); text(c,buf,277,6,White);
  } else if(ui.page==Page::Clock) {
    title(c,"いまなんじ？"); text(c,"ひづけと じかんを あわせてね",14,36);
    const int xs[]={16,136,224,68,180},ys[]={63,63,63,124,124},widths[]={104,72,72,72,72};
    const char* labels[]={"ねん","つき","ひ","じ","ふん"};
    const unsigned values[]={ui.clock.year,ui.clock.month,ui.clock.day,ui.clock.hour,ui.clock.minute};
    for(unsigned i=0;i<ClockEditor::ConfirmField;++i) {
      c.fillRoundRect(xs[i],ys[i],widths[i],35,4,ui.clock.field==i ? Selected : Panel);
      snprintf(buf,sizeof(buf),i ? "%02u" : "%04u",values[i]);
      text(c,buf,xs[i]+(widths[i]-textWidth(buf)*2)/2,ys[i]+3,Ink,320,2);
      text(c,labels[i],xs[i]+(widths[i]-textWidth(labels[i]))/2,ys[i]+39);
    }
    selectionButton(c,"けってい",220,214,92,ui.clock.field==ClockEditor::ConfirmField);

  } else if(ui.page==Page::Settings) {
    title(c,"せってい");
    text(c,ui.sdBackupOk ? "SD OK" : ui.sdBackupError ? "SD !" : ui.sdAvailable ? "SD..." : "SD --",244,6,White);
    const char* labels[]={"なまえ","ねるじかん","おと","しょうとう","あかるさ","つうしん","センサー","とけい","すがたをみる"};
    for(unsigned i=0;i<settingsCount(m);++i) {
      bool compact=settingsCount(m)>8;
      int spacing=compact ? (settingsCount(m)>9 ? 18 : 19) : 22,y=(compact ? 30 : 35)+int(i)*spacing;
      if(ui.cursor==int(i)) c.fillRoundRect(8,y-2,304,spacing-1,3,Selected);
      text(c,i==SettingsCount ? "かんり" : labels[i],18,y);
      if(i==0) text(c,m.settings.username,171,y,Ink,311);
      else if(i==1) { snprintf(buf,sizeof(buf),"%02u:%02u-%02u:%02u",m.settings.bed/60,m.settings.bed%60,m.settings.wake/60,m.settings.wake%60); text(c,buf,177,y); }
      else if(i==4) { snprintf(buf,sizeof(buf),"%u%%",m.settings.brightness); text(c,buf,240,y); }
      else if(i<6) text(c,(i==2 ? m.settings.sound : i==3 ? m.settings.autoOff : social.enabled) ? "ON" : "OFF",246,y);
      else if(i==unsigned(ClockSetting)) { snprintf(buf,sizeof(buf),"%02u:%02u",unsigned(m.now/3600%24),unsigned(m.now/60%60)); text(c,buf,240,y); }
    }

  } else if(ui.page==Page::Sensors) {
    unsigned total=0; for(unsigned value:m.pet.traits.movement) total+=value;
    if(!ui.field) {
      title(c,"センサー"); text(c,"めやす 0-100",220,6,White);
      const char* labels[]={"うごき","あかるさ","おと"};
      const float values[]={ui.sensors.motionLevel,ui.sensors.lightLevel,ui.sensors.soundLevel};
      for(unsigned i=0;i<3;++i) {
        int y=38+int(i)*47;
        bool available=i==0 ? ui.sensorOk && ui.sensors.motion.initialized : ui.sensors.ambientReady;
        unsigned value=Sensors::percent(values[i]);
        text(c,labels[i],14,y);
        snprintf(buf,sizeof(buf),"%u",value); text(c,available ? buf : "--",278,y);
        c.fillRoundRect(14,y+21,292,13,3,Panel);
        if(available && value) c.fillRoundRect(15,y+22,6+int(value)*284/100,11,3,Blue);
      }
      text(c,ui.sensorOk ? ui.sensors.motionLevel>=20 ? "うごいてる" : "じっとしてる" : "センサーなし",130,38);
    } else {
      title(c,"うごきの きろく"); text(c,"ベビーの あいだ",14,36);
      for(unsigned i=0;i<3;++i) {
        int y=65+int(i)*32;
        c.fillRoundRect(12,y-3,296,27,4,Panel);
        snprintf(buf,sizeof(buf),"%uにちめ",i+1); text(c,buf,24,y);
        snprintf(buf,sizeof(buf),"%uふん",m.pet.traits.movement[i]); text(c,buf,303-textWidth(buf),y);
      }
      c.fillRect(14,165,292,2,Blue); text(c,"ごうけい",24,179);
      snprintf(buf,sizeof(buf),"%uふん",total); text(c,buf,303-textWidth(buf),179);
    }

  } else if(ui.page==Page::Sprites) {
    static const char* poses[]={"じどう","ふだん","しぐさ","うれしい","おやすみ"};
    title(c,poses[ui.field%5]);
    unsigned row=unsigned(ui.cursor)%PreviewForms;
    gopherArt(c,85,32,3,previewStage(row),previewForm(row),0,ui.frame,false,false,false,false,ui.field-1);
    const char* name=previewName(row);
    text(c,name,(320-textWidth(name))/2,190);

    snprintf(buf,sizeof(buf),"%u/%u",row+1,PreviewForms); text(c,buf,277,6,White);
  } else if(ui.page==Page::Name) {
    title(c,"おなまえは？");
    const NameEditor& editor=ui.name;
    c.fillRoundRect(10,39,300,31,4,Panel);
    for(unsigned i=0;i<strlen(editor.value);++i) {
      char letter[]={editor.value[i],0}; text(c,letter,20+int(i)*13,46);
    }
    snprintf(buf,sizeof(buf),"%u/16",unsigned(strlen(editor.value))); text(c,buf,260,46);
    for(unsigned i=0;i<NameEditor::TabCount;++i) {
      int x=7+int(i)*78,width=72;
      bool selected=editor.selection==NameSelection::Tab && editor.group==i;
      c.fillRoundRect(x,78,width,20,3,selected ? Blue : editor.group==i ? Selected : Panel);
      const char* label=NameEditor::tab(i);
      text(c,label,x+(width-textWidth(label))/2,80,selected ? White : Ink);
    }
    const char* letters=NameEditor::letters(editor.group);
    for(unsigned i=0;i<strlen(letters);++i) {
      int x=7+int(i%NameEditor::Columns)*39,y=104+int(i/NameEditor::Columns)*20;
      bool selected=editor.selection==NameSelection::Letter && editor.cell==i;
      c.fillRoundRect(x,y,33,18,3,selected ? Blue : Panel);
      char letter[]={letters[i],0}; text(c,letter,x+12,y+2,selected ? White : Ink);
    }
    selectionButton(c,"けす",8,214,70,editor.selection==NameSelection::Erase);
    selectionButton(c,"けってい",220,214,92,editor.selection==NameSelection::Confirm);

  } else if(ui.page==Page::Sleep) {
    title(c,"ねるじかんの やくそく");
    const char* labels[]={"ねる","おきる"};
    for(unsigned i=0;i<2;++i) {
      int x=12+int(i)*152;
      c.fillRoundRect(x,61,144,82,6,ui.field==int(i) ? Selected : Panel);
      text(c,labels[i],x+(144-textWidth(labels[i]))/2,72);
      unsigned value=i ? ui.wake : ui.bed;
      snprintf(buf,sizeof(buf),"%02u:%02u",value/60,value%60);
      text(c,buf,x+(144-2*textWidth(buf))/2,99,Ink,320,2);
    }
    text(c,"↑↓ じかん  ←→ いどう",15,184);

  } else if(ui.page==Page::Memories) {
    title(c,"おもいで");
    if(!m.memoryCount) text(c,"まだ きろくは ないよ",25,100);
    else {
      const Memory& memory=m.memories[ui.memory];
      gopherArt(c,16,56,2,memory.stage,memory.form,memory.color,ui.frame);
      text(c,memory.stage==Stage::Adult ? formName(memory.form) : "ベビゴーファー",131,55,Ink,318);
      snprintf(buf,sizeof(buf),"%luせだい",(unsigned long)memory.generation); text(c,buf,139,89);
      snprintf(buf,sizeof(buf),"%luにち %luじかん",(unsigned long)(memory.lived/Day),(unsigned long)(memory.lived%Day/Hour)); text(c,buf,139,118);
      text(c,causeName(memory.cause),139,149);
    }
    text(c,"←→ えらぶ",12,190);

  } else if(ui.page==Page::Friends || ui.page==Page::MemoryFriends) {
    title(c,"ともだち");
    unsigned shown=0;
    for(unsigned offset=0;offset<m.friendCount && shown<5;++offset) {
      unsigned index=(ui.cursor+offset)%m.friendCount;
      uint32_t count=ui.page==Page::Friends ? m.friends[index].total : m.memories[ui.memory].visits[index];
      if(!count) continue;
      int y=43+int(shown++)*30; text(c,m.friends[index].name,15,y,Ink,225);
      snprintf(buf,sizeof(buf),"%luかい",(unsigned long)count); text(c,buf,238,y);
    }
    if(!shown) text(c,"まだ きろくは ないよ",25,100);
    text(c,"↑↓ えらぶ",12,190);

  } else if(ui.page==Page::Peers) {
    title(c,"おでかけ");
    if(!ui.peerCount) {
      const char* result=ui.scanFailed ? "つうしん できないよ" : "みつからなかったよ";
      text(c,ui.scanning ? "さがしてる" : result,34,96);
      if(!ui.scanning) {
        c.fillRoundRect(24,129,174,30,4,Selected);
        text(c,"もういちど さがす",34,136);
      }
    }
    unsigned start=unsigned(ui.cursor)/5*5;
    for(unsigned i=start;i<ui.peerCount && i<start+5;++i) {
      int y=40+int(i-start)*32;
      if(ui.cursor==int(i)) c.fillRoundRect(12,y-3,296,28,4,Selected);
      text(c,ui.peers[i].name,28,y);
    }

  } else if(ui.page==Page::Target) {
    title(c,ui.peers[ui.chosenPeer].name);
    c.fillRoundRect(ui.go ? 20 : 170,88,130,55,6,Selected);
    text(c,"いく",69,106); text(c,"よぶ",219,106);
  }
  if(ui.toast && !elapsed(ms,ui.toastAt,2800)) {
    int y=ui.page==Page::Name ? 38 : 181;
    c.fillRoundRect(7,y,306,33,5,Ink); text(c,ui.toast,15,y+9,Paper,313);
  }
  if(ui.saveError) { c.fillRect(304,3,12,12,Pink); text(c,"!",307,1,Ink); }
}
template<class C> void render(C& canvas,const Model& m,const Ui& ui,const Social& social,const Activity& activity,uint32_t ms) {
  int inset=sceneInset(ui.page,m,activity);
  if(inset) canvas.fillRect(0,0,320,inset,Paper);
  SceneCanvas<C> scene(canvas,inset);
  renderScene(scene,m,ui,social,activity,ms);
  if(ui.page==Page::Home || (ui.page==Page::Admin && !adminEnabled(m))) roomControls(scene,hasFarewell(m));
  else if(ui.page==Page::Status) rightHint(canvas,"↑ とじる");
}
}
