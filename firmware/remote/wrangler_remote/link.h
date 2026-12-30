// Bluetooth LE central: finds the main unit, bonds with it once (BIND REMOTE window on the main unit, rconfig.h
// REMOTE_BIND_KEY), then reconnects to that one address by itself every time it is switched on.
// NimBLE callbacks run in the BLE host task: they only copy bytes under a mutex and set flags. Everything else
// (connect, subscribe, writes, drawing) happens in loop().
#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "rconfig.h"
#include "proto.h"

namespace rlink {
enum class St : uint8_t { SCAN, CONNECTING, LINKED };
enum class Why : uint8_t { NONE, NOT_FOUND, REFUSED, LOST };   // why the last try ended, for the waiting screen

inline St st = St::SCAN; inline Why why = Why::NONE;
inline NimBLEClient* client = nullptr;
inline NimBLERemoteCharacteristic* inCh = nullptr;
inline bool bound = false; inline NimBLEAddress boundAddr;     // the main unit this remote belongs to
inline uint32_t linkedAt = 0, lostAt = 0, scanFrom = 0, retryAt = 0;
inline uint32_t sent = 0, sendFails = 0;

// host task -> loop
inline SemaphoreHandle_t mux = nullptr;
inline proto::Joiner joiner;
inline uint8_t frameBuf[1400]; inline size_t frameN = 0; inline bool frameNew = false;
inline uint8_t iconBuf[proto::BLOB_MAX]; inline size_t iconN = 0; inline bool iconNew = false;
inline uint8_t stateBuf[64]; inline size_t stateN = 0; inline bool stateNew = false;
inline volatile bool evDisc = false, evFound = false, evAuthOk = false, evAuthBad = false;
inline volatile int discReason = 0;
inline NimBLEAddress foundAddr; inline volatile int foundRssi = 0;

inline void onScreen(NimBLERemoteCharacteristic*, uint8_t* d, size_t len, bool) {
  xSemaphoreTake(mux, portMAX_DELAY);
  if (joiner.feed(d, len)) {
    if (joiner.buf[0] == 'D' && joiner.n <= sizeof frameBuf) { memcpy(frameBuf, joiner.buf, joiner.n); frameN = joiner.n; frameNew = true; }
    else if (joiner.buf[0] == 'I') { memcpy(iconBuf, joiner.buf, joiner.n); iconN = joiner.n; iconNew = true; }
  }
  xSemaphoreGive(mux);
}
inline void onState(NimBLERemoteCharacteristic*, uint8_t* d, size_t len, bool) {
  xSemaphoreTake(mux, portMAX_DELAY);
  stateN = min(len, sizeof stateBuf); memcpy(stateBuf, d, stateN); stateNew = true;
  xSemaphoreGive(mux);
}
// loop(): the newest frame / icon / state, if one came since the last call
inline bool takeFrame(proto::Frame& f) {
  bool ok = false;
  xSemaphoreTake(mux, portMAX_DELAY);
  if (frameNew) { frameNew = false; ok = proto::parseFrame(frameBuf, frameN, f); }
  xSemaphoreGive(mux);
  return ok;
}
inline bool takeIcon(proto::Icon& ic) {
  bool ok = false;
  xSemaphoreTake(mux, portMAX_DELAY);
  if (iconNew) { iconNew = false; ok = proto::parseIcon(iconBuf, iconN, ic); }
  xSemaphoreGive(mux);
  return ok;
}
inline bool takeState(proto::State& s) {
  bool ok = false;
  xSemaphoreTake(mux, portMAX_DELAY);
  if (stateNew) { stateNew = false; ok = proto::parseState(stateBuf, stateN, s); }
  xSemaphoreGive(mux);
  return ok;
}

class ClientCb : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient*, int reason) override { discReason = reason; evDisc = true; }
  void onPassKeyEntry(NimBLEConnInfo& ci) override { NimBLEDevice::injectPassKey(ci, REMOTE_BIND_KEY); }
  void onConfirmPasskey(NimBLEConnInfo& ci, uint32_t) override { NimBLEDevice::injectConfirmPasskey(ci, false); }   // never numeric comparison
  void onAuthenticationComplete(NimBLEConnInfo& ci) override {
    if (ci.isEncrypted() && ci.isAuthenticated()) evAuthOk = true; else evAuthBad = true;
  }
};
class ScanCb : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* d) override {
    if (evFound || !d->isAdvertisingService(NimBLEUUID(SVC_UUID))) return;
    if (bound && !(d->getAddress() == boundAddr)) return;          // another Wrangler Air nearby is not ours
    foundAddr = d->getAddress(); foundRssi = d->getRSSI(); evFound = true;
    NimBLEDevice::getScan()->stop();
  }
};
inline ClientCb clientCb; inline ScanCb scanCb;

inline void loadBound() {
  Preferences p; p.begin("remote", true);
  const String a = p.getString("main", ""); const uint8_t t = p.getUChar("mainT", 0);
  p.end();
  bound = a.length() == 17;
  if (bound) boundAddr = NimBLEAddress(std::string(a.c_str()), t);
}
inline void saveBound(const NimBLEAddress& a) {
  Preferences p; p.begin("remote", false);
  p.putString("main", a.toString().c_str()); p.putUChar("mainT", a.getType());
  p.end();
  bound = true; boundAddr = a;
}
// local menu FORGET: the next switch-on looks for any main unit with its BIND REMOTE window open
inline void forget() {
  if (client && client->isConnected()) client->disconnect();
  NimBLEDevice::deleteAllBonds();
  Preferences p; p.begin("remote", false); p.remove("main"); p.remove("mainT"); p.end();
  bound = false; why = Why::NONE;
}

inline void startScan() {
  evFound = false; st = St::SCAN; scanFrom = millis();
  NimBLEScan* s = NimBLEDevice::getScan();
  s->setScanCallbacks(&scanCb, false);
  s->setActiveScan(true); s->setInterval(60); s->setWindow(45);
  s->start(0, false, true);                                        // until found
}
inline void begin() {
  if (!mux) mux = xSemaphoreCreateMutex();   // begin again after end() (an update): the same mutex
  NimBLEDevice::init("WranglerAirRemote");
  NimBLEDevice::setMTU(517);
  NimBLEDevice::setSecurityAuth(true, true, true);                 // bond, MITM (passkey), secure connections: as the main unit asks
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_ONLY);         // the main unit "shows" the key, the remote "types" it
  loadBound();
  if (bound && !NimBLEDevice::isBonded(boundAddr)) { /* keys lost (bonds wiped): the next connect binds again */ }
  startScan();
}
inline void end() {
  if (!mux) return;                                                 // never started (off before the link came up)
  if (client && client->isConnected()) client->disconnect();
  NimBLEDevice::deinit(true);
  client = nullptr; inCh = nullptr;
}

// found in the scan: connect, encrypt, subscribe. Blocking for a second or two; false = back to the scan
inline bool connectNow() {
  st = St::CONNECTING;
  if (!client) {
    client = NimBLEDevice::createClient();
    client->setClientCallbacks(&clientCb, false);
    client->setConnectionParams(12, 24, 0, 400);                   // 15-30 ms interval, 4 s supervision
    client->setConnectTimeout(6000);
  }
  evAuthOk = false; evAuthBad = false; evDisc = false; inCh = nullptr;
  if (!client->connect(foundAddr)) { why = Why::NOT_FOUND; return false; }
  // INPUT needs an authenticated encrypted link. Bonded: this only starts the encryption. Not bonded: passkey pairing,
  // which the main unit accepts only while its BIND REMOTE window is open (else its passkey is random).
  if (!client->secureConnection()) {
    why = Why::REFUSED; client->disconnect();
    if (NimBLEDevice::isBonded(foundAddr)) NimBLEDevice::deleteBond(foundAddr);   // the main unit forgot us (FORGET ALL): bind afresh next time
    return false;
  }
  NimBLERemoteService* svc = client->getService(SVC_UUID);
  NimBLERemoteCharacteristic* sc = svc ? svc->getCharacteristic(SCREEN_UUID) : nullptr;
  NimBLERemoteCharacteristic* stc = svc ? svc->getCharacteristic(STATE_UUID) : nullptr;
  inCh = svc ? svc->getCharacteristic(INPUT_UUID) : nullptr;
  if (!sc || !stc || !inCh) { why = Why::NOT_FOUND; client->disconnect(); return false; }
  xSemaphoreTake(mux, portMAX_DELAY); joiner.open = false; frameNew = iconNew = stateNew = false; xSemaphoreGive(mux);
  if (!sc->subscribe(true, onScreen) || !stc->subscribe(true, onState)) { why = Why::LOST; client->disconnect(); return false; }
  if (!bound || !(boundAddr == foundAddr)) saveBound(foundAddr);
  st = St::LINKED; why = Why::NONE; linkedAt = millis();
  return true;
}

// 1.1.0: the main unit's OTAKEY ("WA1\n<ssid>\n<password>\n<version>"), readable on our encrypted link only
inline bool readKey(String& ssid, String& pass, String& ver) {
  if (st != St::LINKED || !client) return false;
  NimBLERemoteService* svc = client->getService(SVC_UUID);
  NimBLERemoteCharacteristic* k = svc ? svc->getCharacteristic(OTAKEY_UUID) : nullptr;
  if (!k) return false;                                             // a main unit before 1.1.0
  const std::string v = k->readValue();
  String s(v.c_str()), part[4]; int n = 0, i = 0;
  while (n < 4) { const int e = s.indexOf('\n', i); part[n++] = e < 0 ? s.substring(i) : s.substring(i, e); if (e < 0) break; i = e + 1; }
  if (part[0] != "WA1") return false;
  ssid = part[1]; pass = part[2]; ver = part[3];
  return true;
}

// one INPUT byte (main ble.h: 1 left, 2 right, 3 press, 4 medium, 5 hold, 6 back, 7 PURGE held, 8 released, 9 icons again,
// 10 / 11 this remote's sound off / on, 0.9.1; it also tells the main unit a remote is on the link, CONNECT > REMOTE OFF)
inline bool send(uint8_t code, bool response) {
  if (st != St::LINKED || !inCh) return false;
  const bool ok = inCh->writeValue(&code, 1, response);
  if (ok) sent++; else sendFails++;
  return ok;
}

// every loop pass; true = the state changed (redraw the waiting screen)
inline bool update() {
  bool ch = false;
  if (evDisc) {
    evDisc = false;
    if (st == St::LINKED) { why = Why::LOST; lostAt = millis(); }
    inCh = nullptr; startScan(); ch = true;
  }
  if (st == St::SCAN && evFound) {
    evFound = false; ch = true;
    if (!connectNow()) { st = St::SCAN; retryAt = millis() + 3000; if (!retryAt) retryAt = 1; }   // not at once: a refused try every 3 s at most
  }
  if (st == St::SCAN && retryAt && (int32_t)(millis() - retryAt) >= 0) { retryAt = 0; startScan(); }
  return ch;
}
inline bool linked() { return st == St::LINKED; }
}  // namespace rlink
