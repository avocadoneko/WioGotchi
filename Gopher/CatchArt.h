#pragma once
#include "Drawing.h"
#include "BalanceArt.h"
namespace gopher { namespace catch_art {
using namespace gopher;
constexpr int HeadY=143,CounterY=202;
constexpr uint16_t Mint=rgb(185,235,219),Trace=rgb(147,205,195);
template<class C> void letter(C& c,char value,int x,int y,uint16_t color,int scale=2) {
  static const uint8_t letters[][7]={
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
  if(value<'A' || value>'Z') return;
  for(int yy=0;yy<7;++yy) for(int xx=0;xx<5;++xx)
    if(letters[unsigned(value-'A')][yy]&(1u<<(4-xx))) c.fillRect(x+xx*scale,y+yy*scale,scale,scale,color);
}
template<class C> void fallingLetter(C& c,char value,int x,int y) {
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
    if(dx || dy) letter(c,value,x+dx,y+dy,Ink);
  letter(c,value,x,y,White);
}

template<class C> void star(C& c,int x,int y,uint16_t color,int scale=1) {
  c.fillRect(x+2*scale,y,scale,5*scale,color);
  c.fillRect(x,y+2*scale,5*scale,scale,color);
  c.fillRect(x+scale,y+scale,3*scale,3*scale,color);
}
template<class C> void backdrop(C& c,uint32_t frame) {
  c.fillRect(0,0,320,212,Mint);
  // Subtle traces frame the keyboard without using sky or clouds.
  for(int side=0;side<2;++side) {
    int x=side ? 302 : 17;
    c.fillRect(x,69,2,102,Trace);
    for(int i=0;i<3;++i) {
      int y=84+i*37;
      c.fillRect(side ? x-10 : x,y,12,2,Trace);
      c.fillRect(side ? x-10 : x+10,y,2,12,Trace);
      c.fillCircle(side ? x-9 : x+11,y+13,3,White);
      c.fillCircle(side ? x-9 : x+11,y+13,1,Trace);
    }
  }
  if(frame%34<13) { c.fillRect(16,77,3,4,Gold); c.fillRect(301,145,3,4,White); }
  c.fillRect(0,CounterY,320,10,rgb(151,174,211));
  c.fillRect(0,CounterY,320,3,Gold);
  c.fillRect(0,CounterY+3,320,2,White);
  for(int x=8;x<320;x+=39) c.fillRect(x,CounterY+7,23,2,Paper);
}
template<class C> void character(C& c,float center,Stage stage,Form form,uint32_t frame,bool pleased,bool weak,unsigned color=0) {
  BalanceSprite tile;
  unsigned pose=pleased ? 2 : 0;
  const GopherSprite& sprite=gopherSprites[gopherRow(stage,form)*4];
  int top=int(sprite.runs[0]/50);
  gopherArt(tile,0,0,1,stage,form,color,frame,false,pleased,weak,false,int(pose));
  // Uniform scaling preserves the round eyes. Both ages peek over the counter.
  int size=stage==Stage::Baby ? 120 : 85,left=int(lroundf(center))-size/2;
  for(int y=HeadY;y<CounterY;++y) for(int x=0;x<size;++x) {
    int sx=x*50/size,sy=top+(y-HeadY)*50/size;
    if(sy>=50) continue;
    uint8_t pixel=tile.pixels[sy*50+sx];
    if(pixel) c.drawPixel(left+x,y,BalanceSprite::color(pixel));
  }
  if(pleased) { star(c,int(center)-41,151,Gold); star(c,int(center)+37,159,White); }
}

template<class C> void number(C& c,unsigned value,int x,int y,int scale,uint16_t color) {
  static const uint8_t digits[][7]={
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}};
  char chars[12]; snprintf(chars,sizeof(chars),"%u",value);
  for(unsigned i=0;chars[i];++i) for(int yy=0;yy<7;++yy) for(int xx=0;xx<5;++xx)
    if(digits[unsigned(chars[i]-'0')][yy]&(1u<<(4-xx)))
      c.fillRect(x+(int(i)*6+xx)*scale,y+yy*scale,scale,scale,color);
}
inline int numberWidth(unsigned value,int scale) {
  int digits=1; while(value>=10) { value/=10; ++digits; }
  return (digits*6-1)*scale;
}
template<class C> void scoreHud(C& c,unsigned score,unsigned best,float age,uint32_t frame) {
  int jump=age>=0 && age<.35f ? int(sinf(age/.35f*3.14159f)*3) : 0;
  c.fillRoundRect(12,3,146,27,5,Blue);
  c.fillRoundRect(14,5,142,23,4,White);
  star(c,19,10,Gold,2);
  text(c,"SCORE",34,8,Ink);
  int x=145-numberWidth(score,3),y=7-jump;
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
    if(dx || dy) number(c,score,x+dx,y+dy,3,Ink);
  number(c,score,x,y,3,age<.35f ? Pink : Gold);
  if(age>=0 && age<.4f) {
    star(c,153,2+int(age*14),Pink);
    star(c,x-8,20,Blue);
  }
  char label[24]; snprintf(label,sizeof(label),"BEST %u",best);
  text(c,label,238,9,Ink);
  if(frame%70<20) c.fillRect(230,14,2,2,Gold);
}

template<class C> struct NarrowLabel {
  C& canvas; int left;
  NarrowLabel(C& target,int x):canvas(target),left(x) {}
  void drawPixel(int x,int y,uint16_t color) { canvas.drawPixel(left+x*11/14,y,color); }
  void fillRect(int x,int y,int w,int h,uint16_t color) {
    for(int yy=y;yy<y+h;++yy) for(int xx=x;xx<x+w;++xx) drawPixel(xx,yy,color);
  }
};
template<class C> void buttons(SceneCanvas<C>& c,bool again) {
  controls(c,"もどる",nullptr,nullptr);
  if(!again) return;
  // Keep the guide under the physical button while fitting all five kana.
  C& raw=c.canvas;
  raw.fillRoundRect(69,2,63,23,4,Ink);
  raw.fillRoundRect(70,3,61,19,3,Panel);
  raw.fillRect(75,4,51,1,White);
  NarrowLabel<C> label(raw,73); text(label,"もういちど",0,5,Ink);
}

template<class C> void popper(C& c,int x,int y,bool right,float age) {
  auto px=[&](int value) { return x+(right ? -value : value); };
  c.fillTriangle(px(-13),y+26,px(-6),y,px(10),y+11,Ink);
  c.fillTriangle(px(-10),y+22,px(-5),y+3,px(7),y+11,right ? Blue : Pink);
  c.fillTriangle(px(-8),y+13,px(-6),y+7,px(3),y+13,Gold);
  c.fillTriangle(px(-11),y+22,px(-9),y+17,px(-3),y+18,White);
  c.fillRect(px(-5),y-1,4,3,White);
  if(age>=0 && age<.18f) {
    star(c,px(5),y-8,Gold,2); star(c,px(15),y-1,White);
  }
}
template<class C> void recordParty(C& c,float age) {
  const uint16_t colors[]={Pink,Gold,Blue,White,rgb(167,149,215),rgb(244,151,76)};
  popper(c,35,175,false,age-.1f); popper(c,285,175,true,age-.2f);
  // Two bursts, with gravity and fluttering strips rather than static confetti.
  for(unsigned burst=0;burst<2;++burst) for(unsigned i=0;i<36;++i) {
    float t=age-(.1f+burst*1.15f+float(i%3)*.045f);
    if(t<0 || t>2.8f) continue;
    bool right=i%2;
    float vx=28+float(i*43%83),vy=65+float(i*29%83);
    int x=int((right ? 285 : 35)+(right ? -1 : 1)*vx*t+3*sinf(t*7+i));
    int y=int(175-vy*t+44*t*t);
    if(x<1 || x>315 || y<66 || y>200) continue;
    bool turned=(unsigned(t*12)+i)%3==0;
    c.fillRect(x,y,turned ? 4 : 2,turned ? 2 : 5,colors[(i+burst)%6]);
    if(i%7==0) {
      c.fillRect(x+2,y+4,3,1,colors[i%6]); c.fillRect(x+4,y+5,1,4,colors[i%6]);
    }
  }
}
template<class C> void result(C& c,unsigned score,float age,bool record) {
  c.fillRoundRect(65,71,190,68,5,Ink);
  c.fillRoundRect(67,73,186,64,4,White);
  const char* label="おしまい"; text(c,label,(320-textWidth(label))/2,77,Ink);
  unsigned shown=unsigned(score*fminf(1,age/.65f));
  int hop=age>.65f && age<1.05f ? int(sinf((age-.65f)/.4f*3.14159f)*3) : 0;
  int x=(320-numberWidth(shown,3))/2,y=96-hop;
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
    if(dx || dy) number(c,shown,x+dx,y+dy,3,Ink);
  number(c,shown,x,y,3,Gold);
  if(record) {
    const char* sub="しんきろく";
    text(c,sub,(320-textWidth(sub))/2,119,rgb(222,107,132));
    star(c,88,100,Gold,2); star(c,221,100,Pink,2);
    recordParty(c,age);
  }
}
template<class C> struct PortraitCanvas {
  C& canvas;
  explicit PortraitCanvas(C& target):canvas(target) {}
  void drawPixel(int x,int y,uint16_t color) { canvas.drawPixel(x,y-48,color); }
  void fillRect(int x,int y,int w,int h,uint16_t color) { canvas.fillRect(x,y-48,w,h,color); }
};
template<class C> void playMenu(C& canvas,const Model& m,unsigned selected) {
  canvas.fillRect(0,0,320,240,Paper); SceneCanvas<C> c(canvas);
  text(c,"あそぶ",118,4,Ink,320,2);
  for(unsigned item=0;item<2;++item) {
    int x=10+int(item)*155,center=x+72;
    c.fillRoundRect(x,43,145,162,5,item==selected ? Selected : Panel);
    if(!item) {
      c.fillTriangle(center-58,146,center+58,146,center,164,Ink);
      c.fillTriangle(center-54,148,center+54,148,center,161,Gold);
      gopherArt(c,center-50,48,2,m.pet.stage,m.pet.form,m.pet.color,0,false,false,false,false,0);
      text(c,"バランス",center-textWidth("バランス")/2,178);
    } else {
      PortraitCanvas<SceneCanvas<C>> portrait(c);
      character(portrait,float(center),m.pet.stage,m.pet.form,0,false,false,m.pet.color);
      c.fillRect(center-49,154,98,3,Gold); c.fillRect(center-49,157,98,3,Blue);
      fallingLetter(c,'G',center-36,75); fallingLetter(c,'O',center+23,66); fallingLetter(c,'P',center-5,55);
      text(c,"GOPHER",center-textWidth("GOPHER")/2,168);
      text(c,"もじあつめ",center-textWidth("もじあつめ")/2,186);
    }
  }
  controls(c,"もどる","きめる",nullptr);
}
template<class C> void game(C& c,const Model& m,const Activity& activity,uint32_t frame,uint32_t ms) {
  const LetterCatch& state=activity.letters;
  bool counting=activity.round==Round::CatchCountdown;
  bool ended=activity.round==Round::CatchResult;
  float age=float(uint32_t(ms-activity.started))/1000;
  backdrop(c,frame); c.fillRect(0,0,320,64,Paper);
  scoreHud(c,state.score,m.catchBest,state.seconds-state.lastPoint+(ended ? age : 0),frame);
  bool completed=!ended && state.seconds-state.completedAt<.65f;
  for(unsigned i=0;i<6;++i) {
    int x=50+int(i)*38,hop=state.caught==CatchWord[i] && state.seconds-state.lastPoint<.3f ? 2 : 0;
    bool filled=completed || (state.mask&(1u<<i));
    c.fillRoundRect(x,34-hop,30,25,3,filled ? Blue : Panel);
    letter(c,CatchWord[i],x+10,39-hop,filled ? White : rgb(115,155,188));
  }
  if(!counting) for(const CatchDrop& drop:state.drops) if(drop.active && drop.y>=79)
    fallingLetter(c,drop.letter,int(lroundf(drop.x))-5,int(lroundf(drop.y))-14);
  character(c,state.player,m.pet.stage,m.pet.form,frame,
    (!ended && state.seconds-state.lastCatch<.28f) || (ended && activity.catchRecord),ended && !activity.catchRecord,m.pet.color);
  if(completed) {
    for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
      if(dx || dy) text(c,"GOPHER!",104+dx,106+dy,Ink,320,2);
    text(c,"GOPHER!",104,106,White,320,2);
    for(unsigned i=0;i<10;++i) c.fillRect(55+int(i)*23,83+int((i*17+unsigned((state.seconds-state.completedAt)*90))%44),2,3,i%2 ? Pink : Gold);
  }
  if(counting) {
    char number[4]; snprintf(number,sizeof(number),"%d",clamp(3-int(age),1,3));
    text(c,number,148,95,Ink,320,3);
  }
  if(ended) result(c,state.score,age,activity.catchRecord);
  buttons(c,ended);
}
}
}
