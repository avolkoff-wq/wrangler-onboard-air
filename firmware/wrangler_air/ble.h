// Bluetooth LE link for the phone app (decisions.md 2026-11-24, variant B): the DinMeter sends the screen as data
// (UiSnapshot, ui_state.h) and takes the same inputs as the knob through input::send(). All UI state, menus and
// protections stay in the firmware; a lost link changes nothing in a run.
//   service 7a1f0001-5c0e-4b6a-9d2f-57a1e5a1c0de
//   STATE   7a1f0002-...  read + notify, open: any phone may watch. 36 bytes, little endian (pack() below); bytes 34-35 p0 (0.7.2)
//   INPUT   7a1f0003-...  write, needs an authenticated encrypted link (a bonded phone): 1 byte,
//                         1 = left, 2 = right, 3 = press, 4 = medium press, 5 = hold, 6 = back (one level up),
//                         7 = PURGE held (repeated every 200 ms, input.h phoneHold), 8 = PURGE released (0.8.5; without a response since 0.8.7),
//                         9 = send the preset icon again
//                         10 / 11 = the remote reports its own sound OFF / ON (0.9.1: on link, every 5 s, after a change)
//                         13 / 14 = the answer to UPDATE FROM REMOTE: nothing newer / go (1.1.0)
//                         15 = the phone asks for the same offer itself (app: Versions > update the main unit, 1.1.0)
//   OTAKEY  7a1f0005-...  read, encrypted + authenticated only (a bonded remote or phone), 1.1.0: while the offer of
//                         UPDATE FROM REMOTE is open (STATE 58 bit 64) "WA1\n<ssid>\n<one-time password>\n<version>",
//                         else the same with the two middle lines empty
//                         SCREEN also carries 'M' blobs: the current menu level as a list (0.7.3)
//   SCREEN  7a1f0004-...  notify, open: the display list of the current screen (dlist.h), sent in chunks
//                         [frame id, chunk index, chunk count] + up to MTU - 6 bytes; the phone joins them by frame id
// Pairing: passkey entry, the DinMeter is display-only. Menu BLUETOOTH > PAIR shows a random 6-digit PIN for 60 s.
// Outside that window the passkey is random and never shown, so no new phone can bond. Up to 3 bonds (NimBLE default).
// 0.8.8: BLUETOOTH > BIND REMOTE opens the same 60 s window with the fixed REMOTE_BIND_KEY (config.h), which the hand
// remote (firmware/remote, a second DinMeter) types by itself: nothing to read or enter. The remote is a client like the
// phone, same STATE / INPUT / SCREEN. Advertising goes on after a connect, so a phone and the remote can be on together.
// NimBLE callbacks run in the BLE host task: they only set flags, read the snapshot under its mutex and write the input
// queue. Logging and NimBLE calls from the menu happen in loop() (update()).
#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "ui_state.h"
#include "input.h"
#include "log.h"
#include "dlist.h"

namespace ble {
constexpr char SVC_UUID[]   = "7a1f0001-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char STATE_UUID[] = "7a1f0002-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char INPUT_UUID[] = "7a1f0003-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char SCREEN_UUID[] = "7a1f0004-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char OTAKEY_UUID[] = "7a1f0005-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr uint32_t SCREEN_MS = 150, SCREEN_IDLE_MS = 2000;   // a changed screen at most every 150 ms, an unchanged one every 2 s
constexpr uint32_t PAIR_MS = 60000, NOTIFY_MS = 200, NOTIFY_IDLE_MS = 1000;
constexpr uint8_t PROTO = 1;

inline bool on = false;
inline NimBLEServer* server = nullptr;
inline NimBLECharacteristic* stateCh = nullptr;
inline NimBLECharacteristic* screenCh = nullptr;
inline volatile bool screenNow = false;   // a phone connected: send the screen at once
inline size_t (*menuSource)(uint8_t*, size_t) = nullptr;   // the menu as a list for the phone (ui_screens.h menuBlob)
inline volatile bool iconReset = false;   // the phone asked for the icons again (INPUT 9), or a new phone
inline uint32_t pin = 0, pairUntil = 0;
inline bool pairRemote = false;           // the open window is BIND REMOTE (fixed key), not PAIR A PHONE (random PIN on the screen)
// set in the host task, logged in loop()
inline volatile bool evConn = false, evDisc = false, evPaired = false, evDenied = false;
// 0.9.1, owner: the remote's sound switched from this menu (SETUP > REMOTE SOUND). The remote reports its value (INPUT
// 10 / 11) every 5 s; older than RSND_FRESH_MS = no remote on the link. A press bumps rsndSeq and STATE byte 62 carries
// seq << 1 | wanted value; the remote applies it on a change of seq (not on the first STATE after its connect).
inline volatile int8_t remoteSnd = -1; inline volatile uint32_t remoteSndAt = 0;
inline uint8_t rsndSeq = 0; inline bool rsndWant = true;
// CONNECT > REMOTE OFF: STATE byte 63 counts the presses; the remote switches off on a change (not on its first STATE)
inline uint8_t roffSeq = 0;
// 1.1.0, owner: the remote brings the main firmware (from GitHub) and pushes it. CONNECT > UPDATE FROM REMOTE opens the
// offer: a one-time Wi-Fi password in OTAKEY (bonded, encrypted links only), STATE 58 bit 64. The remote compares the
// version and answers INPUT 13 (nothing newer) or 14 (go); on 14 the main unit drops Bluetooth and opens its access point
// with that password for one upload (ota.h). Wi-Fi and Bluetooth are never on together here.
// 1.2.0, owner: several controllers at once (phones, the remote, remote 2): this unit stays the only state, every one
// mirrors its screen. The knob belongs to the controller that turned / pressed last: another one's inputs within OWN_MS
// are dropped (two people must not fight over one menu). Always let through: a press during a run (any controller stops
// a run) and a PURGE release. The update offer and its one-time key go to the controller that asked for it.
constexpr uint32_t OWN_MS = 1500;
inline volatile uint16_t ownerConn = 0xFFFF; inline volatile uint32_t ownerAt = 0;
inline volatile bool runOn = false;            // loop(): a run, a calibration or an output pulse is on
inline bool mayInput(uint16_t h, uint8_t code) {
  const uint32_t now = millis();
  if (code == 8) return true;                                                     // PURGE released
  const bool take = ownerConn == 0xFFFF || ownerConn == h || now - ownerAt > OWN_MS || (runOn && code >= 3 && code <= 5);
  if (take) { ownerConn = h; ownerAt = now; }
  return take;
}
inline volatile uint16_t offerConn = 0xFFFF;   // who gets the key: the controller that asked, else the first that reads
inline NimBLECharacteristic* otaKeyCh = nullptr;
inline bool offerOpen = false; inline volatile int8_t offerReply = -1;   // -1 none yet, 0 nothing newer, 1 go
inline volatile bool offerAsked = false;   // INPUT 15: the phone wants the offer (loop() opens it when idle)
inline char offerPass[13] = "";
inline void otaKeySet() {
  if (!otaKeyCh) return;
  const String v = String("WA1\n") + (offerOpen ? OTA_SSID : "") + "\n" + (offerOpen ? offerPass : "") + "\n" + FW_VERSION;
  otaKeyCh->setValue((const uint8_t*)v.c_str(), v.length());
}
inline void offerStart() {
  static const char A[] = "abcdefghijkmnpqrstuvwxyz23456789";
  for (int i = 0; i < 12; i++) offerPass[i] = A[esp_random() % (sizeof A - 1)];
  offerPass[12] = 0; offerOpen = true; offerReply = -1;
  offerConn = (ownerConn != 0xFFFF && millis() - ownerAt < 3000) ? ownerConn : 0xFFFF;   // opened from a remote / phone just now
  otaKeySet();
}
inline void offerStop() { offerOpen = false; offerConn = 0xFFFF; otaKeySet(); }
constexpr uint32_t RSND_FRESH_MS = 12000;
inline int remoteSound() { return remoteSnd >= 0 && millis() - remoteSndAt < RSND_FRESH_MS ? remoteSnd : -1; }   // -1 no remote
inline void remoteSoundSet(bool v) { rsndWant = v; rsndSeq = (rsndSeq + 1) & 0x7F; remoteSnd = v; remoteSndAt = millis(); }
inline volatile uint32_t inputs = 0;      // accepted phone inputs, for `status`
inline volatile int discReason = 0, authInfo = 0;   // for the log: NimBLE disconnect reason; enc | auth << 1 | bonded << 2 | key size << 4

inline bool pairing() { return pairUntil && (int32_t)(pairUntil - millis()) > 0; }
inline uint32_t pairLeftMs() { return pairing() ? pairUntil - millis() : 0; }
inline int connected() { return on && server ? server->getConnectedCount() : 0; }
inline int bonds() { return on ? NimBLEDevice::getNumBonds() : 0; }

// STATE packet, 58 bytes (36 until 0.7.3; 36-37 CUSTOM value mbar, 38 step, 39 wheels; 40 sound counter, 41 sound id;
// 0.8.0: 42-57 the eight preset pressures of the tyre size in use, mbar; flags bit 7 = PSI on the screen;
// 0.8.5, 62 bytes: 58 flags PURGE fitted 1, selected 2, valve open 4, release first 8, CLEAN FILTERS 16; 59 seconds left of
// the PURGE hold; 60 wheels of CUSTOM; 61 engine line while armed)
constexpr size_t STATE_N = 64;   // 0.9.1: byte 62 the remote sound command, 63 the remote off command
inline size_t pack(const UiSnapshot& u, uint8_t* b) {
  auto p16 = [&](int i, int32_t v) { v = constrain(v, -32768, 32767); b[i] = v & 0xFF; b[i + 1] = (v >> 8) & 0xFF; };
  auto p32 = [&](int i, uint32_t v) { for (int k = 0; k < 4; k++) b[i + k] = (v >> (8 * k)) & 0xFF; };
  b[0] = PROTO; b[1] = u.screen; b[2] = u.menuPos; b[3] = u.preset; b[4] = u.state; b[5] = u.err; b[6] = u.armStage;
  b[7] = (u.k1 ? 1 : 0) | (u.valve ? 2 : 0) | (u.noAir ? 4 : 0) | (u.inBand ? 8 : 0) | (u.offTarget ? 16 : 0) | (u.fake ? 32 : 0) | (u.demo ? 64 : 0) | (u.psi ? 128 : 0);
  p16(8, lroundf(u.bar * 1000)); p16(10, lroundf(u.est * 1000)); p16(12, lroundf(u.target * 1000));
  p16(14, lroundf(u.staticBar * 1000)); p16(16, lroundf(u.aux1 * 100));
  p32(18, u.runMs); p32(22, u.phaseMs); p32(26, u.seq); p32(30, u.adcFails);
  p16(34, lroundf(u.p0 * 1000));   // start pressure of the run, mbar (0.7.2)
  p16(36, lroundf(u.customEdit * 1000)); b[38] = u.customStep; b[39] = u.customWheels;   // CUSTOM editor (0.7.4)
  b[40] = g_sndSeq; b[41] = g_sndId;   // the last sound (sound.h mark), for the phone to play too (0.7.6)
  for (int i = 0; i < 8; i++) p16(42 + 2 * i, lroundf(u.presets[i] * 1000));   // the preset table (0.8.0)
  b[58] = (u.purgeAvail ? 1 : 0) | (u.purgeSel ? 2 : 0) | (u.purgeOpen ? 4 : 0) | (u.purgeSpent ? 8 : 0) | (u.filters ? 16 : 0) | (u.menuSel ? 32 : 0) | (offerOpen ? 64 : 0);
  b[59] = u.purgeLeft; b[60] = u.wheels; b[61] = u.engLine;
  b[62] = (uint8_t)(rsndSeq << 1 | (rsndWant ? 1 : 0)); b[63] = roffSeq;
  return STATE_N;
}

class ServerCb : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo&) override { evConn = true; screenNow = true; iconReset = true; }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo& ci, int reason) override {
    input::phoneHold(false); discReason = reason; evDisc = true;
    if (ci.getConnHandle() == ownerConn) ownerConn = 0xFFFF;   // the knob is free again
  }
  uint32_t onPassKeyDisplay() override { return pairing() ? pin : (esp_random() % 1000000); }   // no window: nobody knows it
  void onAuthenticationComplete(NimBLEConnInfo& ci) override {
    authInfo = (ci.isEncrypted() ? 1 : 0) | (ci.isAuthenticated() ? 2 : 0) | (ci.isBonded() ? 4 : 0) | (ci.getSecKeySize() << 4);
    if (ci.isEncrypted() && ci.isAuthenticated()) { if (pairing()) { evPaired = true; pairUntil = 0; } }
    else evDenied = true;
  }
};
class InputCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo& ci) override {
    if (!ci.isEncrypted() || !ci.isAuthenticated()) return;          // the stack already refuses, this is the belt
    const std::string v = c->getValue();
    if (v.size() != 1) return;
    const uint8_t code = (uint8_t)v[0]; const uint16_t h = ci.getConnHandle();
    if (((code >= 1 && code <= 8) || code == 15) && !mayInput(h, code)) return;   // another controller has the knob (1.2.0)
    if ((code == 13 || code == 14) && offerConn != 0xFFFF && h != offerConn) return;   // only the one that has the key answers
    bool ok = false;
    switch (code) {
      case 1: ok = input::send(-1, input::Btn::NONE, input::Src::PHONE); break;
      case 2: ok = input::send(1, input::Btn::NONE, input::Src::PHONE); break;
      case 3: ok = input::send(0, input::Btn::SHORT, input::Src::PHONE); break;
      case 4: ok = input::send(0, input::Btn::MID, input::Src::PHONE); break;
      case 5: ok = input::send(0, input::Btn::LONG, input::Src::PHONE); break;
      case 6: ok = input::send(0, input::Btn::BACK, input::Src::PHONE); break;   // the phone back key: one level up
      case 7: input::phoneHold(true);  ok = true; break;                           // PURGE: only acts on that position
      case 8: input::phoneHold(false); ok = true; break;
      case 9: iconReset = true; ok = true; break;                                  // the phone lost an icon: send again
      case 13: case 14: offerReply = (uint8_t)v[0] - 13; ok = true; break;          // 1.1.0: UPDATE FROM REMOTE answer
      case 15: offerAsked = true; offerConn = h; ok = true; break;                                // 1.1.0: the phone asks for the offer
      case 10: case 11: remoteSnd = (uint8_t)v[0] - 10; remoteSndAt = millis(); ok = true; break;   // the remote's sound
    }
    if (ok) inputs = inputs + 1;
  }
};
// OTAKEY: the full key only for the controller the offer belongs to (the first one that reads, when nobody asked)
class KeyCb : public NimBLECharacteristicCallbacks {
  void onRead(NimBLECharacteristic* c, NimBLEConnInfo& ci) override {
    const uint16_t h = ci.getConnHandle();
    if (offerOpen && offerConn == 0xFFFF) offerConn = h;
    const bool mine = offerOpen && h == offerConn;
    const String v = String("WA1\n") + (mine ? OTA_SSID : "") + "\n" + (mine ? offerPass : "") + "\n" + FW_VERSION;
    c->setValue((const uint8_t*)v.c_str(), v.length());
  }
};
inline ServerCb serverCb; inline InputCb inputCb; inline KeyCb keyCb;

inline void begin() {
  if (on) return;
  NimBLEDevice::init("WranglerAir");
  NimBLEDevice::setSecurityAuth(true, true, true);                    // bond, MITM (passkey), secure connections
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  server = NimBLEDevice::createServer();
  server->setCallbacks(&serverCb, false);
  server->advertiseOnDisconnect(true);
  NimBLEService* svc = server->createService(SVC_UUID);
  stateCh = svc->createCharacteristic(STATE_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  NimBLECharacteristic* in = svc->createCharacteristic(INPUT_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN);
  in->setCallbacks(&inputCb);
  screenCh = svc->createCharacteristic(SCREEN_UUID, NIMBLE_PROPERTY::NOTIFY);
  otaKeyCh = svc->createCharacteristic(OTAKEY_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::READ_AUTHEN);
  otaKeyCh->setCallbacks(&keyCb);
  otaKeySet();
  svc->start();
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(SVC_UUID); adv->setName("WranglerAir"); adv->enableScanResponse(true);
  adv->start();
  on = true;
  wlog::ev("BT", wlog::kv("on", String(1)) + wlog::kv("bonds", String(NimBLEDevice::getNumBonds())));
}
inline void end() {
  if (!on) return;
  pairUntil = 0; on = false; stateCh = nullptr; screenCh = nullptr; otaKeyCh = nullptr; server = nullptr; offerOpen = false;
  NimBLEDevice::deinit(true);
  wlog::ev("BT", wlog::kv("on", String(0)));
}
// menu PAIR / BIND REMOTE: false = three devices are bonded already (FORGET ALL first)
inline bool pairStart(bool remote = false) {
  if (!on || NimBLEDevice::getNumBonds() >= CONFIG_BT_NIMBLE_MAX_BONDS) return false;   // 1.2.0: 8 (platformio.ini)
  pairRemote = remote;
  pin = remote ? REMOTE_BIND_KEY : 100000 + esp_random() % 900000; pairUntil = millis() + PAIR_MS; if (!pairUntil) pairUntil = 1;
  wlog::ev("BT_PAIR", String("window=60;") + wlog::kv("remote", String(remote ? 1 : 0)));
  return true;
}
inline void pairStop() { pairUntil = 0; }
inline void forgetAll() {
  if (!on) return;
  NimBLEDevice::deleteAllBonds();
  for (auto h : server->getPeerDevices()) server->disconnect(h);
  wlog::ev("BT_FORGET", "all=1;");
}
// every loop pass: log what the host task flagged, notify the screen (on a change at most every NOTIFY_MS, else 1 / s)
// outgoing blob (frame 'D' or icon 'I') in chunks [id, index, count] + data that fit the smallest MTU. Sent a few
// chunks per loop pass; a chunk the stack can not take (no buffers) is tried again on the next pass, so nothing is lost.
inline uint8_t out[3400]; inline size_t outN = 0, outPos = 0; inline uint8_t outId = 0, outIdx = 0, outCount = 0; inline size_t outRoom = 0;
inline bool outBusy() { return outN && outIdx < outCount; }
inline void queueBlob(const uint8_t* buf, size_t n) {
  if (!n || n > sizeof out) return;
  memcpy(out, buf, n); outN = n; outId++; if (out[0] == 'D' && n > 2) out[2] = outId;
  uint16_t mtu = 517;
  for (auto h : server->getPeerDevices()) mtu = min(mtu, server->getPeerMTU(h));
  outRoom = mtu > 30 ? mtu - 3 - 3 : 17;
  outCount = (n + outRoom - 1) / outRoom; outIdx = 0;
}
inline void pumpOut() {
  static uint8_t chunk[520];
  for (int k = 0; k < 4 && outBusy(); k++) {
    const size_t off = outIdx * outRoom, len = min(outRoom, outN - off);
    chunk[0] = outId; chunk[1] = outIdx; chunk[2] = outCount; memcpy(chunk + 3, out + off, len);
    if (!screenCh->notify(chunk, len + 3)) return;   // try this chunk again next pass
    outIdx++;
  }
}
// the newest display-list frame; before it the preset icon once per connection and icon (the phone caches it by key)
inline void sendScreen() {
  static uint32_t last = 0, lastFrame = 0; static uint8_t prev[1600]; static size_t prevN = 0;
  static uint16_t sentKeys[64] = {0}; static uint8_t sentAt = 0;
  if (!screenCh || !connected()) { outN = 0; return; }
  pumpOut();
  if (outBusy() || dl::frames == lastFrame) return;
  static uint8_t mPrev[1400]; static size_t mPrevN = 0;
  if (iconReset) { memset(sentKeys, 0, sizeof sentKeys); iconReset = false; mPrevN = 0; }   // once, not while screenNow waits
  if (menuSource) {   // the menu level as a list, when it changed (cursor, values, level)
    static uint8_t mb[1400];
    const size_t mn = menuSource(mb, sizeof mb);
    if (!mn) mPrevN = 0;
    else if (mn != mPrevN || memcmp(mb, mPrev, mn)) { memcpy(mPrev, mb, mn); mPrevN = mn; queueBlob(mb, mn); pumpOut(); return; }
  }
  // icons the frame names, each once per connection: the pooled ones (0.9.0 carousels) and the one drawn last
  // (drawPresetIcon on the run screens, dl::icKey)
  auto sent = [&](uint16_t k) { for (uint16_t s : sentKeys) if (s == k) return true; return false; };
  for (int i = 0; i < dl::nReady; i++) {
    const dl::Item& it = dl::ready[i];
    const uint16_t k = it.col;
    if (it.kind != dl::ICON || !k || it.aux == fx::ICON_PURGE || sent(k)) continue;
    static uint8_t ib[3300];
    size_t bn = dl::poolFind(k) ? dl::poolEncode(k, ib, sizeof ib) : k == dl::icKey ? dl::icEncode(ib, sizeof ib) : 0;
    if (!bn) continue;
    queueBlob(ib, bn);
    sentKeys[sentAt++ % 64] = k;
    pumpOut();
    return;   // the frame on a later pass
  }
  const uint32_t now = millis();
  static uint8_t buf[1600];
  const size_t n = dl::encode(buf, sizeof buf, 0);
  const bool changed = n != prevN || memcmp(buf + 3, prev + 3, n > 3 ? n - 3 : 0) != 0;   // byte 2 is the frame id
  if (!screenNow && now - last < (changed ? SCREEN_MS : SCREEN_IDLE_MS)) return;
  screenNow = false; last = now; lastFrame = dl::frames;
  memcpy(prev, buf, n); prevN = n;
  queueBlob(buf, n); pumpOut();
}
inline void update(const UiSnapshot& u) {
  dl::on = true;   // 0.9.0: always recorded, the carousels draw themselves from the record
  if (!on) return;
  sendScreen();
  if (evConn)   {
    evConn = false;   wlog::ev("BT_CONNECT", wlog::kv("n", String(connected())));
    if (connected() < CONFIG_BT_NIMBLE_MAX_CONNECTIONS) NimBLEDevice::startAdvertising();   // 1.2.0: 4 at once   // 0.8.8: a connect stops the advertising; start it again for the next device (phone + remote)
  }
  if (evDisc)   { evDisc = false;   wlog::ev("BT_DISCONNECT", wlog::kv("n", String(connected())) + wlog::kv("reason", String((int)discReason, HEX))); }
  if (evPaired) { evPaired = false; wlog::ev("BT_PAIRED", wlog::kv("bonds", String(NimBLEDevice::getNumBonds())) + wlog::kv("auth", String((int)authInfo, HEX))); }
  if (evDenied) { evDenied = false; wlog::ev("BT_DENIED", wlog::kv("auth", String((int)authInfo, HEX))); }
  if (pairUntil && !pairing()) pairUntil = 0;
  static uint32_t last = 0; static uint8_t prev[STATE_N] = {0};
  uint8_t b[STATE_N]; pack(u, b);
  const uint32_t now = millis();
  // seq (26..29) and the phase / run clocks change every pass: compare the rest
  const bool changed = memcmp(b, prev, 18) != 0 || memcmp(b + 36, prev + 36, 4) != 0 || memcmp(b + 42, prev + 42, STATE_N - 42) != 0;
  const bool snd = b[40] != prev[40];   // a new sound goes out at once, so the phone plays it in time
  if (!stateCh || (!snd && now - last < (changed ? NOTIFY_MS : NOTIFY_IDLE_MS))) return;
  last = now; memcpy(prev, b, STATE_N);
  stateCh->setValue(b, STATE_N);
  if (connected()) stateCh->notify();
}
}  // namespace ble
