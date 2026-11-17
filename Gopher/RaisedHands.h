#pragma once
#include <stdint.h>
namespace gopher {
// Replace the resting palms before drawing the two raised palms. Keeping this
// in sprite coordinates preserves the silhouette at every display scale.
struct RestingPalm { uint8_t left,right,top,bottom,edgeTop,edgeBottom; };
inline uint8_t raisedHandsPixel(unsigned row,int x,int y,uint8_t original) {
  static const RestingPalm palms[9][2]={
    {{12,18,39,43,14,16},{32,38,39,43,35,33}},
    {{1,8,29,36,4,6},{41,48,29,36,44,43}},
    {{4,10,34,40,7,9},{33,40,34,40,39,38}},
    {{10,16,31,36,12,13},{41,48,31,37,44,43}},
    {{14,21,39,44,0,0},{29,36,39,44,49,49}},
    {{3,10,33,39,7,9},{34,41,33,39,37,36}},
    {{5,11,34,40,9,11},{35,42,34,40,39,37}},
    {{7,14,34,40,11,13},{35,42,34,40,39,37}},
    {{9,16,36,41,14,16},{34,40,36,41,36,34}}
  };
  if(row>=9) return original;
  // The affectionate form holds its heart between its resting palms.
  if(row==4 && x>=14 && x<=36 && y>=36 && y<=45) return 3;
  for(unsigned side=0;side<2;++side) {
    const RestingPalm& p=palms[row][side];
    if(x<p.left || x>p.right || y<p.top || y>p.bottom) continue;
    int edge=p.edgeTop+(int(p.edgeBottom)-p.edgeTop)*(y-p.top)/(p.bottom-p.top);
    int inset=side ? edge-x : x-edge;
    return inset<0 ? 0 : inset<=1 ? 1 : inset<=3 ? 4 : 3;
  }
  return original;
}
template<class Pixel> void raisedPalms(unsigned row,Pixel pixel) {
  static const uint8_t positions[9][3]={
    {9,36,25},{0,44,16},{2,36,20},{8,44,17},{5,39,20},
    {2,37,19},{4,38,20},{6,38,20},{8,36,22}
  };
  if(row>=9) return;
  for(unsigned side=0;side<2;++side) {
    int left=positions[row][side],top=positions[row][2];
    const char* palm[]={"  11  "," 1661 ","166661","166661"," 1661 ","  11  "};
    for(int y=0;y<6;++y) for(int x=0;x<6;++x)
      if(palm[y][x]!=' ') pixel(left+x,top+y,palm[y][x]=='1' ? 1 : 6);
  }
  if(row==4) {
    // Keep its heart as a small accessory on the belly, without arm lines.
    const char* heart[]={"pp pp","ppppp"," ppp ","  p  "};
    for(int y=0;y<4;++y) for(int x=0;x<5;++x) if(heart[y][x]=='p') pixel(23+x,38+y,8);
  }
}
}
