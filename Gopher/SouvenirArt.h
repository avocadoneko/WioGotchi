#pragma once
#include "Drawing.h"
#include "SouvenirSprites.h"
namespace gopher { namespace souvenir_art {
template<class C> void windowsill(C& c,const Souvenirs& collection,int selected=-1) {
  for(unsigned slot=0;slot<3;++slot) {
    int x=22+int(slot)*24;
    if(int(slot)==selected) c.fillRoundRect(x-1,94,19,17,3,Selected);
    if(collection.displayed[slot]!=NoSouvenir) item(c,collection.displayed[slot],x,96,16);
  }
  if(selected>=0) {
    int x=30+selected*24;
    c.fillTriangle(x,117,x-4,123,x+4,123,Blue);
  }
}
template<class C> void inventory(C& c,const Souvenirs& collection,unsigned selected) {
  c.fillRect(0,0,320,212,Paper); title(c,"おたから");
  unsigned known=0; for(unsigned count:collection.counts) known+=count>0;
  char count[24]; snprintf(count,sizeof(count),"%u/%u",known,SouvenirCount); text(c,count,270,6,White);
  for(unsigned i=0;i<SouvenirCount;++i) {
    unsigned kind=SouvenirOrder[i];
    int x=8+int(i%4)*78,y=34+int(i/4)*47;
    c.fillRoundRect(x,y,70,43,4,kind==selected ? Selected : Panel);
    if(collection.counts[kind]) {
      item(c,kind,x+21,y+2,26);
      snprintf(count,sizeof(count),"%uこ",unsigned(collection.counts[kind]));
      text(c,count,x+66-textWidth(count),y+26,Ink,x+70);
    } else text(c,"？",x+28,y+12,rgb(112,151,181));
  }
  text(c,souvenirName(collection.counts[selected] ? selected : NoSouvenir),12,184);
  snprintf(count,sizeof(count),"%uこ もってる",unsigned(collection.counts[selected])); text(c,count,183,184);
  controls(c,"もどる",collection.counts[selected] ? "かざる" : nullptr,"へや");
}
template<class C> void found(C& c,unsigned kind,int center,int top) {
  char message[48]; snprintf(message,sizeof(message),"%s GET！",souvenirName(kind));
  int width=textWidth(message),x=clamp(center-width/2,4,316-width);
  int y=top-60; if(y<28) y=28;
  int itemX=clamp(center-15,4,286),itemY=y+20;
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx) if(dx || dy) {
    text(c,message,x+dx,y+dy,Ink);
    item(c,kind,itemX+dx,itemY+dy,30,Ink);
  }
  text(c,message,x,y,White);
  item(c,kind,itemX,itemY,30);
}
template<class C> void placement(C& c,const Souvenirs& collection,unsigned kind,int selected,bool remove=false) {
  c.fillRoundRect(105,40,202,61,6,Panel);
  item(c,kind,115,50,36);
  text(c,souvenirName(kind),164,48);
  c.fillRoundRect(159,70,53,23,3,remove ? Paper : Selected); text(c,"おく",171,73);
  bool occupied=collection.displayed[selected]!=NoSouvenir;
  if(occupied) { c.fillRoundRect(218,70,81,23,3,remove ? Selected : Paper); text(c,"はずす",237,73); }
  bool available=collection.counts[kind]>0;
  controls(c,"もどる",available ? remove ? "はずす" : "おく" : nullptr,nullptr);
}
} }
