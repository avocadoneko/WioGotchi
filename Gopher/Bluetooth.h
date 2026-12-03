#pragma once
#include "PeerScan.h"
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#include <algorithm>
#include <rpcBLEDevice.h>
#include <BLE2902.h>

// rpcUnified 2.1.4 has one GAP callback slot. Retain rpcBLE's installed
// handler for connection events while consuming raw advertisements ourselves.
extern P_FUN_LE_APP_CB _ble_gap_callback;
namespace gopher {
constexpr const char* ServiceUuid="3c173704-0c52-4713-8a21-66c45b426910";
constexpr const char* CharacteristicUuid="3c173704-0c52-4713-8a21-66c45b426911";
class Bluetooth;
static Bluetooth* bluetoothInstance=nullptr;
class Bluetooth : public BLECharacteristicCallbacks, public BLEServerCallbacks {
  enum class LinkStep : uint8_t { Idle, Connecting, Services, Characteristic, Subscribe, Ready, Write, Failed };
  volatile LinkStep linkStep=LinkStep::Idle;
  volatile LinkStep failedStep=LinkStep::Idle;
  volatile uint16_t gapCause=0;
  const char* volatile work="idle";
  enum class Operation { Enable, Disable, Advertise, RestartAdvertising, Scan, Connect, Send, Disconnect };
  struct Request {
    Operation op;
    uint32_t revision=0;
    uint32_t scan=0;
    Profile profile;
    PeerAddress address;
    Message message;
    explicit Request(Operation op) : op(op) {}
  };
  static constexpr unsigned StackWords=2048, QueueDepth=8;
  TaskHandle_t worker=nullptr;
  QueueHandle_t requests=nullptr;
  BLEServer* server=nullptr;
  BLECharacteristic* characteristic=nullptr;
  BLEClient* client=nullptr;
  BLERemoteCharacteristic* remote=nullptr;
  P_FUN_LE_APP_CB nextGap=nullptr;
  Profile local;
  uint8_t partial[48]={}, received[WireSize]={};
  uint8_t expected=0, receivingSequence=0, sendingSequence=0;
  volatile bool ready=false, dropped=false, connected=false;
  volatile bool enabled=false;
  bool central=false;
  volatile uint32_t revision=0, activeScan=0;
  uint32_t nextScan=0, scanStarted=0;
  // The radio task and GAP callback publish results under a short RTOS critical
  // section. UI-facing connection targets survive leaving the results screen.
  uint32_t collecting=0;
  uint64_t scanSelf=0;
  ScanResult scanResult=ScanResult::Pending;
  DiscoveredPeers discovered;
  PeerAddress targets[8];
  unsigned targetCount=0;

  bool enqueue(Request& request) {
    request.revision=revision;
    return requests && xQueueSend(requests,&request,0)==pdPASS;
  }
  static void run(void* context) {
    Bluetooth& radio=*static_cast<Bluetooth*>(context);
    Request request(Operation::Disable);
    while(true) {
      if(xQueueReceive(radio.requests,&request,portMAX_DELAY)==pdPASS &&
         request.revision==radio.revision) radio.execute(request);
    }
  }
  void execute(const Request& r) {
    if(central && !client->isConnected()) {
      central=false; remote=nullptr; dropped=true;
    }
    switch(r.op) {
      case Operation::Enable:
        local=r.profile;
        if(!server) initialize();
        else if(connected || central) disconnectNow();
        if(enabled && r.revision==revision) startAdvertising();
        break;
      case Operation::Disable:
        if(server) { BLEDevice::stopAdvertising(); disconnectNow(); }
        break;
      case Operation::Advertise: local=r.profile; startAdvertising(); break;
      case Operation::RestartAdvertising: startAdvertising(); break;
      case Operation::Scan: runScan(r); break;
      case Operation::Connect:
        if(!connectNow(r.address,r.revision) && r.revision==revision) {
          failedStep=linkStep;
          linkStep=LinkStep::Failed; dropped=true;
        }
        break;
      case Operation::Send:
        if(linkStep==LinkStep::Failed) break;
        if(!sendNow(r.message) && r.revision==revision) {
          failedStep=linkStep;
          linkStep=LinkStep::Failed; dropped=true;
        }
        break;
      case Operation::Disconnect: disconnectNow(); break;
    }
    work="idle";
  }
  static T_APP_RESULT gap(uint8_t event,void* value) {
    Bluetooth& radio=*bluetoothInstance;
    if(event!=GAP_MSG_LE_SCAN_INFO)
      return radio.nextGap ? radio.nextGap(event,value) : APP_RESULT_SUCCESS;
    const T_LE_SCAN_INFO* report=static_cast<T_LE_CB_DATA*>(value)->p_le_scan_info;
    PeerAddress address;
    memcpy(address.bytes,report->bd_addr,sizeof(address.bytes)); address.type=report->remote_addr_type;
    taskENTER_CRITICAL();
    if(radio.collecting && radio.collecting==radio.activeScan)
      radio.discovered.report(radio.scanSelf,address,report->data,report->data_len);
    taskEXIT_CRITICAL();
    return APP_RESULT_SUCCESS;
  }
  void initialize() {
    bluetoothInstance=this;
    // rpcBLE copies GAP_DEVICE_NAME_LEN bytes from its by-value string.
    std::string name(local.name); name.resize(GAP_DEVICE_NAME_LEN,0);
    work="ble-init";
    BLEDevice::init(name);
    if(_ble_gap_callback!=gap) {
      nextGap=_ble_gap_callback;
      le_register_app_cb(gap);
    }
    work="create-server"; server=BLEDevice::createServer();
    if(!server) return;
    server->setCallbacks(this);
    work="create-service"; BLEService* service=server->createService(ServiceUuid);
    if(!service) return;
    work="create-characteristic"; characteristic=service->createCharacteristic(CharacteristicUuid,BLECharacteristic::PROPERTY_READ|BLECharacteristic::PROPERTY_WRITE|BLECharacteristic::PROPERTY_NOTIFY);
    if(!characteristic) return;
    BLE2902* descriptor=new BLE2902();
    if(!descriptor) return;
    characteristic->addDescriptor(descriptor); characteristic->setCallbacks(this);
    work="start-service"; service->start();
    work="create-client"; client=BLEDevice::createClient();
  }
  void startAdvertising() {
    if(!client || !enabled || connected || central) return;
    uint8_t data[24]={0xff,0xff,'G','P',2};
    for(unsigned i=0;i<8;++i) data[5+i]=local.id>>(8*i);
    data[13]=uint8_t(local.stage); data[14]=uint8_t(local.form); data[15]=local.color;
    memcpy(data+16,local.name,8);
    BLEAdvertisementData primary,response;
    primary.setFlags(0x06); primary.setManufacturerData(std::string(reinterpret_cast<char*>(data),sizeof(data)));
    response.setName(local.name);
    BLEAdvertising* ad=BLEDevice::getAdvertising();
    if(!ad) return;
    work="advertising-stop"; ad->stop();
    work="advertising-data"; ad->setAdvertisementData(primary); ad->setScanResponseData(response); ad->setScanResponse(true);
    work="advertising-start"; ad->start();
  }
  void runScan(const Request& r) {
    if(r.scan!=activeScan) return;
    bool success=false;
    if(client && enabled && !connected && !central) {
      work="scan-stop-advertising"; BLEDevice::stopAdvertising();
      taskENTER_CRITICAL();
      collecting=r.scan; scanSelf=r.profile.id; discovered.count=0;
      taskEXIT_CRITICAL();
      // rpcBLE's timed start waits indefinitely for a vendor completion event.
      // Drive ordinary GAP discovery with the local clock instead.
      uint8_t mode=GAP_SCAN_MODE_ACTIVE;
      work="scan-mode";
      T_GAP_CAUSE cause=le_scan_set_param(GAP_PARAM_SCAN_MODE,sizeof(mode),&mode);
      if(cause==GAP_CAUSE_SUCCESS) {
        uint32_t switching=millis();
        do {
          work="scan-start";
          cause=le_scan_start();
          if(cause!=GAP_CAUSE_INVALID_STATE && cause!=GAP_CAUSE_ALREADY_IN_REQ) break;
          vTaskDelay(pdMS_TO_TICKS(20));
        } while(r.scan==activeScan && !connected && !elapsed(millis(),switching,400));
      }
      if(cause==GAP_CAUSE_SUCCESS) {
        uint32_t started=millis();
        while(r.scan==activeScan && !connected && !elapsed(millis(),started,2000))
          vTaskDelay(pdMS_TO_TICKS(20));
        work="scan-stop"; cause=le_scan_stop();
        success=cause==GAP_CAUSE_SUCCESS;
      }
      gapCause=cause;
      taskENTER_CRITICAL();
      collecting=0;
      taskEXIT_CRITICAL();
      startAdvertising();
    }
    taskENTER_CRITICAL();
    if(r.scan==activeScan) scanResult=success ? ScanResult::Complete : ScanResult::Failed;
    taskEXIT_CRITICAL();
  }
  bool connectNow(PeerAddress address,uint32_t requestRevision) {
    linkStep=LinkStep::Connecting; failedStep=LinkStep::Idle;
    if(!enabled || !client || connected || central) return false;
    work="connect-stop-advertising"; BLEDevice::stopAdvertising();
    linkStep=LinkStep::Connecting;
    work="connect"; if(!client->connect(BLEAddress(address.bytes),T_GAP_REMOTE_ADDR_TYPE(address.type))) return false;
    if(requestRevision!=revision) return false;
    linkStep=LinkStep::Services;
    work="services"; BLERemoteService* service=client->getService(ServiceUuid);
    if(!service) { client->disconnect(); return false; }
    if(requestRevision!=revision) return false;
    linkStep=LinkStep::Characteristic;
    work="characteristic"; remote=service->getCharacteristic(CharacteristicUuid);
    if(!remote || !remote->canWrite() || !remote->canNotify()) { client->disconnect(); remote=nullptr; return false; }
    if(requestRevision!=revision) return false;
    linkStep=LinkStep::Subscribe;
    work="subscribe"; if(!remote->subscribe(notified) || requestRevision!=revision) return false;
    central=true; linkStep=LinkStep::Ready; return true;
  }
  bool sendNow(const Message& message) {
    if(!enabled || (!central && !connected)) return false;
    linkStep=LinkStep::Write;
    uint8_t payload[48]={}; encode(message,payload);
    ++sendingSequence;
    for(unsigned i=0;i<3;++i) {
      uint8_t frame[20]={0xa7,sendingSequence,uint8_t(i),3}; memcpy(frame+4,payload+i*16,16);
      if(central && remote && client->isConnected()) {
        if(!remote->writeValueChecked(frame,sizeof(frame))) return false;
      }
      else if(connected) { characteristic->setValue(frame,sizeof(frame)); characteristic->notify(); }
      else return false;
      delay(25);
    }
    linkStep=LinkStep::Ready; return true;
  }
  void disconnectNow() {
    work="disconnect";
    if(client && client->isConnected()) client->disconnect();
    else if(server) {
      auto peers=server->getPeerDevices(false);
      for(const auto& entry:peers) le_disconnect(entry.first);
    }
    central=false; connected=false; remote=nullptr;
    linkStep=LinkStep::Idle;
    taskENTER_CRITICAL(); ready=false; expected=0; taskEXIT_CRITICAL();
  }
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
  const char* operation() const { return work; }
  unsigned failureStep() const { return unsigned(failedStep); }
  unsigned scanCause() const { return gapCause; }
  unsigned connectionId() const { return client ? client->getConnId() : 255; }
  unsigned clientId() const { return client ? client->getGattcIf() : 255; }
  bool isConnected() const { return connected; }
  const char* linkStatus() const {
    static const char* names[]={"idle","connecting","services","characteristic","subscribe","ready","write","failed"};
    return names[unsigned(linkStep)];
  }
  bool linked() const { return linkStep==LinkStep::Ready || linkStep==LinkStep::Write; }
  unsigned stackHeadroom() const {
    return worker ? uxTaskGetStackHighWaterMark(worker)*sizeof(StackType_t) : 0;
  }
  void onWrite(BLECharacteristic* c) override {
    std::string value=c->getValue(); fragment(reinterpret_cast<const uint8_t*>(value.data()),value.size());
  }
  void onConnect(BLEServer*) override { connected=true; }
  void onDisconnect(BLEServer* disconnectedServer) override {
    disconnectedServer->removePeerDevice(disconnectedServer->getconnId(),false);
    connected=false; dropped=true;
    Request request(Operation::RestartAdvertising);
    enqueue(request);
  }
  bool setEnabled(bool value,const Model& model) {
    if(value && !requests) {
      // This board's malloc-failure hook halts the game. Keep room for the
      // queue, task control block and rpcBLE's service/client semaphores.
      HeapStats_t heap;
      vPortGetHeapStats(&heap);
      const size_t workerBytes=StackWords*sizeof(StackType_t)+QueueDepth*sizeof(Request)+512;
      if(heap.xSizeOfLargestFreeBlockInBytes<workerBytes ||
         heap.xAvailableHeapSpaceInBytes<workerBytes+3072) return false;
      requests=xQueueCreate(QueueDepth,sizeof(Request));
      if(requests && xTaskCreate(run,"gopherBLE",StackWords,this,uxTaskPriorityGet(nullptr),&worker)!=pdPASS) {
        vQueueDelete(requests); requests=nullptr;
      }
    }
    cancelScan(); targetCount=0;
    enabled=value; ++revision;
    if(!requests) { enabled=false; return false; }
    xQueueReset(requests);
    Request request(value ? Operation::Enable : Operation::Disable);
    request.profile=Social::profile(model);
    if(!enqueue(request)) enabled=false;
    return enabled;
  }
  void advertise(const Model& model) {
    if(!enabled) return;
    Request r(Operation::Advertise); r.profile=Social::profile(model); enqueue(r);
  }
  bool beginScan(uint64_t self,uint32_t ms) {
    cancelScan(); targetCount=0;
    if(!enabled || !requests) return false;
    if(++nextScan==0) ++nextScan;
    taskENTER_CRITICAL();
    scanStarted=ms; scanResult=ScanResult::Pending; activeScan=nextScan;
    taskEXIT_CRITICAL();
    Request r(Operation::Scan); r.scan=nextScan; r.profile.id=self;
    if(enqueue(r)) return true;
    cancelScan(); return false;
  }
  ScanResult pollScan(Profile* peers,uint8_t& count,uint32_t ms) {
    taskENTER_CRITICAL();
    ScanResult result=scanResult;
    if(!activeScan || (result==ScanResult::Pending && elapsed(ms,scanStarted,5000))) result=ScanResult::Failed;
    if(result!=ScanResult::Pending) {
      activeScan=0;
      count=targetCount=result==ScanResult::Complete ? discovered.count : 0;
      for(unsigned i=0;i<count;++i) { peers[i]=discovered.profiles[i]; targets[i]=discovered.addresses[i]; }
    }
    taskEXIT_CRITICAL();
    return result;
  }
  void cancelScan() { activeScan=0; }
  bool connect(unsigned index) {
    if(!enabled || index>=targetCount) return false;
    Request r(Operation::Connect); r.address=targets[index]; return enqueue(r);
  }
  bool send(const Message& message) {
    if(!enabled) return false;
    Request r(Operation::Send); r.message=message; return enqueue(r);
  }
  bool receive(Message& message) {
    if(!ready) return false;
    uint8_t bytes[WireSize];
    taskENTER_CRITICAL(); memcpy(bytes,received,WireSize); ready=false; taskEXIT_CRITICAL();
    return decode(bytes,sizeof(bytes),message);
  }
  bool lost() {
    taskENTER_CRITICAL();
    bool value=dropped;
    dropped=false;
    taskEXIT_CRITICAL();
    return value;
  }
  void disconnect() {
    ++revision; cancelScan();
    if(requests) xQueueReset(requests);
    Request r(Operation::Disconnect); enqueue(r);
  }
};
}
