#include "../tests/canvas.h"
#include "seasonal_room.h"
#include <cstdio>
using namespace gopher;
int main() {
  for(unsigned month=1;month<=12;++month) for(unsigned frame=0;frame<96;++frame) {
    Canvas canvas; SceneCanvas<Canvas> scene(canvas);
    // September shows both daytime and its night-only full moon.
    seasonal_room::scene(scene,month,20,frame,month==9 && frame>=48 ? 21 : 12);
    controls(scene,"おせわ","そのた","ようす");
    char name[128]; snprintf(name,sizeof(name),"build/seasons/%02u-%03u.ppm",month,frame);
    canvas.save(name);
  }
  Canvas after; SceneCanvas<Canvas> scene(after);
  seasonal_room::scene(scene,12,26,48); controls(scene,"おせわ","そのた","ようす");
  after.save("build/seasons/12-after25.ppm");
}
