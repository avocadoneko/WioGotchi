#pragma once
#include "Drawing.h"
#include <stdio.h>
namespace gopher {
template<class C> void adminChance(C& c,unsigned basisPoints,int x,int y,uint16_t color=Ink) {
  char value[16]; snprintf(value,sizeof(value),"%u.%02u%%",basisPoints/100,basisPoints%100);
  text(c,value,x,y,color);
}
template<class C> void adminScores(C& c,const Model& model,const AdminState& state) {
  const EvolutionScores scores=evolutionScores(model.pet,model.friendCount);
  title(c,model.pet.stage==Stage::Adult ? "かんり しんかずみの しさん" : "かんり いまのきろくで しんか");
  text(c,"すがた",8,33); text(c,"てん",199,33); text(c,"かくりつ",248,33);
  for(unsigned form=0;form<8;++form) {
    int y=53+int(form)*17;
    if(form==state.form) c.fillRoundRect(3,y-1,314,17,3,Selected);
    uint16_t color=form==state.form || form==7 || scores.weights[form] ? Ink : rgb(104,123,145);
    text(c,formName(Form(form)),8,y,color,171);
    char value[20];
    if(form==7) snprintf(value,sizeof(value),"--");
    else snprintf(value,sizeof(value),"%lu",(unsigned long)scores.points[form]);
    text(c,value,244-textWidth(value),y,color,251);
    adminChance(c,scores.chance(form),250,y,color);
  }
  text(c,"↑↓ きりかえ  ←→ すがた",8,194);
  controls(c,"もどる","きろく");
}
template<class C> void adminRecords(C& c,const Model& model,const AdminState& state) {
  const Pet& p=model.pet; const Tendencies& t=p.traits;
  const EvolutionScores scores=evolutionScores(p,model.friendCount);
  title(c,"そだちの きろく");
  char value[80]; snprintf(value,sizeof(value),"%u/3",state.recordPage+1); text(c,value,280,6,White);
  auto row=[&](unsigned line,const char* label) { text(c,label,10,33+int(line)*20,Ink,317); };
  if(state.recordPage==0) {
    snprintf(value,sizeof(value),"%luせだい  %s",(unsigned long)model.generation,p.stage==Stage::Baby ? "ベビー" : p.stage==Stage::Adult ? "おとな" : "そのほか"); row(0,value);
    uint32_t age=model.age(); snprintf(value,sizeof(value),"そだてた %luにち %luじかん",(unsigned long)(age/Day),(unsigned long)(age%Day/Hour)); row(1,value);
    if(p.stage==Stage::Baby) {
      uint32_t duration=QuickLifecycle ? ReviewTimings.baby : NormalTimings.baby,left=age<duration ? duration-age : 0;
      snprintf(value,sizeof(value),"しんかまで %luじかん %luぷん",(unsigned long)(left/Hour),(unsigned long)(left%Hour/Minute));
    } else snprintf(value,sizeof(value),"しんかは ベビーの あと");
    row(2,value);
    snprintf(value,sizeof(value),"おなか     %ld / 10000",(long)p.food); row(3,value);
    snprintf(value,sizeof(value),"ごきげん   %ld / 10000",(long)p.joy); row(4,value);
    snprintf(value,sizeof(value),"けんこう   %ld / 10000",(long)p.health); row(5,value);
    snprintf(value,sizeof(value),"なつきど   %ld / 10000",(long)p.bond); row(6,value);
    snprintf(value,sizeof(value),"バグ %uひき  うんち %uこ",unsigned(p.bugs),unsigned(p.poop)); row(7,value);
  } else if(state.recordPage==1) {
    snprintf(value,sizeof(value),"おきていた %luぷん",(unsigned long)t.awake); row(0,value);
    unsigned healthy=t.awake ? unsigned(uint64_t(t.healthy)*100/t.awake) : 0;
    snprintf(value,sizeof(value),"げんき %luぷん (%u%%)",(unsigned long)t.healthy,healthy); row(1,value);
    unsigned cheerful=t.awake ? unsigned(uint64_t(t.cheerful)*100/t.awake) : 0;
    snprintf(value,sizeof(value),"ごきげんよし %luぷん (%u%%)",(unsigned long)t.cheerful,cheerful); row(2,value);
    snprintf(value,sizeof(value),"ふちょう %luぷん",(unsigned long)t.neglected); row(3,value);
    snprintf(value,sizeof(value),"バグのじかん %luぷん",(unsigned long)t.buggy); row(4,value);
    snprintf(value,sizeof(value),"しずかな ねむり %luぷん",(unsigned long)t.rested); row(5,value);
    snprintf(value,sizeof(value),"はっしょうの きろく %u/240",unsigned(p.risk)); row(6,value);
    unsigned cooldown=model.now<p.nextDebug ? unsigned((p.nextDebug-model.now+59)/60) : 0;
    snprintf(value,sizeof(value),"たいじまで %uぷん",cooldown); row(7,value);
  } else {
    snprintf(value,sizeof(value),"なでる %u  クリア %u",unsigned(t.pets),unsigned(t.plays)); row(0,value);
    snprintf(value,sizeof(value),"まんぷく おやつ %uかい",unsigned(t.excessSnacks)); row(1,value);
    snprintf(value,sizeof(value),"あそんだ あいて %uにん",scores.people); row(2,value);
    snprintf(value,sizeof(value),"こうりゅう %u  おでかけ %u",unsigned(t.socialDays),unsigned(t.outings)); row(3,value);
    snprintf(value,sizeof(value),"うごき %luぷん %uにち",(unsigned long)scores.movement,scores.activeDays); row(4,value);
    snprintf(value,sizeof(value),"1にちめ %u  2にちめ %u",unsigned(t.movement[0]),unsigned(t.movement[1])); row(5,value);
    snprintf(value,sizeof(value),"3にちめ %u  4にちめ %u",unsigned(t.movement[2]),unsigned(t.movement[3])); row(6,value);
    row(7,"ゆうこうな かいすうを きろく");
  }
  text(c,"↑↓ きりかえ  ←→ きろく",8,194);
  controls(c,"もどる","つぎ");
}
template<class C> void adminForecast(C& c,const Model& model,const AdminState& state) {
  title(c,"もしも きろくを ふやすと");
  const EvolutionScores current=evolutionScores(model.pet,model.friendCount);
  text(c,formName(Form(state.form)),8,35,Ink,242); adminChance(c,current.chance(state.form),250,35);
  text(c,forecastName(state.action),8,57);
  text(c,"ほかの きろくは そのまま",8,78);
  static const unsigned counts[]={1,5,10,30,100};
  for(unsigned i=0;i<5;++i) {
    unsigned count=counts[i]; ForecastResult projected=forecast(model,state.action,count);
    int y=100+int(i)*18; char value[24];
    const char* unit=state.action==unsigned(ForecastAction::Movement) ? "ぷん" :
      state.action>=unsigned(ForecastAction::Rest) ? "じかん" : "かい";
    snprintf(value,sizeof(value),"+%u%s",count,unit); text(c,value,12,y);
    if(!projected.possible) { text(c,"できない",183,y); text(c,"--",275,y); continue; }
    if(state.form==7) snprintf(value,sizeof(value),"--");
    else snprintf(value,sizeof(value),"%luてん",(unsigned long)projected.scores.points[state.form]);
    text(c,value,244-textWidth(value),y,Ink,251); adminChance(c,projected.scores.chance(state.form),250,y);
  }
  text(c,"↑↓ きりかえ  ←→ すがた",8,194);
  controls(c,"もどる","おせわ");
}
template<class C> void adminScreen(C& c,const Model& model,const AdminState& state) {
  if(state.view==AdminView::Scores) adminScores(c,model,state);
  else if(state.view==AdminView::Records) adminRecords(c,model,state);
  else adminForecast(c,model,state);
}
}
