// Review-only prototype. This file is not included in the Wio firmware.
#include "../tests/canvas.h"
#include "../Gopher/Render.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace gopher;

namespace {
constexpr unsigned Fps=20;
constexpr float Step=1.0f/Fps, CatchY=143;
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
  float overAt=-1,lastCatch=-10,completedAt=-10;
  unsigned mask=0,score=0,sets=0,cue=0,duplicates=0,avoided=0;
  unsigned best=9;
  char caught=0;
  bool over=false;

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
    player=fmaxf(34,fminf(286,player+tilt*300*Step));
    for(Drop& drop:drops) if(drop.active) {
      float previous=drop.y;
      drop.y+=speed()*Step;
      if(previous<CatchY && drop.y>=CatchY && fabsf(drop.x-player)<23) {
        drop.active=false; caught=drop.letter; lastCatch=time;
        unsigned flag=bit(drop.letter);
        if(!flag) { over=true; overAt=time; best=std::max(best,score); break; }
        if(mask&flag) ++duplicates;
        else { mask|=flag; ++score; }
        if(mask==63) { ++sets; mask=0; completedAt=time; }
      } else if(drop.y>218) {
        drop.active=false;
        if(!bit(drop.letter)) ++avoided;
      }
    }
  }
};

template<class C> void sparkle(C& c,int x,int y,uint16_t color) {
  c.fillRect(x-3,y,7,1,color); c.fillRect(x,y-3,1,7,color);
  c.fillRect(x-1,y-1,3,3,color);
}
template<class C> void character(C& c,const Preview& state,uint32_t frame) {
  bool pleased=!state.over && state.time-state.lastCatch<.28f;
  // The baby artwork starts at row 22. Align its visible head, not its cell,
  // with the collision height, and keep the original integer pixel scale.
  int x=int(lroundf(state.player))-50,y=int(CatchY)-22*2;
  c.fillRoundRect(int(state.player)-21,199,42,4,2,rgb(133,183,204));
  gopherArt(c,x,y,2,Stage::Baby,Form::Maru,0,frame,false,pleased,state.over,false,pleased ? 2 : 0);
  if(pleased) {
    sparkle(c,int(state.player)-31,144,Gold); sparkle(c,int(state.player)+31,152,White);
  }
}
void renderPreview(Canvas& canvas,const Preview& state,unsigned index,bool counting) {
  SceneCanvas<Canvas> c(canvas);
  uint32_t frame=index*1000/Fps/80;
  canvas.fillRect(0,0,320,240,Paper);
  c.fillRect(0,0,320,212,rgb(184,216,255));
  picture(c,Illustration::Cloud,8+int(frame/5%20),78,58);
  picture(c,Illustration::Cloud,237-int(frame/7%17),96,65);
  c.fillRect(0,196,320,16,rgb(153,213,221));
  c.fillRect(0,196,320,2,rgb(115,183,204));
  for(int x=13;x<320;x+=39) c.fillRect(x,205+(x%3),5,2,rgb(222,240,240));
  c.fillRect(0,0,320,64,Paper);
  char score[24];
  snprintf(score,sizeof(score),"SCORE %u",state.score); text(c,score,15,5);
  snprintf(score,sizeof(score),"BEST %u",state.best); text(c,score,241,5);
  bool completed=!state.over && state.time-state.completedAt<.65f;
  for(unsigned i=0;i<6;++i) {
    int x=50+int(i)*38;
    bool filled=completed || (state.mask&(1u<<i));
    c.fillRoundRect(x,30,30,25,3,filled ? Blue : Panel);
    letter(c,Word[i],x+10,35,filled ? White : rgb(115,155,188));
    if(filled) c.fillRect(x+7,58,16,2,Blue);
  }
  if(!counting) for(const Drop& drop:state.drops) if(drop.active) {
    int x=int(lroundf(drop.x))-5,y=int(lroundf(drop.y))-14;
    if(y<65) continue;
    letter(c,drop.letter,x+1,y+1,White);
    letter(c,drop.letter,x,y,rgb(39,102,153));
  }
  character(c,state,frame);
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
    char number[4]; snprintf(number,sizeof(number),"%u",3-index/Fps);
    text(c,number,148,95,Ink,320,3);
  }
  if(state.over) {
    if(state.time-state.overAt<.18f) c.fillRect(0,64,320,3,Pink);
    c.fillRoundRect(70,75,180,65,5,Ink);
    c.fillRoundRect(72,77,176,61,4,Paper);
    const char* label="おしまい";
    text(c,label,(320-textWidth(label))/2,81);
    snprintf(score,sizeof(score),"%u",state.score);
    text(c,score,89,102,Ink,320,2);
    const char* record=state.score>9 ? "しんきろく！" : "BEST";
    text(c,record,136,113,Blue);
  }
  controls(c,"もどる",state.over ? "あそぶ" : nullptr,nullptr);
}
}

int main(int argc,char** argv) {
  const std::string folder=argc>1 ? argv[1] : "build/catch-concept";
  std::ofstream timeline(folder+"/timeline.csv");
  timeline<<"frame,time,tilt,score,sets,mask,over,duplicates,avoided\n";
  Preview state;
  unsigned index=0;
  for(;index<40*Fps;++index) {
    bool counting=index<3*Fps;
    if(!counting) state.update();
    Canvas canvas; renderPreview(canvas,state,index,counting);
    char suffix[32]; snprintf(suffix,sizeof(suffix),"/%03u.ppm",index);
    canvas.save((folder+suffix).c_str());
    timeline<<index<<','<<state.time<<','<<state.tilt<<','<<state.score<<','<<state.sets<<','
      <<state.mask<<','<<state.over<<','<<state.duplicates<<','<<state.avoided<<'\n';
    if(state.over && state.time-state.overAt>3.2f) { ++index; break; }
  }
  assert(state.over && state.caught=='X' && state.sets>=2 && state.duplicates>0 && state.avoided>=2);
  assert(state.score>12 && state.best==state.score);
  printf("Rendered %u frames at %u fps: score=%u, completed=%u, duplicates=%u, avoided=%u\n",
    index,Fps,state.score,state.sets,state.duplicates,state.avoided);
}
