#pragma once
#include "Model.h"
#include <math.h>
namespace gopher {
constexpr uint16_t rgb(int r,int g,int b) { return ((r>>3)<<11)|((g>>2)<<5)|(b>>3); }
constexpr uint16_t Ink=rgb(39,66,84), Paper=rgb(255,249,228), Pink=rgb(241,151,164), Green=rgb(96,155,134), Gold=rgb(250,201,103);
struct Pixels {
  uint8_t cells[50][50]={};
  void dot(int x,int y,uint8_t color) { if(x>=0&&x<50&&y>=0&&y<50) cells[y][x]=color; }
  void rect(int x,int y,int w,int h,uint8_t color) { for(int yy=y;yy<y+h;++yy) for(int xx=x;xx<x+w;++xx) dot(xx,yy,color); }
  void oval(int x,int y,int rx,int ry,uint8_t color) {
    for(int yy=-ry;yy<=ry;++yy) for(int xx=-rx;xx<=rx;++xx)
      if(xx*xx*ry*ry+yy*yy*rx*rx<=rx*rx*ry*ry) dot(x+xx,y+yy,color);
  }
  void triangle(int x,int y,int w,int h,uint8_t color) { for(int row=0;row<h;++row) rect(x-w*row/h,y+row,2*w*row/h+1,1,color); }
};
template<class C> void gopherArt(C& canvas,int x,int y,int scale,Stage stage,Form form,unsigned color,uint32_t frame,bool sleeping=false,bool happy=false,bool weak=false) {
  static const uint16_t bodies[]={rgb(118,188,211),rgb(251,214,108),rgb(239,157,183),rgb(238,165,108),rgb(152,194,146),rgb(185,165,213)};
  uint16_t palette[]={0,Ink,bodies[color%6],rgb(85,132,161),rgb(255,228,185),rgb(255,255,244),Ink,Pink,Gold};
  Pixels p;
  bool adult=stage==Stage::Adult;
  bool dragon=adult&&form==Form::Dragon, round=adult&&form==Form::Maru;
  if(adult && !sleeping && !weak) {
    if(form==Form::Happy) happy|=frame%40<16;
    if(form==Form::Yaruki) happy|=frame%24<8;
    if(form==Form::Uto) sleeping|=frame%90<35;
  }
  if(dragon) {
    int flap=frame%40<20 ? 0 : 5;
    p.triangle(6,18-flap,7,19,1); p.triangle(6,21-flap,5,14,2);
    p.triangle(43,18-flap,7,19,1); p.triangle(43,21-flap,5,14,2);
    p.rect(40,39,8,6,1); p.rect(43,35,5,7,1); p.rect(42,40,5,3,2);
  }
  p.oval(16,46,6,3,1); p.oval(34,46,6,3,1);
  p.rect(13,45,6,2,4); p.rect(31,45,6,2,4);
  p.oval(25,34,round ? 21 : 15,14,1); p.oval(25,34,round ? 19 : 13,12,2);
  p.oval(25,37,round ? 12 : 9,8,4);
  p.oval(11,10,5,6,1); p.oval(38,10,5,6,1);
  p.oval(11,10,3,4,2); p.oval(38,10,3,4,2);
  p.oval(25,23,18,19,1); p.oval(25,23,16,17,2);
  p.rect(22,3,3,3,1); p.rect(25,1,2,4,1);
  if(adult&&form==Form::Bosa) { p.triangle(18,0,4,9,1); p.triangle(30,0,4,9,1); p.rect(6,27,4,3,1); p.rect(40,25,4,3,1); }
  bool eyesClosed=sleeping||happy||frame%71<3;
  int gaze=frame%100<50 ? 0 : -1;
  p.oval(16,22,9,10,1); p.oval(34,22,9,10,1);
  p.oval(16,22,7,8,5); p.oval(34,22,7,8,5);
  if(eyesClosed) {
    p.rect(10,20,12,6,2); p.rect(28,20,12,6,2);
    p.rect(12,23,8,2,1); p.rect(30,23,8,2,1);
  } else {
    p.oval(17+gaze,22+(weak ? 3 : 0),2,3,6); p.oval(35+gaze,22+(weak ? 3 : 0),2,3,6);
    p.dot(17+gaze,20+(weak ? 3 : 0),5); p.dot(35+gaze,20+(weak ? 3 : 0),5);
  }
  p.oval(25,31,3,2,1); p.rect(21,34,9,6,1); p.rect(22,34,3,4,5); p.rect(26,34,3,4,5);
  p.rect(8,30,5,2,7); p.rect(38,30,5,2,7);
  if(weak) { p.rect(22,39,6,2,1); p.rect(23,38,4,1,1); }
  p.oval(happy ? 8 : 10,37,3,5,1); p.oval(happy ? 42 : 40,37,3,5,1);
  p.oval(happy ? 8 : 10,36,2,3,2); p.oval(happy ? 42 : 40,36,2,3,2);
  if(stage==Stage::Baby) { p.oval(25,36,5,4,7); p.oval(25,38,3,3,1); p.oval(25,38,1,1,8); }
  if(adult&&form==Form::Yaruki) { p.rect(8,10,35,4,5); p.rect(22,10,5,4,7); p.rect(42,13,6,3,5); }
  if(adult&&form==Form::Happy) { p.oval(25,7,14,6,1); p.oval(25,7,12,4,8); p.rect(11,9,35,3,1); }
  if(adult&&form==Form::Dere) { p.oval(23,41,3,2,7); p.oval(28,41,3,2,7); p.triangle(25,41,5,5,7); }
  if(adult&&form==Form::Osha) {
    p.rect(7,17,37,3,1); p.rect(8,18,15,10,1); p.rect(28,18,15,10,1); p.rect(10,19,4,2,5); p.rect(30,19,4,2,5);
    if(frame%110<18) { p.oval(42,27,3,5,1); p.oval(42,26,2,3,2); }
  }
  if(adult&&form==Form::Uto) { p.triangle(33,0,18,12,1); p.triangle(33,2,15,9,8); p.rect(8,10,34,3,5); p.oval(45,11,3,3,5); }
  if(dragon) { p.triangle(12,0,4,9,1); p.triangle(12,2,2,6,8); p.triangle(37,0,4,9,1); p.triangle(37,2,2,6,8); }
  for(int yy=0;yy<50;++yy) for(int xx=0;xx<50;) {
    uint8_t index=p.cells[yy][xx]; int end=xx+1;
    while(end<50 && p.cells[yy][end]==index) ++end;
    if(index) canvas.fillRect(x+xx*scale,y+yy*scale,(end-xx)*scale,scale,palette[index]);
    xx=end;
  }
}
template<class C> void heart(C& c,int x,int y,uint16_t color,int scale=1) {
  c.fillRect(x+scale,y,3*scale,scale,color); c.fillRect(x+5*scale,y,3*scale,scale,color);
  c.fillRect(x,y+scale,9*scale,2*scale,color); c.fillRect(x+scale,y+3*scale,7*scale,scale,color);
  c.fillRect(x+2*scale,y+4*scale,5*scale,scale,color); c.fillRect(x+3*scale,y+5*scale,3*scale,scale,color); c.fillRect(x+4*scale,y+6*scale,scale,scale,color);
}
template<class C> void bug(C& c,int x,int y,int scale=1) {
  c.fillRect(x+3*scale,y,2*scale,scale,Ink); c.fillRect(x+2*scale,y+scale,4*scale,6*scale,Ink);
  c.fillRect(x,y+2*scale,8*scale,scale,Ink); c.fillRect(x,y+5*scale,8*scale,scale,Ink);
  c.fillRect(x+3*scale,y+2*scale,2*scale,3*scale,Pink);
}
}
