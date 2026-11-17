#pragma once
#include "../Gopher/Render.h"
namespace gopher { namespace souvenir_concept {
constexpr unsigned Count=SouvenirCount;
using souvenir_art::row;
using souvenir_art::color;
using souvenir_art::item;
using souvenir_art::windowsill;
using souvenir_art::inventory;
using souvenir_art::found;
inline const char* name(unsigned item) { return souvenirName(item); }
struct Collection:Souvenirs {
  Collection() {
    const uint16_t sample[]={3,1,2,1,0,1,1,0,2,1,0,0};
    memcpy(counts,sample,sizeof(sample)); displayed[0]=0; displayed[1]=1; displayed[2]=8;
  }
};
template<class C> void placement(C& c,const Collection& collection,unsigned kind,int selected) {
  souvenir_art::windowsill(c,collection,selected);
  souvenir_art::placement(c,collection,kind,selected);
}
} }
