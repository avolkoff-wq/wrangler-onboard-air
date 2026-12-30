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
    case M_SETTLE: return "SETTLE"; case M_PRESET_RESET: return "RESET"; case M_SCREEN: return "SCREEN"; case M_SOUND: return "SOUND"; case M_RSOUND: return "R SOUND"; case M_ROFF: return "R OFF"; case M_RUPDATE: return "R UPDATE"; case M_UNITS: return "UNITS";
    case M_TYRE: return "TYRE"; case M_EXIT: return "EXIT";
    default: break;
  }
  if (e <= -2) { const String g = GROUPS[-2 - e].name; return g == "PUMP TUNING" ? String("TUNING") : g; }
  if (e >= M_P0 && e <= M_P7) return shortPreset(e - M_P0);
  return label;
}

// the chosen card of a menu or list carousel: picture, name (two lines if needed), value or the ON / OFF pill.
// kind as menuRow: 0 action, 1 group, 2 back, 3 exit, 4 on, 5 off, 6 waiting for the second press (red), 7 greyed out
void carBig(const car::R& s, String label, const String& value, uint8_t kind, uint8_t id) {
  const bool por = portrait(), scene = id < 8;
  if (kind == 2) label = "BACK";
  const uint16_t lc = kind == 6 ? TFT_RED : kind == 7 ? C_GREY : TFT_WHITE;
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
    carBig(s, label, value, kind, entryIcon(menuEntry(i)));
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

// ---------- 0.9.1, owner 30.12 "the same beauty inside": the screens of the menu entries as cards ----------
// A screen of its own: one card with the entry's picture and title at the top, the lines under them, and the hint in a
// card of its own at the bottom (like the remote's waiting screen). Drawn through fx like the carousels (car::begin),
// so the pictures come from the icon pool and the phone and the remote get the same frame.
struct CardBox { int top, bot; };
// the hint card's text: one line, as many leading "control: action" groups as fit, in bold 9 pt, else the 16 px font
void hintLine(const String& t, uint16_t c, int x, int y, int maxW) {
  String up = t; up.toUpperCase();
  for (Font f : {F_TEXT, (Font)&fonts::Font2, (Font)&fonts::Font0}) {
    canvas.setFont(f);
    String show; int i = 0;
    while (i < (int)up.length()) {
      int j = up.indexOf("  ", i); if (j < 0) j = up.length();
      const String cand = up.substring(0, j);
      if (canvas.textWidth(cand) > maxW) break;
      show = cand; i = j + 2;
    }
    if (show.length()) { textAt(show, x, y, f, c, middle_center); return; }
  }
}
CardBox cardScreen(uint8_t icon, const String& title, uint16_t tc, const String& hint, uint16_t hc = 0, const String& corner = "") {
  car::begin(TFT_BLACK);
  const bool por = portrait();
  const int hh = hint.length() ? (por ? 26 : 24) : 0, gap = hint.length() ? 4 : 0;
  const int ch = H() - 8 - hh - gap;
  dlFillRRect(4, 4, W() - 8, ch, 12, car::CARD);
  int top;
  if (!por) {   // a header row: picture, title, the corner value at the right
    int x = 14;
    if (icon < 8) { car::icon(icon, 9, 8, 39, 24); x = 54; }          // a preset scene, 104 x 64
    else if (icon != 0xFF) { car::icon(icon, 10, 7, 26, 26); x = 42; }
    int tw = W() - x - 10;
    if (corner.length()) { canvas.setFont(&fonts::Font2); const int cw = canvas.textWidth(corner); textAt(corner, W() - 12, 20, &fonts::Font2, C_LGREY, middle_right); tw -= cw + 6; }
    textAt(title, x, 20, F_TEXT, tc, middle_left, &fonts::Font2, tw);
    top = 36;
  } else {      // 135 px wide: the picture on top, the corner value beside it, the title under them
    if (icon < 8) car::icon(icon, (W() - 52) / 2, 9, 52, 32);
    else if (icon != 0xFF) car::icon(icon, (W() - 32) / 2, 9, 32, 32);
    if (corner.length()) textAt(corner, W() - 10, 12, &fonts::Font2, C_LGREY, top_right);
    Font f = car::fitFont(title, W() - 16, {F_TEXT, (Font)&fonts::Font2});
    canvas.setFont(f);
    if (canvas.textWidth(title) <= W() - 16) { textAt(title, W() / 2, 52, f, tc, middle_center); top = 64; }
    else {        // two lines split at the balancing word, as the menu cards
      String parts[2]; car::split2(title, W() - 16, &fonts::Font2, parts);
      textAt(parts[0], W() / 2, 50, &fonts::Font2, tc, middle_center); textAt(parts[1], W() / 2, 65, &fonts::Font2, tc, middle_center);
      top = 74;
    }
  }
  if (hh) {
    const int y = H() - 4 - hh;
    dlFillRRect(4, y, W() - 8, hh, 8, car::CARD);
    hintLine(hint, hc ? hc : C_LGREY, W() / 2, y + hh / 2, W() - 16);
    hintTop = y;
  } else hintTop = H() - 20;
  return {top, 4 + ch - 2};
}

// ---------- the lists inside the menu as carousels ----------
// row(i, label, value, kind, icon, shortName) as menuRow (carBig kinds); panel(P) draws the panel's text
template <class Row, class Panel>
void listCarousel(int n, int cur, uint8_t base, Row row, Panel panel) {
  car::begin(TFT_BLACK);
  car::panelBox();
  panel(car::panel());
  auto big = [&](int i, const car::R& s) { String l, v, sh; uint8_t k = 0, id = 0; row(i, l, v, k, id, sh); carBig(s, l, v, k, id); };
  auto mini = [&](int i, const car::R& s) { String l, v, sh; uint8_t k = 0, id = 0; row(i, l, v, k, id, sh); car::miniIcon(id, s); car::miniLabel(s, sh); };
  car::cards(n, cur, base, big, mini);
}
// the panel: a title and a big line (landscape: under each other, a small third line; portrait: side by side)
void listPanel(const car::R& P, const String& title, const String& big, uint16_t bigCol = TFT_WHITE, const String& small = "") {
  if (!portrait()) {
    textAt(title, P.x + 6, P.y + 5, &fonts::Font2, C_LGREY, top_left, &fonts::Font0, P.w - 10);
    textAt(big, P.x + 6, P.y + 22, F_TEXT, bigCol, top_left, &fonts::Font2, P.w - 10);
    if (small.length()) textAt(small, P.x + 6, P.y + P.h - 4, &fonts::Font0, C_LGREY, bottom_left);
  } else {
    textAt(title, P.x + 6, P.y + P.h / 2, &fonts::Font2, C_LGREY, middle_left, &fonts::Font0, P.w / 2 - 6);
    textAt(big, P.x + P.w - 6, P.y + P.h / 2, F_TEXT, bigCol, middle_right, &fonts::Font2, P.w / 2 - 6);
  }
}
constexpr uint8_t ID_LEARN = 60, ID_OUT = 66, ID_BT = 72;
inline String nOf(int i, int n) { return String(i + 1) + "/" + String(n); }

void drawLearnPick() {
  listCarousel(LEARN_N, learnPos, ID_LEARN,
    [](int i, String& l, String& v, uint8_t& k, uint8_t& id, String& sh) {
      const Mode m = learnItem(i);
      if (m == Mode::INF) { l = "LEARN INFLATE"; sh = "INFLATE"; id = IC_SUB + SI_LEARN_INF; v = "PUMP " + String(CAL_PULSE_MS / 1000) + " S"; }
      else if (m == Mode::DEF) { l = "LEARN DEFLATE"; sh = "DEFLATE"; id = IC_SUB + SI_LEARN_DEF; v = "VALVE " + String(LEARN_DEF_MS / 1000) + " S"; }
      else { l = "BACK"; sh = "BACK"; id = IC_BACK; k = 2; }
    },
    [](const car::R& P) { listPanel(P, "LEARN TEST", nOf(learnPos, LEARN_N)); });
  push();
}
void drawLearnConf() {
  const bool def = learnSel == Mode::DEF;
  const CardBox b = cardScreen(IC_SUB + (def ? SI_LEARN_DEF : SI_LEARN_INF), def ? "LEARN DEFLATE" : "LEARN INFLATE", def ? TFT_SKYBLUE : TFT_ORANGE,
    learnArm ? (portrait() ? "PRESS: CONFIRM  hold: back" : "PRESS AGAIN: CONFIRM  hold: back") : "press: start  hold: back", learnArm ? TFT_RED : C_LGREY);
  drawLines({ {def ? "valve " + String(LEARN_DEF_MS / 1000) + " s" : "compressor " + String(CAL_PULSE_MS / 1000) + " s", F_TEXT, TFT_WHITE},
              {def ? "" : engText(engine()), F_TEXT, engColor(engine())},
              {"measure, pulse, measure", F_SMALL, C_LGREY} }, b.top, b.bot);
  push();
}
void drawLearnMsg(const String& msg) {
  const CardBox b = cardScreen(IC_ITEM + M_LEARN, "LEARN TEST", TFT_WHITE, "press: back");
  drawLines({ {msg, F_TEXT, TFT_ORANGE} }, b.top, b.bot);
  push();
}

void drawOutTest() {
  listCarousel(OUT_N, outPos, ID_OUT,
    [](int i, String& l, String& v, uint8_t& k, uint8_t& id, String& sh) {
      if (i == OUT_N - 1) { l = "BACK"; sh = "BACK"; id = IC_BACK; k = 2; return; }
      const bool valve = i == 1, on = pump.pulsing() && pump.pulseIsValve() == valve;
      l = valve ? "DEFLATE VALVE" : "COMPRESSOR"; sh = valve ? "VALVE" : "COMP";
      id = IC_SUB + (valve ? SI_VALVE : SI_COMP); k = on ? 4 : 5;
    },
    [](const car::R& P) {
      const String pt = sensor.fault() ? String("FAULT") : String(fmt(sensor.bar(settings.calA, settings.calB))) + " " + unitName();
      const String on = pump.pulsing() ? String("ON ") + String((pump.pulseLeft() + 999) / 1000) + " S" : String("");
      listPanel(P, on.length() ? on : String("OUTPUTS"), pt, sensor.fault() ? TFT_RED : TFT_GREENYELLOW,
                supply.fitted() ? String("AUX1 ") + String(supply.volts(), 1) + " V" : String("AUX1 --"));
    });
  push();
}

void drawBt() {
  if (ble::pairing()) {   // the PIN the phone asks for, with the seconds left; the remote needs no PIN (0.8.8)
    const CardBox b = cardScreen(IC_SUB + (ble::pairRemote ? SI_BIND : SI_PAIR), ble::pairRemote ? "BIND REMOTE" : "PAIR A PHONE", TFT_YELLOW,
                                 "press: cancel", 0, String(ble::pairLeftMs() / 1000) + " S");
    if (ble::pairRemote) drawLines({ {"SWITCH THE REMOTE ON", F_TEXT, TFT_WHITE, F_SMALL}, {"it binds by itself", F_SMALL, C_LGREY} }, b.top, b.bot);
    else drawLines({ {"TYPE ON THE PHONE", F_TEXT, TFT_WHITE, F_SMALL}, {String(ble::pin), F_LARGE, TFT_YELLOW} }, b.top, b.bot);
    push(); return;
  }
  listCarousel(BT_ROWS, btPos, ID_BT,
    [](int i, String& l, String& v, uint8_t& k, uint8_t& id, String& sh) {
      const bool off = !ble::on;
      switch (i) {
        case 0: l = "BT ON"; sh = "BT"; id = IC_SUB + SI_BT_ON; k = settings.bt ? 4 : 5; break;
        case 1: l = "PAIR A PHONE"; sh = "PHONE"; id = IC_SUB + SI_PAIR; k = off ? 7 : 0; break;
        case 2: l = "BIND REMOTE"; sh = "REMOTE"; id = IC_SUB + SI_BIND; k = off ? 7 : 0; break;
        case 3: { const bool arm = btForgetArm && millis() - btForgetArm < 3000;
                  l = arm ? "PRESS AGAIN" : "FORGET ALL"; sh = "FORGET"; id = IC_SUB + SI_FORGET; k = arm ? 6 : off ? 7 : 0; } break;
        default: l = "BACK"; sh = "BACK"; id = IC_BACK; k = 2; break;
      }
    },
    [](const car::R& P) {
      if (!ble::on) { listPanel(P, "BLUETOOTH", "OFF", C_GREY); return; }
      listPanel(P, "BLUETOOTH", String(ble::bonds()) + (portrait() ? "/" + String(ble::connected()) : String(" PAIRED")), TFT_WHITE,
                String(ble::connected()) + " ON LINE");
    });
  push();
}

// ---------- the screens of their own ----------
void drawEdit() {
  const bool off = editItem == M_OFFSET, omx = editItem == M_OFFMAX;
  String hint, title, val;
  if (off) {
    title = "OFFSET WHILE PUMPING"; val = offText(editIdx);
    hint = "learned now: " + (settings.c > 0 ? "c " + String(settings.c, 1) + " s" : String(settings.offset, 2) + " bar");
  } else if (omx) {   // AUTO shows what it would use now: 1.5 x learned offset + 0.1 (0.60 until learned)
    Settings a = settings; a.omAuto = true;
    title = "MAX OFFSET (SAFETY)"; val = editIdx ? String(omxVal(editIdx), 2) + " bar" : "AUTO " + String(a.offCap(), 2);
    hint = "learned offset " + String(settings.offset, 2) + (settings.learned ? " bar" : " bar (default)");
  } else {
    title = "SETTLE BEFORE MEASURE"; val = setText(editIdx);
    hint = "last auto: " + String(settings.settleLearn, 1) + " s";
  }
  const CardBox b = cardScreen(IC_ITEM + editItem, title, TFT_CYAN, "press: save  hold: back  turn: change");
  drawLines({ {val, F_LARGE, TFT_GREENYELLOW, F_MID}, {hint, F_SMALL, TFT_LIGHTGREY} }, b.top, b.bot);
  push();
}
// menu AUX1 TRIM: the AUX1 volts as shown after the trim; set them to what a multimeter reads on AUX1
void drawTrim(float shown, float trim) {
  const CardBox b = cardScreen(IC_ITEM + M_VTRIM, "AUX1: MATCH THE METER", TFT_CYAN, "press: save  hold: back  turn: 0.05 V");
  drawLines({ {String(shown, 2) + " V", F_LARGE, TFT_GREENYELLOW, F_MID}, {"trim x" + String(trim, 3), F_SMALL, TFT_LIGHTGREY} }, b.top, b.bot);
  push();
}
// menu ENGINE ON VOLTS: AUX1 at or above this = engine runs (no extra press before inflating), off again below it - 0.2 V
void drawEngV(float v) {
  const bool def = fabsf(v - ENGINE_ON_V) < 0.05f;
  const CardBox b = cardScreen(IC_ITEM + M_ENGV, "ENGINE RUNS FROM", TFT_CYAN, "press: save  hold: back  turn: 0.1 V");
  drawLines({ {String(v, 1) + " V", F_LARGE, TFT_GREENYELLOW, F_MID},
              {"OFF BELOW " + String(v - ENGINE_HYST, 1) + " V", F_SMALL, TFT_LIGHTGREY},
              {supply.fitted() ? "AUX1 NOW " + String(supply.volts(), 1) + " V" : (def ? String("= DEFAULT") : "DEFAULT " + String(ENGINE_ON_V, 1) + ": PRESS 1 S"), F_SMALL, C_LGREY} }, b.top, b.bot);
  push();
}
// menu PRESETS, one preset: its scene and name, the value being set, the factory value; the tyre size in the corner
void drawPresetEdit() {
  const float def = settings.presetFactory(presetIdx);
  const bool isDef = fabsf(presetEdit - def) < 0.005f;
  const CardBox b = cardScreen(presetIdx, PRESETS[presetIdx].name, TFT_CYAN,
                               settings.psi ? "press: save  hold: back  turn: 1 psi" : "press: save  hold: back  turn: 0.1", 0, portrait() ? "" : TYRES[settings.tyre].name);
  drawLines({ {String(fmt(presetEdit)) + " " + unitName(), F_LARGE, TFT_GREENYELLOW, F_MID},
              {isDef ? String("= DEFAULT") : String("DEFAULT ") + fmt(def) + ": PRESS 1 S", F_SMALL, TFT_LIGHTGREY},
              {portrait() ? String("TYRE ") + TYRES[settings.tyre].name : String(""), F_SMALL, C_LGREY} }, b.top, b.bot);
  push();
}

void drawCal() {
  const int i = cal.index();
  const bool live = cal.state() != CState::DONE && cal.state() != CState::FAILED;
  const String t = live ? mmss(cal.totalMs()) : String("");
  const String n = "CALIBRATE " + String(i + 1) + "/4";
  const uint8_t icn = IC_ITEM + M_CAL;
  switch (cal.state()) {
    case CState::ZERO_WAIT: {
      // the next press starts the compressor: same engine line and confirmation as LEARN INFLATE (ENGINE CONFIRM)
      const CardBox b = cardScreen(icn, "CALIBRATE 1/4", TFT_WHITE,
        calEngArm ? (portrait() ? "PRESS: CONFIRM  hold: abort" : "PRESS AGAIN: CONFIRM  hold: abort") : "press: next  hold: abort", calEngArm ? TFT_RED : C_LGREY, t);
      drawLines({ {"hose open to air", F_TEXT, TFT_WHITE}, {engText(engine()), F_TEXT, engColor(engine())} }, b.top, b.bot);
    } break;
    case CState::PUMPING: {
      const CardBox b = cardScreen(icn, n, TFT_WHITE, "press: abort", 0, t);
      drawLines({ {"pumping to ~" + String(cal.points[i], 0), F_TEXT, TFT_WHITE}, {mmss(cal.phaseMs()), F_LARGE, TFT_ORANGE, F_MID} }, b.top, b.bot);
    } break;
    case CState::SETTLING: {
      const uint32_t e = cal.phaseMs(), L = Calibration::SETTLE_TOTAL_MS;
      const CardBox b = cardScreen(icn, n, TFT_WHITE, "press: abort", 0, t);
      drawLines({ {"settling", F_TEXT, TFT_WHITE}, {String((e >= L ? 0 : L - e) / 1000.0f, 1), F_DIGIT, TFT_CYAN} }, b.top, b.bot);
    } break;
    case CState::ENTER: {
      const CardBox b = cardScreen(icn, n, TFT_WHITE, "turn + press: next  hold: abort", 0, t);
      drawLines({ {"gauge shows?", F_TEXT, TFT_WHITE}, {String(cal.entry(), 2), F_DIGIT, TFT_GREENYELLOW} }, b.top, b.bot);
    } break;
    case CState::DONE: {   // plain words: how wrong the sensor was, and how good the result is
      const float pct = (settings.calA - 1.0f) * 100.0f;   // a > 1: sensor read low
      const float z = -settings.calB;                       // b < 0: sensor read high at zero
      const CardBox b = cardScreen(icn, "CALIBRATION SAVED", TFT_GREEN, "press: back");
      drawLines({ {fabsf(pct) < 0.2f ? "Sensor slope: exact" : "Sensor reads " + String(fabsf(pct), 1) + "% " + (pct > 0 ? "low" : "high"), F_TEXT, TFT_WHITE, F_SMALL},
                  {fabsf(z) < 0.01f ? "Zero: exact" : "Zero: " + String(fabsf(z), 2) + " bar " + (z > 0 ? "high" : "low"), F_TEXT, TFT_WHITE, F_SMALL},
                  {"Accuracy +/-" + String(cal.fitErr(), 2) + " bar", F_TEXT, TFT_WHITE, F_SMALL} }, b.top, b.bot);
    } break;
    case CState::FAILED: {
      const CardBox b = cardScreen(icn, "CALIBRATION FAILED", TFT_RED, "press: back");
      drawLines({ {"old calibration kept", F_SMALL, TFT_LIGHTGREY} }, b.top, b.bot);
    } break;
    default: break;
  }
  push();
}

extern bool otaRemote, rupdPhone;
// 1.1.0: UPDATE FROM REMOTE: asking the remote (it reads the one-time key and compares versions), or why not
void drawRupd(const String& msg) {
  const CardBox b = cardScreen(IC_ITEM + M_RUPDATE, rupdPhone ? "UPDATE FROM PHONE" : "UPDATE FROM REMOTE", TFT_CYAN, msg.length() ? "press: back" : "hold: cancel");
  if (msg.length()) drawLines({ {msg, F_TEXT, TFT_ORANGE, F_SMALL}, {"THIS UNIT " FW_VERSION, F_SMALL, C_LGREY} }, b.top, b.bot);
  else drawLines({ {rupdPhone ? "WAITING FOR THE PHONE" : "ASKING THE REMOTE", F_TEXT, TFT_WHITE, F_SMALL}, {"THIS UNIT " FW_VERSION, F_SMALL, C_LGREY} }, b.top, b.bot);
  push();
}
void drawOta() {
  if (otaRemote) {   // the remote uploads into this unit's access point: no password on the screen, the progress
    const CardBox b = cardScreen(IC_ITEM + M_RUPDATE, rupdPhone ? "UPDATING FROM PHONE" : "UPDATING FROM REMOTE", TFT_CYAN, "hold: cancel");
    const size_t kb = ota.progress() / 1024;
    drawLines({ {kb ? String(kb) + " kB" : String(rupdPhone ? "WAITING FOR THE PHONE" : "WAITING FOR THE REMOTE"), F_MID, TFT_GREENYELLOW, F_TEXT},
                {"outputs off, do not switch off", F_SMALL, C_LGREY, &fonts::Font2} }, b.top, b.bot);
    push(); return;
  }
  const CardBox b = cardScreen(IC_ITEM + M_UPDATE, "UPDATE MODE", TFT_CYAN, "hold: exit");
  drawLines({ {"WiFi " OTA_SSID, F_TEXT, TFT_WHITE, F_SMALL},
              {String("pass ") + settings.wifiPass, F_TEXT, TFT_WHITE, F_SMALL},
              {"192.168.4.1  (log: /log)", F_SMALL, TFT_WHITE, &fonts::Font2},
              {ota.progress() ? String(ota.progress() / 1024) + " kB received" : "", F_SMALL, TFT_LIGHTGREY} }, b.top, b.bot);
  push();
}

// the learned values in the 16 px font, five lines; no hint card (any press goes back), so they have the room
void drawVersion() {
  const CardBox b = cardScreen(IC_ITEM + M_VERSION, "WRANGLER AIR " FW_VERSION, TFT_WHITE, "");
  const Font f = &fonts::Font2;
  drawLines({ {"off " + String(settings.offset, 2) + "  c " + String(settings.c, 1) + (settings.offAuto ? " AUTO" : " MAN") + "  max " + String(settings.offCap(), 2), f, TFT_LIGHTGREY},
              {"rate " + String(settings.rate, 3) + "  top " + String(settings.kTop, 3) + "  bias " + String(settings.bias, 2), f, TFT_LIGHTGREY},
              {"dev " + String(settings.dev, 2) + "  settle " + String(settings.settleLearn, 1) + "s  starts " + String(pump.starts()), f, TFT_LIGHTGREY},
              {String(TYRES[settings.tyre].name) + "  air " + String(settings.airL(), 0) + " L", f, TFT_LIGHTGREY},
              {String(settings.learned ? "learned" : "not learned yet") + (DEFLATE ? "  tauD " + String(settings.tauD, 0) + "s " + (settings.learnedD ? "learned" : "model") : String("")), f, TFT_LIGHTGREY} }, b.top, b.bot);
  push();
}

void drawHours(bool confirm) {
  const uint32_t svc = settings.cmpSec - settings.svcSec;
  if (!confirm) {
    const CardBox b = cardScreen(IC_ITEM + M_HOURS, "HOURS", TFT_CYAN, "press: back  hold: filters cleaned");
    drawLines({ {String("compressor total ") + hmm(settings.cmpSec), F_TEXT, TFT_WHITE, F_SMALL},
                {String("since cleaning ") + hmm(svc), F_TEXT, filtersDue() ? TFT_ORANGE : TFT_WHITE, F_SMALL},
                {DEFLATE ? String("valve ") + hmm(settings.ventSec) : "", F_TEXT, TFT_WHITE, F_SMALL} }, b.top, b.bot);
  } else {
    const CardBox b = cardScreen(IC_ITEM + M_HOURS, "FILTERS CLEANED?", TFT_ORANGE, "hold 2 s: reset service  press: back");
    drawLines({ {String("since service ") + hmm(svc), F_TEXT, TFT_WHITE, F_SMALL} }, b.top, b.bot);
  }
  push();
}

// pressure first, then the sensor's output voltage, the raw reading and the AUX1 supply; no hint card (any press: back)
void drawSensor() {
  const float vs = sensor.vG1() * DIVIDER;
  const CardBox b = cardScreen(IC_ITEM + M_SENSOR, "PRESSURE SENSOR", TFT_CYAN, "");
  drawLines({ {sensor.fault() ? String("OUT OF RANGE") : String(fmt(sensor.bar(settings.calA, settings.calB))) + " " + unitName(), F_MID, sensor.fault() ? TFT_RED : TFT_GREENYELLOW},
              {"sensor output " + String(vs, 2) + " V", F_SMALL, TFT_WHITE, &fonts::Font2},
              {"before calibration " + String(sensor.rawBar(), 2) + " bar", F_SMALL, C_LGREY, &fonts::Font2},
              {supply.fitted() ? "AUX1 " + String(supply.volts(), 1) + " V" + (supply.engineOn() ? ", engine on" : ", engine off") : String("AUX1: no reading"), F_SMALL, C_LGREY, &fonts::Font2} }, b.top, b.bot);
  push();
}

// menu WIFI PASSWORD: 8 characters, the one being changed underlined
void drawWifiPass(const char* pass, int pos) {
  const CardBox b = cardScreen(IC_ITEM + M_WIFIPASS, "WIFI PASSWORD", TFT_CYAN, "press: next  hold: back  turn: char", 0, String(pos + 1) + "/8");
  const int y = (b.top + b.bot) / 2 - 4;
  textAt(pass, W() / 2, y, F_MID, TFT_GREENYELLOW, middle_center);
  canvas.setFont(F_MID);
  const int tw = canvas.textWidth(pass), cw = max(1, (int)canvas.textWidth("A"));
  dlFillRect((W() - tw) / 2 + pos * cw, y + 13, cw, 3, TFT_CYAN);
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
