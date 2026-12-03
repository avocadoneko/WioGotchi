"""Run the pinned SDK's connection and subscription code with timed BLE events."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SDK = ROOT / ".arduino/libraries/Seeed_Arduino_rpcBLE-1.0.0/src"


def function(file, signature):
    source = (SDK / file).read_text()
    start = source.rindex(signature)
    end = source.index("{", start) + 1
    depth = 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


fixture = r"""
#include <cassert>
#include <cstdint>
#include <map>
#include <string>
using T_GAP_REMOTE_ADDR_TYPE=uint8_t;
using T_GAP_CAUSE=int;
constexpr int GAP_CAUSE_SUCCESS=0, BLE_LE_MAX_LINKS=1, GAP_CONN_PARAM_1M=0;
constexpr int GAP_LOCAL_ADDR_LE_PUBLIC=0, GATT_WRITE_TYPE_REQ=1;
uint32_t tick=0;
uint32_t millis() { return tick; }
void delay(unsigned ms) { tick+=ms; }
struct Semaphore {
    bool available=true;
    unsigned takeCalls=0, waitCalls=0;
    bool take(unsigned timeout,std::string) { assert(timeout==0); ++takeCalls; bool had=available; available=false; return had; }
    bool timedWait(std::string,unsigned ms) { assert(ms==3000); ++waitCalls; return available; }
    unsigned value() const { return 0; }
    void give() { available=true; }
};
struct BLEAddress {
    uint8_t bytes[6]={};
    uint8_t (*getNative())[6] { return &bytes; }
};
constexpr int GAP_CONN_STATE_CONNECTED=2;
struct T_GAP_CONN_INFO { int conn_state; };
bool le_get_conn_info(uint8_t,T_GAP_CONN_INFO* p) { p->conn_state=tick>=60 ? 2 : 1; return true; }
struct T_GAP_LE_CONN_REQ_PARAM {
    unsigned scan_interval,scan_window,conn_interval_min,conn_interval_max,supv_tout,ce_len_min,ce_len_max;
};
struct BLERemoteService;
struct BLEClient {
    uint8_t m_gattc_if=0xff,m_conn_id=0xff;
    bool m_haveServices=false,m_isConnected=false;
    BLEAddress m_peerAddress;
    unsigned m_appId=0;
    Semaphore m_semaphoreSearchCmplEvt;
    std::map<std::string,BLERemoteService*> m_servicesMap;
    bool connect(BLEAddress,T_GAP_REMOTE_ADDR_TYPE);
    void disconnect();
    std::map<std::string,BLERemoteService*>* getServices();
    void clearServices() { m_haveServices=false; m_servicesMap.clear(); }
    uint8_t getConnId() const { return m_conn_id; }
    uint8_t getGattcIf() const { return m_gattc_if; }
    bool isConnected() const { return m_isConnected; }
};
struct BLEDevice {
    static BLEClient* getClient() { return nullptr; }
    static unsigned m_appId;
    static void addPeerDevice(void*,bool,unsigned) {}
    static void removePeerDevice(unsigned,bool) {}
};
unsigned BLEDevice::m_appId=0;
unsigned registrations=0;
uint8_t ble_add_client(int,int) { ++registrations; return 3; }
void le_set_conn_param(int,T_GAP_LE_CONN_REQ_PARAM*) {}
unsigned disconnectedId=255;
void le_disconnect(unsigned id) { disconnectedId=id; }
uint8_t addressType=0;
bool connectionCompletes=true,discoveryCompletes=true;
int le_connect(int,uint8_t*,uint8_t type,int,int) { addressType=type; return 0; }
bool le_get_conn_id(uint8_t*,uint8_t type,uint8_t* id) {
    assert(type==addressType);
    if (!connectionCompletes) return false;
    *id=2; return true;
}
BLEClient* activeClient=nullptr;
int client_all_primary_srv_discovery(uint8_t,uint8_t id) {
    assert(id==3);
    if (discoveryCompletes) activeClient->m_semaphoreSearchCmplEvt.give();
    return 0;
}
struct BLEUUID { explicit BLEUUID(uint16_t) {} };
struct BLERemoteDescriptor { uint16_t getHandle() const { return 7; } };
struct BLERemoteService { BLEClient* client; BLEClient* getClient() { return client; } };
using notify_callback=void(*)();
struct BLERemoteCharacteristic {
    notify_callback m_notifyCallback=nullptr;
    BLERemoteService* m_pRemoteService;
    bool hasDescriptor=true;
    uint16_t m_writeHandle=0,m_writeCause=0xffff;
    Semaphore m_semaphoreWriteCharEvt;
    BLERemoteDescriptor* getDescriptor(BLEUUID) {
        static BLERemoteDescriptor descriptor;
        return hasDescriptor ? &descriptor : nullptr;
    }
    uint16_t getHandle() const { return 6; }
    bool subscribe(notify_callback,bool);
    bool writeChecked(uint16_t,uint8_t*,size_t);
    bool writeValueChecked(uint8_t*,size_t);
};
BLERemoteCharacteristic* activeCharacteristic=nullptr;
bool writeAccepted=true,writeCompletes=true;
unsigned writes=0;
uint16_t lastHandle=0;
int client_attr_write(uint8_t,uint8_t id,int,uint16_t handle,size_t,uint8_t*) {
    assert(id==3);
    ++writes; lastHandle=handle;
    if (!writeAccepted) return 1;
    if (writeCompletes) {
        activeCharacteristic->m_writeCause=0;
        activeCharacteristic->m_semaphoreWriteCharEvt.give();
    }
    return 0;
}
void notification() {}
struct T_GAP_DEV_STATE {
    unsigned gap_init_state=0,gap_scan_state=0,gap_adv_state=0,gap_adv_sub_state=0;
};
T_GAP_DEV_STATE ble_gap_dev_state;
constexpr int GAP_INIT_STATE_STACK_READY=1,GAP_SCAN_STATE_IDLE=0,GAP_SCAN_STATE_SCANNING=1;
constexpr int GAP_ADV_STATE_IDLE=0,GAP_ADV_STATE_ADVERTISING=1,GAP_ADV_TO_IDLE_CAUSE_CONN=1;
enum { GAP_PARAM_BD_ADDR=0 };
unsigned callbackQueries=0;
void gap_get_param(int,uint8_t*) { ++callbackQueries; }
template<class... Args> void ignoredLog(Args...) {}
#define RPC_DEBUG(...) ignoredLog(__VA_ARGS__)

"""
functions = [
    ("BLEDevice.cpp", "void ble_dev_state_evt_handler(T_GAP_DEV_STATE new_state, uint16_t cause)"),
    ("BLEClient.cpp", "bool BLEClient::connect(BLEAddress address, T_GAP_REMOTE_ADDR_TYPE type)"),
    ("BLEClient.cpp", "void BLEClient::disconnect()"),
    ("BLEClient.cpp", "std::map<std::string, BLERemoteService*>* BLEClient::getServices()"),
    ("BLERemoteCharacteristic.cpp", "bool BLERemoteCharacteristic::subscribe("),
    ("BLERemoteCharacteristic.cpp", "bool BLERemoteCharacteristic::writeChecked("),
    ("BLERemoteCharacteristic.cpp", "bool BLERemoteCharacteristic::writeValueChecked("),
]
fixture += "\n".join(function(file, signature) for file, signature in functions)
fixture += r"""
int main() {
    T_GAP_DEV_STATE readyState;
    readyState.gap_init_state=GAP_INIT_STATE_STACK_READY;
    ble_dev_state_evt_handler(readyState,0);
    assert(callbackQueries==0); // The firmware can still be awaiting the callback return.
    assert(ble_gap_dev_state.gap_init_state==GAP_INIT_STATE_STACK_READY);
    BLEClient client; activeClient=&client;
    assert(client.connect(BLEAddress(),1));
    assert(registrations==1 && client.getGattcIf()==3 && addressType==1);
    assert(client.connect(BLEAddress(),1) && registrations==1);
    client.getServices();
    assert(client.m_haveServices); // A completion delivered inside the RPC is preserved.
    discoveryCompletes=false;
    client.getServices();
    assert(!client.m_haveServices && client.m_semaphoreSearchCmplEvt.waitCalls==2);
    BLERemoteService service{&client};
    BLERemoteCharacteristic characteristic;
    characteristic.m_pRemoteService=&service; activeCharacteristic=&characteristic;
    // No notification is ever delivered. The CCCD write acknowledgement is sufficient.
    assert(characteristic.subscribe(notification,true));
    assert(lastHandle==7 && characteristic.m_notifyCallback==notification);
    uint8_t frame[20]={};
    assert(characteristic.writeValueChecked(frame,sizeof(frame)) && lastHandle==6);
    writeCompletes=false;
    assert(!characteristic.subscribe(notification,true));
    writeAccepted=false;
    assert(!characteristic.writeValueChecked(frame,sizeof(frame)));
    unsigned attempts=writes;
    characteristic.hasDescriptor=false;
    assert(!characteristic.subscribe(notification,true) && writes==attempts);
    client.disconnect();
    assert(!client.isConnected() && client.getConnId()==0xff && disconnectedId==2);
    assert(!client.m_haveServices);
    assert(client.connect(BLEAddress(),1) && registrations==1);
    connectionCompletes=false;
    unsigned started=tick;
    assert(!client.connect(BLEAddress(),1));
    assert(tick-started==2000 && !client.isConnected());
}
"""
with tempfile.TemporaryDirectory(prefix="wiogotchi-rpcble-test-") as folder:
    source = Path(folder) / "test.cpp"
    binary = Path(folder) / "test"
    source.write_text(fixture)
    subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++11", "-Wall", "-Wextra",
                    "-Werror", "-fsanitize=address,undefined", str(source), "-o", str(binary)],
                   check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: callback avoids nested RPC, registration, private address, early completion, CCCD acknowledgement and timeouts")

with tempfile.TemporaryDirectory(prefix="wiogotchi-rpcble-uuid-") as folder:
    temporary = Path(folder)
    (temporary / "Arduino.h").write_text("#include <cstdint>\n#include <cstring>\n")
    source = temporary / "uuid_test.cpp"
    source.write_text(r"""
#include <cassert>
#include "BLEUUID.h"
int main() {
    uint8_t bytes[]={0x10,0x69,0x42,0x5b,0xc4,0x66,0x21,0x8a,0x13,0x47,0x52,0x0c,0x04,0x37,0x17,0x3c};
    BLEUUID service(bytes,16);
    assert(service.getNative() && service.getNative()->len==16);
    assert(service.equals(BLEUUID("3c173704-0c52-4713-8a21-66c45b426910")));
    bytes[0]=0x11;
    BLEUUID characteristic(bytes,16);
    assert(characteristic.equals(BLEUUID("3c173704-0c52-4713-8a21-66c45b426911")));
    uint8_t descriptorBytes[]={0x02,0x29};
    BLEUUID descriptor(descriptorBytes,2);
    assert(descriptor.equals(BLEUUID(uint16_t(0x2902))));
    uint8_t wideBytes[]={0x78,0x56,0x34,0x12};
    BLEUUID wide(wideBytes,4);
    assert(wide.toString()=="12345678-0000-1000-8000-00805f9b34fb");
    assert(!BLEUUID(bytes,3).getNative());
    assert(!BLEUUID(nullptr,16).getNative());
}
""")
    binary = temporary / "uuid_test"
    subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++11",
                    "-fsanitize=address,undefined", "-Wno-deprecated-declarations", "-I", str(temporary), "-I", str(SDK),
                    str(source), str(SDK / "BLEUUID.cpp"), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: discovered 16/32/128-bit UUIDs match the server and characteristic identifiers")
