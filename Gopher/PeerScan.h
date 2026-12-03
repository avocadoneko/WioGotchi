#pragma once
#include "Social.h"

namespace gopher {
enum class ScanResult { Pending, Complete, Failed };

struct PeerAddress {
  uint8_t bytes[6]={};
  uint8_t type=0;
  bool operator==(const PeerAddress& other) const {
    return type==other.type && !memcmp(bytes,other.bytes,sizeof(bytes));
  }
};

struct DiscoveredPeers {
  Profile profiles[8];
  PeerAddress addresses[8];
  unsigned count=0;

  // A scan response can supply the full name after the primary advertisement.
  void report(uint64_t self,const PeerAddress& address,const uint8_t* bytes,unsigned length) {
    if(length>31) return;
    for(unsigned offset=0;offset<length;) {
      unsigned size=bytes[offset++];
      if(!size || size>length-offset) return;
      const uint8_t* field=bytes+offset;
      if(size==25 && field[0]==0xff && field[1]==0xff && field[2]==0xff &&
         field[3]=='G' && field[4]=='P' && field[5]==2) {
        Profile p;
        for(unsigned i=0;i<8;++i) p.id|=uint64_t(field[6+i])<<(8*i);
        p.stage=Stage(field[14]); p.form=Form(field[15]); p.color=field[16];
        memcpy(p.name,field+17,8);
        if(p.id && p.id!=self && (p.stage==Stage::Baby || p.stage==Stage::Adult) &&
           unsigned(p.form)<=7 && p.color<=5 && validName(p.name) && count<8) {
          unsigned i=0;
          while(i<count && profiles[i].id!=p.id) ++i;
          if(i==count) { profiles[count]=p; addresses[count]=address; ++count; }
        }
      } else if(field[0]==0x09 && size>=2 && size<=17) {
        char name[17]={};
        memcpy(name,field+1,size-1);
        if(validName(name)) {
          for(unsigned i=0;i<count;++i)
            if(addresses[i]==address) memcpy(profiles[i].name,name,sizeof(name));
        }
      }
      offset+=size;
    }
  }
};
}
