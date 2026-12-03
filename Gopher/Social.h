#pragma once
#include "Model.h"
namespace gopher {
struct Profile {
  uint64_t id=0;
  char name[17]={};
  Stage stage=Stage::Baby;
  Form form=Form::Maru;
  uint8_t color=0;
};
enum class MessageKind : uint8_t { Invite=1, Accept, Reject, Ready, Beat, Leave };
struct Message {
  MessageKind kind=MessageKind::Beat;
  uint32_t session=0, generation=0;
  uint64_t host=0;
  Profile profile;
};
enum class VisitPhase : uint8_t { Idle, Outgoing, Incoming, Connecting, Visiting };
struct Social {
  bool enabled=false, recorded=false, guest=false;
  VisitPhase phase=VisitPhase::Idle;
  uint32_t session=0, started=0, heard=0, invited=0, peerGeneration=0;
  Profile peer;
  static Profile profile(const Model& model) {
    Profile p; p.id=model.id; memcpy(p.name,model.settings.username,17);
    p.stage=model.pet.stage; p.form=model.pet.form; p.color=model.pet.color; return p;
  }
  Message packet(const Model& model,MessageKind kind) const {
    Message m; m.kind=kind; m.session=session; m.generation=model.generation; m.profile=profile(model);
    m.host=guest ? peer.id : model.id; return m;
  }
  bool invite(Model& model,const Profile& other,bool go,uint32_t nonce) {
    if(!enabled || phase!=VisitPhase::Idle || !model.canSocialize() || !other.id || other.id==model.id || !validName(other.name)) return false;
    peer=other; guest=go; session=nonce ? nonce : 1; recorded=false;
    phase=VisitPhase::Outgoing; invited=heard=model.now; return true;
  }
  bool receive(Model& model,const Message& m) {
    if(!enabled || !validName(m.profile.name) || m.profile.id==model.id || !m.profile.id || unsigned(m.kind)<1 || unsigned(m.kind)>6
      || (m.profile.stage!=Stage::Baby && m.profile.stage!=Stage::Adult) || unsigned(m.profile.form)>7 || m.profile.color>5 || !m.session) return false;
    if(m.kind==MessageKind::Invite) {
      if(phase!=VisitPhase::Idle || !model.canSocialize() || (m.host!=model.id && m.host!=m.profile.id)) return false;
      peer=m.profile; session=m.session; guest=m.host!=model.id; recorded=false;
      invited=heard=model.now; peerGeneration=m.generation; phase=VisitPhase::Incoming; return true;
    }
    if(phase==VisitPhase::Idle || session!=m.session || peer.id!=m.profile.id) return false;
    heard=model.now; peer=m.profile;
    if(peerGeneration && peerGeneration!=m.generation) { end(model); return true; }
    peerGeneration=m.generation;
    if(m.kind==MessageKind::Leave || m.kind==MessageKind::Reject) { tick(model); end(model); return true; }
    if(m.kind==MessageKind::Accept && phase==VisitPhase::Outgoing) {
      phase=VisitPhase::Visiting; started=model.now; return true;
    }
    if((m.kind==MessageKind::Ready || m.kind==MessageKind::Beat) && phase==VisitPhase::Connecting) {
      phase=VisitPhase::Visiting; started=model.now; return true;
    }
    return m.kind==MessageKind::Beat || m.kind==MessageKind::Ready;
  }
  bool accept(const Model& model) {
    if(phase!=VisitPhase::Incoming || !model.canSocialize()) return false;
    phase=VisitPhase::Connecting; heard=model.now; return true;
  }
  void tick(Model& model) {
    if(phase==VisitPhase::Idle) return;
    if(phase==VisitPhase::Visiting && !recorded && model.now-started>=30 && model.now-heard<=5) {
      recorded=model.recordVisit(peer.id,peer.name,guest);
    }
    if(!enabled || !model.canSocialize() || (phase==VisitPhase::Visiting && model.now-heard>6)
       || ((phase==VisitPhase::Outgoing || phase==VisitPhase::Incoming || phase==VisitPhase::Connecting) && model.now-invited>=30)
       || (phase==VisitPhase::Visiting && model.now-started>=180)) end(model);
  }
  void end(Model& model) {
    if(phase==VisitPhase::Visiting && !recorded && model.now-started>=30 && model.now-heard<=5)
      recorded=model.recordVisit(peer.id,peer.name,guest);
    if(phase==VisitPhase::Visiting && recorded && model.alive()) model.pet.joy=clamp(model.pet.joy+1500,0,10000);
    phase=VisitPhase::Idle; session=0; recorded=false; peerGeneration=0;
  }
};
// Explicit byte encoding keeps padding, native enum layout and pointers off BLE.
constexpr unsigned WireSize=45;
inline void encode(const Message& m,uint8_t* bytes) {
  memset(bytes,0,WireSize); bytes[0]=0x47; bytes[1]=2; bytes[2]=uint8_t(m.kind);
  for(unsigned i=0;i<4;++i) { bytes[3+i]=m.session>>(i*8); bytes[7+i]=m.generation>>(i*8); }
  for(unsigned i=0;i<8;++i) { bytes[11+i]=m.host>>(i*8); bytes[19+i]=m.profile.id>>(i*8); }
  memcpy(bytes+27,m.profile.name,16);
  // Color needs three bits, so pack form and color separately in name terminator's
  // guaranteed zero byte. Names are at most sixteen characters.
  bytes[43]=m.profile.color; bytes[44]=uint8_t(m.profile.stage)|(uint8_t(m.profile.form)<<3);
}
inline bool decode(const uint8_t* bytes,unsigned length,Message& m) {
  if(length!=WireSize || bytes[0]!=0x47 || bytes[1]!=2 || bytes[2]<1 || bytes[2]>6) return false;
  m=Message(); m.kind=MessageKind(bytes[2]);
  for(unsigned i=0;i<4;++i) { m.session|=uint32_t(bytes[3+i])<<(i*8); m.generation|=uint32_t(bytes[7+i])<<(i*8); }
  for(unsigned i=0;i<8;++i) { m.host|=uint64_t(bytes[11+i])<<(i*8); m.profile.id|=uint64_t(bytes[19+i])<<(i*8); }
  memcpy(m.profile.name,bytes+27,16); m.profile.name[16]=0;
  m.profile.stage=Stage(bytes[44]&7); m.profile.form=Form((bytes[44]>>3)&7); m.profile.color=bytes[43];
  return m.session && m.profile.id && validName(m.profile.name) && (m.profile.stage==Stage::Baby || m.profile.stage==Stage::Adult) && m.profile.color<6;
}
}
