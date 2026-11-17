#pragma once
#include "Ui.h"
#include "Art.h"
#include "Font.h"
#include "DotIcons.generated.h"
#include "SouvenirSprites.h"
namespace gopher {
// Leave the upper 28 pixels for guides beneath the three physical buttons.
template<class C> struct SceneCanvas {
  C& canvas;
  explicit SceneCanvas(C& target):canvas(target) {}
  void drawPixel(int x,int y,uint16_t color) { canvas.drawPixel(x,y+28,color); }
  void fillRect(int x,int y,int w,int h,uint16_t color) { canvas.fillRect(x,y+28,w,h,color); }
  void fillCircle(int x,int y,int r,uint16_t color) { canvas.fillCircle(x,y+28,r,color); }
  void fillRoundRect(int x,int y,int w,int h,int r,uint16_t color) { canvas.fillRoundRect(x,y+28,w,h,r,color); }
  void fillTriangle(int ax,int ay,int bx,int by,int cx,int cy,uint16_t color) { canvas.fillTriangle(ax,ay+28,bx,by+28,cx,cy+28,color); }
};
inline uint32_t nextCodepoint(const uint8_t*& p) {
  uint32_t cp=*p++;
  if(cp>=0xe0 && cp<0xf0 && p[0] && p[1]) { cp=((cp&15)<<12)|((p[0]&63)<<6)|(p[1]&63); p+=2; }
  else if(cp>=0xc0 && cp<0xe0 && *p) { cp=((cp&31)<<6)|(*p++&63); }
  return cp;
}
inline int textWidth(const char* value) {
  int width=0; const uint8_t* p=reinterpret_cast<const uint8_t*>(value);
  while(*p) width+=nextCodepoint(p)<256 ? 8 : 14;
  return width;
}
template<class C> void text(C& c,const char* value,int x,int y,uint16_t color=Ink,int limit=320,int scale=1) {
  const uint8_t* p=reinterpret_cast<const uint8_t*>(value);
  while(*p) {
    uint32_t cp=nextCodepoint(p);
    int advance=cp<256 ? 8 : 14;
    if(x+14*scale>limit) break;
    for(unsigned i=0;i<glyphCount;++i) if(glyphs[i].code==cp) {
      for(int yy=0;yy<16;++yy) for(int xx=0;xx<14;++xx) if(glyphs[i].rows[yy]&(1u<<(13-xx))) {
        if(scale==1) c.drawPixel(x+xx,y+yy,color);
        else c.fillRect(x+xx*scale,y+yy*scale,scale,scale,color);
        if(cp<256 && advance<xx+2) advance=xx+2;
      }
      break;
    }
    x+=advance*scale;
  }
}
template<class C> void title(C& c,const char* label) { c.fillRect(0,0,320,28,Blue); text(c,label,12,6,White); }
// The three keycaps follow the actual top buttons, left to right.
template<class C> void controls(SceneCanvas<C>& scene,const char* left="もどる",const char* middle="きめる",const char* right="へや",int selected=-1) {
  C& c=scene.canvas;
  const char* labels[]={left,middle,right};
  c.fillRect(0,0,320,28,Paper);
  for(unsigned i=0;i<3;++i) {
    int x=3+int(i)*66;
    bool active=labels[i] && *labels[i];
    if(!active) continue;
    c.fillRoundRect(x,2,63,23,4,Ink);
    c.fillRoundRect(x+1,3,61,19,3,int(i)==selected ? Blue : Panel);
    c.fillRect(x+6,4,51,1,White);
    text(c,labels[i],x+(63-textWidth(labels[i]))/2,5,int(i)==selected ? White : Ink,x+62);
  }
}
template<class C> void dotPicture(C& c,Illustration illustration,int x,int y,int size,bool filled) {
  const DotIcon& image=dotIcons[unsigned(illustration)];
  for(unsigned i=0;i<image.count;++i) {
    const uint16_t* run=image.runs+i*3;
    int px=run[0]&31,py=run[0]>>5;
    int left=px*size/32,top=py*size/32;
    int width=(px+run[1])*size/32-left,height=(py+1)*size/32-top;
    uint16_t color=illustration==Illustration::Cloud ? White : run[2];
    if(width && height) c.fillRect(x+left,y+top,width,height,filled ? color : rgb(205,202,187));
  }
}
template<class C> void picture(C& c,Illustration illustration,int x,int y,int size=32,bool filled=true) {
  if(illustration==Illustration::Clean) { mopArt(c,x,y,size,filled); return; }
  if(illustration==Illustration::Heal) { flySwatter(c,x,y,size,filled); return; }
  if(illustration==Illustration::Pc) { desktopPc(c,x,y,size,filled); return; }
  dotPicture(c,illustration,x,y,size,filled);
}
template<class C> void icon(C& c,unsigned kind,int x,int y,bool filled=true,int size=24) {
  if(kind==CreditsItem) { copyrightIcon(c,x,y,size,filled); return; }
  if(kind==AdminItem) { picture(c,Illustration::Pc,x,y,size,filled); return; }
  if(kind==SouvenirItem) { souvenir_art::item(c,8,x,y,size); return; }
  picture(c,Illustration(kind%MenuCount),x,y,size,filled);
}
template<class C> struct IconHalfCanvas {
  C& canvas; int right;
  IconHalfCanvas(C& target,int edge):canvas(target),right(edge) {}
  void fillRect(int x,int y,int w,int h,uint16_t color) {
    int end=x+w<right ? x+w : right;
    if(end>x) canvas.fillRect(x,y,end-x,h,color);
  }
};
template<class C> void statusIcon(C& c,Illustration item,int x,int y,unsigned fill) {
  picture(c,item,x,y,22,fill==2);
  if(fill==1) {
    IconHalfCanvas<C> half(c,x+11); dotPicture(half,item,x,y,22,true);
  }
}
}
