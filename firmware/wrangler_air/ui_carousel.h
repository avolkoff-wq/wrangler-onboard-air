// Carousels (0.9.0, owner: "like the stock M5 menu, the next ones peek from below and spring up when reached").
// The main screen at rest: the modes (presets, CUSTOM, PURGE, MENU) as cards; the menu levels: their entries as cards.
// The chosen card is big at the top, the next ones wait small in a row below (portrait: two and a bit), the one before
// waits off the screen at the top right. The knob moves the ring one card per step. Bottom left a panel: the pressure
// now and what a start would do (main), or where in the menu (menu).
//
// The screen is recorded at rest with tagged cards (dlist.h DlTag, ../common/fx.h) and drawn through fx_draw.h in
// push(), so the glide is drawn here at the loop rate and on the remote / phone from the same rest frames.
// Card ids: main ring 1.., menu top level 20.., a menu group 40.. (a change of level never glides between levels).
#pragma once
#include "icons.h"
#include "../common/fx_draw.h"

namespace car {
struct R { int x, y, w, h; };
constexpr uint16_t CARD = icons::CARD;
constexpr uint8_t ID_MAIN = 1, ID_TOP = 20, ID_GROUP = 40;
constexpr uint32_t OPEN_MS = 300;

inline fx::Tweener tw;
inline bool local = false;              // this frame goes through fx (push)
inline uint32_t openT = 0;              // a card is opening over the screen (OPEN_MS), its action waits
inline int openKind = 0, openArg = 0;   // .ino: what happens when it is open
inline bool wasPress = false;
inline void open(int kind, int arg) { openT = millis(); if (!openT) openT = 1; openKind = kind; openArg = arg; }

inline R slot(int k, int n) {   // k = 0 the chosen card, 1.. the next ones, n - 1 the one before
  if (!portrait()) {
    if (k == 0) return {4, 4, 232, 74};
    if (k == n - 1 && n > 2) return {244, 4, 64, 46};
    return {90 + 68 * (k - 1), 86, 64, 46};   // two and a bit: owner 30.12, bigger labels before more cards
  }
  if (k == 0) return {4, 4, 127, 140};
  if (k == n - 1 && n > 2) return {140, 4, 58, 48};
  return {4 + 62 * (k - 1), 148, 58, 48};
}
// owner 30.12: the panel at the very bottom (portrait: under the waiting cards)
inline R panel() { return portrait() ? R{0, 200, 135, 40} : R{0, 84, 84, 51}; }
inline R openRect() { return portrait() ? R{-8, -8, 151, 255} : R{-8, -8, 255, 151}; }
inline bool pressing() { const uint32_t h = input::heldMs(); return h > 30 && h < input::BTN_LONG_MS && !openT; }
inline bool onScreen(const R& r) { return r.x < W() && r.y < H() && r.x + r.w > 0 && r.y + r.h > 0; }

// the frame starts: record only, the glide class from what changed
inline void begin(uint16_t bg) {
  dl::noDraw = true; local = true;
  dlClear(bg);
  const bool pr = pressing();
  dl::animCur = openT ? fx::A_OPEN : (pr != wasPress ? fx::A_PRESS : fx::A_SPRING);
  wasPress = pr;
  hintTop = H() - 20;   // drawHoldBar's strip
}
// the cards: big(i, s) and mini(i, s) record what is on card i laid out in its slot s; a squeezed or opening big card
// gets the same layout mapped into its box (dlist.h xf)
template <class Big, class Mini>
void cards(int n, int cur, uint8_t base, Big big, Mini mini) {
  for (int k = n - 1; k >= 0; k--) {
    const int i = (cur + k) % n;
    const R s = slot(k, n);
    R r = s;
    if (k == 0) { if (openT) r = openRect(); else if (pressing()) r = {s.x + 8, s.y + 6, s.w - 16, s.h - 12}; }
    const uint8_t id = base + i;
    { DlTag t(id); dlFillRRect(r.x, r.y, r.w, r.h, k == 0 ? 12 : 8, CARD); }
    if (!onScreen(s)) continue;   // a waiting card off the screen: its box only, for the glide
    DlTag t(id | fx::CHILD);
    dl::xfSet(s.x, s.y, s.w, s.h, r.x, r.y, r.w, r.h);
    if (k == 0) big(i, s); else mini(i, s);
    dl::xfOff();
  }
}
inline void panelBox() { const R p = panel(); dlFillRRect(p.x, p.y, p.w, p.h, 8, CARD); }
inline void icon(uint8_t id, int x, int y, int w, int h) { dlIcon(id, icKeys[id], x, y, w, h); }
// owner 30.12: the label in Font2 (16 px) at least, never the 8 px font: a short name, cut if it still does not fit
inline void miniLabel(const R& s, String t) {
  canvas.setFont(&fonts::Font2);
  while (t.length() > 2 && canvas.textWidth(t) > s.w - 4) t.remove(t.length() - 1);
  textAt(t, s.x + s.w / 2, s.y + s.h - 9, &fonts::Font2, C_LGREY, middle_center);
}
// a mini card's picture above the label: a preset scene (0.62 high) or a square menu picture
inline void miniIcon(uint8_t id, const R& s) {
  const int h = s.h - 21;
  if (id < 8) { const int w = lroundf(h / 0.62f); icon(id, s.x + (s.w - w) / 2, s.y + 4, w, h); }
  else icon(id, s.x + (s.w - h) / 2, s.y + 3, h, h);
}
// two lines split at the word that balances them (the label must not lose a word); returns the line count
inline int split2(const String& t, int maxW, Font f, String* out) {
  canvas.setFont(f);
  out[0] = t; out[1] = "";
  if (canvas.textWidth(t) <= maxW) return 1;
  int best = -1, bestW = 1 << 30;
  for (int i = 0; i < (int)t.length(); i++) if (t[i] == ' ') {
    const int w = max(canvas.textWidth(t.substring(0, i)), canvas.textWidth(t.substring(i + 1)));
    if (w < bestW) { bestW = w; best = i; }
  }
  if (best < 0) return 1;
  out[0] = t.substring(0, best); out[1] = t.substring(best + 1);
  return 2;
}
// the widest of the fonts that fits; selected after
inline Font fitFont(const String& t, int maxW, std::initializer_list<Font> fs) {
  Font f = nullptr;
  for (Font x : fs) { f = x; canvas.setFont(f); if (canvas.textWidth(t) <= maxW) break; }
  return f;
}
}  // namespace car

// ---------- the main screen at rest ----------
// ring positions: presets (those at or above the lowest target), PURGE (valve fitted), MENU
constexpr int POS_PURGE = 8, POS_MENU = 9;
int ringList(int* out) {
  int n = 0;
  for (int i = 0; i < N_PRESETS; i++) if (settings.presetBar(i) >= TARGET_MIN || i == settings.preset) out[n++] = i;
  if (DEFLATE) out[n++] = POS_PURGE;
  out[n++] = POS_MENU;
  return n;
}
int ringNow() { return menuSel ? POS_MENU : purgeSel ? POS_PURGE : settings.preset; }
const char* shortPreset(int p) {
  const char* n = PRESETS[p].name;
  return !strcmp(n, "ROUGH ROAD") ? "ROUGH" : !strcmp(n, "RECOVERY") ? "RECOV" : n;
}

void drawCarousel() {
  const bool open = purgeOpen && pump.valveOpen();
  car::begin(menuSel || !purgeSel || !open ? (uint16_t)TFT_BLACK : rgb(0, 40, 90));
  int pos[12]; const int n = ringList(pos);
  int cur = 0; for (int i = 0; i < n; i++) if (pos[i] == ringNow()) cur = i;
  const float now = sensor.bar(settings.calA, settings.calB);
  const String nowS = sensor.fault() ? String("--.-") : String(fmt(max(0.0f, now)));

  // panel: the pressure now and what a start would do
  car::panelBox();
  const car::R P = car::panel();
  const int sel = pos[cur];
  if (sel < N_PRESETS) {
    const float bar = settings.target;
    const IdleDir dir = idleDir(bar);
    const bool dead = dir == D_DEAD;
    const char* word = dir == D_UP ? "INFLATE" : dir == D_DOWN ? "DEFLATE" : dir == D_OK ? "= OK" : "ABOVE";
    const uint16_t dc = dir == D_UP ? TFT_ORANGE : dir == D_DOWN ? TFT_SKYBLUE : dir == D_OK ? rgb(0, 220, 0) : C_GREY;
    const bool tri = dir == D_UP || dir == D_DOWN;
    const bool eng = armed && dir == D_UP && *engText(engine());      // compressor ahead, engine off / unknown
    const bool filt = filtersDue() && (millis() / 1500) % 2;           // every other 1.5 s
    if (!portrait()) {
      auto two = [&](const char* a, const char* b, uint16_t c) {
        const Font f = car::fitFont(a, P.w - 10, {F_TEXT, F_SMALL, &fonts::Font2});
        textAt(a, P.x + 6, P.y + 8, f, c, top_left); textAt(b, P.x + 6, P.y + 27, f, c, top_left);
      };
      if (dead) two("CONNECT", "SYSTEM", C_LGREY);
      else if (filt) two("CLEAN", "FILTERS", TFT_ORANGE);
      else {
        if (eng) textAt(engText(engine()), P.x + 6, P.y + 5, &fonts::Font2, engColor(engine()), top_left, &fonts::Font0, P.w - 8);
        else {
          int x = P.x + 6;
          if (tri) { dlArrow(x, P.y + 7, 10, 10, dir == D_UP, dc); x += 14; }
          textAt(word, x, P.y + 5, F_TEXT, dc, top_left, &fonts::Font2, P.x + P.w - 4 - x);
        }
        textAt(nowS, P.x + 6, P.y + 22, F_LARGE, dc, top_left);
        textAt(unitName(), P.x + P.w - 5, P.y + P.h - 4, &fonts::Font2, C_LGREY, bottom_right);
      }
    } else {
      if (dead) textAt("CONNECT SYSTEM", P.x + P.w / 2, P.y + 11, F_TEXT, C_LGREY, middle_center, &fonts::Font2, P.w - 6);
      else if (filt) textAt("CLEAN FILTERS", P.x + P.w / 2, P.y + 11, F_TEXT, TFT_ORANGE, middle_center, &fonts::Font2, P.w - 6);
      else if (eng) textAt(engText(engine()), P.x + P.w / 2, P.y + 11, F_TEXT, engColor(engine()), middle_center, &fonts::Font2, P.w - 6);
      else {
        canvas.setFont(F_TEXT); const int ww = canvas.textWidth(word) + (tri ? 14 : 0);
        int x = P.x + (P.w - ww) / 2;
        if (tri) { dlArrow(x, P.y + 6, 10, 10, dir == D_UP, dc); x += 14; }
        textAt(word, x, P.y + 11, F_TEXT, dc, middle_left);
      }
      if (!dead) textAt("actual " + nowS + " " + unitName(), P.x + P.w / 2, P.y + 28, F_TEXT, dc, middle_center, &fonts::Font2, P.w - 6);
    }
  } else if (sel == POS_PURGE) {
    const String left = String((pump.pulseLeft() + 999) / 1000) + "s";
    const String st = open ? (portrait() ? "VALVE OPEN " : "OPEN ") + left : purgeSpent ? String("RELEASE") : String(portrait() ? "VALVE CLOSED" : "CLOSED");
    const uint16_t sc = open ? TFT_SKYBLUE : C_LGREY;
    if (!portrait()) { textAt(st, P.x + 6, P.y + 7, F_TEXT, sc, top_left, &fonts::Font2, P.w - 8); textAt(purgeSpent ? "THE KNOB" : "hold: open", P.x + 6, P.y + 28, &fonts::Font2, C_GREY, top_left); }
    else { textAt(st, P.x + P.w / 2, P.y + 11, F_TEXT, sc, middle_center, &fonts::Font2, P.w - 6); textAt(purgeSpent ? "RELEASE THE KNOB" : "hold: open valve", P.x + P.w / 2, P.y + 28, &fonts::Font2, C_GREY, middle_center); }
  } else {
    if (!portrait()) { textAt("ACTUAL", P.x + 6, P.y + 6, &fonts::Font2, C_GREY, top_left); textAt(nowS, P.x + 6, P.y + 22, F_LARGE, C_LGREY, top_left); }
    else textAt("actual " + nowS + " " + unitName(), P.x + P.w / 2, P.y + P.h / 2, F_TEXT, C_LGREY, middle_center, &fonts::Font2, P.w - 6);
  }

  auto big = [&](int i, const car::R& s) {
    const int p = pos[i];
    const bool por = portrait();
    if (p < N_PRESETS) {
      const float bar = settings.presetBar(p);
      const bool low = bar < TARGET_LOW_WARN;
      const uint8_t nw = settings.wheels;
      String name = String(PRESETS[p].name) + (p == P_CUSTOM && nw < 4 ? " x" + String(nw) : String(""));
      uint16_t nc = low ? TFT_ORANGE : TFT_WHITE;
      if (armed) { name = armStage == 2 ? (por ? "CONFIRM" : "PRESS: CONFIRM") : "PRESS AGAIN"; nc = armStage == 2 ? TFT_RED : TFT_WHITE; }
      if (!por) {
        car::icon(p, s.x + 8, s.y + 20, 80, 50);   // the scenery (HIGHWAY towers) reaches above its box
        textAt(fmt(bar), s.x + s.w - 8, s.y + 2, F_DIGIT, TFT_GREENYELLOW, top_right);
        if (armed && armStage == 2) name = "CONFIRM";
        const Font f = car::fitFont(name, s.w - 96, {F_MID, F_TEXT});   // owner 30.12: F_MID (bigger would run into the digits)
        textAt(name, s.x + s.w - 8, s.y + s.h - 3, f, nc, bottom_right);
      } else {
        car::icon(p, s.x + (s.w - 80) / 2, s.y + 14, 80, 50);   // the scenery reaches a little above its box
        textAt(fmt(bar), s.x + s.w - 6, s.y + 66, F_DIGIT, TFT_GREENYELLOW, top_right);
        const Font f = car::fitFont(name, s.w - 6, {F_MID, F_TEXT});
        textAt(name, s.x + s.w / 2, s.y + s.h - 3, f, nc, bottom_center);
      }
      if (armed) {   // the time left to press again
        const float left = 1.0f - constrain((float)(millis() - armT) / ARM_MS, 0.0f, 1.0f);
        dlFillRect(s.x + 12, s.y + s.h - 3, (int)((s.w - 24) * left), 2, armStage == 2 ? TFT_RED : TFT_WHITE);
      }
    } else if (p == POS_PURGE) {
      const uint16_t vc = open ? TFT_SKYBLUE : TFT_GREENYELLOW;
      if (!por) {
        dlIcon(fx::ICON_PURGE, open ? 1 : 0, s.x + 6, s.y + 14, 88, 55);
        textAt(nowS, s.x + s.w - 8, s.y + 2, F_DIGIT, vc, top_right);
        textAt("PURGE", s.x + s.w - 8, s.y + s.h - 3, F_MID, TFT_WHITE, bottom_right);
      } else {
        dlIcon(fx::ICON_PURGE, open ? 1 : 0, s.x + (s.w - 84) / 2, s.y + 10, 84, 52);
        textAt(nowS, s.x + s.w - 6, s.y + 66, F_DIGIT, vc, top_right);
        textAt("PURGE", s.x + s.w / 2, s.y + s.h - 3, F_MID, TFT_WHITE, bottom_center);
      }
    } else {   // MENU
      if (!por) {
        car::icon(IC_MENU, s.x + 10, s.y + 7, 60, 60);
        textAt("MENU", s.x + s.w - 10, s.y + 14, F_LARGE, TFT_WHITE, top_right);
        textAt("press: open", s.x + s.w - 10, s.y + s.h - 6, F_TEXT, C_GREY, bottom_right);
      } else {
        car::icon(IC_MENU, s.x + (s.w - 64) / 2, s.y + 6, 64, 64);
        textAt("MENU", s.x + s.w / 2, s.y + 76, F_LARGE, TFT_WHITE, top_center);
        textAt("press: open", s.x + s.w / 2, s.y + s.h - 6, F_TEXT, C_GREY, bottom_center);
      }
    }
  };
  auto mini = [&](int i, const car::R& s) {
    const int p = pos[i];
    if (p < N_PRESETS) { car::miniIcon(p, s); car::miniLabel(s, shortPreset(p)); }
    else if (p == POS_PURGE) { const int w = s.w - 12; dlIcon(fx::ICON_PURGE, 0, s.x + 6, s.y + 3, w, lroundf(w * 0.62f)); car::miniLabel(s, "PURGE"); }
    else { car::miniIcon(IC_MENU, s); car::miniLabel(s, "MENU"); }
  };
  car::cards(n, cur, car::ID_MAIN, big, mini);
  if (!purgeSel) drawHoldBar();
  push();
}

// ---------- the menu levels ----------
// names for the small cards: about 7 letters, they are drawn in Font2 (owner 30.12)
String shortEntry(int e, const String& label) {
  switch (e) {
    case -1: return "BACK";
    case M_CAL: return "CALIB"; case M_LEARN: return "LEARN"; case M_SENSOR: return "SENSOR"; case M_OUTPUT: return "OUTPUTS";
    case M_DEMO: return "DEMO"; case M_HOURS: return "HOURS"; case M_RESET: return "FORGET"; case M_VERSION: return "VERSION";
    case M_UPDATE: return "UPDATE"; case M_WIFIPASS: return "WIFI PW"; case M_BT: return "BT";
    case M_VALVE: return "VALVE"; case M_HOSECHK: return "HOSES"; case M_RUNCHK: return "RUN CHK"; case M_VSTUCK: return "V ALARM";
    case M_PSTUCK: return "P ALARM"; case M_VCHECK: return "AUX1 V"; case M_ECONF: return "ENGINE?"; case M_ENGV: return "ENG V";
    case M_WDOG: return "WDOG"; case M_VTRIM: return "V TRIM"; case M_OFFSET: return "OFFSET"; case M_OFFMAX: return "LIMIT";
    case M_SETTLE: return "SETTLE"; case M_PRESET_RESET: return "RESET"; case M_SCREEN: return "SCREEN"; case M_SOUND: return "SOUND"; case M_RSOUND: return "R SOUND"; case M_ROFF: return "R OFF"; case M_UNITS: return "UNITS";
    case M_TYRE: return "TYRE"; case M_EXIT: return "EXIT";
    default: break;
  }
  if (e <= -2) { const String g = GROUPS[-2 - e].name; return g == "PUMP TUNING" ? String("TUNING") : g; }
  if (e >= M_P0 && e <= M_P7) return shortPreset(e - M_P0);
  return label;
}

void drawMenuCarousel() {
  car::begin(TFT_BLACK);
  const int n = menuLen();
  car::panelBox();
  {
    const car::R P = car::panel();
    const String t = menuGroup < 0 ? String("MENU") : portrait() ? String(GROUPS[menuGroup].name) : groupTitle(menuGroup);
    const String at = String(menuPos + 1) + "/" + String(n);
    if (!portrait()) {
      textAt(t, P.x + 6, P.y + 6, &fonts::Font2, C_LGREY, top_left);
      textAt(at, P.x + 6, P.y + 24, F_MID, TFT_WHITE, top_left);
    } else {
      textAt(t, P.x + 6, P.y + P.h / 2, F_TEXT, C_LGREY, middle_left, &fonts::Font2, P.w - 50);
      textAt(at, P.x + P.w - 6, P.y + P.h / 2, F_TEXT, TFT_WHITE, middle_right);
    }
  }
  auto big = [&](int i, const car::R& s) {
    String label, value; uint8_t kind; menuRow(i, label, value, kind);
    const int e = menuEntry(i);
    const uint8_t id = entryIcon(e);
    const bool por = portrait(), scene = id < 8;
    if (kind == 2) label = "BACK";
    const uint16_t lc = kind == 6 ? TFT_RED : TFT_WHITE;
    if (!por) {
      int textW;
      if (scene) { car::icon(id, s.x + 6, s.y + 8, 96, 60); textW = s.w - 112; }
      else { car::icon(id, s.x + 10, s.y + 11, 52, 52); textW = s.w - 76; }
      // owner 30.12: names F_MID or bigger; two lines split at the balancing word, the value / ON-OFF row under them
      Font f = car::fitFont(label, textW, {F_LARGE, F_MID});
      String parts[2]; int k = 1; parts[0] = label;
      if (canvas.textWidth(label) > textW) { f = F_MID; k = car::split2(label, textW, f, parts); }
      if (k == 2) { canvas.setFont(f); if (max(canvas.textWidth(parts[0]), canvas.textWidth(parts[1])) > textW) f = F_TEXT; }
      const bool val = kind == 4 || kind == 5 || value.length();
      const int y0 = k > 1 ? s.y + 4 : (val ? s.y + 9 : s.y + 22);
      for (int j = 0; j < k; j++) textAt(parts[j], s.x + s.w - 8, y0 + j * 21, f, lc, top_right);
      const int vb = s.y + s.h - 4;   // bottom of the value row
      if (kind == 4 || kind == 5) {
        const bool on = kind == 4; const int pw = 46, ph = 19, px = s.x + s.w - 8 - pw;
        dlFillRRect(px, vb - ph, pw, ph, 9, on ? rgb(48, 209, 88) : rgb(72, 72, 74));
        textAt(on ? "ON" : "OFF", px + pw / 2, vb - ph / 2, F_TEXT, TFT_WHITE, middle_center);
      } else if (value.length()) textAt(value, s.x + s.w - 8, vb + 1, k > 1 ? F_TEXT : car::fitFont(value, textW, {F_MID, F_TEXT}), C_LGREY, bottom_right);
    } else {
      if (scene) car::icon(id, s.x + (s.w - 96) / 2, s.y + 5, 96, 60);
      else car::icon(id, s.x + (s.w - 54) / 2, s.y + 5, 54, 54);
      const int textW = s.w - 8;
      String parts[2]; int k = 1; parts[0] = label;
      Font f = car::fitFont(label, textW, {F_MID});
      if (canvas.textWidth(label) > textW) k = car::split2(label, textW, f, parts);
      if (k == 2) { canvas.setFont(f); if (max(canvas.textWidth(parts[0]), canvas.textWidth(parts[1])) > textW) f = F_TEXT; }
      for (int j = 0; j < k; j++) textAt(parts[j], s.x + s.w / 2, s.y + 64 + j * 23, f, lc, top_center, F_TEXT, textW);
      const int vy = s.y + s.h - 6;
      if (kind == 4 || kind == 5) {
        const bool on = kind == 4; const int pw = 48, ph = 21, px = s.x + (s.w - pw) / 2;
        dlFillRRect(px, vy - ph, pw, ph, 10, on ? rgb(48, 209, 88) : rgb(72, 72, 74));
        textAt(on ? "ON" : "OFF", px + pw / 2, vy - ph / 2, F_TEXT, TFT_WHITE, middle_center);
      } else if (value.length()) textAt(value, s.x + s.w / 2, vy, F_TEXT, C_LGREY, bottom_center);
    }
  };
  auto mini = [&](int i, const car::R& s) {
    String label, value; uint8_t kind; menuRow(i, label, value, kind);
    const int e = menuEntry(i);
    car::miniIcon(entryIcon(e), s);
    car::miniLabel(s, shortEntry(e, label));
  };
  car::cards(n, menuPos, menuGroup < 0 ? car::ID_TOP : car::ID_GROUP, big, mini);
  push();
}

// push(): a carousel frame is drawn here from its rest layout and the glide
void carRender() {
  static fx::Frame F;
  F.w = dl::W; F.h = dl::H; F.bg = dl::bgReady; F.anim = dl::animReady; F.n = dl::nReady;
  for (int i = 0; i < dl::nReady; i++) {
    const dl::Item& s = dl::ready[i]; fx::Item& d = F.it[i];
    d.kind = s.kind; d.aux = s.aux; d.datum = s.datum; d.len = s.len; d.tag = s.tag; d.x = s.x; d.y = s.y; d.w = s.w; d.h = s.h; d.col = s.col;
    memcpy(d.t, s.t, s.len); d.t[s.len] = 0;
  }
  const uint32_t now = millis();
  car::tw.frame(F, now);
  auto suv = [](float x, float y, float s, float ang, uint16_t) { drawSuv(x, y, s, ang); };
  fx::render(canvas, F, car::tw, now, [&](const fx::Item& it, float x, float y, float w, float h) {
    (void)h;
    if (it.aux == fx::ICON_PURGE) { drawPurgeIcon(x, y, w, it.col & 1, F.bg); return true; }
    const dl::PoolIc* p = dl::poolFind(it.col);
    if (!p) return false;
    fx::strokes(canvas, dl::pool + p->off, p->n, x, y, w / p->refW, suv);
    return true;
  });
}
