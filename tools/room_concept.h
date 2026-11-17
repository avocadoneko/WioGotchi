#pragma once
#include "../Gopher/Render.h"

// Preview the same room drawing used by the firmware.
namespace gopher { namespace room_concept {
using room_art::PcMode;
using room_art::Palette;
using room_art::desktop;
using room_art::awayNote;
template<class C> void room(C& c,unsigned hour,unsigned minute=0,PcMode mode=PcMode::Coding,uint32_t frame=60) {
  room_art::drawRoom(c,hour,minute,mode,frame);
}
template<class C> void character(C& c,unsigned hour,bool adult=false) {
  Stage stage=adult ? Stage::Adult : Stage::Baby;
  Palette p(hour); const unsigned frame=0;
  if(hour>=23 || hour<7) {
    RoomPose pose=sleepingPose(stage); pose.y-=sleepBreath(frame);
    room_art::CharacterCanvas<C> body(c,pose.x,pose.y,adult);
    gopherArt(body,0,0,pose.scale,stage,Form::Osha,0,frame,true,false,false,true);
    sleepingZs(c,pose.x+roomExtent(stage)-17,pose.y-4,frame,p.night);
  } else {
    RoomMotion motion; RoomPose pose=motion.pose(stage,frame);
    int center=pose.x+roomExtent(stage)/2,feet=pose.y+roomExtent(stage);
    c.fillRoundRect(center-18,feet-2,36,4,2,p.ink);
    room_art::CharacterCanvas<C> body(c,pose.x,pose.y,adult);
    gopherArt(body,0,0,pose.scale,stage,Form::Osha,0,frame);
  }
}
} }
