#pragma once
#include "Model.h"
#include <math.h>
namespace gopher {
inline int roomScale(Stage stage) { return stage==Stage::Baby ? 2 : 3; }
inline int roomExtent(Stage stage) { return 50*roomScale(stage)*(stage==Stage::Adult ? 19 : 20)/20; }
struct RoomPose { int x,y,scale; bool walking,left; };
constexpr int RoomBedX=8,RoomBedY=164,RoomBedWidth=104,RoomBedHeight=40;
inline RoomPose sleepingPose(Stage stage) { return {-14,198-(50*roomScale(stage)+roomExtent(stage))/2,roomScale(stage),false,false}; }
inline int sleepBreath(uint32_t frame) {
  unsigned phase=frame%48;
  return int((phase<24 ? phase : 47-phase)/8);
}
inline RoomPose sickPose(Stage stage) { int scale=roomScale(stage); return {60-roomExtent(stage)/2,186-roomExtent(stage)+3*scale,scale,false,false}; }
// Visual motion has its own random state and never counts as physical activity.
struct RoomMotion {
  float x=160,feet=208,goalX=160,goalY=208;
  uint32_t randomState=1,generation=0,updatedAt=0,restUntil=0;
  bool initialized=false,walking=false,left=false,resting=false;
  uint32_t random() {
    uint32_t value=randomState; value^=value<<13; value^=value>>17; value^=value<<5;
    return randomState=value ? value : 1;
  }
  void update(const Model& m,uint32_t ms,bool paused=false) {
    if(!initialized || generation!=m.generation) {
      initialized=true; generation=m.generation; x=goalX=160;
      feet=goalY=m.pet.stage==Stage::Baby ? 203 : 208;
      randomState=uint32_t(m.id)^uint32_t(m.id>>32)^m.generation*0x9e3779b9u^m.pet.born;
      if(!randomState) randomState=1;
      updatedAt=ms; restUntil=ms+700; walking=left=resting=false;
    }
    float dt=fminf(float(uint32_t(ms-updatedAt))/1000,0.16f); updatedAt=ms;
    int half=roomExtent(m.pet.stage)/2, low=half+6, high=314-half;
    x=fmaxf(float(low),fminf(float(high),x)); goalX=fmaxf(float(low),fminf(float(high),goalX));
    if(m.alive() && m.sleeping()) {
      RoomPose pose=sleepingPose(m.pet.stage);
      x=goalX=pose.x+half; feet=goalY=pose.y+roomExtent(m.pet.stage); walking=false; resting=true; return;
    }
    if(m.alive() && m.pet.bugs) {
      RoomPose pose=sickPose(m.pet.stage);
      x=goalX=pose.x+half; feet=goalY=pose.y+roomExtent(m.pet.stage); walking=left=false; resting=true; return;
    }
    if(resting) { resting=false; restUntil=ms+900; }
    if(paused || !m.alive() || m.pet.health<2500) { walking=false; return; }
    if(int32_t(ms-restUntil)<0) { walking=false; return; }
    float dx=goalX-x,dy=goalY-feet,distance=sqrtf(dx*dx+dy*dy);
    if(distance<0.25f) {
      goalX=float(low+random()%unsigned(high-low+1)); goalY=float(206+random()%3);
      if(fabsf(goalX-x)<40) goalX=x<160 ? float(high) : float(low);
      dx=goalX-x; dy=goalY-feet; distance=sqrtf(dx*dx+dy*dy);
    }
    float speed=m.pet.stage==Stage::Baby ? 22 : m.pet.form==Form::Yaruki ? 25 : m.pet.form==Form::Uto ? 11 : m.pet.form==Form::Maru ? 14 : 18;
    float step=fminf(distance,speed*dt);
    if(distance>0) { x+=dx/distance*step; feet+=dy/distance*step; }
    walking=step>0; if(fabsf(dx)>0.25f) left=dx<0;
    if(step>=distance) { walking=false; restUntil=ms+900+random()%2200; }
  }
  RoomPose pose(Stage stage,uint32_t frame,bool healthy=true,bool allowWalk=true) const {
    int scale=roomScale(stage),base=initialized ? int(lroundf(feet)) : stage==Stage::Baby ? 203 : 208;
    bool moving=walking && healthy && allowWalk;
    int bob=healthy ? (moving ? ((frame/2)%2 ? -2 : 0) : (frame%24<12 ? -2 : 0)) : 0;
    return {int(lroundf(x))-roomExtent(stage)/2,base-roomExtent(stage)+bob,scale,moving,left};
  }
};
}
