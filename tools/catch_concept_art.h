#pragma once
// Artwork for the review clip only; not part of the firmware.
#include "../Gopher/Render.h"
namespace catch_concept {
using namespace gopher;
constexpr int HeadY=143,CounterY=202;
constexpr uint16_t Mint=rgb(185,235,219),Trace=rgb(147,205,195);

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
template<class C> void keyboard(C& c,int x,int y,int width,int height,uint32_t frame,bool quiet,float seconds) {
  int shake=quiet ? 0 : int((frame/2)%3)-1;
  x+=shake;
  c.fillRoundRect(x,y+2,width,height,3,Trace);
  c.fillRoundRect(x,y,width,height-2,3,Ink);
  c.fillRoundRect(x+1,y+1,width-2,height-4,2,Gold);
  int keyWidth=(width-12)/20,keyHeight=(height-10)/3;
  unsigned pace=2+unsigned(seconds/6),pressed=quiet ? 100 : frame*pace%60;
  for(unsigned row=0;row<3;++row) for(unsigned column=0;column<20;++column) {
    unsigned index=row*20+column;
    int left=x+5+int(column)*keyWidth,top=y+3+int(row)*(keyHeight+1);
    bool down=index==pressed || (!quiet && index==(pressed+23)%60);
    if(row==2 && column>=7 && column<=12) {
      if(column==7) c.fillRect(left,top,keyWidth*6-1,keyHeight,down ? Pink : White);
      continue;
    }
    c.fillRect(left,top+(down ? 1 : 0),keyWidth-1,keyHeight,down ? Pink : White);
    if(keyWidth>9 && keyHeight>5) c.fillRect(left+2,top+2,2,2,Blue);
  }
}
template<class C> void character(C& c,float center,Stage stage,Form form,uint32_t frame,bool pleased,bool weak) {
  BalanceSprite tile;
  unsigned pose=pleased ? 2 : 0;
  const GopherSprite& sprite=gopherSprites[gopherRow(stage,form)*4];
  int top=int(sprite.runs[0]/50);
  gopherArt(tile,0,0,1,stage,form,0,frame,false,pleased,weak,false,int(pose));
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
template<class C> void result(C& c,unsigned score,float age) {
  bool record=score>9;
  c.fillRoundRect(65,71,190,68,5,Ink);
  c.fillRoundRect(67,73,186,64,4,White);
  const char* label="おしまい"; text(c,label,(320-textWidth(label))/2,77,Ink);
  unsigned shown=unsigned(score*fminf(1,age/.65f));
  int hop=age>.65f && age<1.05f ? int(sinf((age-.65f)/.4f*3.14159f)*3) : 0;
  int x=(320-numberWidth(shown,3))/2,y=96-hop;
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
    if(dx || dy) number(c,shown,x+dx,y+dy,3,Ink);
  number(c,shown,x,y,3,Gold);
  const char* sub=record ? "しんきろく！" : "BEST";
  text(c,sub,(320-textWidth(sub))/2,119,record ? rgb(222,107,132) : Blue);
  if(record) {
    star(c,88,100,Gold,2); star(c,221,100,Pink,2);
    recordParty(c,age);
  }
}
}
