#pragma once
#include "Social.h"
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#include <algorithm>
#include <rpcBLEDevice.h>
#include <BLE2902.h>
namespace gopher {
constexpr const char* ServiceUuid="3c173704-0c52-4713-8a21-66c45b426910";
constexpr const char* CharacteristicUuid="3c173704-0c52-4713-8a21-66c45b426911";
class Bluetooth;
static Bluetooth* bluetoothInstance=nullptr;
class Bluetooth : public BLECharacteristicCallbacks, public BLEServerCallbacks {
  BLEServer* server=nullptr;
  BLECharacteristic* characteristic=nullptr;
  BLEClient* client=nullptr;
  BLERemoteCharacteristic* remote=nullptr;
  std::string addresses[8];
  T_GAP_REMOTE_ADDR_TYPE addressTypes[8]={};
  uint8_t partial[48]={}, received[WireSize]={};
  uint8_t expected=0, receivingSequence=0, sendingSequence=0;
  volatile bool ready=false, dropped=false;
  bool initialized=false, enabled=false, central=false, connected=false;
  void fragment(const uint8_t* bytes,size_t length) {
    if(!enabled || length!=20 || bytes[0]!=0xa7 || bytes[3]!=3 || bytes[2]>2 || ready) return;
    if(bytes[2]==0) { expected=0; receivingSequence=bytes[1]; }
    if(bytes[1]!=receivingSequence || bytes[2]!=expected) return;
    memcpy(partial+expected*16,bytes+4,16);
    if(++expected==3) { memcpy(received,partial,WireSize); __DMB(); ready=true; expected=0; }
  }
  static void notified(BLERemoteCharacteristic*,uint8_t* bytes,size_t length,bool) {
    if(bluetoothInstance) bluetoothInstance->fragment(bytes,length);
  }
public:
  void onWrite(BLECharacteristic* c) override {
    std::string value=c->getValue(); fragment(reinterpret_cast<const uint8_t*>(value.data()),value.size());
  }
  void onConnect(BLEServer*) override { connected=true; }
  void onDisconnect(BLEServer*) override { connected=false; dropped=true; }
  void setEnabled(bool value,const Model& model) {
    if(value && !initialized) {
      bluetoothInstance=this;
      BLEDevice::init(model.settings.username);
      server=BLEDevice::createServer(); server->setCallbacks(this);
      BLEService* service=server->createService(ServiceUuid);
      characteristic=service->createCharacteristic(CharacteristicUuid,BLECharacteristic::PROPERTY_READ|BLECharacteristic::PROPERTY_WRITE|BLECharacteristic::PROPERTY_NOTIFY);
      characteristic->addDescriptor(new BLE2902()); characteristic->setCallbacks(this); service->start();
      client=BLEDevice::createClient(); initialized=true;
    }
    enabled=value;
    if(!initialized) return;
    if(!value) {
      BLEDevice::getScan()->stop(); BLEDevice::stopAdvertising(); disconnect();
    } else advertise(model);
  }
  void advertise(const Model& model) {
    if(!initialized || !enabled || connected || central) return;
    uint8_t data[24]={0xff,0xff,'G','P',2};
    for(unsigned i=0;i<8;++i) data[5+i]=model.id>>(8*i);
    data[13]=uint8_t(model.pet.stage); data[14]=uint8_t(model.pet.form); data[15]=model.pet.color;
    memcpy(data+16,model.settings.username,8);
    BLEAdvertisementData primary,response;
    primary.setFlags(0x06); primary.setManufacturerData(std::string(reinterpret_cast<char*>(data),sizeof(data)));
    response.setName(model.settings.username);
    BLEAdvertising* ad=BLEDevice::getAdvertising();
    ad->stop(); ad->setAdvertisementData(primary); ad->setScanResponseData(response); ad->setScanResponse(true); ad->start();
  }
  unsigned scan(Profile* peers,uint64_t self) {
    if(!enabled || !initialized || connected || central) return 0;
    BLEScan* scan=BLEDevice::getScan(); scan->setActiveScan(true);
    BLEScanResults results=scan->start(2,false);
    unsigned count=0;
    for(int i=0;i<results.getCount() && count<8;++i) {
      BLEAdvertisedDevice device=results.getDevice(i);
      // rpcBLE 1.0.0 never sets haveManufacturerData; its 27-byte buffer
      // is zero-initialized. Validate our protocol marker instead.
      const uint8_t* data=device.getManufacturerData();
      if(data[0]!='G' || data[1]!='P' || data[2]!=2) continue;
      Profile p;
      for(unsigned j=0;j<8;++j) p.id|=uint64_t(data[3+j])<<(j*8);
      p.stage=Stage(data[11]); p.form=Form(data[12]); p.color=data[13];
      if(!p.id || p.id==self || (p.stage!=Stage::Baby && p.stage!=Stage::Adult) || unsigned(p.form)>7 || p.color>5) continue;
      bool duplicate=false; for(unsigned j=0;j<count;++j) duplicate|=peers[j].id==p.id;
      if(duplicate) continue;
      std::string name=device.getName();
      if(!name.empty()) strncpy(p.name,name.c_str(),16);
      else memcpy(p.name,data+14,8);
      p.name[16]=0;
      if(!validName(p.name)) continue;
      peers[count]=p; addresses[count]=device.getAddress().toString(); addressTypes[count]=device.getAddressType(); ++count;
    }
    scan->clearResults(); return count;
  }
  bool connect(unsigned index) {
    if(!enabled || index>=8 || connected || central) return false;
    BLEDevice::stopAdvertising();
    if(!client->connect(BLEAddress(addresses[index]),addressTypes[index])) return false;
    BLERemoteService* service=client->getService(ServiceUuid);
    if(!service) { client->disconnect(); return false; }
    remote=service->getCharacteristic(CharacteristicUuid);
    if(!remote || !remote->canWrite() || !remote->canNotify()) { client->disconnect(); remote=nullptr; return false; }
    remote->registerForNotify(notified); central=true; return true;
  }
  bool send(const Message& message) {
    if(!enabled || (!central && !connected)) return false;
    uint8_t payload[48]={}; encode(message,payload);
    ++sendingSequence;
    for(unsigned i=0;i<3;++i) {
      uint8_t frame[20]={0xa7,sendingSequence,uint8_t(i),3}; memcpy(frame+4,payload+i*16,16);
      if(central && remote && client->isConnected()) remote->writeValue(frame,sizeof(frame),true);
      else if(connected) { characteristic->setValue(frame,sizeof(frame)); characteristic->notify(); }
      else return false;
      delay(25);
    }
    return true;
  }
  bool receive(Message& message) {
    if(!ready) return false;
    uint8_t bytes[WireSize];
    noInterrupts(); __DMB(); memcpy(bytes,received,WireSize); ready=false; interrupts();
    return decode(bytes,sizeof(bytes),message);
  }
  bool lost() {
    if(central && !client->isConnected()) { central=false; remote=nullptr; dropped=true; }
    bool value=dropped; dropped=false; return value;
  }
  void disconnect() {
    if(central && client && client->isConnected()) client->disconnect();
    if(server) { auto peers=BLEDevice::getPeerDevices(false); for(const auto& entry:peers) server->disconnect(entry.first); }
    central=false; connected=false; remote=nullptr; ready=false; expected=0;
  }
};
}
