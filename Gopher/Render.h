#pragma once
#include "Ui.h"
#include "Art.h"
#include "Font.h"
#include <stdio.h>
namespace gopher {
template<class C> void text(C& c,const char* value,int x,int y,uint16_t color=Ink,int limit=320) {
  const uint8_t* p=reinterpret_cast<const uint8_t*>(value);
  while(*p) {
    uint32_t cp=*p++;
    if(cp>=0xe0 && cp<0xf0 && p[0] && p[1]) { cp=((cp&15)<<12)|((p[0]&63)<<6)|(p[1]&63); p+=2; }
    else if(cp>=0xc0 && cp<0xe0 && *p) { cp=((cp&31)<<6)|(*p++&63); }
    int advance=cp<128 ? 8 : 14;
    if(x+14>limit) break;
    for(unsigned i=0;i<glyphCount;++i) if(glyphs[i].code==cp) {
      for(int yy=0;yy<16;++yy) for(int xx=0;xx<14;++xx) if(glyphs[i].rows[yy]&(1u<<(13-xx))) {
        c.drawPixel(x+xx,y+yy,color); if(cp<128 && advance<xx+2) advance=xx+2;
      }
      break;
    }
    x+=advance;
  }
}
template<class C> void title(C& c,const char* label) { c.fillRect(0,0,320,28,Green); text(c,label,12,6,Paper); }
template<class C> void footer(C& c,const char* label="←→ えらぶ  B きめる  C もどる") { c.fillRect(0,216,320,24,Paper); text(c,label,8,220,Ink); }
template<class C> void icon(C& c,unsigned kind,int x,int y,bool filled=true) {
  uint16_t color=filled ? Ink : rgb(205,202,187);
  if(kind==0) {
    c.fillTriangle(x+11,y,x,y+17,x+22,y+17,color);
    c.fillTriangle(x+11,y+3,x+3,y+15,x+19,y+15,filled ? Paper : rgb(235,231,215));
    c.fillRect(x+8,y+10,7,8,color);
  } else if(kind==1) {
    c.fillCircle(x+11,y+10,9,filled ? Gold : color);
    c.fillRect(x+9,y+1,3,19,color); c.fillRect(x+2,y+8,18,3,color);
  } else if(kind==2) {
    c.fillRect(x+10,y,3,13,color); c.fillTriangle(x+10,y+9,x+2,y+20,x+22,y+20,color);
  } else if(kind==3) heart(c,x+2,y+2,filled ? Pink : color,2);
  else if(kind==4) { c.fillTriangle(x+11,y+2,x,y+19,x+22,y+19,color); c.fillRect(x,y+4,23,3,color); }
  else if(kind==5) bug(c,x+3,y+2,2);
  else if(kind==6) { c.fillRect(x+2,y,18,22,color); c.fillRect(x+5,y+3,12,19,Paper); c.fillRect(x+13,y+11,3,3,color); }
  else if(kind==7) { c.fillRect(x+1,y+3,21,17,color); c.fillRect(x+4,y+6,4,11,Paper); c.fillRect(x+10,y+10,4,7,Paper); c.fillRect(x+16,y+14,3,3,Paper); }
  else if(kind==8) { c.fillRect(x+1,y,21,22,color); c.fillRect(x+4,y+3,15,16,Paper); heart(c,x+7,y+7,Pink); }
  else if(kind==9) { c.fillCircle(x+6,y+5,4,color); c.fillCircle(x+17,y+5,4,color); c.fillRect(x+2,y+10,9,10,color); c.fillRect(x+13,y+10,9,10,color); }
  else if(kind==10) { c.fillCircle(x+11,y+11,10,color); c.fillCircle(x+11,y+11,4,Paper); c.fillRect(x+9,y-2,4,26,color); c.fillCircle(x+11,y+11,3,Paper); }
  else { c.fillCircle(x+11,y+4,7,Gold); c.fillCircle(x+11,y+4,4,Paper); c.fillCircle(x+11,y+15,6,color); }
}
template<class C> void room(C& c,unsigned hour) {
  bool night=hour<6 || hour>=19;
  uint16_t wall=night ? rgb(91,111,141) : hour<10 ? rgb(255,239,210) : Paper;
  uint16_t floor=night ? rgb(100,108,127) : rgb(220,184,148);
  uint16_t sky=night ? rgb(43,64,101) : hour<10 ? rgb(255,219,160) : rgb(174,220,226);
  c.fillRect(0,0,320,240,wall); c.fillRect(0,177,320,63,floor);
  c.fillRect(0,174,320,4,Ink);
  for(int y=195;y<240;y+=22) c.fillRect(0,y,320,1,night ? rgb(89,95,115) : rgb(200,160,126));
  c.fillRect(15,29,77,80,Ink); c.fillRect(19,33,69,72,sky);
  c.fillCircle(68,50,11,night ? Paper : Gold);
  if(night) { c.fillCircle(73,46,10,sky); c.fillRect(30,46,2,2,Paper); c.fillRect(40,78,2,2,Paper); }
  else { c.fillRoundRect(24,78,24,8,3,Paper); c.fillRoundRect(56,68,26,7,3,Paper); }
  c.fillRect(51,32,4,73,Ink); c.fillRect(18,66,70,4,Ink);
  c.fillRect(238,123,67,6,Ink); c.fillRect(244,129,5,45,Ink); c.fillRect(294,129,5,45,Ink);
  c.fillRect(250,89,42,30,Ink); c.fillRect(254,93,34,22,night ? rgb(90,145,148) : rgb(142,195,180));
  c.fillRect(268,119,6,4,Ink); c.fillRect(258,132,28,3,Ink);
  c.fillRect(258,98,18,2,Paper); c.fillRect(258,103,26,2,Paper); c.fillRect(262,108,17,2,Paper);
  c.fillRoundRect(12,161,76,39,5,Ink); c.fillRect(16,165,68,29,Pink);
  c.fillRoundRect(20,166,19,16,3,Paper); c.fillRect(44,165,3,29,Paper);
  c.fillRoundRect(88,212,164,15,7,night ? rgb(94,145,141) : rgb(163,197,161));
}
template<class C> void egg(C& c,int x,int y,uint32_t frame) {
  int wiggle=frame%38<4 ? 2 : 0;
  c.fillCircle(x+wiggle,y,24,Ink); c.fillCircle(x+wiggle,y-13,18,Ink);
  c.fillCircle(x+wiggle,y,21,Paper); c.fillCircle(x+wiggle,y-13,15,Paper);
  c.fillRect(x-12+wiggle,y-9,8,7,Gold); c.fillRect(x+8+wiggle,y+4,9,7,Green);
  c.fillRect(x-5+wiggle,y+12,5,5,Pink);
}
template<class C> void home(C& c,const Model& m,const Ui& ui,const Social& social,const Activity& activity) {
  room(c,(m.now/Hour)%24);
  if(social.phase==VisitPhase::Visiting) {
    if(social.guest) { text(c,"るす",143,110); return; }
    gopherArt(c,29,105,2,m.pet.stage,m.pet.form,m.pet.color,ui.frame,false,ui.frame%60<25);
    gopherArt(c,193,105,2,social.peer.stage,social.peer.form,social.peer.color,ui.frame+18,false,ui.frame%60>=25);
    c.fillRect(135,143,50,7,Ink); c.fillRect(145,113,30,26,Ink); c.fillRect(148,116,24,19,Green);
    c.fillRect(142,151,4,28,Ink); c.fillRect(174,151,4,28,Ink);
    text(c,m.settings.username,20,8,Ink,155); text(c,social.peer.name,174,8,Ink,315); return;
  }
  if(m.pet.stage==Stage::Waiting) return;
  if(m.pet.stage==Stage::Egg) { egg(c,161,169,ui.frame); return; }
  if(m.pet.stage==Stage::Angel && !m.sleeping()) {
    c.fillCircle(160,78,24,Gold); c.fillCircle(160,78,18,(m.now/Hour)%24>=19 ? rgb(91,111,141) : Paper);
    c.fillCircle(118,145,20,Paper); c.fillCircle(202,145,20,Paper);
    const Memory& memory=m.memories[m.memoryCount ? m.memoryCount-1 : 0];
    gopherArt(c,110,98,2,memory.stage,memory.form,memory.color,ui.frame,false,true);
    return;
  }
  bool asleep=m.sleeping(), happy=activity.round==Round::Pet || activity.round==Round::Feed || activity.round==Round::Snack || (m.pet.joy>7000 && ui.frame%160<30);
  Stage stage=m.pet.stage;
  if(stage==Stage::Angel && m.memoryCount) stage=m.memories[m.memoryCount-1].stage;
  if(asleep) {
    gopherArt(c,17,111,1,stage,m.pet.form,m.pet.color,ui.frame,true);
    text(c,"z",74,111,Paper); return;
  }
  int bob=m.pet.health>2500 && ui.frame%24<12 ? -2 : 0;
  int x=85+(m.pet.form==Form::Dere && stage==Stage::Adult && ui.frame%100<40 ? 5 : 0);
  if(activity.round==Round::Refuse) x+=ui.frame%8<4 ? -5 : 5;
  gopherArt(c,stage==Stage::Baby ? x+25 : x,(stage==Stage::Baby ? 103 : 58)+bob,stage==Stage::Baby ? 2 : 3,stage,m.pet.form,m.pet.color,ui.frame,false,happy,m.pet.health<2500);
  if(activity.round==Round::Pet) {
    c.fillRoundRect(145+int(sinf(ui.frame*0.2f)*12),stage==Stage::Baby ? 92 : 47,43,16,4,Paper);
    c.fillRect(162,stage==Stage::Baby ? 81 : 36,20,14,Paper); heart(c,225,57,Pink,2);
  }
  if(activity.round==Round::Feed) {
    c.fillRoundRect(139,188,46,17,4,Paper); c.fillRect(145,201,34,5,Ink);
    c.fillTriangle(163,174,148,195,178,195,Paper); c.fillRect(158,188,10,9,Ink);
  }
  if(activity.round==Round::Snack) {
    c.fillCircle(165,190,14,Ink); c.fillCircle(165,190,11,Gold);
    c.fillRect(158,183,3,3,Ink); c.fillRect(169,188,3,3,Ink); c.fillRect(161,195,3,3,Ink);
  }
  if(activity.round==Round::Clean) {
    int broom=35+int(ui.frame%25)*7;
    c.fillRect(broom,166,4,35,Gold); c.fillTriangle(broom+2,194,broom-8,212,broom+13,212,Green);
    c.fillRect(broom-16,210,3,3,Paper); c.fillRect(broom-25,205,3,3,Paper);
  }
  if(m.pet.poop) for(unsigned i=0;i<m.pet.poop;++i) {
    int px=19+int(i)*23; c.fillRoundRect(px,207,19,9,3,Ink); c.fillRoundRect(px+3,201,13,8,3,Ink); c.fillRect(px+6,197,6,5,Ink);
  }
  if(activity.round!=Round::Debug) for(unsigned i=0;i<m.pet.bugs;++i) bug(c,95+int(i)*58,45+int(sinf(ui.frame*0.2f+i)*5),2);
  if(!m.pet.bugs && (m.pet.food<5000 || m.pet.joy<5000)) {
    c.fillRoundRect(233,35,48,36,5,Paper); c.fillTriangle(239,67,244,78,251,67,Paper);
    icon(c,m.pet.food<5000 ? 0 : 4,246,42);
  }
}
template<class C> void render(C& c,const Model& m,const Ui& ui,const Social& social,const Activity& activity,uint32_t ms) {
  c.fillRect(0,0,320,240,Paper);
  char buf[96];
  if(ui.page==Page::Home || ui.page==Page::Visit || ui.page==Page::Incoming || ui.page==Page::Activity) {
    home(c,m,ui,social,activity);
    if(ui.page==Page::Visit && social.phase!=VisitPhase::Visiting) {
      c.fillRoundRect(22,84,276,60,7,Paper); text(c,"おへんじを まってるよ",38,105);
    }
    if(ui.page==Page::Incoming) {
      c.fillRoundRect(14,66,292,100,7,Paper); text(c,social.peer.name,30,79);
      text(c,"いっしょに あそぶ？",30,107); text(c,"B いいよ   C またね",30,139);
    }
    if(ui.page==Page::Activity) {
      float seconds=float(ms-activity.started)/1000;
      if(activity.counting()) {
        c.fillCircle(160,103,30,Paper); snprintf(buf,sizeof(buf),"%d",3-int(seconds)); text(c,buf,155,97);
      } else if(activity.round==Round::Balance) {
        c.fillRect(0,0,320,240,rgb(186,218,230));
        c.fillRoundRect(18,45,65,18,8,Paper); c.fillRoundRect(220,75,80,20,10,Paper);
        int lift=int(activity.balance.angle*70);
        c.fillTriangle(49,187-lift,270,187+lift,160,208,Ink);
        c.fillTriangle(56,184-lift,263,184+lift,160,201,Gold);
        gopherArt(c,110+int(activity.balance.angle*70),76,2,m.pet.stage,m.pet.form,m.pet.color,ui.frame);
        snprintf(buf,sizeof(buf),"%d",int(ceilf(20-activity.balance.seconds))); text(c,buf,150,19);
      } else if(activity.round==Round::Debug) {
        float jump=debugAccuracy(seconds);
        for(unsigned i=0;i<m.pet.bugs;++i) bug(c,75+int(i)*77,69-int(jump*40),2);
        snprintf(buf,sizeof(buf),"%d",10-int(seconds)); text(c,buf,152,8);
      } else if(activity.round==Round::Result) {
        c.fillRoundRect(48,85,224,66,7,Paper);
        if(activity.balanceResult) snprintf(buf,sizeof(buf),"%uびょう",activity.result);
        else snprintf(buf,sizeof(buf),"%u",activity.result);
        text(c,buf,141,109);
      } else if(activity.round==Round::Evolution) {
        if(seconds<1.0f && (ms/160)%2==0) c.fillRect(72,38,180,177,Paper);
        else if(seconds>1.2f) { c.fillRoundRect(14,5,292,26,5,Paper); text(c,m.pet.stage==Stage::Baby ? "ベビゴーファー" : formName(m.pet.form),20,10); }
      }
    }
  } else if(ui.page==Page::Menu) {
    unsigned start=unsigned(ui.cursor)/6*6, count=m.pet.stage==Stage::Angel && !m.sleeping() ? 12 : 11;
    for(unsigned j=0;j<6 && start+j<count;++j) {
      unsigned item=start+j; int x=8+int(j%3)*105,y=20+int(j/3)*91;
      bool selected=int(item)==ui.cursor;
      c.fillRoundRect(x,y,96,82,6,selected ? rgb(212,231,205) : rgb(241,229,203));
      if(selected) { c.fillRect(x,y,96,3,Green); c.fillRect(x,y+79,96,3,Green); }
      icon(c,item,x+36,y+13); text(c,menuName(item),x+5,y+55,Ink,x+95);
    }
    footer(c);
  } else if(ui.page==Page::Status) {
    title(c,m.pet.stage==Stage::Adult ? formName(m.pet.form) : m.pet.stage==Stage::Baby ? "ベビゴーファー" : "じょうたい");
    const char* labels[]={"おなか","けんこう","なつきど","ごきげん"};
    int values[]={m.pet.food,m.pet.health,m.pet.bond,m.pet.joy};
    for(unsigned i=0;i<4;++i) {
      int x=12+int(i%2)*158,y=42+int(i/2)*67;
      text(c,labels[i],x,y);
      for(unsigned j=0;j<4;++j) {
        bool full=j<level(values[i]);
        if(i==0) icon(c,0,x+int(j)*33,y+23,full);
        else if(i==1) heart(c,x+int(j)*33,y+24,full ? Pink : rgb(211,207,190),2);
        else if(i==2) heart(c,x+int(j)*33,y+24,full ? Gold : rgb(211,207,190),2);
        else { c.fillCircle(x+10+int(j)*33,y+33,9,full ? Gold : rgb(211,207,190)); c.fillRect(x+6+int(j)*33,y+30,2,2,Ink); c.fillRect(x+12+int(j)*33,y+30,2,2,Ink); }
      }
    }
    snprintf(buf,sizeof(buf),"%luせだい  %luにち %luじかん",(unsigned long)m.generation,(unsigned long)(m.age()/Day),(unsigned long)(m.age()%Day/Hour)); text(c,buf,12,190);
    footer(c,"C もどる");
  } else if(ui.page==Page::Settings) {
    title(c,"せってい");
    const char* labels[]={"なまえ","ねるじかん","おと","しょうとう","あかるさ","つうしん"};
    for(unsigned i=0;i<6;++i) {
      int y=37+int(i)*28;
      if(ui.cursor==int(i)) c.fillRoundRect(8,y-2,304,25,3,rgb(219,233,207));
      text(c,labels[i],18,y);
      if(i==0) text(c,m.settings.username,171,y,Ink,311);
      else if(i==1) { snprintf(buf,sizeof(buf),"%02u:%02u-%02u:%02u",m.settings.bed/60,m.settings.bed%60,m.settings.wake/60,m.settings.wake%60); text(c,buf,177,y); }
      else if(i==4) { snprintf(buf,sizeof(buf),"%u%%",m.settings.brightness); text(c,buf,240,y); }
      else text(c,(i==2 ? m.settings.sound : i==3 ? m.settings.autoOff : social.enabled) ? "ON" : "OFF",246,y);
    }
    footer(c);
  } else if(ui.page==Page::Name) {
    title(c,"なまえ");
    for(unsigned i=0;i<16;++i) {
      int x=15+int(i%8)*37,y=72+int(i/8)*50;
      if(int(i)==ui.field) c.fillRoundRect(x-5,y-5,30,33,4,rgb(213,231,205));
      char letter[]={i<strlen(ui.name) ? ui.name[i] : '_',0}; text(c,letter,x+3,y);
    }
    text(c,"↑↓ もじ  ←→ いどう",15,178); footer(c,"B きめる  C けす  A もどる");
  } else if(ui.page==Page::Sleep) {
    title(c,"ねるじかん");
    const char* labels[]={"ねる","おきる"};
    for(unsigned i=0;i<2;++i) {
      int y=65+int(i)*57;
      if(ui.field==int(i)) c.fillRoundRect(22,y-8,276,40,6,rgb(213,231,205));
      text(c,labels[i],40,y);
      unsigned value=i ? ui.wake : ui.bed; snprintf(buf,sizeof(buf),"%02u:%02u",value/60,value%60); text(c,buf,196,y);
    }
    footer(c,"↑↓ じかん  ←→ いどう  B きめる");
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
    footer(c,"←→ えらぶ  B ともだち  C もどる");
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
    footer(c,"↑↓ えらぶ  C もどる");
  } else if(ui.page==Page::Peers) {
    title(c,"おでかけ");
    if(!ui.peerCount) text(c,ui.scanning ? "さがしてる" : "ちかくに いるかな？",34,96);
    unsigned start=unsigned(ui.cursor)/5*5;
    for(unsigned i=start;i<ui.peerCount && i<start+5;++i) {
      int y=40+int(i-start)*32;
      if(ui.cursor==int(i)) c.fillRoundRect(12,y-3,296,28,4,rgb(213,231,205));
      text(c,ui.peers[i].name,28,y);
    }
    footer(c);
  } else if(ui.page==Page::Target) {
    title(c,ui.peers[ui.chosenPeer].name);
    c.fillRoundRect(ui.go ? 20 : 170,88,130,55,6,rgb(213,231,205));
    text(c,"いく",69,106); text(c,"よぶ",219,106); footer(c);
  }
  if(ui.toast && !elapsed(ms,ui.toastAt,2800)) {
    c.fillRoundRect(7,181,306,33,5,Ink); text(c,ui.toast,15,190,Paper,313);
  }
  if(ui.saveError) { c.fillRect(304,3,12,12,Pink); text(c,"!",307,1,Ink); }
}
}
