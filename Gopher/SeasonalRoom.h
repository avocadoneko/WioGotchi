#pragma once
#include "RoomArt.h"
#include <algorithm>
#include <utility>

// Seasonal changes stay on the existing shelf or beside the window.
namespace gopher { namespace seasonal_room {
template<class C> struct Pixels {
  C& canvas; int x,y;
  Pixels(C& target,int xx,int yy):canvas(target),x(xx),y(yy) {}
  void fillRect(int xx,int yy,int w,int h,uint16_t color) { canvas.fillRect(x+xx,y+yy,w,h,color); }
  void circle(int xx,int yy,int radius,uint16_t color) {
    for(int row=-radius;row<=radius;++row) for(int col=-radius;col<=radius;++col)
      if(col*col+row*row<=radius*radius) fillRect(xx+col,yy+row,1,1,color);
  }
  void triangle(int ax,int ay,int bx,int by,int cx,int cy,uint16_t color) {
    auto edge=[](int x,int y,int a,int b,int d,int e) { return (x-d)*(b-e)-(a-d)*(y-e); };
    for(int row=std::min({ay,by,cy});row<=std::max({ay,by,cy});++row)
      for(int col=std::min({ax,bx,cx});col<=std::max({ax,bx,cx});++col) {
        int a=edge(col,row,ax,ay,bx,by),b=edge(col,row,bx,by,cx,cy),d=edge(col,row,cx,cy,ax,ay);
        if((a>=0 && b>=0 && d>=0)||(a<=0 && b<=0 && d<=0)) fillRect(col,row,1,1,color);
      }
  }
};
constexpr uint16_t Green=rgb(111,174,86),DarkGreen=rgb(65,116,72),Leaf=rgb(168,193,107);
constexpr uint16_t Sakura=rgb(246,207,220),Red=rgb(220,78,91),Orange=rgb(247,150,86),Brown=rgb(139,101,80);
inline uint32_t hash(uint32_t n) { n^=n>>16; n*=0x7feb352du; n^=n>>15; return n; }
template<class C> void clearShelf(C& c,const room_art::Palette& p,bool books=false) {
  // Keep the standing books, shelf board, brackets and all other furniture intact.
  c.fillRect(books ? 150 : 171,46,books ? 48 : 27,31,p.wall);
}
template<class C> void blossom(C& c,int x,int y) {
  c.fillRect(x-1,y-2,3,5,Sakura); c.fillRect(x-2,y-1,5,3,Sakura);
  c.fillRect(x,y,1,1,Gold);
}
template<class C> void weather(C& c,unsigned month,unsigned frame,unsigned hour=12) {
  if(month==9 && skyPeriod(hour)==SkyPeriod::Night) {
    room_art::WindowClip<C> glass(c,23,32,62,74);
    glass.fillRect(57,41,25,25,rgb(22,46,97));
    Pixels<room_art::WindowClip<C>> moon(glass,69,53);
    moon.circle(0,0,11,rgb(255,224,130));
    moon.circle(0,0,9,rgb(255,244,188));
    return;
  }
  if(month!=4 && month!=6) return;
  room_art::WindowClip<C> glass(c,23,32,62,74);
  if(month==6) {
    // An overcast sky, without outlined clouds or RGB332 gradient bands.
    glass.fillRect(23,32,62,74,skyPeriod(hour)==SkyPeriod::Night ? rgb(65,78,88) : rgb(186,190,184));
    picture(glass,Illustration::Cloud,26,77,27); picture(glass,Illustration::Cloud,57,64,26);
    // Short, translucent-looking drops at independent speeds, with quiet gaps.
    for(unsigned i=0;i<16;++i) {
      uint32_t seed=hash(17+i*93);
      unsigned period=71+seed%47,age=(frame+(seed>>8)%period)%period;
      if(age>55+(seed>>16)%13) continue;
      int x=25+int((seed>>12)%57)+int(sinf(frame*.035f+i)*1.5f);
      int y=32+int((age*(2+seed%2)+(seed>>20))%77);
      int length=i%3==0 ? 2 : 0;
      uint16_t trail=rgb(131,159,185),tip=i%4==0 ? rgb(177,205,224) : rgb(151,186,211);
      glass.fillRect(x,y,1,length,trail); glass.fillRect(x,y+length,1,1,tip);
    }
    // Two slow beads on the glass, much quieter than a white rain pattern.
    for(unsigned i=0;i<2;++i) {
      int y=48+int((frame/5+i*23)%49);
      glass.fillRect(39+int(i)*32,y,1,2,rgb(172,199,216));
    }
  } else {
    // Five independent trajectories, with different speeds and pauses between petals.
    for(unsigned i=0;i<5;++i) {
      uint32_t seed=hash(31+i*187);
      unsigned lifetime=82+seed%47,period=lifetime+43+(seed>>10)%39;
      unsigned age=(frame+(seed>>16)%period)%period;
      if(age>=lifetime) continue;
      float drift=sinf(age*.066f+i*1.7f)*3+sinf(frame*.027f+i)*2;
      int x=27+int((seed>>8)%44)+int(age*7/lifetime)+int(lroundf(drift));
      int y=32+int(age*74/lifetime);
      uint16_t color=i%3==0 ? rgb(244,184,193) : Sakura;
      switch((age/13+i)%4) {
        case 0: glass.fillRect(x,y,3,1,color); glass.fillRect(x+1,y+1,1,1,color); break;
        case 1: glass.fillRect(x,y,1,3,color); glass.fillRect(x+1,y+1,1,1,color); break;
        default: glass.fillRect(x,y,1,1,color); glass.fillRect(x+1,y+1,1,1,color); glass.fillRect(x+2,y+1,1,1,color); break;
      }
    }
  }
  glass.fillRect(53,32,3,74,White); glass.fillRect(23,77,62,3,White);
}
template<class C> void mochi(C& c,int x,int y,const room_art::Palette& p) {
  Pixels<C> art(c,x,y);
  art.fillRect(0,18,18,2,Red); art.fillRect(1,18,16,1,p.cream);
  static const int bottom[]={5,2,1,0,0,1,3};
  for(int row=0;row<7;++row) art.fillRect(2+bottom[row],11+row,14-bottom[row]*2,1,row>=5 ? Paper : White);
  static const int top[]={3,1,0,0,1,2};
  for(int row=0;row<6;++row) art.fillRect(5+top[row],6+row,8-top[row]*2,1,row>=4 ? Paper : White);
  art.circle(9,4,2,Orange); art.fillRect(10,1,3,1,Green);
}
template<class C> void frog(C& c,unsigned frame,const room_art::Palette& p) {
  static const char* rows[]={
    "            gg      ",
    "      gggggggeg     ",
    "    gghhhgggg.gg    ",
    "   gghggggggggggg   ",
    "  gghggggggbbbgg    ",
    "  ggGGgggggbbbbg    ",
    "  gGDDGgggbbbbb     ",
    "   DDDDGgggDgb      ",
    "  DDDDDggg  Dg      ",
    " DDDgggg    Dgg     ",
    "gggg        gggg    "
  };
  unsigned phase=frame%96; bool reverse=(frame/96)%2;
  float progress=phase<48 ? 0 : phase>=72 ? 1 : float(phase-48)/24;
  int hop=int(lroundf(5*sinf(progress*3.14159265f)));
  int x=176+(reverse ? 6 : 0)+(reverse ? -1 : 1)*int(lroundf(progress*6));
  int y=66-hop;
  for(int row=0;row<11;++row) for(int col=0;rows[row][col];++col) {
    char pixel=rows[row][col]; if(pixel==' ') continue;
    uint16_t color=pixel=='h' ? Leaf : pixel=='G' ? DarkGreen : pixel=='D' ? rgb(68,100,70) :
      pixel=='b' ? rgb(177,188,125) : pixel=='e' ? Gold : pixel=='.' ? p.ink : Green;
    c.fillRect(x+col,y+row,1,1,color);
  }
  if(hop>0) {
    room_art::line(c,x+3,y+8,x,y+11,DarkGreen);
    c.fillRect(x-1,y+11,3,1,Green);
  }
}
template<class C> void windChime(C& c,const room_art::Palette& p,unsigned frame) {
  int sway=int(lroundf(sinf(frame*6.2831853f/64)*1.5f));
  c.fillRect(97,41,2,2,p.ink); room_art::line(c,98,43,98+sway,53,p.ink);
  Pixels<C> bell(c,92+sway,52);
  static const int inset[]={4,2,1,0,0,0,1};
  for(int row=0;row<7;++row) {
    int n=inset[row]; bell.fillRect(n,row,13-2*n,1,row==6 ? p.ink : p.light);
  }
  bell.fillRect(3,2,1,3,White); bell.fillRect(8,3,2,2,p.rose);
  c.fillRect(98+sway,59,1,5,p.ink);
  c.fillRect(96+sway,64,5,12,p.rose); c.fillRect(97+sway,66,1,7,White);
}
template<class C> void christmasWindow(C& c,unsigned frame) {
  int lastX=90,lastY=63;
  for(unsigned i=1;i<=12;++i) {
    float angle=float(i)*3.14159265f/12;
    int x=54+int(lroundf(cosf(angle)*36)),y=63-int(lroundf(sinf(angle)*36));
    room_art::line(c,lastX,lastY,x,y,rgb(185,207,169));
    if(i%2==1) {
      bool bright=(frame+i*7)%48<17;
      uint16_t color=i%3==0 ? Red : Gold;
      if(bright) {
        c.fillRect(x-2,y,5,1,rgb(255,238,185)); c.fillRect(x,y-2,1,5,rgb(255,238,185));
        color=White;
      }
      c.fillRect(x,y,2,2,color);
    }
    lastX=x; lastY=y;
  }
  for(int side:{18,90}) {
    c.fillRect(side,64,1,42,rgb(185,207,169));
    for(int y=73;y<108;y+=16) {
      bool bright=(frame+unsigned(y))%57<18;
      if(bright) { c.fillRect(side-1,y,4,1,Gold); c.fillRect(side,y-1,1,4,Gold); }
      c.fillRect(side,y,2,2,bright ? White : rgb(241,151,164));
    }
  }
  Pixels<C> ribbon(c,50,23);
  ribbon.fillRect(0,0,2,3,Red); ribbon.fillRect(6,0,2,3,Red);
  ribbon.fillRect(1,1,6,3,rgb(241,151,164)); ribbon.fillRect(3,2,2,2,Gold);
  ribbon.fillRect(2,4,1,3,Red); ribbon.fillRect(5,4,1,3,Red);
  // A single red stocking hangs below the sill, with a white fluffy cuff.
  c.fillRect(56,115,1,5,Brown);
  Pixels<C> sock(c,47,119);
  sock.fillRect(5,1,9,4,White); sock.fillRect(4,2,11,2,White);
  sock.fillRect(6,5,7,10,Red); sock.fillRect(5,13,8,4,Red);
  sock.fillRect(2,15,10,4,Red); sock.fillRect(1,16,10,2,Red);
  sock.fillRect(7,6,1,6,rgb(241,151,164)); sock.fillRect(3,16,2,1,rgb(241,151,164));
}
template<class C> void decoration(C& c,const room_art::Palette& p,unsigned month,unsigned day,unsigned frame) {
  if(month==2 || month==7 || (month==12 && day>25)) return;
  if(month==8) { windChime(c,p,frame); return; }
  if(month==11) {
    c.fillRect(177,56,6,5,Red); c.fillRect(184,53,5,7,Orange);
    c.fillRect(174,60,7,4,Orange); c.fillRect(183,58,8,5,Gold);
    c.fillRect(179,56,2,3,White);
    return;
  }
  if(month==12) christmasWindow(c,frame);
  clearShelf(c,p,month==3 || month==5);
  if(month==1) {
    mochi(c,175,57,p);
  } else if(month==3) {
    Pixels<C> art(c,158,56);
    art.fillRect(0,6,37,14,p.cream); art.fillRect(1,6,35,1,Gold);
    for(int x=7;x<37;x+=7) art.fillRect(x,7,1,12,Gold);
    art.fillRect(0,19,37,2,Red);
    art.triangle(10,10,4,18,16,18,p.blue); art.triangle(27,10,21,18,33,18,p.rose);
    art.circle(10,8,3,p.ink); art.circle(27,8,3,p.ink);
    art.fillRect(8,7,5,4,rgb(246,221,180)); art.fillRect(25,7,5,4,rgb(246,221,180));
    art.fillRect(9,2,3,4,p.ink); art.fillRect(9,0,2,2,p.ink); art.fillRect(26,3,3,2,Gold);
    art.fillRect(10,9,1,1,p.ink); art.fillRect(27,9,1,1,p.ink);
    art.fillRect(9,14,3,2,White); art.fillRect(26,14,3,2,Gold);
  } else if(month==4) {
    c.fillRect(177,66,13,11,p.ink); c.fillRect(178,67,11,8,p.rose);
    room_art::line(c,183,66,183,51,Brown); room_art::line(c,183,59,175,52,Brown);
    room_art::line(c,183,61,194,55,Brown); room_art::line(c,183,55,190,49,Brown);
    for(auto point:{std::pair<int,int>(175,52),{181,55},{190,49},{194,55},{188,60}}) blossom(c,point.first,point.second);
  } else if(month==5) {
    Pixels<C> art(c,157,53);
    art.fillRect(1,21,38,3,p.ink); art.fillRect(3,21,34,1,p.rose);
    art.triangle(20,7,9,20,31,20,p.ink); art.triangle(20,9,12,19,28,19,p.blue);
    art.fillRect(8,19,24,2,Gold); art.fillRect(19,10,3,9,Gold);
    art.triangle(19,11,8,1,13,12,Gold); art.triangle(21,11,32,1,27,12,Gold);
    art.fillRect(7,20,3,1,p.ink); art.fillRect(30,20,3,1,p.ink);
  } else if(month==6) {
    frog(c,frame,p);
  } else if(month==9) {
    Pixels<C> art(c,171,52);
    art.fillRect(0,22,28,3,Brown); art.fillRect(1,22,26,1,rgb(220,181,126));
    for(auto point:{std::pair<int,int>(14,4),{10,11},{18,11},{6,18},{14,18},{22,18}}) {
      art.circle(point.first,point.second+1,3,rgb(103,146,181));
      art.circle(point.first,point.second,3,rgb(151,190,219));
      art.fillRect(point.first-2,point.second-2,5,5,White);
    }
  } else if(month==10) {
    Pixels<C> art(c,173,57);
    art.fillRect(10,0,3,4,Brown); art.fillRect(12,1,3,1,DarkGreen);
    static const int inset[]={7,4,2,1,0,0,0,0,0,0,0,1,2,4,7};
    for(int row=0;row<15;++row) {
      int n=inset[row]; art.fillRect(n,4+row,22-2*n,1,row>11 ? rgb(217,121,72) : Orange);
    }
    art.fillRect(4,8,1,7,rgb(215,123,79)); art.fillRect(17,8,1,7,rgb(215,123,79));
    art.fillRect(6,6,2,1,rgb(255,187,104)); art.fillRect(14,6,2,1,rgb(255,187,104));
    bool glowing=hash(frame/5+763)%9<2;
    uint16_t eyes=glowing ? p.cream : p.ink;
    art.triangle(7,9,5,11,8,11,eyes); art.triangle(15,9,13,11,16,11,eyes);
    art.fillRect(8,14,7,2,p.ink); art.fillRect(10,14,1,1,Gold);
  } else if(month==12) {
    Pixels<C> art(c,167,46);
    art.fillRect(11,26,5,5,Brown); art.fillRect(9,30,9,1,p.rose);
    art.triangle(13,4,7,14,19,14,Green); art.triangle(13,10,4,21,22,21,DarkGreen);
    art.triangle(13,16,1,26,25,26,Green);
    room_art::line(art,8,13,18,16,Gold); room_art::line(art,5,22,22,24,p.cream);
    for(auto point:{std::pair<int,int>(10,12),{18,18},{7,23},{21,25},{14,8}})
      art.fillRect(point.first,point.second,1,1,((frame/12+point.first)%3==0) ? White : Red);
    art.fillRect(12,0,3,4,Gold); art.fillRect(10,1,7,2,Gold);
  }
}
template<class C> void drawRoom(C& c,unsigned month,unsigned day,unsigned hour,unsigned minute,room_art::PcMode mode,uint32_t frame) {
  room_art::Palette palette(hour);
  room_art::drawRoom(c,hour,minute,mode,frame);
  weather(c,month,frame,hour); decoration(c,palette,month,day,frame);
}
} }
