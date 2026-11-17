#pragma once
#include "../Gopher/RoomArt.h"
#include <algorithm>
#include <utility>

// Monthly decorations for review videos only; the firmware does not include this.
namespace gopher { namespace seasonal_room {
template<class C> struct Pixels {
  C& canvas; int x,y,scale;
  Pixels(C& target,int xx,int yy,int size=2):canvas(target),x(xx),y(yy),scale(size) {}
  void fillRect(int xx,int yy,int w,int h,uint16_t color) { canvas.fillRect(x+xx*scale,y+yy*scale,w*scale,h*scale,color); }
  void circle(int xx,int yy,int radius,uint16_t color) {
    for(int row=-radius;row<=radius;++row) for(int col=-radius;col<=radius;++col)
      if(col*col+row*row<=radius*radius) fillRect(xx+col,yy+row,1,1,color);
  }
  void triangle(int ax,int ay,int bx,int by,int cx,int cy,uint16_t color) {
    auto edge=[](int x,int y,int a,int b,int d,int e) { return (x-d)*(b-e)-(a-d)*(y-e); };
    for(int row=std::min({ay,by,cy});row<=std::max({ay,by,cy});++row)
      for(int col=std::min({ax,bx,cx});col<=std::max({ax,bx,cx});++col) {
        int a=edge(col,row,ax,ay,bx,by),b=edge(col,row,bx,by,cx,cy),c=edge(col,row,cx,cy,ax,ay);
        if((a>=0 && b>=0 && c>=0)||(a<=0 && b<=0 && c<=0)) fillRect(col,row,1,1,color);
      }
  }
};
constexpr uint16_t Green=rgb(90,183,129),DarkGreen=rgb(55,128,113),Leaf=rgb(169,220,156);
constexpr uint16_t Coral=rgb(247,126,143),Red=rgb(220,78,91),Orange=rgb(247,150,86),Brown=rgb(139,101,80);
template<class C> void sparkle(C& c,int x,int y,unsigned frame,uint16_t color) {
  unsigned phase=frame%48;
  if(phase<12) { c.fillRect(x-2,y,5,1,color); c.fillRect(x,y-2,1,5,color); }
  else if(phase<20) c.fillRect(x,y,1,1,color);
}
template<class C> void stand(C& c,const room_art::Palette& p) {
  c.fillRect(24,154,68,4,p.ink); c.fillRect(26,154,64,2,p.wood);
  c.fillRect(29,158,4,16,p.ink); c.fillRect(83,158,4,16,p.ink);
  c.fillRect(33,159,50,10,p.light); c.fillRect(35,160,46,7,p.blue);
  c.fillRect(56,162,4,2,p.cream);
}
template<class C> void blossom(C& c,int x,int y) {
  c.fillRect(x-2,y-1,5,3,Coral); c.fillRect(x-1,y-2,3,5,Coral);
  c.fillRect(x-1,y-1,3,3,White); c.fillRect(x,y,1,1,Gold);
}
template<class C> void weather(C& c,unsigned month,unsigned frame) {
  room_art::WindowClip<C> glass(c,23,32,62,74);
  if(month==6) {
    glass.fillRect(23,32,62,74,rgb(124,162,201));
    picture(glass,Illustration::Cloud,28,38,40); picture(glass,Illustration::Cloud,54,49,30);
    for(unsigned i=0;i<18;++i) {
      int x=26+int((i*19+frame/4)%56),y=33+int((i*23+frame*2)%74);
      glass.fillRect(x+1,y,1,2,Paper); glass.fillRect(x,y+2,1,2,Paper);
    }
    unsigned phase=frame%48;
    int hop=phase<24 ? int(9*sinf(float(phase)*3.14159265f/24)) : 0;
    Pixels<room_art::WindowClip<C>> frog(glass,56,86-hop,2);
    frog.circle(3,2,2,Green); frog.circle(10,2,2,Green);
    frog.fillRect(1,3,12,6,Green); frog.fillRect(3,8,8,2,DarkGreen);
    frog.fillRect(0,8,4,2,Green); frog.fillRect(10,8,4,2,Green);
    frog.fillRect(2,1,2,2,White); frog.fillRect(9,1,2,2,White);
    frog.fillRect(3,2,1,1,Ink); frog.fillRect(9,2,1,1,Ink);
    frog.fillRect(5,6,4,1,DarkGreen); frog.fillRect(3,5,2,1,Coral); frog.fillRect(10,5,2,1,Coral);
  } else if(month==4) {
    for(unsigned i=0;i<16;++i) {
      int x=25+int((i*17+frame/3)%58),y=34+int((i*13+frame)%70);
      glass.fillRect(x,y,2,1,Coral); glass.fillRect(x+1,y+1,2,1,White);
    }
  }
  if(month==4 || month==6) {
    glass.fillRect(53,32,3,74,White); glass.fillRect(23,77,62,3,White);
  }
}
template<class C> void decoration(C& c,const room_art::Palette& p,unsigned month,unsigned day,unsigned frame) {
  if(month==12 && day>25) return;
  if(month==6) return;
  stand(c,p); Pixels<C> art(c,25,112);
  if(month==1) {
    art.fillRect(3,17,26,3,Red); art.fillRect(5,16,22,1,White);
    art.circle(16,14,6,Paper); art.fillRect(8,12,17,5,Paper);
    art.circle(16,12,6,White); art.fillRect(8,12,17,3,White);
    art.circle(16,8,4,Paper); art.fillRect(11,7,11,4,White); art.circle(16,7,4,White);
    art.circle(16,3,2,Orange); art.fillRect(16,0,1,2,Brown);
    art.fillRect(17+(frame/24)%2,1,3,1,Green);
    art.fillRect(13,18,6,1,Gold);
  } else if(month==2) {
    art.fillRect(3,11,26,8,Coral); art.fillRect(5,12,22,6,Paper);
    art.fillRect(6,6,20,9,Brown); art.fillRect(7,7,18,7,rgb(100,73,72));
    for(int yy=8;yy<14;yy+=3) for(int xx=8;xx<25;xx+=4) art.fillRect(xx,yy,3,2,rgb(188,135,100));
    art.fillRect(3,11,26,2,Red); art.fillRect(14,12,3,7,Red);
    int bob=frame%48<24 ? 0 : -1;
    heart(c,51,113+bob,Coral,1); sparkle(c,78,118,frame,White);
  } else if(month==3) {
    art.fillRect(1,7,29,10,p.cream); art.fillRect(2,6,27,1,Gold);
    for(int x=6;x<30;x+=6) art.fillRect(x,7,1,9,Gold);
    art.fillRect(0,18,32,3,Red); art.fillRect(1,18,30,1,Coral);
    art.triangle(9,9,3,17,15,17,rgb(115,175,218));
    art.triangle(23,9,17,17,29,17,Coral);
    art.circle(9,8,3,p.ink); art.circle(23,8,3,p.ink);
    art.fillRect(7,7,5,4,rgb(246,221,180)); art.fillRect(21,7,5,4,rgb(246,221,180));
    art.fillRect(8,3,3,4,p.ink); art.fillRect(8,1,2,3,p.ink); art.fillRect(22,3,3,2,Gold);
    art.fillRect(9,9,1,1,Ink); art.fillRect(23,9,1,1,Ink);
    art.fillRect(8,13,3,2,White); art.fillRect(22,13,3,2,Gold);
    sparkle(c,81,129,frame,White);
  } else if(month==4) {
    art.fillRect(11,14,10,6,p.ink); art.fillRect(12,14,8,5,p.rose);
    art.fillRect(13,13,6,1,p.cream); art.fillRect(14,16,1,2,White);
    room_art::line(art,16,14,16,4,Brown); room_art::line(art,16,9,8,4,Brown);
    room_art::line(art,16,10,24,5,Brown); room_art::line(art,16,5,21,2,Brown);
    for(auto point:{std::pair<int,int>(8,4),{13,6},{16,3},{21,2},{24,5},{20,9}})
      blossom(c,25+point.first*2,112+point.second*2);
  } else if(month==5) {
    art.fillRect(2,17,28,3,p.ink); art.fillRect(3,17,26,1,Coral);
    art.triangle(16,5,6,15,26,15,p.ink); art.triangle(16,6,9,14,23,14,rgb(66,118,157));
    art.fillRect(6,14,20,2,Gold); art.fillRect(15,9,3,5,Gold);
    art.triangle(15,9,7,2,11,10,Gold); art.triangle(17,9,25,2,21,10,Gold);
    art.fillRect(6,15,3,2,p.ink); art.fillRect(23,15,3,2,p.ink);
    sparkle(c,74,117,frame,White);
  } else if(month==7) {
    int sway=int(lroundf(sinf(frame*6.2831853f/96)));
    art.fillRect(12,17,10,4,p.rose); art.fillRect(13,18,8,2,p.cream);
    room_art::line(art,17,17,16+sway,0,DarkGreen);
    for(int i=0;i<4;++i) {
      int yy=3+i*3,x=16+sway;
      room_art::line(art,x,yy,x-7,yy-2,Green); room_art::line(art,x,yy+1,x+8,yy-2,Green);
      art.triangle(x-7,yy-2,x-4,yy-3,x-3,yy,Leaf);
      art.triangle(x+8,yy-2,x+5,yy-3,x+3,yy,Leaf);
    }
    art.fillRect(8+sway,6,2,5,Coral); art.fillRect(22+sway,4,2,5,p.cream);
    art.fillRect(11+sway,12,2,4,p.light); art.fillRect(24+sway,12,2,5,White);
    art.fillRect(16+sway,0,2,1,Gold);
  } else if(month==8) {
    art.circle(22,15,5,Green); art.triangle(21,11,17,17,27,17,Coral);
    art.fillRect(21,13,1,1,Ink); art.fillRect(24,15,1,1,Ink); art.fillRect(20,16,1,1,Ink);
    art.fillRect(2,16,15,3,Gold); art.fillRect(5,12,9,5,p.cream); art.fillRect(6,11,7,1,p.cream);
    art.fillRect(5,15,9,2,Coral); art.fillRect(4,18,12,1,p.cream);
    int sway=int(lroundf(sinf(frame*6.2831853f/48)));
    c.fillRect(84,113,1,7,p.ink); c.fillCircle(84+sway,122,4,p.light);
    c.fillRect(80+sway,123,9,2,White); c.fillRect(84+sway,126,1,4,p.ink);
    c.fillRect(82+sway,130,4,9,p.rose); c.fillRect(83+sway,132,1,5,White);
  } else if(month==9) {
    art.fillRect(1,17,18,3,p.wood); art.fillRect(3,20,3,1,p.ink); art.fillRect(14,20,3,1,p.ink);
    for(auto point:{std::pair<int,int>(10,8),{7,11},{13,11},{4,14},{10,14},{16,14}}) {
      art.circle(point.first,point.second+1,2,Paper); art.circle(point.first,point.second,2,White);
    }
    art.fillRect(24,15,6,6,p.rose); art.fillRect(25,16,4,4,p.cream);
    int sway=frame%64<32 ? 0 : 1;
    for(int x=23;x<=29;x+=3) {
      room_art::line(art,27,16,x+sway,3,p.wood);
      for(int y=3;y<8;++y) art.fillRect(x+sway+(y%2),y,2,1,p.cream);
    }
  } else if(month==10) {
    art.circle(15,12,8,Brown); art.circle(15,11,8,Orange);
    art.fillRect(14,2,3,4,DarkGreen); art.fillRect(17,3,3,1,Green);
    art.fillRect(10,7,1,8,rgb(215,116,79)); art.fillRect(20,7,1,8,rgb(215,116,79));
    uint16_t glow=frame%48<28 ? p.cream : Gold;
    art.triangle(11,8,9,11,13,11,glow); art.triangle(19,8,17,11,21,11,glow);
    art.fillRect(11,14,9,2,glow); art.fillRect(13,16,5,1,glow); art.fillRect(15,14,1,1,Brown);
    sparkle(c,83,119,frame+12,p.cream);
  } else if(month==11) {
    art.fillRect(1,15,17,4,p.ink); art.fillRect(2,15,15,1,p.rose); art.fillRect(3,17,13,1,Paper);
    art.fillRect(3,11,17,4,p.ink); art.fillRect(4,11,15,1,p.mint); art.fillRect(5,13,13,1,Paper);
    art.fillRect(24,12,6,6,p.rose); art.fillRect(30,13,2,3,p.rose); art.fillRect(25,12,4,1,Brown);
    int sway=int((frame/16)%2);
    art.fillRect(25+sway,8,1,2,White); art.fillRect(27-sway,5,1,2,White);
    art.triangle(12,2,14,8,18,5,Orange); art.triangle(12,2,11,8,6,5,Orange);
    art.triangle(11,5,6,2,8,9,Coral); art.triangle(13,5,18,2,16,9,Coral);
    art.fillRect(10,7,5,3,Orange); room_art::line(art,12,7,13,12,Brown);
  } else if(month==12) {
    art.fillRect(13,17,6,4,Brown); art.fillRect(11,20,10,1,p.rose);
    art.triangle(16,1,9,10,23,10,Green); art.triangle(16,5,6,15,26,15,DarkGreen);
    art.triangle(16,10,3,19,29,19,Green);
    room_art::line(art,10,10,22,13,Gold); room_art::line(art,7,16,26,17,p.cream);
    for(auto point:{std::pair<int,int>(12,9),{21,13},{10,16},{24,17},{17,7}})
      art.circle(point.first,point.second,1,((frame/12+point.first)%3==0) ? White : Coral);
    art.fillRect(15,0,3,3,Gold); art.fillRect(14,1,5,1,Gold);
    sparkle(c,57,111,frame,p.cream);
  }
}
template<class C> void scene(C& c,unsigned month,unsigned day,unsigned frame) {
  unsigned hour=month==9 || month==12 ? 20 : month==10 ? 17 : 12;
  room_art::Palette palette(hour);
  room_art::drawRoom(c,hour,30,room_art::PcMode::Coding,frame);
  weather(c,month,frame); decoration(c,palette,month,day,frame);
}
} }
