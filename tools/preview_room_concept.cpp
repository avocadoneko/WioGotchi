#include "../tests/canvas.h"
#include "room_concept.h"
using namespace gopher;
int main() {
  const unsigned hours[]={12,18,23};
  const unsigned minutes[]={30,10,15};
  for(unsigned i=0;i<3;++i) {
    Canvas canvas; SceneCanvas<Canvas> scene(canvas);
    room_concept::room(scene,hours[i],minutes[i]);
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
  room_concept::room(night,23,15); room_concept::character(night,23,true);
  controls(night,"おせわ","そのた","ようす"); sleeping.save("build/room-concept-adult-sleep.ppm");
}
