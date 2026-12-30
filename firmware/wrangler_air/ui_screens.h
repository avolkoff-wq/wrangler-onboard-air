// Screen drawing functions extracted from wrangler_air.ino
// Header-only: included once from the .ino after shared state is declared.
#pragma once
#include <M5Unified.h>
#include "config.h"
#include "storage.h"
#include "sensor.h"
#include "pump.h"
#include "calibration.h"
#include "ota.h"
#include "input.h"
#include "ui_draw.h"
#include "ble.h"

extern M5Canvas canvas;
extern Settings settings;
extern Sensor sensor;
extern Supply supply;
extern Pump pump;
extern Calibration cal;
extern Ota ota;
extern bool iconDim;
extern int hintTop;
extern bool noAir;
extern bool armed;
extern uint8_t armStage;
extern uint32_t armT;
extern float customEdit;
extern int customStep;
extern uint8_t customWheels;
extern int menuPos;
extern int editItem, editIdx;
extern uint32_t resetArm;
extern int learnPos;
extern Mode learnSel;
extern bool learnArm;
extern bool calEngArm;
extern String learnMsg;
extern int outPos;
extern Screen screen;
extern int btPos;
extern uint32_t btForgetArm;
extern int presetIdx;
extern float presetEdit;
extern uint32_t presetResetArm;
extern const char* const MENU[];
extern const int MENU_N;
// menu groups: menuGroup, menuLen(), menuEntry(), GROUPS are defined in the .ino before this header
extern const int OFF_N;
extern const int OMX_N;
extern const int SET_N;

IdleDir idleDir(float bar);
Eng engine();
const char* engText(Eng e);
uint16_t engColor(Eng e);
bool filtersDue();
int offIdx();
int omxIdx();
float omxVal(int i);
int setIdx();
Mode learnItem(int i);
void push();
void drawCarousel();

// timing constants used by idle / hold UI (kept here so screens compile standalone of .ino order)
#ifndef UI_ARM_MS
#define UI_ARM_MS 6000   // 0.7.4, owner: 3 s was too short to read NO VOLTAGE / PRESS AGAIN and press
constexpr uint32_t ARM_MS = UI_ARM_MS;
constexpr uint32_t HOLD_SHOW_MS = 300;
#endif

#ifndef LEARN_N
#define LEARN_N (DEFLATE ? 3 : 2)
#endif
#ifndef OUT_N
#define OUT_N (DEFLATE ? 3 : 2)
#endif

void drawHoldBar() {
  const uint32_t h = input::heldMs();
  if (h < HOLD_SHOW_MS) return;
  const float f = constrain((float)(h - HOLD_SHOW_MS) / (input::BTN_LONG_MS - HOLD_SHOW_MS), 0.0f, 1.0f);
  const int top = min(hintTop, H() - 20);
  dlFillRect(0, top, W(), H() - top, TFT_BLACK);
  textAt("HOLD FOR MENU", W() / 2, H() - 19, &fonts::Font2, TFT_WHITE, top_center);
  dlFillRect(0, H() - 3, (int)(W() * f), 3, TFT_WHITE);
}

// idle screen and the CUSTOM value screen (edit = true): icon, big target value, unit, preset name and, below a
// coloured rule, the live pressure and what a start would do (spec: ui/screens/screen_mockup_idle_direction.py)
void drawIdle(bool edit) {
  dlClear(TFT_BLACK);
  const int p = settings.preset;
  const float bar = edit ? customEdit : settings.target;
  const bool low = bar < TARGET_LOW_WARN;
  const float now = sensor.bar(settings.calA, settings.calB);
  const IdleDir dir = idleDir(bar);
  const bool dead = dir == D_DEAD && !edit;
  const char* word = dir == D_UP ? "INFLATE" : dir == D_DOWN ? "DEFLATE" : dir == D_OK ? "= OK" : "ABOVE";
  const uint16_t dc = dir == D_UP ? TFT_ORANGE : dir == D_DOWN ? TFT_SKYBLUE : dir == D_OK ? rgb(0, 220, 0) : C_GREY;
  const uint16_t dim = rgb(55, 55, 55);
  // 0.7.1, owner: with no pressure (CONNECT SYSTEM) the icon, the target and the name keep their colours, only the reading is grey
  const uint16_t numc = edit ? TFT_CYAN : TFT_GREENYELLOW;
  const uint16_t namec = edit ? TFT_CYAN : low ? TFT_ORANGE : TFT_WHITE;
  const uint16_t unitc = C_LGREY;
  const bool wsel = edit && customStep == 1;                              // CUSTOM, second step: wheel count
  const uint8_t nw = edit ? customWheels : settings.wheels;
  const String name = String(PRESETS[p].name) + (p == P_CUSTOM && (nw < 4 || wsel) ? (portrait() ? " x" + String(nw) : "  " + String(nw) + (nw == 1 ? " WHEEL" : " WHEELS")) : ""),
               nowT = String("actual ") + fmt(max(0.0f, now));
  const String valS = wsel ? String(nw) : String(fmt(bar)), unitS = wsel ? (nw == 1 ? "wheel" : "wheels") : unitName();
  // "now x.x", triangle, word; one line centred at y, or two lines (portrait)
  auto dirLine = [&](int y, bool twoLines, bool second = true) {
    canvas.setFont(F_TEXT);
    const bool tri = dir == D_UP || dir == D_DOWN;
    const int th = 11, tw = 12, gap = 6;
    const int w1 = canvas.textWidth(nowT), w2 = canvas.textWidth(word) + (tri ? tw + 4 : 0);
    auto part2 = [&](int x, int yy) {   // triangle + word from x
      if (tri) {
        const int cy = yy + canvas.fontHeight() / 2 - 1;
        dlArrow(x, cy - th / 2, tw, 2 * (th / 2), dir == D_UP, dc);
        x += tw + 4;
      }
      textAt(word, x, yy, F_TEXT, dc, top_left);
    };
    if (!twoLines) {
      const int x = (W() - (w1 + gap + w2)) / 2;
      textAt(nowT, x, y, F_TEXT, dc, top_left); part2(x + w1 + gap, y);
    } else {
      textAt(nowT, W() / 2, y, F_TEXT, dc, top_center); if (second) part2((W() - w2) / 2, y + 17);
    }
  };
  const bool hint = dir == D_UP || dir == D_DOWN;                      // "press to start" only when a start would do something
  auto idleHint = [&]() {
    if (edit) { drawHint(wsel ? "press: OK  hold: back  turn: wheels" : "press: next  hold: cancel  turn: 0.1"); return; }
    if (armed && !dead) {   // ARMED: white hint, a bar running out over ARM_MS under it
      drawHint(armStage == 2 ? (portrait() ? "PRESS: CONFIRM  turn: cancel" : "PRESS AGAIN: CONFIRM  turn: cancel") : "PRESS AGAIN: START  turn: cancel", armStage == 2 ? TFT_RED : TFT_WHITE, H() - 4);
      const float left = 1.0f - constrain((float)(millis() - armT) / ARM_MS, 0.0f, 1.0f);
      dlFillRect(20, H() - 3, (int)((W() - 40) * left), 3, TFT_WHITE);
      return;
    }
    // portrait has no free row: the filter note takes the hint line every other 1.5 s
    if (portrait() && filtersDue() && (millis() / 1500) % 2) { drawHint("CLEAN FILTERS", TFT_ORANGE); return; }
    drawHint(hint && !dead ? "press: start  hold: menu  turn: mode" : "hold: menu  turn: mode");
  };
  iconDim = false;
  if (!portrait()) {
    drawPresetIcon(p, 6, 6, 104);
    iconDim = false;
    bigValue(valS, false, W() - 8, 2, numc, 1);
    textAt(unitS, W() - 8, 56, F_TEXT, unitc, top_right);
    if (!edit && filtersDue()) {   // small, not blocking: left of the unit, right of the icon
      canvas.setFont(F_TEXT); const int uw = canvas.textWidth(unitName());
      textAt("CLEAN FILTERS", W() - 8 - uw - 6, 58, &fonts::Font2, TFT_ORANGE, top_right);
    }
    textAt(name + (low && !edit ? "  LOW" : ""), W() / 2, 72, F_MID, namec, top_center, F_TEXT, W() - 8);
    if (!edit) {
      dlFillRect(10, 94, W() - 20, 2, dead ? dim : dc);
      if (dead) textAt("CONNECT SYSTEM", W() / 2, 99, F_TEXT, C_LGREY, top_center);
      else if (armed && dir == D_UP && *engText(engine()))                  // compressor ahead: engine off / unknown
        textAt(engText(engine()), W() / 2, 99, F_TEXT, engColor(engine()), top_center);
      else dirLine(99, false);
    }
    idleHint();
  } else {
    drawPresetIcon(p, 6, !strcmp(PRESETS[p].name, "ROCK") ? 14 : 8, 123);   // tilted ROCK SUV would touch the top edge
    iconDim = false;
    textAt(name, W() / 2, 84, F_MID, namec, top_center, F_TEXT, W() - 6);
    bigValue(valS, false, W() / 2, 100, numc, 0);
    textAt(unitS + (low && !edit ? "  LOW" : ""), W() / 2, 150, F_TEXT, low && !edit && !dead ? TFT_ORANGE : unitc, top_center);
    if (!edit) {
      dlFillRect(10, 169, W() - 20, 2, dead ? dim : dc);
      if (dead) {
        textAt("CONNECT", W() / 2, 173, F_TEXT, C_LGREY, top_center);
        textAt("SYSTEM", W() / 2, 190, F_TEXT, C_LGREY, top_center);
      } else if (armed && dir == D_UP && *engText(engine())) {   // compressor ahead: engine off / unknown
        dirLine(173, true, false);   // 0.7.7: the engine line takes the place of the direction word (was painted over it)
        textAt(engText(engine()), W() / 2, 190, F_TEXT, engColor(engine()), top_center);
      } else dirLine(173, true);
    }
    idleHint();
  }
  if (!edit) drawHoldBar();
  push();
}

// result of a menu LEARN test
void drawLearnResult() {
  dlClear(TFT_BLACK);
  const bool def = pump.testMode() == Mode::DEF;
  if (pump.testOk())
    drawLines({ {def ? "LEARN DEFLATE OK" : "LEARN INFLATE OK", F_TEXT, TFT_GREEN},
                {def ? String(pump.testResult(), 0) : String(pump.testResult(), 3), F_DIGIT, TFT_GREENYELLOW},
                {def ? "tau, s" : "rate, bar/s", F_TEXT, C_LGREY} }, 0, H() - 18);
  else
    drawLines({ {def ? "LEARN DEFLATE" : "LEARN INFLATE", F_TEXT, TFT_ORANGE}, {"NO RESULT", F_MID, TFT_ORANGE},
                {String("before ") + fmt(pump.testBefore()) + String("  after ") + fmt(pump.staticBar()), F_SMALL, C_LGREY} }, 0, H() - 18);
  drawHint("press: back");
  push();
}

// 0.8.3, owner 10.12: every error is a full screen with what happened and what to do (spec ui/screens/error_screens_mockup.py).
// Red = stop, something is broken or unsafe; amber = watch out, fix the hoses / engine and start again.
struct ErrInfo { const char* title; const char* text; bool red; };
ErrInfo errInfo(PErr e) {
  switch (e) {
    case PErr::NO_HOSE:   return {"CONNECT HOSES", "Air only in the manifold, no wheels on the line. Compressor not started.", false};
    case PErr::HOSE_OFF:  return {"HOSE OFF?", "Pressure fell while pumping. Check hoses and chucks.", false};
    case PErr::WHEEL_OFF: return {"WHEEL OFF?", "Line fills faster than at the start. A chuck came off a valve.", false};
    case PErr::VENT_FAST: return {"VENT TOO FAST", "Air leaves faster than learned. Check hoses and chucks.", false};
    case PErr::LEAK:      return {"NO RISE", "No rise in 60 s. Leak or compressor not running.", false};
    case PErr::LOW_V:     return {"LOW VOLTAGE", "Below 11.5 V while pumping. Start the engine, then retry.", false};
    case PErr::TIMEOUT:   return {"TIMEOUT", "Run took longer than 8 min. Check hoses and the compressor.", false};
    case PErr::LOW_P:     return {"PUMP UP FIRST", "Learn deflate needs at least 1.5 bar on the line.", false};
    case PErr::PUMP_ON:   return {"COMPRESSOR ON", "Runs without the controller. AUX2 on? Else a relay is stuck.", true};
    case PErr::OVER:      return {"OVER 3.0 BAR", "Line above the cap. Compressor stopped, check the target.", true};
    case PErr::SENSOR:    return {"SENSOR", "No signal from the pressure sensor. Check the sensor cable.", true};
    case PErr::VALVE:     return {"VALVE OPEN", "Pressure falls with the valve shut. Valve stuck or leaking.", true};
    default:              return {"ERROR", "", true};
  }
}
void drawError() {
  const ErrInfo ei = errInfo(pump.error());
  const uint16_t bg = ei.red ? rgb(210, 20, 20) : rgb(255, 150, 0), fg = ei.red ? TFT_WHITE : TFT_BLACK;
  dlClear(bg);
  const int maxW = W() - 6;
  int y = portrait() ? 14 : 6;
  // warning triangle with "!"
  dlArrow(W() / 2 - 13, y, 26, 22, true, fg);
  textAt("!", W() / 2, y + 7, F_TEXT, bg, top_center);
  y += 28;
  // title: 12 pt bold, else 9 pt bold; portrait may split it into words, one per line
  String tl[3]; int nt = 1; tl[0] = ei.title; Font tf = F_MID;
  canvas.setFont(F_MID);
  if (canvas.textWidth(ei.title) > maxW) {
    nt = wrapText(ei.title, maxW, tl, 3);
    bool fit = true; for (int q = 0; q < nt; q++) fit = fit && canvas.textWidth(tl[q]) <= maxW;
    if (!fit || (!portrait() && nt > 1)) { tf = F_TEXT; canvas.setFont(F_TEXT); nt = wrapText(ei.title, maxW, tl, 3); }
  }
  canvas.setFont(tf); const int th = canvas.fontHeight();
  for (int q = 0; q < nt; q++) { textAt(tl[q], W() / 2, y, tf, fg, top_center); y += th + 2; }
  y += portrait() ? 12 : 4;
  // explanation, wrapped to the width, regular 9 pt
  canvas.setFont(F_SMALL);
  String ln[8]; const int n = wrapText(ei.text, maxW, ln, 8);
  for (int q = 0; q < n; q++) { textAt(ln[q], W() / 2, y, F_SMALL, fg, top_center); y += 17; }
  // hint bar
  dlFillRect(0, H() - 18, W(), 18, TFT_BLACK);
  drawHint("press: OK", TFT_WHITE);
  push();
}

// PURGE (0.8.4, owner): the position after CUSTOM. Live line pressure in the big digits; blue while the knob holds the
// valve open, with the seconds left of the PURGE_MAX_MS cap.
void drawPurge() {
  const bool open = purgeOpen && pump.valveOpen();
  const uint16_t bg = open ? rgb(0, 40, 90) : TFT_BLACK;
  dlClear(bg);
  const String val = sensor.fault() ? String("--") : String(fmt(max(0.0f, sensor.bar(settings.calA, settings.calB))));
  const uint16_t vc = open ? TFT_SKYBLUE : TFT_GREENYELLOW, rule = open ? TFT_SKYBLUE : rgb(55, 55, 55);
  const String left = String((pump.pulseLeft() + 999) / 1000) + "s";
  if (!portrait()) {
    drawPurgeIcon(6, 4, 104, open, bg);                       // laid out like a preset (drawIdle)
    textAt("PURGE", W() / 2, 72, F_MID, TFT_WHITE, top_center);
    bigValue(val, false, W() - 8, 2, vc, 1);
    textAt(unitName(), W() - 8, 56, F_TEXT, C_LGREY, top_right);
    dlFillRect(10, 94, W() - 20, 2, rule);
    textAt(open ? String("VALVE OPEN  ") + left : purgeSpent ? String("RELEASE THE KNOB") : String("VALVE CLOSED"), W() / 2, 99, F_TEXT, open ? TFT_SKYBLUE : C_LGREY, top_center);
  } else {
    drawPurgeIcon(6, 4, 123, open, bg);
    textAt("PURGE", W() / 2, 80, F_MID, TFT_WHITE, top_center);
    bigValue(val, false, W() / 2, 100, vc, 0);
    textAt(unitName(), W() / 2, 150, F_TEXT, C_LGREY, top_center);
    dlFillRect(10, 169, W() - 20, 2, rule);
    textAt(open ? "VALVE OPEN" : purgeSpent ? "RELEASE" : "VALVE", W() / 2, 173, F_TEXT, open ? TFT_SKYBLUE : C_LGREY, top_center);
    textAt(open ? left : purgeSpent ? String("THE KNOB") : String("CLOSED"), W() / 2, 190, F_TEXT, open ? TFT_SKYBLUE : C_LGREY, top_center);
  }
  drawHint(open ? "release: close valve" : "hold: open valve  turn: mode", open ? TFT_WHITE : 0);
  push();
}

void drawMain() {
  const PState st = pump.state();
  if (st == PState::IDLE) { drawCarousel(); return; }   // 0.9.0: the modes as a carousel (ui_carousel.h)
  if (st == PState::ERROR) { drawError(); return; }
  const bool test = pump.testMode() != Mode::NONE;
  if (test && st == PState::DONE) { drawLearnResult(); return; }
  // background by phase: compressor pumping = dark amber, valve venting = dark blue, pauses and results = black
  dlClear(pump.compressorOn() ? rgb(90, 38, 0) : pump.valveOpen() ? rgb(0, 40, 90) : TFT_BLACK);
  const bool est = pump.estimating();
  // after an error always the live line pressure: what the tyres hold right now (stuck valve, air from AUX2, leak)
  const float cur = est ? pump.estimate() : (pump.mode() == Mode::NONE || st == PState::ERROR ? sensor.bar(settings.calA, settings.calB) : pump.staticBar());
  const String tm = phaseTimer(pump.phaseMs(), pump.phaseLenMs());
  const String pause = String(pump.pauseLeftMs() / 1000.0f, 1) + "s";
  String line; uint16_t col = TFT_WHITE;
  switch (st) {
    case PState::PROBE:     line = "CHECKING HOSES"; col = TFT_SKYBLUE; break;
    case PState::SETTLE:    line = "SETTLING " + pause; col = TFT_CYAN; break;
    case PState::MEASURE:   line = "MEASURING " + pause; col = TFT_CYAN; break;
    case PState::CAL_PULSE: line = String(test ? "LEARN " : "LEARNING ") + tm; col = TFT_ORANGE; break;
    case PState::MAIN:      line = String("PUMP ") + tm; col = TFT_ORANGE; break;
    case PState::TOPUP:     line = String("TOP-UP ") + tm; col = TFT_ORANGE; break;
    case PState::VENT:      line = String(test ? "LEARN " : "VENT ") + tm; col = TFT_SKYBLUE; break;
    case PState::DONE:
      if (pump.offTarget()) { line = String("OFF TARGET ") + fmt(pump.staticBar()); col = TFT_ORANGE; break; }
      line = pump.inBand() ? "OK, WITHIN 0.1" : String("DONE ") + fmt(pump.staticBar()) + (portrait() ? String("") : String("  ") + mmss(pump.runMs()))   /* portrait: the run time is in the top row */; col = TFT_GREEN; break;
    case PState::ERROR:
      col = TFT_RED;
      switch (pump.error()) {
        case PErr::SENSOR:  line = "ERR SENSOR"; break;
        case PErr::OVER:    line = "ERR OVER 3.0 BAR"; break;
        case PErr::LEAK:    line = "ERR NO RISE: LEAK?"; break;
        case PErr::TIMEOUT: line = "ERR TIMEOUT"; break;
        case PErr::LOW_P:   line = String("PUMP UP TO ") + fmt(LEARN_DEF_MIN_BAR) + " FIRST"; break;
        case PErr::LOW_V:   line = "ERR LOW VOLTAGE"; break;
        case PErr::VALVE:   line = "ERR VALVE OPEN"; break;
        case PErr::PUMP_ON: line = "NO SIGNAL, PRESSURE RISING"; break;   // the controller keeps the compressor off, yet air comes
        default:            line = "ERR"; break;
      }
      break;
    default: break;
  }
  const String mode = pump.mode() == Mode::DEF ? "DEF " : pump.mode() == Mode::INF ? "INF " : "";
  const String counts = "starts " + String(pump.starts()) + (DEFLATE ? "  vents " + String(pump.vents()) : "");
  const String val = sensor.fault() ? String("--.-") : String(fmt(max(0.0f, cur)));
  const uint16_t valc = sensor.fault() ? TFT_RED : TFT_GREENYELLOW;
  int y, x0, x1;
  if (!portrait()) {
    textAt((DEFLATE ? mode : String("")) + mmss(pump.runMs()) + "  " + counts, 4, 2, F_SMALL, C_LGREY, top_left);
    drawPresetIcon(settings.preset, 6, 22, 64);
    bigValue(val, est, W() - 10, 16, valc, 1);
    y = 72; x0 = 10; x1 = W() - 10;
  } else {
    textAt((DEFLATE ? mode : String("")) + mmss(pump.runMs()), 4, 2, F_SMALL, C_LGREY, top_left);
    drawPresetIcon(settings.preset, 22, 22, 90);
    bigValue(val, est, W() / 2, 82, valc, 0);
    y = 146; x0 = 8; x1 = W() - 8;
  }
  // progress bar p0 -> target (LEARN test: time of the pulse), coloured by what is happening now
  const bool known = pump.mode() != Mode::NONE;
  const float p0 = pump.p0(), span = settings.target - p0;
  const bool pulse = test && (st == PState::CAL_PULSE || st == PState::VENT);
  float f = !known ? 0 : fabsf(span) < 0.01f ? 1.0f : constrain((cur - p0) / span, 0.0f, 1.0f);
  if (test) f = pulse ? constrain((float)pump.phaseMs() / max(1UL, (unsigned long)pump.phaseLenMs()), 0.0f, 1.0f)
                     : (pump.starts() + pump.vents() > 0 ? 1.0f : 0.0f);            // before the pulse 0, after it full
  const uint16_t bc = pump.compressorOn() ? TFT_ORANGE : pump.valveOpen() ? TFT_SKYBLUE : (st == PState::DONE ? TFT_GREEN : TFT_CYAN);
  dlFillRect(x0, y, x1 - x0 + 1, 13, TFT_BLACK);              // bar inside stays black so the fill reads
  dlDrawRect(x0, y, x1 - x0 + 1, 13, C_GREY);
  if (known) dlFillRect(x0 + 2, y + 2, (int)((x1 - x0 - 4) * f) + 1, 9, bc);
  if (test) {
    textAt("0 s", x0, y + 14, F_SMALL, C_GREY, top_left);
    textAt(String((pump.testMode() == Mode::DEF ? LEARN_DEF_MS : CAL_PULSE_MS) / 1000) + " s", x1, y + 14, F_SMALL, C_GREY, top_right);
  } else {
    if (known) textAt(fmt(p0), x0, y + 14, F_SMALL, C_GREY, top_left);
    textAt(fmt(settings.target), x1, y + 14, F_SMALL, C_GREY, top_right);
  }
  // status line: 6 px free at each side (0.6.2, bench: the green DONE line touched the screen edges), else the small font
  if (!portrait()) textAt(line, W() / 2, 101, F_TEXT, col, top_center, F_SMALL, W() - 12);
  else {
    // portrait is 135 px wide (0.6.2, bench: DONE 2.29  0:47 ran off both edges even in the small font): one line in
    // the bold or the small font if it fits, else two small lines split at the space nearest the middle, and the
    // starts / vents line gives its row away
    const int maxW = W() - 12;
    canvas.setFont(F_TEXT); const bool fitB = canvas.textWidth(line) <= maxW;
    canvas.setFont(F_SMALL); const bool fitS = canvas.textWidth(line) <= maxW;
    int cut = -1;
    if (!fitB && !fitS) {
      const int mid = line.length() / 2;
      for (int k = 0; k < (int)line.length(); k++) if (line[k] == ' ' && (cut < 0 || abs(k - mid) < abs(cut - mid))) cut = k;
    }
    if (cut > 0) {
      String l1 = line.substring(0, cut), l2 = line.substring(cut + 1); l1.trim(); l2.trim();
      textAt(l1, W() / 2, 176, F_SMALL, col, top_center);
      textAt(l2, W() / 2, 194, F_SMALL, col, top_center);
    } else {
      textAt(line, W() / 2, 178, fitB ? F_TEXT : F_SMALL, col, top_center);
      textAt(counts, W() / 2, 198, F_SMALL, C_GREY, top_center);
    }
  }
  if (pump.state() == PState::ERROR && pump.error() == PErr::PUMP_ON) drawHint("AUX2 ON? ELSE A RELAY IS STUCK  press: back", TFT_RED);
  else drawHint(pump.busy() ? "press: STOP" : "press: back");
  if (pump.compressorOn()) dlFillCircle(W() - 10, 10, 6, TFT_ORANGE);
  if (pump.valveOpen())    dlFillCircle(W() - 10, 10, 6, TFT_SKYBLUE);
  push();
}

// a group's title; PRESETS names the tyre size its values belong to
String groupTitle(int g) {
  String t = GROUPS[g].name;
  if (GROUPS[g].items[0] == M_P0) t += String(" ") + TYRES[settings.tyre].name;
  return t;
}

// one menu row as data (0.7.3): the DinMeter draws it, the phone gets it as a list (menuBlob below).
// kind: 0 action, 1 group, 2 back, 3 exit, 4 switch on, 5 switch off, 6 waiting for the second press (red)
void menuRow(int pos, String& label, String& value, uint8_t& kind) {
  const int i = menuEntry(pos);
  value = ""; kind = 0;
  if (i == -1) { label = "BACK"; kind = 2; return; }
  if (i <= -2) { label = GROUPS[-2 - i].name; kind = 1; return; }
  label = MENU[i];
  if (i == M_EXIT) kind = 3;
  if (i == M_UNITS)  value = unitName();
  if (i == M_TYRE)   value = TYRES[settings.tyre].name;
  if (i == M_OFFSET) value = offText(offIdx());
  if (i == M_OFFMAX) value = String(settings.omAuto ? "AUTO " : "") + String(settings.offCap(), 2);
  if (i == M_SETTLE) value = setText(setIdx());
  if (i == M_SCREEN) value = rotName(settings.rot);
  if (i == M_ROFF && ble::remoteSound() < 0) value = "NO REMOTE";
  if (i == M_RSOUND) { const int r = ble::remoteSound(); if (r < 0) value = "NO REMOTE"; else kind = r ? 4 : 5; }
  if (i == M_SOUND)  value = settings.snd == 1 ? "OFF" : settings.snd == 2 ? "MUTE ON BT" : "ON";
  if (i == M_ENGV)   value = String(settings.engV, 1) + " V";
  if (i == M_DEMO || i == M_VALVE || i == M_VCHECK || i == M_ECONF || i == M_WDOG || i == M_VSTUCK || i == M_PSTUCK || i == M_HOSECHK || i == M_RUNCHK) {
    const bool on = i == M_DEMO ? g_demo : i == M_VALVE ? settings.valve : i == M_VCHECK ? settings.vcheck : i == M_WDOG ? settings.wdog : i == M_VSTUCK ? settings.vchk2 : i == M_PSTUCK ? settings.pchk : i == M_HOSECHK ? settings.hosechk : i == M_RUNCHK ? settings.runchk : settings.econfirm;
    kind = on ? 4 : 5;
  }
  if (i == M_RESET && resetArm && millis() - resetArm < 3000) { label = "PRESS AGAIN"; kind = 6; }
  if (i >= M_P0 && i <= M_P7) { label = PRESETS[i - M_P0].name; value = String(fmt(settings.presetBar(i - M_P0))) + " " + unitName(); }
  if (i == M_PRESET_RESET && presetResetArm && millis() - presetResetArm < 3000) { label = "PRESS AGAIN"; kind = 6; }
}

// the whole menu level for the phone: 'M', 1, group (255 = top), cursor, count, title, then per row kind, label, value
// (strings as length + bytes). The phone draws it as a list and moves the cursor by the same knob steps.
size_t menuBlob(uint8_t* b, size_t cap) {
  if (screen != Screen::MENU || cap < 64) return 0;
  size_t n = 0;
  auto str = [&](const String& t) { const uint8_t L = min((int)t.length(), 40); if (n + 1 + L > cap) return; b[n++] = L; memcpy(b + n, t.c_str(), L); n += L; };
  const int cnt = menuLen();
  b[n++] = 'M'; b[n++] = 1; b[n++] = menuGroup < 0 ? 255 : menuGroup; b[n++] = menuPos; b[n++] = cnt;
  str(menuGroup < 0 ? String("MENU") : groupTitle(menuGroup));
  for (int pos = 0; pos < cnt && n + 90 < cap; pos++) {
    String label, value; uint8_t kind; menuRow(pos, label, value, kind);
    b[n++] = kind; str(label); str(value);
  }
  return n;
}

// the widest font a list row fits in: bold, regular, then the 16 px one (portrait is 135 px wide). Leaves it selected.
Font rowFont(const String& t, int maxW) {
  Font f = F_TEXT; canvas.setFont(f);
  if (canvas.textWidth(t) > maxW) { f = F_SMALL; canvas.setFont(f); }
  if (canvas.textWidth(t) > maxW) { f = &fonts::Font2; canvas.setFont(f); }
  return f;
}

void drawMenu() {
  dlClear(TFT_BLACK);
  const int ht = drawHint("press: select  hold: exit  turn: scroll");
  canvas.setTextDatum(middle_left);
  int top = 2;
  if (menuGroup >= 0) {   // group title in grey over the list
    textAt(groupTitle(menuGroup), 8, 2, &fonts::Font2, C_LGREY, top_left);
    top = 19;
  }
  // 0.7.7, bench: in portrait "[x] STUCK VALVE ALARM" ran off the 135 px screen even in the 16 px font. Such a row now
  // takes two lines (38 px instead of 26); the window is then counted in pixels around the cursor
  const int n = min(menuLen(), 16), rowH = 26, rowH2 = 38, maxW = W() - 14, avail = ht - top - 2;
  struct R { String a, b; Font f; uint16_t col; int h; } rows[16];
  bool tall = false;
  for (int pos = 0; pos < n; pos++) {
    String label, value; uint8_t kind; menuRow(pos, label, value, kind);
    String t = kind == 2 ? String("< BACK") : kind == 1 ? label + " >" : kind == 4 ? "[x] " + label : kind == 5 ? "[ ] " + label : label;
    if (value.length()) t += ": " + value;
    R& r = rows[pos];
    r.col = kind == 2 || kind == 3 ? C_LGREY : TFT_WHITE; r.f = rowFont(t, maxW); r.a = t; r.b = ""; r.h = rowH;
    if (canvas.textWidth(t) > maxW) {
      String parts[2]; const int k = wrapText(t, maxW, parts, 2);
      r.a = parts[0]; if (k > 1) { r.b = parts[1]; r.h = rowH2; tall = true; }
    }
  }
  int first;
  if (!tall) { const int vis = max(1, avail / rowH); first = constrain(menuPos - vis / 2, 0, max(0, n - vis)); }
  else {
    auto span = [&](int a, int b) { int sum = 0; for (int k = a; k <= b && k < n; k++) sum += rows[k].h; return sum; };
    first = min(menuPos, n - 1);
    while (first > 0 && span(first - 1, menuPos) - rows[menuPos].h / 2 <= avail / 2) first--;   // the cursor near the middle
    while (first > 0 && span(first - 1, n - 1) <= avail) first--;                               // no empty rows at the end
    while (first < menuPos && span(first, menuPos) > avail) first++;
  }
  int y0 = top;
  for (int pos = first; pos < n && y0 + rows[pos].h <= top + avail + 2; pos++) {
    const R& r = rows[pos];
    const int y = y0 + r.h / 2;
    if (pos == menuPos) dlFillRRect(3, y - r.h / 2 + 2, W() - 6, r.h - 4, 4, TFT_DARKGREEN);
    canvas.setFont(r.f); canvas.setTextColor(r.col); canvas.setTextDatum(middle_left);
    if (r.b.length()) { dlString(r.a, 8, y - 8); dlString(r.b, 8, y + 8); }
    else dlString(r.a, 8, y);
    y0 += r.h;
  }
  push();
}

// ---------- menu BLUETOOTH ----------
constexpr int BT_ROWS = 5;   // BT ON, PAIR A PHONE, BIND REMOTE, FORGET ALL, BACK
void drawBt() {
  dlClear(TFT_BLACK);
  if (ble::pairing()) {   // the PIN the phone asks for, with the seconds left; the remote needs no PIN (0.8.8)
    drawHint("press: cancel");
    if (ble::pairRemote)
      drawLines({ {"BIND REMOTE", F_MID, TFT_YELLOW, F_TEXT}, {"SWITCH THE REMOTE ON", F_TEXT, TFT_WHITE, F_SMALL},
                  {String(ble::pairLeftMs() / 1000) + " s", F_TEXT, C_LGREY} }, 0, hintTop);
    else
      drawLines({ {"TYPE ON THE PHONE", F_TEXT, TFT_WHITE, F_SMALL}, {String(ble::pin), F_LARGE, TFT_YELLOW},
                  {String(ble::pairLeftMs() / 1000) + " s", F_TEXT, C_LGREY} }, 0, hintTop);
    push(); return;
  }
  const int ht = drawHint("press: select  hold: back  turn: scroll");
  const int rowH = portrait() ? 28 : 23;   // five rows since 0.8.8 (BIND REMOTE): 2 + 5 x 23 = 117, the hint starts at 117
  for (int i = 0; i < BT_ROWS; i++) {
    const int y = 2 + rowH / 2 + i * rowH;
    if (i == btPos) dlFillRRect(3, y - 10, W() - 6, 20, 4, TFT_DARKGREEN);
    String t = i == 0 ? String(settings.bt ? "[x] " : "[ ] ") + "BT ON" : i == 1 ? "PAIR A PHONE" : i == 2 ? "BIND REMOTE"
             : i == 3 ? (btForgetArm && millis() - btForgetArm < 3000 ? "PRESS AGAIN" : "FORGET ALL") : "BACK";
    rowFont(t, W() - 14);
    canvas.setTextColor(i && i < 4 && !ble::on ? C_GREY : TFT_WHITE); canvas.setTextDatum(middle_left);
    dlString(t, 8, y);
    if (i == 0 && ble::on) {   // 0.7.7, bench: "[x] BT ON  2 PAIRED, 1 ON LINE" was 255 px on the 240 px screen. Paired / connected at the right, small
      canvas.setFont(&fonts::Font2); canvas.setTextColor(C_LGREY); canvas.setTextDatum(middle_right);
      dlString(String(ble::bonds()) + (portrait() ? "/" : " PAIRED, ") + String(ble::connected()) + (portrait() ? "" : " LIVE"), W() - 8, y);
    }
  }
  (void)ht;
  push();
}

// ---------- menu LEARN ----------
void drawLearnPick() {
  dlClear(TFT_BLACK);
  drawHint("press: select  hold: back  turn: scroll");
  for (int i = 0; i < LEARN_N; i++) {
    const int y = 16 + i * 30;
    if (i == learnPos) dlFillRRect(3, y - 11, W() - 6, 22, 4, TFT_DARKGREEN);
    const Mode m = learnItem(i);
    const String t = m == Mode::INF ? "LEARN INFLATE" : m == Mode::DEF ? "LEARN DEFLATE" : "BACK";
    rowFont(t, W() - 14);   // 0.7.7, bench: the regular 9 pt font ran off the portrait screen
    canvas.setTextColor(TFT_WHITE); canvas.setTextDatum(middle_left);
    dlString(t, 8, y);
  }
  push();
}
void drawLearnConf() {
  dlClear(TFT_BLACK);
  const bool def = learnSel == Mode::DEF;
  drawLines({ {def ? "LEARN DEFLATE:" : "LEARN INFLATE:", F_TEXT, def ? TFT_SKYBLUE : TFT_ORANGE},
              {def ? "valve " + String(LEARN_DEF_MS / 1000) + " s." : "compressor " + String(CAL_PULSE_MS / 1000) + " s.", F_TEXT, TFT_WHITE},
              {def ? "" : engText(engine()), F_TEXT, engColor(engine())},
              {"Measure, pulse, measure.", F_SMALL, C_LGREY} }, 0, H() - 18);
  drawHint(learnArm ? (portrait() ? "PRESS: CONFIRM  hold: back" : "PRESS AGAIN: CONFIRM  hold: back") : "press: start  hold: back", learnArm ? TFT_RED : C_LGREY);
  push();
}

void drawEdit() {
  dlClear(TFT_BLACK);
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
  drawLines({ {title, F_TEXT, TFT_CYAN},
              {val, F_LARGE, TFT_GREENYELLOW, F_MID},
              {hint, F_SMALL, TFT_LIGHTGREY} }, 0, H() - 18);
  drawHint("press: save  hold: back  turn: change");
  push();
}

// menu AUX1 TRIM: the AUX1 volts as shown after the trim; set them to what a multimeter reads on AUX1
void drawTrim(float shown, float trim) {
  dlClear(TFT_BLACK);
  drawLines({ {"MATCH THE MULTIMETER", F_TEXT, TFT_CYAN, F_SMALL},
              {"AUX1 power", F_SMALL, C_LGREY},
              {String(shown, 2) + " V", F_LARGE, TFT_GREENYELLOW, F_MID},
              {"trim x" + String(trim, 3), F_SMALL, TFT_LIGHTGREY} }, 0, H() - 18);
  drawHint("press: save  hold: back  turn: 0.05 V");
  push();
}

// menu ENGINE ON VOLTS: AUX1 at or above this = engine runs (no extra press before inflating), off again below it - 0.2 V
void drawEngV(float v) {
  dlClear(TFT_BLACK);
  const bool def = fabsf(v - ENGINE_ON_V) < 0.05f;
  drawLines({ {"ENGINE RUNS FROM", F_TEXT, TFT_CYAN, F_SMALL},
              {String(v, 1) + " V", F_LARGE, TFT_GREENYELLOW, F_MID},
              {"OFF BELOW " + String(v - ENGINE_HYST, 1) + " V", F_SMALL, TFT_LIGHTGREY},
              {supply.fitted() ? "AUX1 NOW " + String(supply.volts(), 1) + " V" : (def ? String("= DEFAULT") : "DEFAULT " + String(ENGINE_ON_V, 1) + ": PRESS 1 S"), F_SMALL, C_LGREY} }, 0, H() - 18);
  drawHint("press: save  hold: back  turn: 0.1 V");
  push();
}

// menu PRESETS, one preset: name, the value being set, the factory value and the tyre size it belongs to
void drawPresetEdit() {
  dlClear(TFT_BLACK);
  const float def = settings.presetFactory(presetIdx);
  const bool isDef = fabsf(presetEdit - def) < 0.005f;
  drawLines({ {PRESETS[presetIdx].name, F_TEXT, TFT_CYAN},
              {String(fmt(presetEdit)) + " " + unitName(), F_LARGE, TFT_GREENYELLOW, F_MID},
              {isDef ? String("= DEFAULT") : String("DEFAULT ") + fmt(def) + ": PRESS 1 S", F_SMALL, TFT_LIGHTGREY},
              {String("TYRE ") + TYRES[settings.tyre].name, F_SMALL, C_LGREY} }, 0, H() - 18);
  drawHint(settings.psi ? "press: save  hold: back  turn: 1 psi" : "press: save  hold: back  turn: 0.1");
  push();
}

void drawCustom() { drawIdle(true); }   // CUSTOM value: idle layout, value and name in cyan

void drawCal() {
  dlClear(TFT_BLACK);
  const int i = cal.index();
  int top = 0;
  if (cal.state() != CState::DONE && cal.state() != CState::FAILED) top = drawTopBar(mmss(cal.totalMs()));
  const String n = "CAL " + String(i + 1) + "/4";
  switch (cal.state()) {
    case CState::ZERO_WAIT:
      // the next press starts the compressor: same engine line and confirmation as LEARN INFLATE (ENGINE CONFIRM)
      drawLines({ {"CAL 1/4", F_TEXT, TFT_WHITE}, {"hose open to air", F_TEXT, TFT_WHITE},
                  {engText(engine()), F_TEXT, engColor(engine())} }, top, H() - 18);
      drawHint(calEngArm ? (portrait() ? "PRESS: CONFIRM  hold: abort" : "PRESS AGAIN: CONFIRM  hold: abort") : "press: next  hold: abort", calEngArm ? TFT_RED : C_LGREY); break;
    case CState::PUMPING:
      drawLines({ {n + ": pumping to ~" + String(cal.points[i], 0), F_TEXT, TFT_WHITE},
                  {mmss(cal.phaseMs()), F_LARGE, TFT_ORANGE, F_MID} }, top, H() - 18);
      drawHint("press: abort"); break;
    case CState::SETTLING: {
      const uint32_t e = cal.phaseMs(), L = Calibration::SETTLE_TOTAL_MS;
      drawLines({ {n + ": settling", F_TEXT, TFT_WHITE}, {String((e >= L ? 0 : L - e) / 1000.0f, 1), F_DIGIT, TFT_CYAN} }, top, H() - 18);
      drawHint("press: abort");
    } break;
    case CState::ENTER:
      drawLines({ {"Gauge shows?", F_TEXT, TFT_WHITE}, {String(cal.entry(), 2), F_DIGIT, TFT_GREENYELLOW} }, top, H() - 18);
      drawHint("turn + press: next  hold: abort"); break;
    case CState::DONE: {   // plain words: how wrong the sensor was, and how good the result is
      const float pct = (settings.calA - 1.0f) * 100.0f;   // a > 1: sensor read low
      const float z = -settings.calB;                       // b < 0: sensor read high at zero
      drawLines({ {"CALIBRATION SAVED", F_TEXT, TFT_GREEN},
                  {fabsf(pct) < 0.2f ? "Sensor slope: exact" : "Sensor reads " + String(fabsf(pct), 1) + "% " + (pct > 0 ? "low" : "high"), F_TEXT, TFT_WHITE},
                  {fabsf(z) < 0.01f ? "Zero: exact" : "Zero: " + String(fabsf(z), 2) + " bar " + (z > 0 ? "high" : "low"), F_TEXT, TFT_WHITE},
                  {"Accuracy +/-" + String(cal.fitErr(), 2) + " bar", F_TEXT, TFT_WHITE} }, 0, H() - 18);
      drawHint("press: back");
    } break;
    case CState::FAILED:
      drawLines({ {"CALIBRATION FAILED", F_TEXT, TFT_RED}, {"old calibration kept", F_SMALL, TFT_LIGHTGREY} }, 0, H() - 18);
      drawHint("press: back"); break;
    default: break;
  }
  push();
}

void drawOta() {
  dlClear(TFT_BLACK);
  drawLines({ {"UPDATE MODE", F_TEXT, TFT_CYAN}, {"WiFi " OTA_SSID, F_TEXT, TFT_WHITE},
              {String("pass ") + settings.wifiPass, F_TEXT, TFT_WHITE},
              {"192.168.4.1  (log: /log)", F_TEXT, TFT_WHITE, F_SMALL},
              {ota.progress() ? String(ota.progress() / 1024) + " kB received" : "", F_SMALL, TFT_LIGHTGREY} }, 0, H() - 18);
  drawHint("hold: exit");
  push();
}

// 0.7.7, bench: eight 18 px lines on a 135 px screen, the last three were below the edge in both orientations.
// The values in the 16 px font, grouped into five lines (portrait wraps them, it has the height)
void drawVersion() {
  dlClear(TFT_BLACK);
  const Font f = &fonts::Font2;
  drawLines({ {"Wrangler Air " FW_VERSION, F_TEXT, TFT_WHITE},
              {"off " + String(settings.offset, 2) + "  c " + String(settings.c, 1) + (settings.offAuto ? " AUTO" : " MAN") + "  max " + String(settings.offCap(), 2), f, TFT_LIGHTGREY},
              {"rate " + String(settings.rate, 3) + "  top " + String(settings.kTop, 3) + "  bias " + String(settings.bias, 2), f, TFT_LIGHTGREY},
              {"dev " + String(settings.dev, 2) + "  settle " + String(settings.settleLearn, 1) + "s  starts " + String(pump.starts()), f, TFT_LIGHTGREY},
              {String(TYRES[settings.tyre].name) + "  air " + String(settings.airL(), 0) + " L", f, TFT_LIGHTGREY},
              {String(settings.learned ? "learned" : "not learned yet") + (DEFLATE ? "  tauD " + String(settings.tauD, 0) + "s " + (settings.learnedD ? "learned" : "model") : String("")), f, TFT_LIGHTGREY} }, 0, H() - 18);
  drawHint("press: back");
  push();
}
void drawOutTest() {
  dlClear(TFT_BLACK);
  drawHint("press: on / off  hold: back  turn: choose");
  for (int i = 0; i < OUT_N; i++) {
    const int y = 12 + i * 24;
    if (i == outPos) dlFillRRect(3, y - 11, W() - 6, 22, 4, TFT_DARKGREEN);
    const bool on = i < OUT_N - 1 && pump.pulsing() && pump.pulseIsValve() == (i == 1);
    // 0.7.7, bench: portrait rows ran off the screen. The 16 px font there, and VALVE alone leaves room for "ON 30s"
    const String t = i == OUT_N - 1 ? "BACK" : i == 0 ? "COMPRESSOR" : portrait() ? "VALVE" : "DEFLATE VALVE";
    rowFont(t, W() - 14 - (portrait() ? 46 : 0));
    canvas.setTextColor(TFT_WHITE); canvas.setTextDatum(middle_left);
    dlString(t, 8, y);
    if (on) { canvas.setTextDatum(middle_right); canvas.setTextColor(i == 1 ? TFT_SKYBLUE : TFT_ORANGE);
              dlString(String("ON ") + String((pump.pulseLeft() + 999) / 1000) + "s", W() - 8, y); canvas.setTextDatum(middle_left); }
  }
  const int y0 = 8 + OUT_N * 24;
  const float vg = sensor.vG1();
  (void)vg;   // 0.7.2, owner: words, no pin names
  const String pt = sensor.fault() ? String("SENSOR FAULT") : String("pressure ") + fmt(sensor.bar(settings.calA, settings.calB)) + " " + unitName();
  const String at = supply.fitted() ? String("AUX1 power ") + String(supply.volts(), 1) + " V" : String(portrait() ? "AUX1: no reading" : "AUX1 power: no reading");
  textAt(pt, W() / 2, y0, rowFont(pt, W() - 4), sensor.fault() ? TFT_RED : TFT_GREENYELLOW, top_center);
  textAt(at, W() / 2, y0 + 18, rowFont(at, W() - 4), C_LGREY, top_center);
  push();
}
void drawHours(bool confirm) {
  dlClear(TFT_BLACK);
  const uint32_t svc = settings.cmpSec - settings.svcSec;
  if (!confirm) {
    drawLines({ {"HOURS", F_TEXT, TFT_CYAN},
                {String("compressor total ") + hmm(settings.cmpSec), F_TEXT, TFT_WHITE, F_SMALL},
                {String("since cleaning ") + hmm(svc), F_TEXT, filtersDue() ? TFT_ORANGE : TFT_WHITE, F_SMALL},
                {DEFLATE ? String("valve ") + hmm(settings.ventSec) : "", F_TEXT, TFT_WHITE} }, 0, H() - 18);
    drawHint("press: back  hold: filters cleaned");
  } else {
    drawLines({ {"FILTERS CLEANED?", F_TEXT, TFT_ORANGE},
                {String("since service ") + hmm(svc), F_TEXT, TFT_WHITE, F_SMALL} }, 0, H() - 18);
    drawHint("hold 2 s: reset service  press: back");
  }
  push();
}

void drawSensor() {
  dlClear(TFT_BLACK);
  const float vg = sensor.vG1(), vs = vg * DIVIDER;
  // 0.7.2, owner: in words, no pin names. Pressure first, then the sensor's output voltage, then the AUX1 supply
  (void)vg;
  drawLines({ {"PRESSURE SENSOR", F_TEXT, TFT_CYAN},
              {sensor.fault() ? String("OUT OF RANGE") : String(fmt(sensor.bar(settings.calA, settings.calB))) + " " + unitName(), F_MID, sensor.fault() ? TFT_RED : TFT_GREENYELLOW},
              {"sensor output " + String(vs, 2) + " V", F_TEXT, TFT_WHITE, F_SMALL},
              {"before calibration " + String(sensor.rawBar(), 2) + " bar", F_SMALL, C_LGREY},
              {supply.fitted() ? "AUX1 power " + String(supply.volts(), 1) + " V" + (supply.engineOn() ? ", engine on" : ", engine off") : String("AUX1 power: no reading"), F_SMALL, C_LGREY},
              }, 0, H() - 18);
  drawHint("press: back");
  push();
}
// ---------- boot splash: VOLKOV AIR, a generic SUV drives over bumps (1.6 s, a press skips it) ----------
// bumpy track: two humps and a dip at fixed fractions of the width w, heights and widths scale with the car (q)
float splashGround(float x, float g, float w, float q) {
  const float u = x / w * 240, f = w / 240;
  return g - q * (12 * expf(-sq((u - 95) * f / (10 * q))) + 9 * expf(-sq((u - 165) * f / (8 * q))) - 3 * expf(-sq((u - 200) * f / (6 * q))));
}
void splash() {
  const int w = W(), h = H();
  const bool port = h > w;
  const float SS = port ? 2.6f : 1.8f, q = SS / 1.4f;           // px per unit: the car fills the space under the title
  const float g = h - (port ? 46 : 21);
  const uint16_t grey = canvas.color565(110, 110, 110);
  constexpr int N = 40, FRAME_MS = 40;
  for (int i = 0; i < N; i++) {
    const uint32_t t0 = millis();
    if (digitalRead(PIN_BTN) == LOW) break;
    const float t = i / float(N - 1), fade = min(1.0f, t * 2.2f);
    dlClear(TFT_BLACK);
    for (int x = 0; x < w - 1; x++) canvas.drawLine(x, splashGround(x, g, w, q), x + 1, splashGround(x + 1, g, w, q), grey);
    for (int x = 4; x < w; x += 11) canvas.drawPixel(x, splashGround(x, g, w, q) + 4, grey);
    // SUV: both wheels on the track, the body pitched along the line through them
    const float wb = SUV_WB * SS, xw = -40 * q + t * (w + 20 + 40 * q);
    const float yr = splashGround(xw, g, w, q), yf = splashGround(xw + wb, g, w, q), a = atan2f(yf - yr, wb);
    drawSuv(xw, yr, SS, a * RAD_TO_DEG);
    // title fades in
    const uint8_t v = 255 * fade;
    const uint16_t white = canvas.color565(v, v, v), amb = canvas.color565(255 * fade, 165 * fade, 0);
    canvas.setFont(&fonts::FreeSansBold18pt7b); canvas.setTextDatum(top_left);
    if (port) {
      // 135 px wide: VOLKOV in the 18 pt bold touched both edges (owner, bench 24.11). Squeezed sideways to leave 5 px
      // at each side, the height stays
      const int vw = canvas.textWidth("VOLKOV");
      const float sx = vw > w - 10 ? float(w - 10) / vw : 1.0f;
      canvas.setTextSize(sx, 1.0f);
      textAt("VOLKOV", w / 2, 40, &fonts::FreeSansBold18pt7b, white, top_center);
      textAt("AIR", w / 2, 80, &fonts::FreeSansBold18pt7b, amb, top_center);
      canvas.setTextSize(1.0f, 1.0f);
    } else {
      const int tw = canvas.textWidth("VOLKOV "), aw = canvas.textWidth("AIR"), x0 = (w - tw - aw) / 2;
      textAt("VOLKOV ", x0, 30, &fonts::FreeSansBold18pt7b, white, top_left);
      textAt("AIR", x0 + tw, 30, &fonts::FreeSansBold18pt7b, amb, top_left);
    }
    push();
    while (millis() - t0 < FRAME_MS) delay(1);
  }
  while (digitalRead(PIN_BTN) == LOW) delay(5);   // a press that skipped the splash does not reach the main screen
}
