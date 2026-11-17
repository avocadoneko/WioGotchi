#pragma once
#include "../Gopher/Render.h"

// Visual proposal only; no changes to the live model, save format or firmware.
namespace gopher { namespace souvenir_concept {
constexpr unsigned Count=12;
inline const char* name(unsigned item) {
  static const char* names[]={"このは","こいし","ぼたん","どんぐり","はなびら","しろいはな",
    "かいがら","うみのいし","もみじ","まつぼっくり","あかいみ","すず"};
  return names[item%Count];
}
inline const char* row(unsigned item,unsigned y) {
  static const char* sprites[Count][16]={
    {"","","         ggg","      gggGGg","    ggGGGLgg","   gGGGLLGGg","  gGGLLGGGGg","  gGLLGGGGg","  gLLGGGGg","   lGGGgg","   lggg","   l","","","",""},
    {"","","","","","      bbbb","    bbSSSbb","   bSHHHSSSb","  bSHHSSSSSSb","  bSSSSSSDDDb","   bDDDDDDDb","    bbbbbbb","","","",""},
    {"","","     bbbbbb","   bbSSSSSSbb","  bSHHHSSSSSSb","  bSHbSSSSbSSb"," bSSHSSSSSSSSSb"," bSSSSSSSSSSSSb"," bSSSbSSSSbSSSb","  bSSSSSSSSSSb","  bDDSSSSSSDDb","   bbDDDDDDbb","     bbbbbb","","",""},
    {"","       l","      ll","    lllllll","  llaaaaaaall"," laaaaaaaaaaal"," lllllllllllll","   lYYYYYYYl","   lYYYYYYYl","    lYYYYYl","    lYYYYYl","     lYYYl","      lYl","       l","",""},
    {"","","","","      ppp","     pPPHp","    pPPHHp","     pPPp","      pp","","","","","","",""},
    {"","","       HH","      HHHH","   HHHHYYHHHH","   HHHYYYYHHH","    HHYYYYHH","      HYYH","       gg","       g","    Gg g","     GGg","       g","","",""},
    {"","","","     ppppp","   ppHHHHHpp","  pHPHPHPHPHp","  pPHPHPHPHPp","  pPPHPHPHPPp","   pPPHPHPPp","    pPPHPPp","    pPPPPPp","     ppppp","","","",""},
    {"","","        b","      bbTb","     bTTHHb","    bTTHHHTb","   bTTHHTTTTb","   bTHHTTTTTb","    bTTTTTTb","    bTTTTDb","     bDDDb","      bbb","","","",""},
    {"       o","   o   o   o","   oO oOo Oo"," o OOoOOOoOO o","  oOOOOOOOOOo","   oOOOLOOOo","oOOOOOOLLOOOOOo"," oOOOOOLLOOOOo","   ooOOLLOoo","    oOOLLOo","   ooo l ooo","       l","","","",""},
    {"","       l","      lla","     laaal","    laYaaal","    laaaYal","   laYaaYaal","   laaaaaaal","   laYaaYaal","    laaaYal","    laYaaal","     laaal","      lll","","",""},
    {"","","       ggg","      gGGg","      ggg","    rr g rr","   rRRr rRRr","   rRHr rRHr","    rr r rr","      rRRr","      rRHr","       rr","","","",""},
    {"","","     p  p","     pppp","      YY","     lYYl","    lYYYYl","    lYHYYl","   lYHYYYYl","   lYYYYYYl","  lYYYYYYYYl","  llllllllll","      YY","","",""}
  };
  return sprites[item%Count][y];
}
inline uint16_t color(char pixel) {
  switch(pixel) {
    case 'b': return rgb(63,105,148);
    case 'S': return rgb(164,203,224);
    case 'D': return rgb(112,157,181);
    case 'H': return White;
    case 'g': return rgb(57,133,88);
    case 'G': return rgb(126,192,102);
    case 'L': return rgb(220,224,131);
    case 'l': return rgb(133,101,79);
    case 'a': return rgb(186,137,91);
    case 'Y': return rgb(250,201,103);
    case 'p': return rgb(208,126,153);
    case 'P': return rgb(251,184,204);
    case 'T': return rgb(110,220,216);
    case 'o': return rgb(171,100,70);
    case 'O': return rgb(247,150,86);
    case 'r': return rgb(176,77,86);
    case 'R': return rgb(239,113,123);
    default: return 0;
  }
}
template<class C> void item(C& c,unsigned kind,int x,int y,int size=16) {
  for(unsigned yy=0;yy<16;++yy) {
    const char* pixels=row(kind,yy);
    for(unsigned xx=0;pixels[xx];++xx) if(pixels[xx]!=' ') {
      int left=int(xx)*size/16,top=int(yy)*size/16;
      c.fillRect(x+left,y+top,(int(xx)+1)*size/16-left,(int(yy)+1)*size/16-top,color(pixels[xx]));
    }
  }
}
struct Collection {
  uint16_t counts[Count]={3,1,2,1,0,1,1,0,2,1,0,0};
  unsigned displayed[3]={0,1,8};
};
template<class C> void windowsill(C& c,const Collection& collection,int selected=-1) {
  for(unsigned slot=0;slot<3;++slot) {
    int x=22+int(slot)*24;
    if(int(slot)==selected) c.fillRoundRect(x-1,94,19,17,3,Selected);
    item(c,collection.displayed[slot],x,96,16);
  }
  if(selected>=0) {
    int x=30+selected*24;
    c.fillTriangle(x,117,x-4,123,x+4,123,Blue);
  }
}
template<class C> void inventory(C& c,const Collection& collection,unsigned selected) {
  c.fillRect(0,0,320,212,Paper); title(c,"おみやげ");
  unsigned known=0; for(unsigned count:collection.counts) known+=count>0;
  char count[24]; snprintf(count,sizeof(count),"%u/%u",known,Count); text(c,count,270,6,White);
  for(unsigned i=0;i<Count;++i) {
    int x=8+int(i%4)*78,y=34+int(i/4)*47;
    c.fillRoundRect(x,y,70,43,4,i==selected ? Selected : Panel);
    if(collection.counts[i]) {
      item(c,i,x+21,y+2,26);
      snprintf(count,sizeof(count),"%uこ",unsigned(collection.counts[i]));
      text(c,count,x+41,y+26,Ink,x+69);
    } else text(c,"？",x+28,y+12,rgb(112,151,181));
  }
  text(c,name(selected),12,184);
  snprintf(count,sizeof(count),"%uこ もってる",unsigned(collection.counts[selected])); text(c,count,183,184);
  controls(c,"もどる","かざる","へや");
}
template<class C> void found(C& c,unsigned kind) {
  c.fillRoundRect(105,40,202,61,6,Panel);
  item(c,kind,115,50,36);
  text(c,"みつけた！",164,48); text(c,name(kind),164,72);
}
template<class C> void placement(C& c,const Collection& collection,unsigned kind,int selected) {
  windowsill(c,collection,selected);
  c.fillRoundRect(105,40,202,61,6,Panel);
  item(c,kind,115,50,36);
  text(c,name(kind),164,48); text(c,"←→ ばしょ",164,72);
  controls(c,"もどる","おく","はずす");
}
} }
