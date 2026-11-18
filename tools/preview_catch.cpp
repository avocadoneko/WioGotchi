// Review-only prototype. This file is not included in the Wio firmware.
#include "../tests/canvas.h"
#include "catch_concept_art.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace gopher;

namespace {
constexpr unsigned Fps=20;
constexpr float Step=1.0f/Fps, CatchY=catch_concept::HeadY;
constexpr unsigned IntroFrames=3*Fps,CountdownFrames=3*Fps;
const char Word[]="GOPHER";
// Deliberately unordered; repeats, avoided decoys and a final mistake are shown.
struct Cue { char letter; int x; };
const Cue Cues[]={{'O',100},{'G',155},{'O',175},{'X',32},
  {'R',240},{'P',190},{'E',110},{'H',160},
  {'P',225},{'H',260},{'Q',34},{'G',205},{'R',145},{'O',90},{'E',145},
  {'R',220},{'H',255},{'G',205},{'P',145},{'X',145}};

const uint8_t* glyph(char letter) {
  static const uint8_t letters[][7]={
    {14,17,16,23,17,17,14}, // G
    {14,17,17,17,17,17,14}, // O
    {30,17,17,30,16,16,16}, // P
    {17,17,17,31,17,17,17}, // H
    {31,16,16,30,16,16,31}, // E
    {30,17,17,30,20,18,17}, // R
    {17,17,10,4,10,17,17},  // X
    {14,17,17,17,21,18,13}, // Q
  };
  const char* names="GOPHERXQ";
  const char* found=strchr(names,letter);
  assert(found);
  return letters[found-names];
}
template<class C> void letter(C& c,char value,int x,int y,uint16_t color,int scale=2) {
  const uint8_t* rows=glyph(value);
  for(int yy=0;yy<7;++yy) for(int xx=0;xx<5;++xx)
    if(rows[yy]&(1u<<(4-xx))) c.fillRect(x+xx*scale,y+yy*scale,scale,scale,color);
}
template<class C> void fallingLetter(C& c,char value,int x,int y) {
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
    if(dx || dy) letter(c,value,x+dx,y+dy,Ink);
  letter(c,value,x,y,White);
}
unsigned bit(char value) {
  const char* at=strchr(Word,value);
  return at ? 1u<<unsigned(at-Word) : 0;
}
struct Drop {
  char letter;
  float x,y=64;
  unsigned id;
  bool active=true;
  Drop(char value,float column,unsigned index):letter(value),x(column),id(index) {}
};
struct Preview {
  std::vector<Drop> drops;
  float time=0,player=160,tilt=0,nextDrop=.25f;
  float overAt=-1,lastCatch=-10,lastPoint=-10,completedAt=-10;
  unsigned mask=0,score=0,sets=0,cue=0,duplicates=0,avoided=0;
  unsigned best=9;
  char caught=0;
  bool over=false;
  Stage stage=Stage::Adult;
  Form form=Form::Happy;

  float speed() const { return 43+time*3.3f; }
  void update() {
    time+=Step;
    if(over) { tilt*=.8f; return; }
    if(cue<sizeof(Cues)/sizeof(Cues[0]) && time>=nextDrop) {
      drops.emplace_back(Cues[cue].letter,float(Cues[cue].x),cue);
      ++cue; nextDrop+=fmaxf(.48f,1.12f-time*.023f);
    }
    // Simulated tilt for a review clip, not a recording of the physical sensor.
    float lowest=-100,target=player;
    for(const Drop& drop:drops) if(drop.active &&
      (bit(drop.letter) || drop.id+1==sizeof(Cues)/sizeof(Cues[0])) && drop.y>lowest) {
      lowest=drop.y; target=drop.x;
    }
    for(const Drop& drop:drops) if(drop.active && !bit(drop.letter) &&
      drop.id+1<sizeof(Cues)/sizeof(Cues[0]) && drop.y>CatchY-22 &&
      fabsf(drop.x-player)<40) target=drop.x<160 ? drop.x+65 : drop.x-65;
    float aim=fmaxf(-.65f,fminf(.65f,(target-player)/35));
    tilt+=(aim-tilt)*.65f;
    player=fmaxf(50,fminf(270,player+tilt*300*Step));
    for(Drop& drop:drops) if(drop.active) {
      float previous=drop.y;
      drop.y+=speed()*Step;
      if(previous<CatchY && drop.y>=CatchY && fabsf(drop.x-player)<23) {
        drop.active=false; caught=drop.letter; lastCatch=time;
        unsigned flag=bit(drop.letter);
        if(!flag) { over=true; overAt=time; best=std::max(best,score); break; }
        if(mask&flag) ++duplicates;
        else { mask|=flag; ++score; lastPoint=time; }
        if(mask==63) { ++sets; mask=0; completedAt=time; }
      } else if(drop.y>218) {
        drop.active=false;
        if(!bit(drop.letter)) ++avoided;
      }
    }
  }
};

void renderPreview(Canvas& canvas,const Preview& state,unsigned index,bool counting,bool intro=false) {
  SceneCanvas<Canvas> c(canvas);
  uint32_t frame=index*1000/Fps/80;
  canvas.fillRect(0,0,320,240,Paper);
  catch_concept::backdrop(c,frame);
  c.fillRect(0,0,320,64,Paper);
  catch_concept::scoreHud(c,state.score,state.best,state.time-state.lastPoint,frame);
  bool completed=!state.over && state.time-state.completedAt<.65f;
  for(unsigned i=0;i<6;++i) {
    int x=50+int(i)*38;
    bool filled=completed || (state.mask&(1u<<i));
    int hop=state.caught==Word[i] && state.time-state.lastPoint<.3f ? 2 : 0;
    c.fillRoundRect(x,34-hop,30,25,3,filled ? Blue : Panel);
    letter(c,Word[i],x+10,39-hop,filled ? White : rgb(115,155,188));
  }
  if(!counting && !intro) for(const Drop& drop:state.drops) if(drop.active) {
    int x=int(lroundf(drop.x))-5,y=int(lroundf(drop.y))-14;
    if(y<65) continue;
    fallingLetter(c,drop.letter,x,y);
  }
  catch_concept::character(c,state.player,state.stage,state.form,frame,
    (!state.over && state.time-state.lastCatch<.28f) || (state.over && state.score>9),state.over && state.score<=9);
  if(completed) {
    for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
      if(dx || dy) text(c,"GOPHER!",104+dx,106+dy,Ink,320,2);
    text(c,"GOPHER!",104,106,White,320,2);
    for(unsigned i=0;i<10;++i) {
      int x=55+int(i)*23,y=83+int((i*17+unsigned((state.time-state.completedAt)*90))%44);
      c.fillRect(x,y,2,3,i%2 ? Pink : Gold);
    }
  }
  if(counting) {
    char number[4]; snprintf(number,sizeof(number),"%u",3-(index-IntroFrames)/Fps);
    text(c,number,148,95,Ink,320,3);
  }
  if(intro) {
    c.fillRect(0,0,320,80,catch_concept::Mint);
    const char* title="GOPHERもじあつめ";
    text(c,title,(320-textWidth(title)*2)/2,8,Ink,320,2);
    float seconds=float(index)/Fps;
    for(unsigned i=0;i<4;++i) {
      float age=seconds-.75f-float(i)*.32f;
      if(age<0 || age>1.6f) continue;
      int x=73+int(i)*51,y=int(90-27*sinf(fminf(age,1.1f)*2.85f)+20*age*age);
      fallingLetter(c,Word[(i*3+1)%6],x,y);
    }
  }
  if(state.over) {
    if(state.time-state.overAt<.18f) c.fillRect(0,64,320,3,Pink);
    catch_concept::result(c,state.score,state.time-state.overAt);
  }
  catch_concept::buttons(c,state.over);
}
template<class C> struct PortraitCanvas {
  C& canvas;
  explicit PortraitCanvas(C& target):canvas(target) {}
  void drawPixel(int x,int y,uint16_t color) { canvas.drawPixel(x,y-48,color); }
  void fillRect(int x,int y,int w,int h,uint16_t color) { canvas.fillRect(x,y-48,w,h,color); }
};
void renderPlayMenu(Canvas& canvas,unsigned selected) {
  canvas.fillRect(0,0,320,240,Paper);
  SceneCanvas<Canvas> c(canvas);
  text(c,"あそぶ",118,4,Ink,320,2);
  for(unsigned item=0;item<2;++item) {
    int x=10+int(item)*155,center=x+72;
    c.fillRoundRect(x,43,145,162,5,item==selected ? Selected : Panel);
    if(item==0) {
      c.fillTriangle(center-58,146,center+58,146,center,164,Ink);
      c.fillTriangle(center-54,148,center+54,148,center,161,Gold);
      gopherArt(c,center-50,48,2,Stage::Adult,Form::Happy,0,0,false,false,false,false,0);
      text(c,"バランス",center-textWidth("バランス")/2,178);
    } else {
      PortraitCanvas<SceneCanvas<Canvas>> portrait(c);
      catch_concept::character(portrait,float(center),Stage::Adult,Form::Happy,0,false,false);
      c.fillRect(center-49,154,98,3,Gold);
      c.fillRect(center-49,157,98,3,Blue);
      fallingLetter(c,'G',center-36,75);
      fallingLetter(c,'O',center+23,66);
      fallingLetter(c,'P',center-5,55);
      text(c,"GOPHER",center-textWidth("GOPHER")/2,168);
      text(c,"もじあつめ",center-textWidth("もじあつめ")/2,186);
    }
  }
  controls(c,"もどる","きめる",nullptr);
}
}

int main(int argc,char** argv) {
  const std::string folder=argc>1 ? argv[1] : "build/catch-concept";
  std::ofstream timeline(folder+"/timeline.csv");
  timeline<<"frame,time,tilt,score,sets,mask,over,duplicates,avoided\n";
  Preview state;
  unsigned index=0;
  for(;index<45*Fps;++index) {
    bool intro=index<IntroFrames,counting=!intro && index<IntroFrames+CountdownFrames;
    if(!intro && !counting) state.update();
    Canvas canvas; renderPreview(canvas,state,index,counting,intro);
    char suffix[32]; snprintf(suffix,sizeof(suffix),"/%03u.ppm",index);
    canvas.save((folder+suffix).c_str());
    timeline<<index<<','<<state.time<<','<<state.tilt<<','<<state.score<<','<<state.sets<<','
      <<state.mask<<','<<state.over<<','<<state.duplicates<<','<<state.avoided<<'\n';
    if(state.over && state.time-state.overAt>5.2f) { ++index; break; }
  }
  assert(state.over && state.caught=='X' && state.sets>=2 && state.duplicates>0 && state.avoided>=2);
  assert(state.score>12 && state.best==state.score);
  printf("Rendered %u frames at %u fps: score=%u, completed=%u, duplicates=%u, avoided=%u\n",
    index,Fps,state.score,state.sets,state.duplicates,state.avoided);
  for(unsigned selected=0;selected<2;++selected) {
    Canvas menu; renderPlayMenu(menu,selected);
    menu.save((folder+"/play-menu-"+std::to_string(selected)+".ppm").c_str());
  }
  for(unsigned row=0;row<9;++row) {
    Preview head; head.stage=row ? Stage::Adult : Stage::Baby;
    head.form=row ? Form(row-1) : Form::Maru;
    head.time=2; head.lastCatch=-10; head.lastPoint=-10; head.mask=5; head.score=2;
    Canvas canvas; renderPreview(canvas,head,160,false);
    canvas.save((folder+"/head-"+std::to_string(row)+".ppm").c_str());
  }
}
