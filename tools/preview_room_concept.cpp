#include "../tests/canvas.h"
#include "room_concept.h"
using namespace gopher;
int main() {
  const unsigned hours[]={12,18,23};
  const unsigned minutes[]={30,10,15};
  for(unsigned i=0;i<3;++i) {
    Canvas canvas; SceneCanvas<Canvas> scene(canvas);
    room_concept::room(scene,hours[i],minutes[i],hours[i]==23 ? room_concept::PcMode::Sleeping : room_concept::PcMode::Coding);
    room_concept::character(scene,hours[i]);
    controls(scene,"おせわ","そのた","ようす");
    canvas.save(("build/room-concept-"+std::to_string(hours[i])+".ppm").c_str());
  }
  Canvas empty; SceneCanvas<Canvas> scene(empty);
  room_concept::room(scene,12,30); controls(scene,"おせわ","そのた","ようす");
  empty.save("build/room-concept-empty.ppm");
  Canvas adult; SceneCanvas<Canvas> grown(adult);
  room_concept::room(grown,12,30); room_concept::character(grown,12,true);
  controls(grown,"おせわ","そのた","ようす"); adult.save("build/room-concept-adult.ppm");
  Canvas sleeping; SceneCanvas<Canvas> night(sleeping);
  room_concept::room(night,23,15,room_concept::PcMode::Sleeping); room_concept::character(night,23,true);
  controls(night,"おせわ","そのた","ようす"); sleeping.save("build/room-concept-adult-sleep.ppm");
  Canvas away; SceneCanvas<Canvas> travelling(away);
  room_concept::room(travelling,12,30,room_concept::PcMode::Away); room_concept::awayNote(travelling);
  controls(travelling,nullptr,"そのた",nullptr); away.save("build/room-concept-away.ppm");
  const room_concept::PcMode modes[]={room_concept::PcMode::Coding,room_concept::PcMode::Sleeping,room_concept::PcMode::Away};
  for(unsigned mode=0;mode<3;++mode) for(unsigned frame=0;frame<72;++frame) {
    Canvas monitor; SceneCanvas<Canvas> pc(monitor);
    room_concept::Palette palette(mode==1 ? 23 : 12);
    pc.fillRect(0,0,320,212,palette.wall);
    room_concept::desktop(pc,palette,modes[mode],(frame*2+60)%144);
    monitor.save(("build/room-concept-pc-"+std::to_string(mode)+"-"+std::to_string(frame)+".ppm").c_str());
  }
}
