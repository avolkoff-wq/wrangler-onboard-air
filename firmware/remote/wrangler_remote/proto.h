// The main unit's BLE protocol as the remote reads it (main firmware: ble.h, dlist.h). Plain C++, no Arduino calls,
// so the desk test (../test/run.sh) builds it on the PC.
//   SCREEN notifies: chunks [blob id, chunk index, chunk count] + data. A blob is a display-list frame 'D', a preset
//                    icon 'I' or a menu list 'M' (not used here: the menu is in the frame as well).
//   STATE notify:    62 bytes, the fields the remote needs are picked out in State.
#pragma once
#include <stdint.h>
#include <string.h>

namespace proto {

// ---------- chunks -> one blob ----------
constexpr size_t BLOB_MAX = 3400;   // the main unit's out[] size
struct Joiner {
  uint8_t buf[BLOB_MAX]; size_t n = 0;
  uint8_t id = 0, next = 0, count = 0; bool open = false;
  // one notify; true = buf[0..n) now holds a whole blob
  bool feed(const uint8_t* d, size_t len) {
    if (len < 4) return false;
    const uint8_t bid = d[0], idx = d[1], cnt = d[2];
    if (!cnt || idx >= cnt) return false;
    if (idx == 0) { id = bid; next = 0; count = cnt; n = 0; open = true; }
    if (!open || bid != id || idx != next || cnt != count) { open = false; return false; }   // a chunk was lost: wait for the next blob
    if (n + (len - 3) > BLOB_MAX) { open = false; return false; }
    memcpy(buf + n, d + 3, len - 3); n += len - 3; next++;
    if (next < count) return false;
    open = false;
    return true;
  }
};

// ---------- display-list frame ----------
enum Kind : uint8_t { TEXT = 1, FILL_RECT, FILL_RRECT, DRAW_RECT, FILL_CIRCLE, ARROW, ICON };
constexpr int MAXI = 56, MAXT = 40;   // as dlist.h
struct Item { uint8_t kind, aux, datum, len; int16_t x, y; uint8_t w, h; uint16_t col; char t[MAXT + 1]; };
struct Frame { uint8_t w = 0, h = 0; uint16_t bg = 0; int n = 0; Item it[MAXI]; };

inline int16_t i16(const uint8_t* p) { return (int16_t)(p[0] | (p[1] << 8)); }
inline uint16_t u16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

// false = not a frame this code understands (the frame in f is then left as it was)
inline bool parseFrame(const uint8_t* b, size_t len, Frame& f) {
  if (len < 8 || b[0] != 'D' || b[1] != 1) return false;
  Frame t; t.w = b[3]; t.h = b[4]; t.bg = u16(b + 5);
  const int cnt = b[7]; size_t n = 8;
  for (int i = 0; i < cnt; i++) {
    if (n + 11 > len || t.n >= MAXI) return false;
    Item& it = t.it[t.n];
    it.kind = b[n]; it.x = i16(b + n + 1); it.y = i16(b + n + 3); it.w = b[n + 5]; it.h = b[n + 6];
    it.col = u16(b + n + 7); it.aux = b[n + 9]; it.datum = b[n + 10]; it.len = 0; it.t[0] = 0;
    n += 11;
    if (it.kind == TEXT) {
      if (n + 1 > len) return false;
      const uint8_t L = b[n++];
      if (n + L > len) return false;
      it.len = L > MAXT ? MAXT : L; memcpy(it.t, b + n, it.len); it.t[it.len] = 0;
      n += L;
    }
    t.n++;
  }
  f = t;
  return true;
}

// ---------- preset icon: strokes in 1/8 px relative to the icon box ----------
enum IKind : uint8_t { I_LINE = 1, I_TRI, I_CIRCLE, I_RING, I_RECT, I_RRECT, I_SUV };
struct IItem { uint8_t k, e; int16_t a, b, c, d, f, g; uint16_t col; };
constexpr int MAXIC = 200;
struct Icon { uint16_t key = 0; int n = 0; IItem it[MAXIC]; };

inline bool parseIcon(const uint8_t* b, size_t len, Icon& ic) {
  if (len < 5 || b[0] != 'I' || b[1] != 1) return false;
  const int cnt = b[4];
  if (cnt > MAXIC || 5 + (size_t)cnt * 16 > len) return false;
  ic.key = u16(b + 2); ic.n = cnt;
  for (int i = 0; i < cnt; i++) {
    const uint8_t* p = b + 5 + i * 16; IItem& it = ic.it[i];
    it.k = p[0]; it.e = p[1]; it.a = i16(p + 2); it.b = i16(p + 4); it.c = i16(p + 6); it.d = i16(p + 8);
    it.f = i16(p + 10); it.g = i16(p + 12); it.col = u16(p + 14);
  }
  return true;
}

// ---------- STATE ----------
constexpr size_t STATE_MIN = 42, STATE_FULL = 62;
enum PState : uint8_t { IDLE, SETTLE, MEASURE, CAL_PULSE, MAIN_RUN, TOPUP, VENT, DONE, ERROR_, PROBE };   // pump.h PState
struct State {
  bool ok = false;
  uint8_t screen = 0, state = 0, err = 0, sndSeq = 0, sndId = 0;
  bool purgeSel = false, purgeOpen = false;
  // a run (or a calibration pulse) is on: a press must stop it at once, and the remote must not switch itself off
  bool running() const { return ok && state != IDLE && state != DONE && state != ERROR_; }
};
inline bool parseState(const uint8_t* b, size_t len, State& s) {
  if (len < STATE_MIN || b[0] != 1) return false;
  s.ok = true; s.screen = b[1]; s.state = b[4]; s.err = b[5]; s.sndSeq = b[40]; s.sndId = b[41];
  const uint8_t pf = len >= STATE_FULL ? b[58] : 0;
  s.purgeSel = pf & 2; s.purgeOpen = pf & 4;
  return true;
}

// ---------- the button, as the main unit times it, plus the remote's own power-off hold ----------
// SHORT: released before 0.5 s. MID: released between 0.5 and 2 s. From 2 s the bar shows "release: menu"; a release then
// sends LONG, and a hold up to OFF_MS switches the remote off instead (nothing is sent). So the menu opens on the release,
// not at 2 s as on the main unit: at 2 s the remote can not know yet which of the two the finger means.
// While a run is on (immediate = true) the press itself is sent as SHORT at once: any press stops a run, and the
// rest of that press is ignored. On the PURGE position (purge = true) the button is the valve and gives no events here.
constexpr uint32_t DEBOUNCE_MS = 30, SHORT_MAX_MS = 500, LONG_MS = 2000, OFF_MS = 5000, BAR_SHOW_MS = 300;
enum class Ev : uint8_t { NONE, SHORT, MID, LONG, OFF };
struct Button {
  bool down = false, eaten = false; uint32_t t0 = 0;
  Ev update(bool pressed, uint32_t now, bool immediate, bool purge) {
    if (pressed && !down) { down = true; eaten = false; t0 = now; return Ev::NONE; }
    if (pressed && down && !eaten) {
      const uint32_t h = now - t0;
      if (purge) return Ev::NONE;
      if (immediate && h >= DEBOUNCE_MS) { eaten = true; return Ev::SHORT; }
      if (h >= OFF_MS) { eaten = true; return Ev::OFF; }
      return Ev::NONE;
    }
    if (!pressed && down) {
      down = false;
      if (eaten || purge) return Ev::NONE;
      const uint32_t h = now - t0;
      if (h <= DEBOUNCE_MS) return Ev::NONE;
      return h < SHORT_MAX_MS ? Ev::SHORT : h < LONG_MS ? Ev::MID : Ev::LONG;
    }
    return Ev::NONE;
  }
  uint32_t held(uint32_t now) const { return down && !eaten ? now - t0 : 0; }
};

}  // namespace proto
