#pragma once
#include "Art.h"
namespace gopher { namespace souvenir_art {
inline const char* row(unsigned item,unsigned y) {
  static const char* const sprites[SouvenirCount][16]={
    {"","","         ggg","      gggGGg","    ggGGGLgg","   gGGGLLGGg","  gGGLLGGGGg","  gGLLGGGGg","  gLLGGGGg","   lGGGgg","   lggg","   l","","","",""},
    {"","","","","","      bbbb","    bbSSSbb","   bSHHHSSSb","  bSHHSSSSSSb","  bSSSSSSDDDb","   bDDDDDDDb","    bbbbbbb","","","",""},
    {"     c","     cCCc","  c   cCCec"," cCc  cCCeec"," cCCc  cCCeec"," cCCec  cCCeec"," cCCeCc cCCeec","  cCCeCccCCeec","  cCCeCCCCCeec","   cCCCCCCCeec","    cCCCCCCec","     cCCCCcc","      cCCcc","      cCCc","       cc",""},
    {"","       l","      ll","    lllllll","  llaaaaaaall"," laaaaaaaaaaal"," lllllllllllll","   lYYYYYYYl","   lYYYYYYYl","    lYYYYYl","    lYYYYYl","     lYYYl","      lYl","       l","",""},
    {"","","","","      ppp","     pPPHp","    pPPHHp","     pPPp","      pp","","","","","","",""},
    {"","","    bbbbbbbb","   bSHHHHSSSb","   bSSSSSSSSb","    bbbbbbbb","      bSHb","     bDDSSb","      bSHb","     bDDSSb","      bSHb","     bDDSSb","      bSHb","       bDb","        b",""},
    {"","","","     ppppp","   ppHHHHHpp","  pHPHPHPHPHp","  pPHPHPHPHPp","  pPPHPHPHPPp","   pPPHPHPPp","    pPPHPPp","    pPPPPPp","     ppppp","","","",""},
    {"","     uuuuuu","    uvvvvvuu","   uvUUvUUUUu","  uvUUUvvUUUUu","  uUUUUvUUUUUu","   uUUUvuUUUu","    uUUvuUUu","     uUvUUu","      uvUu","       uu","","","","",""},
    {"       o","   o   o   o","   oO oOo Oo"," o OOoOOOoOO o","  oOOOOOOOOOo","   oOOOLOOOo","oOOOOOOLLOOOOOo"," oOOOOOLLOOOOo","   ooOOLLOoo","    oOOLLOo","   ooo l ooo","       l","","","",""},
    {"","   gggggggggg","  gGGGGGGGGGGg","  gGLLGGGLLGGg","  gGLbbbbbGLGg","  gGLbDDDbGLGg","  gGLbbbbbGLGg","  gGLLGLGLLGGg","  gGGGGLGbbGGg","  gGbbGLGbbGGg","  gGbbGLLLGGGg","  gGGGGGGGGGGg","   gggggggggg","    Y Y Y Y","    l l l l",""},
    {"","       gg","    ggGgGgg","   gGGGgGGGg","    ggGggGg","    rrr rrr","   rRvRrRvRr","   rRRRrRRRr","    rrrRrrr","   rRvRrRvRr","   rRRRrRRRr","    rrRvRrr","     rRRRr","      rrr","",""},
    {"","","     p  p","     pppp","      YY","     lYYl","    lYYYYl","    lYHYYl","   lYHYYYYl","   lYYYYYYl","  lYYYYYYYYl","  llllllllll","      YY","","",""}
  };
  return sprites[item%SouvenirCount][y];
}
inline uint16_t color(char pixel) {
  switch(pixel) {
    case 'b': return rgb(63,105,148);
    case 'S': return rgb(164,203,224);
    case 'D': return rgb(112,157,181);
    case 'H': return White;
    case 'g': return rgb(57,133,88);
    case 'G': return rgb(126,192,102);
    case 'L': return rgb(220,224,131);
    case 'l': return rgb(133,101,79);
    case 'a': return rgb(186,137,91);
    case 'Y': return rgb(250,201,103);
    case 'p': return rgb(208,126,153);
    case 'P': return rgb(251,184,204);
    case 'T': return rgb(110,220,216);
    case 'o': return rgb(171,100,70);
    case 'O': return rgb(247,150,86);
    case 'r': return rgb(137,32,84);
    case 'R': return rgb(238,48,106);
    case 'v': return rgb(255,135,181);
    case 'u': return rgb(136,24,40);
    case 'U': return rgb(232,36,52);
    case 'c': return rgb(176,41,32);
    case 'C': return rgb(248,66,40);
    case 'e': return rgb(255,139,80);
    default: return 0;
  }
}
template<class C> void item(C& c,unsigned kind,int x,int y,int size=16,uint16_t tint=0) {
  for(unsigned yy=0;yy<16;++yy) {
    const char* pixels=row(kind,yy);
    for(unsigned xx=0;pixels[xx];++xx) if(pixels[xx]!=' ') {
      int left=int(xx)*size/16,top=int(yy)*size/16;
      c.fillRect(x+left,y+top,(int(xx)+1)*size/16-left,(int(yy)+1)*size/16-top,tint ? tint : color(pixels[xx]));
    }
  }
}
} }
