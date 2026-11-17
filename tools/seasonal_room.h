#pragma once
#include "../Gopher/SeasonalRoom.h"

// Review adapter: use the same seasonal room drawing as the firmware.
namespace gopher { namespace seasonal_room {
template<class C> void scene(C& c,unsigned month,unsigned day,unsigned frame,unsigned hour=12,unsigned minute=30) {
  drawRoom(c,month,day,hour,minute,room_art::PcMode::Coding,frame);
}
} }
