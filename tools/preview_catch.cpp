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
constexpr unsigned CountdownFrames=3*Fps;
const char Word[]="GOPHER";
// Deliberately unordered; repeats, avoided decoys and a final mistake are shown.
struct Cue { char letter; int x; };
const Cue Cues[]={{'O',100},{'G',155},{'O',175},{'X',32},
  {'R',240},{'P',190},{'E',110},{'H',160},
  {'P',225},{'H',260},{'Q',34},{'G',205},{'R',145},{'O',90},{'E',145},
  {'R',220},{'H',255},{'G',205},{'P',145},{'X',145}};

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

void renderPreview(Canvas& canvas,const Preview& state,unsigned index,bool counting) {
  Model m; m.pet.stage=state.stage; m.pet.form=state.form; m.catchBest=state.best;
  Activity activity;
  activity.round=counting ? Round::CatchCountdown : state.over ? Round::CatchResult : Round::Catch;
  uint32_t ms=index*1000/Fps;
  activity.started=counting ? 0 : state.over ? ms-uint32_t(lroundf((state.time-state.overAt)*1000)) : 0;
  activity.catchRecord=state.over && state.score>9;
  LetterCatch& game=activity.letters;
  game.seconds=state.over ? state.overAt : state.time; game.player=state.player;
  game.lastCatch=state.lastCatch; game.lastPoint=state.lastPoint; game.completedAt=state.completedAt;
  game.score=state.score; game.mask=uint8_t(state.mask); game.caught=state.caught;
  unsigned used=0;
  for(const Drop& drop:state.drops) if(drop.active) {
    assert(used<CatchDropCount); CatchDrop& target=game.drops[used++];
    target.active=true; target.x=drop.x; target.y=drop.y; target.letter=drop.letter;
  }
  canvas.fillRect(0,0,320,240,Paper); SceneCanvas<Canvas> scene(canvas);
  catch_art::game(scene,m,activity,index*1000/Fps/80,ms);
}
void renderPlayMenu(Canvas& canvas,unsigned selected) {
  Model m; m.pet.stage=Stage::Adult; m.pet.form=Form::Happy;
  catch_art::playMenu(canvas,m,selected);
}
}

int main(int argc,char** argv) {
  const std::string folder=argc>1 ? argv[1] : "build/catch-concept";
  std::ofstream timeline(folder+"/timeline.csv");
  timeline<<"frame,time,tilt,score,sets,mask,over,duplicates,avoided\n";
  Preview state;
  unsigned index=0;
  for(;index<45*Fps;++index) {
    bool counting=index<CountdownFrames;
    if(!counting) state.update();
    Canvas canvas; renderPreview(canvas,state,index,counting);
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
