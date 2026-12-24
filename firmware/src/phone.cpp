#include "phone.h"
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <BLEServer.h>
#include <deque>
#include <mutex>
#include "host/ble_store.h"

#define NUS "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_WRITE "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_NOTIFY "6e400003-b5a3-f393-e0a9-e50e24dcca9e"

static std::mutex lock;                     // le Bluetooth tourne dans sa propre tâche
static std::deque<std::string> lines;
static std::string partial;
static BLECharacteristic *tx = nullptr;
static volatile bool on = false, connected = false, secured = false;

struct LinkEvents : BLEServerCallbacks {
  void onConnect(BLEServer *, ble_gap_conn_desc *desc) override { connected = true; secured = false; BLESecurity::startSecurity(desc->conn_handle); }
  void onDisconnect(BLEServer *) override { connected = false; secured = false; { std::lock_guard<std::mutex> g(lock); partial.clear(); } if (on) BLEDevice::startAdvertising(); }
};
struct PairEvents : BLESecurityCallbacks {
  void onAuthenticationComplete(ble_gap_conn_desc *desc) override { secured = desc->sec_state.encrypted; }
};
struct Input : BLECharacteristicCallbacks {  // les messages arrivent par petits morceaux
  void onWrite(BLECharacteristic *c) override {
    String v = c->getValue();
    std::lock_guard<std::mutex> g(lock);
    for (size_t i = 0; i < v.length(); i++) {
      char ch = v[i];
      if (ch == '\n') { if (lines.size() < 20) lines.push_back(partial); partial.clear(); }
      else if (partial.size() < 4096) partial += ch;
    }
  }
};

void phoneStart(uint32_t pin) {
  BLESecurity::setPassKey(true, pin);
  if (!tx) {
    BLEDevice::init("Espruino Compagnon");  // nom reconnu par Gadgetbridge
    BLEDevice::setMTU(256);
    static PairEvents security;
    BLEDevice::setSecurityCallbacks(&security);
    BLESecurity::setCapability(ESP_IO_CAP_OUT);                     // on affiche le code, le téléphone le saisit
    BLESecurity::setAuthenticationMode(true, true, true);
    BLEServer *server = BLEDevice::createServer();
    static LinkEvents events;
    server->setCallbacks(&events);
    BLEService *service = server->createService(NUS);
    tx = service->createCharacteristic(NUS_NOTIFY, BLECharacteristic::PROPERTY_NOTIFY);
    BLECharacteristic *rx = service->createCharacteristic(NUS_WRITE,   // rien n'entre sans appairage par code
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_ENC | BLECharacteristic::PROPERTY_WRITE_AUTHEN);
    static Input input;
    rx->setCallbacks(&input);
    service->start();
    BLEDevice::getAdvertising()->addServiceUUID(NUS);
    BLEDevice::getAdvertising()->setScanResponse(true);
  }
  on = true;
  BLEDevice::startAdvertising();
}

void phoneStop() {
  if (!tx) return;
  on = false;
  BLEDevice::getAdvertising()->stop();
  if (connected) BLEDevice::getServer()->disconnect(BLEDevice::getServer()->getConnId());
}

bool phoneLinked() { return on && connected && secured; }

bool phonePoll(std::string &line) {
  std::lock_guard<std::mutex> g(lock);
  if (lines.empty()) return false;
  line = lines.front(); lines.pop_front();
  return true;
}

void phoneSend(const std::string &json) {
  if (!phoneLinked()) return;
  std::string s = json + "\n";
  for (size_t i = 0; i < s.size(); i += 20) {           // 20 octets passent toujours
    tx->setValue((uint8_t *)s.data() + i, min((size_t)20, s.size() - i));
    tx->notify();
    delay(8);
  }
}

void phoneForget() { ble_store_clear(); if (connected) BLEDevice::getServer()->disconnect(BLEDevice::getServer()->getConnId()); }
