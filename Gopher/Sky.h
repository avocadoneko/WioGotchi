#pragma once
#include "Art.h"
namespace gopher {
enum class SkyPeriod { Day, Sunset, Night };
inline SkyPeriod skyPeriod(unsigned hour) {
  hour%=24;
  return hour<6 || hour>=19 ? SkyPeriod::Night : hour>=17 ? SkyPeriod::Sunset : SkyPeriod::Day;
}
template<class C> void sunsetSky(C& c,int x,int y,int width,int height) {
  const uint16_t colors[]={rgb(238,118,55),rgb(247,145,70),rgb(255,165,82),
    rgb(255,187,98),rgb(255,205,114),rgb(255,230,127)};
  for(int row=0;row<6;++row) {
    int top=row*height/6,bottom=(row+1)*height/6;
    c.fillRect(x,y+top,width,bottom-top,colors[row]);
  }
}
}
