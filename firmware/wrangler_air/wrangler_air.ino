// Wrangler Onboard Air - M5Stack DinMeter controller for the ARB Twin compressor
// Stage 1: K1 (G2) switches the compressor relay K2. Measuring pauses = compressor off.
// Deflate build (schematic C, pio env dinmeter-deflate): K4 (G1) opens the deflate valve; one target, the controller
// measures first and then pumps or vents by itself. Within +/-0.1 bar of the target it does nothing.
// Every build keeps a log on the flash: menu UPDATE -> Wi-Fi WranglerAir -> http://192.168.4.1/log
//
// Controls
//   turn            pick a typical pressure: HIGHWAY 2.5, ROUGH ROAD 1.8, GRAVEL 1.5, TRAIL 1.2, ROCK 1.0, SAND 0.8,
//                   RECOVERY 0.5 bar, CUSTOM x.x (config.h PRESETS); LOW shown below 0.8
//   press           (released within 0.5 s) two-press start: the first press arms (only when the screen says INFLATE
//                   or DEFLATE): "PRESS AGAIN: START" with a 3 s bar (INFLATE: AUX3 >= 13.0 V on G15 = engine runs, nothing extra;
//                   below it red "ENGINE OFF", the second press is the confirmation; no 0-25 V module = "ENGINE ON?" reminder); a second press within 3 s starts. A turn, a
//                   long press or 3 s without a press disarm (log ARM_CANCEL). While running one press stops at once.
//                   On CUSTOM the first press opens the value: turn 0.1 bar steps, press OK = save and arm,
//                   long press = cancel (one look at the value before every custom run)
//   PURGE           (0.8.4) with the valve fitted, one more position after CUSTOM. Hold the knob = valve open (fast low
//                   rattle, at most 60 s per hold), release = closed. The phone mirrors it and can hold it too (0.8.5). No start and no menu from this position.
//   long press      held 2.0 s (from 0.3 s a "HOLD FOR MENU" bar fills along the bottom; released 0.5..2.0 s = nothing):
//                   menu: CALIBRATE, LEARN, SENSOR (live volts for the bench), OUTPUT TEST, UNITS, TYRE, OFFSET, SETTLE, SCREEN,
//                   RESET LEARNING, UPDATE, VERSION, HOURS, EXIT. Not while running.
//   OUTPUT TEST: COMPRESSOR (K1) / VALVE (K4, valve builds) / BACK, press = one 1 s pulse, then off (never latched,
//          the other output forced off, not during a run); live sensor reading; log OUTPUT_TEST with p before / after.
//   HOURS: compressor hours, hours since the last filter service, valve hours (h:mm); hold 2 s, then hold 2 s again
//          on the confirmation = FILTERS CLEANED (log FILTER_RESET). After FILTER_SERVICE_H (10 h) idle shows CLEAN FILTERS.
//   LEARN: LEARN INFLATE (compressor 15 s) / LEARN DEFLATE (valve 20 s, builds with the valve, needs >= 1.5 bar) / BACK;
//          needs > 0.15 bar; confirm with a press (long: back). Measure, one fixed pulse, measure: INFLATE learns like
//          the first-run pulse, DEFLATE sets tauD = 20 / ln(p_before_abs / p_after_abs). Press aborts. Log LEARN_*_TEST.
//   SCREEN: press to turn the picture 90 degrees (WIDE, PORTRAIT, WIDE 180, PORTRAIT 180)
//   OFFSET / SETTLE: press to edit, turn: AUTO or a fixed value, press to save
// Screen (layout: docs/screen/screen_mockup.py, screen_mockup_idle_direction.py, scenery: sim2.py)
//   idle: the preset icon (SUV on its terrain, scenery behind: city, cone, firs, peaks, sun and cactus, beach),
//   the target in big digits, the preset name and, under a coloured rule, the live pressure ("actual x.x") and
//   what a start would do: INFLATE / DEFLATE (with "press to start"),
//   = OK, ABOVE (builds without the valve); CONNECT SYSTEM below 0.05 bar or on a sensor fault, the whole screen grey
//   and start blocked (a press only beeps) until the reading stays above 0.15 bar for 1 s
//   running: a small icon, the pressure (~ = estimate), a bar from the start pressure to the target
//   (orange = compressor, sky blue = venting, cyan = measuring) and the phase line;
//   the background turns dark amber while the compressor pumps and dark blue while the valve vents
//
// Libraries: M5Unified (Arduino Library Manager). Board: M5Stack StampS3 / "M5DinMeter".
// Partition scheme must have two OTA app partitions (default 8MB scheme does).
//
// UI: drawing helpers in ui_draw.h, screens in ui_screens.h (header-only).

#include <esp_mac.h>
#include "suv_bitmap.h"
#include <esp_task_wdt.h>
#include <esp_ota_ops.h>
#include <M5Unified.h>
#include "config.h"
#include "storage.h"
#include "sensor.h"
#include "pump.h"
#include "calibration.h"
#include "ota.h"
#include "log.h"
#include "trace.h"
#include "input.h"
#include "guards.h"
#include "sound.h"
#include "ui_state.h"
#include <algorithm>

Settings settings;
Sensor sensor;
Supply supply;
Pump pump;
Calibration cal;
Ota ota;
Trace trace;   // pressure trace of the current run, written to /runs at its end
Guards guards; // idle safety checks: VALVE CHECK, PUMP CHECK, battery guard (guards.h)
M5Canvas canvas(&M5.Display);

enum IdleDir { D_UP, D_DOWN, D_OK, D_ABOVE, D_DEAD };   // what a start would do from the idle screen
enum class Screen { MAIN, MENU, EDIT, CAL, OTA, VERSION, SENSOR, CUSTOM, LEARN_PICK, LEARN_CONF, LEARN_MSG, HOURS, HOURS_CONF, OUT_TEST, WIFI_PASS, BT, PRESET_EDIT, RUPD };   // 1.1.0: RUPD = UPDATE FROM REMOTE
int presetIdx = 0; float presetEdit = 0;   // menu PRESETS: the preset being set and its value (bar)
uint32_t presetResetArm = 0;               // RESET ALL: two presses within 3 s
int btPos = 0; uint32_t btForgetArm = 0;   // menu BLUETOOTH
uint32_t rupdT = 0; String rupdMsg; bool otaRemote = false, rupdPhone = false;   // 1.1.0: UPDATE FROM REMOTE (offer time, result, the OTA screen shows the remote upload)
Screen screen = Screen::MAIN;
int menuPos = 0;
enum MenuItem { M_CAL, M_LEARN, M_SENSOR, M_OUTPUT, M_DEMO, M_UNITS, M_TYRE, M_OFFSET, M_OFFMAX, M_SETTLE, M_VALVE, M_VSTUCK, M_PSTUCK, M_VCHECK, M_VTRIM, M_ECONF, M_WDOG, M_SCREEN, M_RESET, M_UPDATE, M_WIFIPASS, M_BT, M_VERSION, M_HOURS, M_EXIT,
  M_P0, M_P1, M_P2, M_P3, M_P4, M_P5, M_P6, M_P7, M_PRESET_RESET, M_ENGV, M_HOSECHK, M_RUNCHK, M_SOUND, M_RSOUND, M_ROFF, M_RUPDATE, M_COUNT };   // 1.1.0: UPDATE FROM REMOTE   // 0.9.1: SOUND, REMOTE SOUND, REMOTE OFF   // 0.8.3: HOSE CHECK, RUN CHECK   // 0.8.0 menu PRESETS: one row per preset, then RESET ALL
// 0.7.2, owner: names that explain themselves (labels only, NVS keys unchanged); same order as MenuItem
const char* const MENU[] = {"CALIBRATE GAUGE", "LEARN TEST", "SENSOR LIVE", "OUTPUT TEST", "DEMO MODE", "UNITS", "TYRE",
  "FLOW OFFSET", "OFFSET LIMIT", "SETTLE TIME", "VALVE FITTED", "STUCK VALVE ALARM", "STUCK PUMP ALARM", "READ AUX3 VOLTS",
  "AUX3 VOLT TRIM", "ASK IF ENGINE OFF", "HANG RESTART", "SCREEN", "FORGET LEARNING", "WIFI UPDATE + LOG", "WIFI PASSWORD",
  "BLUETOOTH", "VERSION + VALUES", "COMPRESSOR HOURS", "EXIT",
  "", "", "", "", "", "", "", "", "RESET ALL", "ENGINE ON VOLTS", "HOSE CHECK", "RUN CHECK", "SOUND", "REMOTE SOUND", "REMOTE OFF", "UPDATE FROM REMOTE"};   // preset rows are named from PRESETS (ui_screens.h menuRow)
const int MENU_N = sizeof(MENU) / sizeof(MENU[0]);
// 0.7.2, owner: the menu in groups. Top level: TYRE (changed often), five groups, EXIT. In a group the last entry is BACK.
// Entry codes: >= 0 a MenuItem, -1 BACK, <= -2 group (-2 - index). Hold leaves the menu from any level.
struct MenuGroup { const char* name; const int8_t* items; int n; };
const int8_t G_SETUP[]   = {M_CAL, M_LEARN, M_UNITS, M_SCREEN, M_SOUND, M_RSOUND, M_DEMO};
const int8_t G_SERVICE[] = {M_SENSOR, M_OUTPUT, M_HOURS, M_RESET, M_VERSION};
const int8_t G_CONNECT[] = {M_BT, M_ROFF, M_RUPDATE, M_UPDATE, M_WIFIPASS};
const int8_t G_ALARMS[]  = {M_VALVE, M_HOSECHK, M_RUNCHK, M_VSTUCK, M_PSTUCK, M_VCHECK, M_ECONF, M_ENGV, M_WDOG, M_VTRIM};
const int8_t G_TUNING[]  = {M_OFFSET, M_OFFMAX, M_SETTLE};
const int8_t G_PRESETS[] = {M_P0, M_P1, M_P2, M_P3, M_P4, M_P5, M_P6, M_P7, M_PRESET_RESET};
static_assert(N_PRESETS == 8, "menu PRESETS has one row per preset");
#define MG(n, a) {n, a, (int)(sizeof(a) / sizeof(a[0]))}
const MenuGroup GROUPS[] = {MG("SETUP", G_SETUP), MG("SERVICE", G_SERVICE), MG("CONNECT", G_CONNECT), MG("SAFETY", G_ALARMS), MG("PUMP TUNING", G_TUNING), MG("PRESETS", G_PRESETS)};
#undef MG
// 0.8.0: PRESETS (group 5, code -7) right under TYRE: the values shown are the ones of that tyre size
const int8_t MENU_TOP[] = {M_TYRE, -7, -2, -3, -4, -5, -6, M_EXIT};
constexpr int MENU_TOP_N = sizeof(MENU_TOP);
int menuGroup = -1;   // -1 = top level
int menuLen() { return menuGroup < 0 ? MENU_TOP_N : GROUPS[menuGroup].n + 1; }
int menuEntry(int i) { return menuGroup < 0 ? MENU_TOP[i] : i < GROUPS[menuGroup].n ? GROUPS[menuGroup].items[i] : -1; }
// where a group sits on the top level (BACK and the phone back key land on it)
int topPos(int g) { for (int k = 0; k < MENU_TOP_N; k++) if (MENU_TOP[k] == -2 - g) return k; return 0; }
// the preset table of the tyre size in use, for BOOT and PRESETS_RESET: p_highway=2.30;p_rough_road=1.80;...
String presetsKv() {
  String r;
  for (int i = 0; i < N_PRESETS; i++) {
    String k = String("p_") + PRESETS[i].name; k.toLowerCase(); k.replace(" ", "_");
    r += wlog::kv(k.c_str(), settings.presetBar(i), 2);
  }
  return r;
}

// ---------- OFFSET / SETTLE editor: index 0 = AUTO ----------
const int OFF_N = 30;                     // 0.05 .. 1.50 bar
const int SET_N = 19;                     // 1.0 .. 10.0 s
float offVal(int i) { return i * 0.05f; }
float setVal(int i) { return 0.5f + i * 0.5f; }
const int OMX_N = 25;                     // OFFSET MAX: index 0 = AUTO, 1..25 = 0.30 .. 1.50 bar
float omxVal(int i) { return OFFMAX_LO - 0.05f + i * 0.05f; }
int editItem = M_OFFSET, editIdx = 0;
float customEdit = 2.0f;   // value being set on the CUSTOM screen
float trimEdit = 1.0f;     // AUX3 TRIM being set
float engVEdit = ENGINE_ON_V;   // ENGINE ON VOLTS being set
int customStep = 0;        // CUSTOM screen: 0 = pressure, 1 = number of wheels
uint8_t customWheels = 4;
// PURGE (0.8.4, owner): the position after CUSTOM on the main screen. Not a preset: nothing in NVS. The phone
// shows it too and can hold it (0.8.5). purgeOpen = this hold has the valve open; purgeSpent = the 60 s cap (or a refusal) ended
// the hold, the knob must be released before the valve opens again.
bool purgeSel = false, purgeOpen = false, purgeSpent = false;
bool menuSel = false;   // 0.9.0: the MENU card of the main carousel is chosen (a press opens the menu)
uint32_t resetArm = 0;   // RESET LEARNING waits for a second press
int offIdx() { return settings.offAuto ? 0 : constrain((int)roundf(settings.offManual / 0.05f), 1, OFF_N); }
int omxIdx() { return settings.omAuto ? 0 : constrain((int)roundf((settings.omMan - OFFMAX_LO) / 0.05f) + 1, 1, OMX_N); }
int setIdx() { return settings.settleAuto ? 0 : constrain((int)roundf((settings.settleManual - 0.5f) / 0.5f), 1, SET_N); }

// ARM_MS / HOLD_SHOW_MS live in ui_screens.h (UI_ARM_MS) so idle drawing sees them
// Sounds (sound.h, non-blocking): high = good (one long: target reached, two short: already within the band),
// low = look at the screen (three short: any error or OFF TARGET; a fast series ~2 s: OVER, PUMP_ON).
void beep(int n = 1) { sound::beep(n); }

// drawing / screens (need enums and globals above)
#include "ble.h"
#include "ui_draw.h"
#include "ui_screens.h"

// every screen ends here: in DEMO a magenta tag in the top right corner, so virtual tyres are never mistaken for real ones
void carRender();   // ui_carousel.h
bool carTake();
void push() {
  if (g_demo || g_fakeV >= 0) {   // DEMO: virtual tyres; FAKE: a pressure typed over USB
    // 0.9.1, owner: small, in the very corner, so it covers no title (the 17 px Font2 tag hid "PRESSURE SENSOR" and the
    // BT counts). The 8 px font on a magenta tab above the cards' rounded corner.
    const char* tag = g_demo ? "DEMO" : "FAKE";
    canvas.setFont(&fonts::Font0); canvas.setTextDatum(top_center);
    const int w = canvas.textWidth(tag) + 6;
    dlFillRRect(canvas.width() - w, 0, w, 10, 3, TFT_MAGENTA);
    canvas.setTextColor(TFT_WHITE); dlString(tag, canvas.width() - w / 2, 1);
  }
  if (screen == Screen::MAIN && ble::connected()) {   // a phone is connected: small blue BT mark, top left
    dlFillRRect(0, 0, 17, 11, 2, TFT_BLUE);
    canvas.setFont(&fonts::Font0); canvas.setTextDatum(top_left); canvas.setTextColor(TFT_WHITE); dlString("BT", 3, 2);
  }
  dl::finish();   // the frame for the phone (dlist.h)
  if (carTake()) carRender();   // a carousel: recorded at rest, drawn here with the glide (ui_carousel.h)
  canvas.pushSprite(0, 0);
}

// "no air" state (hoses not connected): entered below NOAIR_IN or on a sensor fault, left only after the reading
// stayed above NOAIR_OUT for NOAIR_HOLD_MS, so the screen does not flicker. Starting a run is blocked meanwhile.
constexpr float NOAIR_IN = 0.05f, NOAIR_OUT = 0.15f;
constexpr uint32_t NOAIR_HOLD_MS = 1000;
bool noAir = true;
void updateNoAir() {
  static uint32_t okSince = 0;
  const float now = sensor.bar(settings.calA, settings.calB);
  // raw bar too: an open signal wire reads 0 V = raw 0, while the calibrated value is lifted by calB
  if (sensor.fault() || now < NOAIR_IN || sensor.rawBar() < NOAIR_IN) { noAir = true; okSince = 0; }
  else if (noAir) {
    if (now <= NOAIR_OUT) okSince = 0;
    else if (!okSince) okSince = millis();
    else if (millis() - okSince >= NOAIR_HOLD_MS) noAir = false;
  }
}

// 0.6.2, owner: CUSTOM starts from an empty line too (a flat tyre, anything at 0 bar), so "no air" blocks only the
// fixed presets. A sensor fault still blocks. An open signal wire is still caught 3 s after the compressor starts
// (DEAD_AFTER_MS / DEAD_BAR, ERR SENSOR): a connected tyre lifts the line above 0.1 bar by the flow alone.
bool startBlocked() { return noAir && (settings.preset != P_CUSTOM || sensor.fault()); }
// what a start would do from the idle screen (IdleDir is declared at the top)
IdleDir idleDir(float bar) {
  const float now = sensor.bar(settings.calA, settings.calB);
  if (startBlocked()) return D_DEAD;                                   // hoses not connected / no air
  if (fabsf(now - bar) <= START_BAND) return D_OK;
  if (now < bar) return D_UP;
  return DEFLATE ? D_DOWN : D_ABOVE;                                   // inflate-only builds do nothing above the target
}
// engine state before the compressor starts (menu VOLT CHECK / ENGINE CONFIRM, AUX3 on G15)
Eng engine() {
  if (!settings.vcheck) return Eng::NOCHECK;
  if (!supply.fitted()) return Eng::NOMOD;
  return supply.engineOn() ? Eng::RUN : Eng::OFF;
}
const char* engText(Eng e) { return e == Eng::RUN ? "" : e == Eng::OFF ? "ENGINE OFF" : e == Eng::NOMOD ? "NO VOLTAGE" : "ENGINE ON?"; }
uint16_t engColor(Eng e) { return e == Eng::OFF ? TFT_RED : TFT_ORANGE; }
bool engConfirm() { return settings.econfirm && engine() != Eng::RUN; }   // a third press before the compressor
// two-press start: the first press arms, a second one within ARM_MS starts; knob, long press or timeout disarm.
// Inflating with the engine off or unknown (ENGINE CONFIRM): the second press only confirms, a third one starts.
bool armed = false; uint8_t armStage = 0; uint32_t armT = 0;
void arm() {   // only when a start would inflate or deflate
  const IdleDir d = idleDir(settings.target);
  if (d == D_UP || d == D_DOWN) { armed = true; armStage = 1; armT = millis(); } else sound::refuse();   // nothing to start: say so
}
void disarm(const char* why) { if (!armed) return; armed = false; armStage = 0; wlog::ev("ARM_CANCEL", wlog::kv("reason", String(why))); }
#include "ui_carousel.h"
bool carTake() { if (!car::local) return false; car::local = false; dl::noDraw = false; return true; }

// ---------- menu LEARN ----------
#define LEARN_N (DEFLATE ? 3 : 2)
bool learnArm = false;   // LEARN INFLATE waiting for the engine confirmation
bool calEngArm = false;  // CALIBRATE: point 1 starts the compressor, same engine confirmation
int learnPos = 0; Mode learnSel = Mode::INF; String learnMsg;
Mode learnItem(int i) { if (i == 0) return Mode::INF; if (DEFLATE && i == 1) return Mode::DEF; return Mode::NONE; }

// ---------- run traces (trace.h) ----------
char phaseChar(PState s) {
  switch (s) {
    case PState::SETTLE: return 'S'; case PState::MEASURE: return 'E'; case PState::CAL_PULSE: return 'C';
    case PState::MAIN: return 'M'; case PState::TOPUP: return 'T'; case PState::VENT: return 'V'; case PState::PROBE: return 'P'; default: return '-';
  }
}
// newest TRACE_KEEP files stay; names sort by boot and run number
void pruneRuns() {
  String names[64]; int n = 0;
  File d = LittleFS.open("/runs");
  if (!d) return;
  for (File f = d.openNextFile(); f && n < 64; f = d.openNextFile()) { names[n++] = String(f.name()); f.close(); }
  d.close();
  std::sort(names, names + n, [](const String& a, const String& b) { return a < b; });
  for (int i = 0; i + TRACE_KEEP < n; i++) LittleFS.remove("/runs/" + names[i].substring(names[i].lastIndexOf('/') + 1));
}
void traceStep() {
  static uint32_t runNo = 0; static PState prev = PState::IDLE; static float t0s = 0;
  const uint32_t now = millis();
  const PState st = pump.state();
  if (pump.busy() && !trace.active()) { trace.begin(now); t0s = now / 1000.0f; }
  if (trace.active()) {
    trace.sample(now, sensor.bar(settings.calA, settings.calB), pump.estimate(), phaseChar(st), pump.compressorOn(), pump.valveOpen());
    if (prev == PState::MEASURE && st != PState::MEASURE) trace.marker(now, pump.staticBar());
    if (!pump.busy()) {
      // errName() (pump.h) knows every PErr; the old local table stopped at LOW_P and read past its end on ERR LOW VOLTAGE
      const String res = st == PState::DONE ? (pump.inBand() ? "IN_BAND" : "DONE") : st == PState::ERROR ? String("ERR_") + errName(pump.error()) : "STOPPED";
      const Mode tm = pump.testMode();
      const String hdr = wlog::kv("preset", String(PRESETS[settings.preset].name)) + wlog::kv("target", settings.target, 2) +
                         wlog::kv("p0", pump.p0()) + wlog::kv("p", pump.staticBar()) + wlog::kv("result", res) +
                         wlog::kv("boot", String((int)settings.bootN)) + wlog::kv("t0", t0s, 1) + wlog::kv("tyre", String(TYRES[settings.tyre].name)) +
                         wlog::kv("starts", String(pump.starts())) + wlog::kv("vents", String(pump.vents())) +
                         wlog::kv("dur", trace.seconds(now), 1) + wlog::kv("test", String(tm == Mode::INF ? "INF" : tm == Mode::DEF ? "DEF" : "-"));
      const String body = trace.finish(hdr);
      if (wlog::ok) {
        LittleFS.mkdir("/runs");
        char name[32]; snprintf(name, sizeof name, "/runs/r%05lu_%03lu.csv", (unsigned long)settings.bootN, (unsigned long)++runNo);
        File f = LittleFS.open(name, "w");
        if (f) { f.print(body); f.close(); }
        pruneRuns();
      }
    }
  }
  prev = st;
}

// ---------- bench builds only (BENCH_USB): USB serial live stream and commands ----------
#if BENCH_USB
// LIVE,t,bar,est,phase,k1,valve twice per second while something runs (run, LEARN, OUTPUT TEST, calibration pumping)
void benchLive() {
  static uint32_t last = 0;
  const uint32_t now = millis();
  const bool on = pump.busy() || pump.pulsing() || cal.state() == CState::PUMPING;
  if (!on || now - last < 500) return;
  last = now;
  Serial.printf("LIVE,%.1f,%.3f,%.3f,%c,%d,%d\n", now / 1000.0f, sensor.bar(settings.calA, settings.calB), pump.estimate(),
                phaseChar(pump.state()), pump.compressorOn() ? 1 : 0, pump.valveOpen() ? 1 : 0);
}
void benchDump(const char* path) {
  File f = LittleFS.open(path, "r");
  if (!f) { Serial.printf("# %s: none\n", path); return; }
  Serial.printf("# ---- %s (%u bytes)\n", path, (unsigned)f.size());
  uint8_t buf[256];
  while (f.available()) { const size_t n = f.read(buf, sizeof buf); Serial.write(buf, n); }
  f.close();
  Serial.println("# ---- end");
}
void benchCommand(String c) {
  c.trim(); c.toLowerCase();
  if (!c.length()) return;
  if (c == "help") {
    Serial.println("# commands: status | log | runs | run <id> | clear | pulse k1 | pulse valve | k1 on|off | valve on|off | fake <bar>|off | io | ui | dl | presets | press | mid | hold | left | right | phold | prel | shot | id | help");
    Serial.println("# k1 / valve on: held up to 30 s, never both; fake: the sensor reads the typed pressure (FAKE tag), off at power-up");
  } else if (c == "id") {   // 0.8.8: two DinMeters on one computer (this one and the hand remote): which port is which
    uint8_t m[6]; esp_read_mac(m, ESP_MAC_BT);
    Serial.printf("# Wrangler Air %s  role=MAIN  bt=%02x:%02x:%02x:%02x:%02x:%02x\n", FW_VERSION, m[0], m[1], m[2], m[3], m[4], m[5]);
  } else if (c == "status") {
    Serial.printf("# fw %s  preset %s  target %.2f bar  sensor %.3f bar (%.3f V)%s  state %d err %d\n", FW_VERSION,
                  PRESETS[settings.preset].name, settings.target, sensor.bar(settings.calA, settings.calB), sensor.vG1() * DIVIDER,
                  sensor.fault() ? " FAULT" : "", (int)pump.state(), (int)pump.error());
    Serial.printf("# ADC2 failed samples since the last RUN: %lu%s\n", (unsigned long)adc2::fails, sensor.adcFault() ? "  (sensor ADC fault)" : "");
    Serial.printf("# AUX3 %.2f V  %s (on >= %.1f V)  volt check %d  engine confirm %d  valve %d  demo %d\n", supply.volts(),
                  !supply.fitted() ? "no module" : supply.engineOn() ? "engine on" : "engine off", settings.engV, settings.vcheck, settings.econfirm, g_valve, g_demo);
    Serial.printf("# tyre %s  rate %.4f  kTop %.4f  offset %.3f  c %.2f  offcap %.2f%s  tauD %.1f  learned %d/%d  cal a %.4f b %.3f\n",
                  TYRES[settings.tyre].name, settings.rate, settings.kTop, settings.offset, settings.c, settings.offCap(), settings.omAuto ? " AUTO" : "", settings.tauD,
                  settings.learned, settings.learnedD, settings.calA, settings.calB);
    Serial.printf("# BT %s  bonds %d  connected %d  pairing %d  phone inputs %lu\n", ble::on ? "on" : "off", ble::bonds(), ble::connected(), ble::pairing() ? 1 : 0, (unsigned long)ble::inputs);
    Serial.printf("# compressor %.2f h  valve %.2f h  since filter service %.2f h  boot %lu\n", settings.cmpSec / 3600.0f,
                  settings.ventSec / 3600.0f, settings.svcHours(), (unsigned long)settings.bootN);
  } else if (c == "log") {
    benchDump("/log_old.csv"); benchDump("/log.csv");
  } else if (c == "runs") {
    File d = LittleFS.open("/runs");
    if (!d) { Serial.println("# no runs"); return; }
    for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      String n = f.name(); n = n.substring(n.lastIndexOf('/') + 1);
      Serial.printf("# %s  %s\n", n.c_str(), f.readStringUntil('\n').c_str());
      f.close();
    }
    d.close();
  } else if (c.startsWith("run ")) {
    String id = c.substring(4); id.trim();
    if (id.indexOf('/') >= 0 || id.indexOf("..") >= 0) { Serial.println("# bad id"); return; }
    if (!id.endsWith(".csv")) id += ".csv";
    benchDump(("/runs/" + id).c_str());
  } else if (c == "clear") {
    wlog::clear(); wlog::ev("LOG", "cleared=1;"); Serial.println("# log cleared (runs kept)");
  } else if ((ota.running() || cal.active()) && !c.endsWith("off") && (c.startsWith("pulse") || c.startsWith("k1") || c.startsWith("valve"))) {
    // Wi-Fi is on: the sensor (ADC2) can not be read, so the pressure cut-offs of a pulse would be blind.
    // Calibration: K1 is the calibration's, an extra pulse would spoil the point (review item 5)
    Serial.println(ota.running() ? "# blocked: Wi-Fi UPDATE is on, outputs stay off" : "# blocked: calibration is running");
  } else if (c == "pulse k1" || c == "pulse valve") {
    const bool v = c.endsWith("valve");
    if (v && !DEFLATE) Serial.println("# no valve in this build");
    else if (!pump.pulse(v)) Serial.println("# blocked: a run or a pulse is active");
    else Serial.printf("# %s pulse %lu ms\n", v ? "VALVE" : "K1", (unsigned long)OUTPUT_PULSE_MS);
  } else if (c == "presets") {   // 0.8.0: the preset table, both tyre sizes, the one in use marked
    for (int t = 0; t < N_TYRE_SIZES; t++) {
      Serial.printf("# %s%s:", TYRES[t].name, t == settings.tyre ? " (in use)" : "");
      for (int i = 0; i < N_PRESETS - 1; i++) Serial.printf("  %s %.2f", PRESETS[i].name, settings.ptab[t][i]);
      Serial.println();
    }
    Serial.printf("# CUSTOM %.2f  preset %s  target %.2f bar\n", settings.custom, PRESETS[settings.preset].name, settings.target);
  } else if (c == "io") {   // one line for the Mac bench app: IO,t,bar,pinV,aux1V,k1,valve,fake,state,err,adcfail
    const UiSnapshot u = uiRead();
    Serial.printf("IO,%.1f,%.3f,%.3f,%.2f,%d,%d,%d,%d,%d,%lu\n", millis() / 1000.0f, u.bar, sensor.vG1(),
                  u.aux1, u.k1, u.valve, u.fake, u.state, u.err, (unsigned long)u.adcFails);   // last field: failed ADC2 samples since the last RUN
  } else if (c == "ui") {   // the screen as data (ui_state.h): what the BLE notify will send
    const UiSnapshot u = uiRead();
    Serial.printf("UI,%lu,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.2f,%.3f,%.2f,%d,%d,%d,%d,%d,%lu,%lu,%d,%d,%d,%d,%d\n", (unsigned long)u.seq, u.screen, u.menuPos,
                  u.preset, u.state, u.err, u.armStage, u.bar, u.est, u.target, u.staticBar, u.aux1, u.k1, u.valve, u.noAir,
                  u.inBand, u.offTarget, (unsigned long)u.runMs, (unsigned long)u.phaseMs, u.purgeSel, u.purgeOpen, u.purgeSpent, u.purgeLeft, M5.Speaker.isPlaying() ? 1 : 0);
    Serial.printf("UI2,%d,%d,%d,%d\n", menuSel ? 1 : 0, menuGroup, car::openT ? 1 : 0, settings.rot);   // 0.9.0: carousel state for the bench
  } else if (c == "dl") {   // the screen as drawn: every text with its box, for the bench layout check (tools/bench_auto.py)
    if (!dl::force) { dl::force = true; Serial.println("# dl: recording on, ask again"); return; }
    Serial.printf("DL,%d,%d,%d,%d\n", dl::W, dl::H, dl::nReady, (int)screen);
    for (int i = 0; i < dl::nReady; i++) {
      const dl::Item& it = dl::ready[i];
      if (it.kind != dl::TEXT) continue;
      char t[dl::MAXT + 1]; memcpy(t, it.t, it.len); t[it.len] = 0;
      Serial.printf("DLT,%d,%d,%d,%d,%d,%d,%s\n", it.x, it.y, it.w, it.h, it.datum, it.aux, t);
    }
  } else if (c == "press" || c == "mid" || c == "hold" || c == "left" || c == "right") {   // the phone path, typed: same queue as the knob (mid = the 1 s press, 0.8.0)
    input::send(c == "left" ? -1 : c == "right" ? 1 : 0, c == "press" ? input::Btn::SHORT : c == "mid" ? input::Btn::MID : c == "hold" ? input::Btn::LONG : input::Btn::NONE, input::Src::USB);
  } else if (c.startsWith("rot ")) {   // 0.9.0, bench: the screen rotation without the menu (0 knob up, 1 right, 2 down, 3 left)
    settings.rot = c.substring(4).toInt() & 3; settings.save(); applyRotation(); Serial.printf("# rot=%d %s\n", settings.rot, rotName(settings.rot));
  } else if (c == "shot") {   // the screen as it is, for the bench: "SHOT,w,h" and w x h RGB565 pixels, high byte first
    Serial.printf("SHOT,%d,%d\n", canvas.width(), canvas.height());
    for (int y = 0; y < canvas.height(); y++) {
      uint8_t row[480]; const int w = min((int)canvas.width(), 240);
      for (int x = 0; x < w; x++) { const uint16_t v = canvas.readPixel(x, y); row[2 * x] = v >> 8; row[2 * x + 1] = v & 0xFF; }
      Serial.write(row, 2 * w);
    }
    Serial.println();
  } else if (c == "phold" || c == "prel") {   // PURGE held / released on the phone, typed: "phold" counts for PURGE_PHONE_MS
    input::phoneHold(c == "phold");
  } else if (c == "k1 on" || c == "valve on") {
    const bool v = c.startsWith("valve");
    if (v && !DEFLATE) Serial.println("# no valve (menu VALVE off)");
    else { pump.pulseOff(); pump.update(); if (!pump.pulse(v, IO_HOLD_MS)) Serial.println("# blocked: a run is active");
           else Serial.printf("# %s ON, auto off in %lu s\n", v ? "VALVE" : "K1", (unsigned long)(IO_HOLD_MS / 1000)); }
  } else if (c == "k1 off" || c == "valve off") {
    pump.pulseOff(); Serial.println("# outputs off");
  } else if (c.startsWith("fake")) {
    String a = c.substring(4); a.trim();
    if (a == "off" || !a.length()) { g_fakeV = -1; sensor.resetFilter(); Serial.println("# fake off: real sensor"); }
    else {   // typed bar (calibrated) -> raw bar -> pin voltage, so every screen and check sees it as the sensor
      const float bar = a.toFloat(), raw = (bar - settings.calB) / settings.calA;
      g_fakeV = max(0.0f, (raw / SENSOR_FS * SENSOR_SPAN + SENSOR_V0) / DIVIDER); sensor.resetFilter();
      Serial.printf("# fake %.2f bar (pin %.3f V)\n", bar, g_fakeV);
      wlog::ev("FAKE", wlog::kv("bar", bar));
    }
  } else {
    Serial.println("# unknown command, type help");
  }
}
void benchLoop() {
  static String line;
  while (Serial.available()) {
    const char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { benchCommand(line); line = ""; }
    else if (line.length() < 80) line += ch;
  }
  benchLive();
}
#endif

// ---------- hour meter ----------
// every second the compressor (run, LEARN, calibration) or the valve is on; saved when a run or calibration ends
void countHours() {
  static uint32_t last = millis(), cmpMs = 0, ventMs = 0;
  static bool wasActive = false;
  const uint32_t now = millis(), dt = now - last; last = now;
  if (pump.compressorOn() || cal.state() == CState::PUMPING) cmpMs += dt;
  if (pump.valveOpen()) ventMs += dt;
  settings.cmpSec += cmpMs / 1000; cmpMs %= 1000;
  settings.ventSec += ventMs / 1000; ventMs %= 1000;
  const bool active = pump.busy() || cal.active();
  if (wasActive && !active) settings.save();             // not every second: once per run
  wasActive = active;
}

bool filtersDue() { return settings.svcHours() >= FILTER_SERVICE_H; }

// 0.9.0, bench (owner's eye on the spare DinMeter): the panel's own rotations are 0 wide knob right, 1 tall knob up,
// 2 wide knob LEFT, 3 tall knob down. settings.rot means 0 knob up, 1 right, 2 down, 3 left; a panel whose rotation 0
// is tall (not seen yet) is taken as rot = panel rotation.
int panelRot(uint8_t rot) {
  static int wide0 = -1;
  if (wide0 < 0) { M5.Display.setRotation(0); wide0 = M5.Display.width() > M5.Display.height() ? 1 : 0; }
  static const uint8_t MAP[4] = {1, 0, 3, 2};   // up, right, down, left
  return wide0 ? MAP[rot & 3] : (rot & 3);
}
void applyRotation() {
  M5.Display.setRotation(panelRot(settings.rot));
  canvas.deleteSprite();
  canvas.createSprite(M5.Display.width(), M5.Display.height());
}

// ---------- menu OUTPUT TEST / WIFI PASS ----------
#define OUT_N (DEFLATE ? 3 : 2)   // COMPRESSOR, (VALVE), BACK
int outPos = 0;
int wifiPassPos = 0;   // digit index 0..7 while editing Wi-Fi password
char wifiPassEdit[9] = "";

// ---------- OTA rollback ----------
// The Arduino core (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1) marks a new Wi-Fi image valid before setup() unless this
// returns true. We keep it pending and mark it valid only after APP_OK_MS of normal loop passes. A new image that
// crashes or hangs (watchdog) before that restarts in the pending state, and the bootloader goes back to the old one.
// Images flashed over USB are not pending: the call is then a no-op.
constexpr uint32_t APP_OK_MS = 30000;
extern "C" bool verifyRollbackLater() { return true; }   // overrides the weak C function in esp32-hal-misc.c
void markAppValid() {
  static bool done = false;
  if (done || millis() < APP_OK_MS) return;
  done = true;
  esp_ota_img_states_t st;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    wlog::ev("OTA", "app_valid=1;");
  }
}

// reset reason for the BOOT line (review item 7)
const char* resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "POWERON";   case ESP_RST_SW: return "SW";           case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";   case ESP_RST_TASK_WDT: return "TASK_WDT"; case ESP_RST_WDT: return "WDT";
    case ESP_RST_BROWNOUT: return "BROWNOUT"; case ESP_RST_DEEPSLEEP: return "DEEPSLEEP"; case ESP_RST_EXT: return "EXT";
    case ESP_RST_USB: return "USB";           default: return "OTHER";
  }
}

// the screen as data, once per pass (ui_state.h)
// share of the way from the start pressure to the target, 0..1, for the working sound (same as the run screen bar)
float workProgress() {
  const float cur = pump.estimating() ? pump.estimate() : sensor.bar(settings.calA, settings.calB);
  const float span = settings.target - pump.p0();
  if (fabsf(span) < 0.01f) return 1.0f;
  return constrain((cur - pump.p0()) / span, 0.0f, 1.0f);
}

void publishUi(int scr) {
  UiSnapshot u = uiRead();
  u.seq++; u.screen = (uint8_t)scr; u.menuPos = (uint8_t)menuPos; u.preset = settings.preset;
  u.state = (uint8_t)pump.state(); u.err = (uint8_t)pump.error(); u.armStage = armed ? armStage : 0;
  u.k1 = pump.compressorOn(); u.valve = pump.valveOpen(); u.noAir = noAir; u.inBand = pump.inBand(); u.offTarget = pump.offTarget();
  u.fake = g_fakeV >= 0; u.demo = g_demo;
  u.bar = sensor.bar(settings.calA, settings.calB); u.est = pump.estimate(); u.target = settings.target; u.staticBar = pump.staticBar(); u.p0 = pump.p0(); u.customEdit = customEdit; u.customStep = customStep; u.customWheels = customWheels;
  u.psi = settings.psi; for (int i = 0; i < N_PRESETS && i < 8; i++) u.presets[i] = settings.presetBar(i);
  u.menuSel = menuSel; u.purgeAvail = DEFLATE; u.purgeSel = purgeSel; u.purgeOpen = purgeOpen && pump.valveOpen(); u.purgeSpent = purgeSpent;
  u.purgeLeft = u.purgeOpen ? (uint8_t)min((pump.pulseLeft() + 999) / 1000, (uint32_t)255) : 0;
  u.filters = filtersDue(); u.wheels = settings.wheels;
  u.engLine = armed && idleDir(settings.target) == D_UP && *engText(engine()) ? (engine() == Eng::OFF ? 1 : engine() == Eng::NOMOD ? 2 : 3) : 0;
  u.aux1 = supply.volts(); u.runMs = pump.runMs(); u.phaseMs = pump.phaseMs(); u.adcFails = adc2::fails;
  uiPublish(u);
  ble::update(u);   // notify the phone (ble.h), nothing when BT is off
}

// ---------- setup / loop ----------
void setup() {
  // outputs first: compressor and K4 must never twitch at boot
  pinMode(PIN_K1, OUTPUT); digitalWrite(PIN_K1, LOW);
  if (PIN_K4 >= 0) { pinMode(PIN_K4, OUTPUT); digitalWrite(PIN_K4, LOW); }
  pinMode(PIN_HOLD, OUTPUT); digitalWrite(PIN_HOLD, HIGH);

  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Speaker.setVolume(255);   // 0.6.2, owner: the buzzer at full volume
#if BENCH_USB
  Serial.begin(115200);
  Serial.println("# Wrangler Air " FW_VERSION " bench: type help");
#endif
  M5.Display.setBrightness(255);   // always full brightness (sunlight)
  settings.load();
  settings.bootN++; settings.save();
  wlog::begin(settings.bootN);
  const esp_reset_reason_t rr = esp_reset_reason();
  wlog::ev("BOOT", wlog::kv("fw", FW_VERSION) + wlog::kv("reset", String(resetName(rr))) + wlog::kv("tyre", String(TYRES[settings.tyre].name)) + wlog::kv("air_L", settings.airL(), 0) + wlog::kv("target", settings.target, 2) +
                   wlog::kv("offset", settings.offset) + wlog::kv("c", settings.c, 2) + wlog::kv("offcap", settings.offCap()) + wlog::kv("rate", settings.rate, 4) +
                   wlog::kv("kTop", settings.kTop, 4) + wlog::kv("bias", settings.bias) + wlog::kv("dev", settings.dev) +
                   wlog::kv("learned", settings.learned ? "1" : "0") + wlog::kv("tauD", settings.tauD, 1) +
                   wlog::kv("learnedD", settings.learnedD ? "1" : "0") + wlog::kv("calA", settings.calA, 4) + wlog::kv("calB", settings.calB) +
                   wlog::kv("cmp_h", settings.cmpSec / 3600.0f, 2) + wlog::kv("vent_h", settings.ventSec / 3600.0f, 2) +
                   wlog::kv("svc_h", settings.svcHours(), 2) + presetsKv());
  applyRotation();     // WIDE / PORTRAIT, chosen in the menu
  sensor.begin();
  supply.begin();
  pump.begin(&sensor, &settings);
  cal.begin(&sensor, &settings);
  input::begin();
  input::queueBegin();
  ble::menuSource = menuBlob;      // the menu as a list for the phone
  dl::on = true;
  iconsBuild();                    // the carousel pictures, once (icons.h)
  if (settings.bt) ble::begin();   // menu BLUETOOTH, off by default
  supply.setTrim(settings.vtrim);
  supply.setEngineOnV(settings.engV);
  splash();          // outputs are already off; sensor and pump wait

  // supply dip (engine crank, loose -X7 contact): the restart cut the outputs; logged so it is not mistaken for AUX3 off
  if (rr == ESP_RST_BROWNOUT) wlog::ev("BROWNOUT_RESET", "");
  // the last start was a watchdog reset or a crash: outputs were cut by the restart, say so
  if (rr == ESP_RST_TASK_WDT || rr == ESP_RST_INT_WDT || rr == ESP_RST_WDT || rr == ESP_RST_PANIC) {
    const bool wdt = rr != ESP_RST_PANIC;
    wlog::ev(wdt ? "WATCHDOG_RESET" : "CRASH_RESET", wlog::kv("reason", String((int)rr)));
    dlClear(TFT_BLACK);
    drawLines({ {wdt ? "WATCHDOG RESET" : "CRASH RESET", F_TEXT, TFT_ORANGE}, {"outputs were switched off", F_SMALL, TFT_WHITE},
                {"check the tyres", F_SMALL, TFT_WHITE} }, 0, H() - 18);
    push();
    if (settings.snd != 1) for (int i = 0; i < 3; i++) { M5.Speaker.tone(1800, 120); delay(220); }
    delay(2500);
  }
  // watchdog on the main loop: no loop pass for WDT_MS = restart, and a restart drops both outputs
  esp_task_wdt_config_t wc = { .timeout_ms = WDT_MS, .idle_core_mask = 0, .trigger_panic = true };
  if (esp_task_wdt_reconfigure(&wc) != ESP_OK) esp_task_wdt_init(&wc);
  if (settings.wdog) esp_task_wdt_add(NULL);   // menu WATCHDOG
}

// a menu entry chosen (press on its card; the cards that lead somewhere first open over the screen, menuOpens)
bool menuOpens(int e) {
  switch (e) {
    case M_UNITS: case M_TYRE: case M_DEMO: case M_VALVE: case M_VCHECK: case M_ECONF: case M_PSTUCK: case M_VSTUCK:
    case M_HOSECHK: case M_RUNCHK: case M_WDOG: case M_SCREEN: case M_SOUND: case M_RSOUND: case M_ROFF: case M_RESET: case M_PRESET_RESET: return false;
    default: return true;   // groups, BACK, presets, EXIT and every entry with a screen of its own
  }
}
void menuSelect(int e) {
  if (e == -1) { menuPos = topPos(menuGroup); menuGroup = -1; return; }   // BACK: up, on the group just left
        if (e >= M_P0 && e <= M_P7) { presetIdx = e - M_P0; presetEdit = settings.presetBar(presetIdx); screen = Screen::PRESET_EDIT; }
        else if (e == M_PRESET_RESET) {   // two presses within 3 s
          if (presetResetArm && millis() - presetResetArm < 3000) {
            presetResetArm = 0;
            if (settings.resetPresets(pump.busy() || pump.pulsing() || cal.active())) { wlog::ev("PRESETS_RESET", presetsKv()); beep(); }
            else sound::refuse();
          } else presetResetArm = millis();
        }
        else if (e <= -2) { menuGroup = -2 - e; menuPos = 0; }                      // into a group
        else switch (e) {
          case M_CAL:     pump.stop(); cal.start(); calEngArm = false; screen = Screen::CAL; break;   // no IO TEST pulse left on (review item 5)
          case M_LEARN:   learnPos = 0; screen = Screen::LEARN_PICK; break;
          case M_SENSOR:  screen = Screen::SENSOR; break;
          case M_OUTPUT:  outPos = 0; screen = Screen::OUT_TEST; break;
          case M_UNITS:   settings.psi = !settings.psi; settings.save(); break;
          case M_TYRE: {  // press: next size; learned values are scaled by the air volume
            const uint8_t old = settings.tyre;
            settings.setTyre((settings.tyre + 1) % N_TYRE_SIZES);
            wlog::ev("TYRE", wlog::kv("from", String(TYRES[old].name)) + wlog::kv("to", String(TYRES[settings.tyre].name)) +
                             wlog::kv("air_L", settings.airL(), 0) + wlog::kv("rate", settings.rate, 4) + wlog::kv("tauD", settings.tauD, 1));
          } break;
          case M_OFFSET:  editItem = M_OFFSET; editIdx = offIdx(); screen = Screen::EDIT; break;
          case M_OFFMAX:  editItem = M_OFFMAX; editIdx = omxIdx(); screen = Screen::EDIT; break;
          case M_SETTLE:  editItem = M_SETTLE; editIdx = setIdx(); screen = Screen::EDIT; break;
          case M_DEMO:    // virtual tyres for the desk: never saved, off at every power-up
            g_demo = !g_demo; Sensor::simReset(); sensor.resetFilter(); wlog::ev("DEMO", wlog::kv("on", String(g_demo ? 1 : 0))); break;
          case M_VALVE:
            pump.stop();   // outputs off BEFORE g_valve changes (pump valve() closes K4 either way since 0.5.2)
            settings.valve = g_valve = !settings.valve;
            // with the valve the lowest target is 0.5 bar: the CUSTOM value too, not only the active target
            if (settings.target < TARGET_MIN) settings.target = TARGET_MIN;
            if (settings.custom < TARGET_MIN) settings.custom = TARGET_MIN;
            for (auto& row : settings.ptab) for (float& v : row) if (v < TARGET_MIN) v = TARGET_MIN;   // the preset table too (0.8.0)
            settings.save(); wlog::ev("VALVE", wlog::kv("on", String(g_valve ? 1 : 0))); break;
          case M_VCHECK:  settings.vcheck = !settings.vcheck; settings.save(); break;
          case M_VTRIM:   // set the shown AUX3 volts to the multimeter reading (needs the module and a voltage)
            if (supply.rawVolts() < VBAT_MIN_V) beep(3);
            else { trimEdit = settings.vtrim; editItem = M_VTRIM; screen = Screen::EDIT; }
            break;
          case M_ECONF:   settings.econfirm = !settings.econfirm; settings.save(); break;
          case M_ENGV:    engVEdit = settings.engV; editItem = M_ENGV; screen = Screen::EDIT; break;
          case M_PSTUCK:  settings.pchk = !settings.pchk; settings.save(); break;
          case M_VSTUCK:  settings.vchk2 = !settings.vchk2; settings.save(); break;
          case M_HOSECHK: settings.hosechk = !settings.hosechk; settings.save(); break;
          case M_RUNCHK:  settings.runchk = !settings.runchk; settings.save(); break;
          case M_WDOG:
            settings.wdog = !settings.wdog; settings.save();
            if (settings.wdog) esp_task_wdt_add(NULL); else esp_task_wdt_delete(NULL);
            wlog::ev("WATCHDOG", wlog::kv("on", String(settings.wdog ? 1 : 0))); break;
          case M_SOUND:   settings.snd = (settings.snd + 1) % 3; settings.save(); break;
          case M_RUPDATE:   // 1.1.0: offer the remote to push the main firmware it carries; never during a run
            if (ble::remoteSound() < 0 || pump.busy() || pump.pulsing() || cal.active()) sound::refuse();
            else { ble::offerStart(); rupdT = millis(); rupdMsg = ""; rupdPhone = false; screen = Screen::RUPD; wlog::ev("OTA_REMOTE", "offer=1;"); }
            break;
          case M_ROFF:    if (ble::remoteSound() < 0) sound::refuse(); else { ble::roffSeq = (ble::roffSeq + 1) & 0xFF; ble::remoteSnd = -1; beep(); } break;   // the remote goes off
          case M_RSOUND:  if (ble::remoteSound() < 0) sound::refuse(); else ble::remoteSoundSet(!ble::remoteSound()); break;   // no remote on the link: refused
          case M_SCREEN:  settings.rot = (settings.rot + 1) % 4; settings.save(); applyRotation(); break;
          case M_RESET:   // two presses within 3 s, so a stray click cannot wipe what was learned
            if (resetArm && millis() - resetArm < 3000) { settings.resetLearning(); wlog::ev("RESET_LEARNING", ""); beep(); resetArm = 0; }
            else resetArm = millis();
            break;
          case M_UPDATE:  pump.stop(); ble::end(); ota.start(&settings.psi, settings.wifiPass); screen = Screen::OTA; break;   // Wi-Fi and BLE never together
          case M_BT:      btPos = 0; btForgetArm = 0; screen = Screen::BT; break;
          case M_WIFIPASS:
            strncpy(wifiPassEdit, settings.wifiPass, sizeof wifiPassEdit);
            wifiPassEdit[sizeof wifiPassEdit - 1] = 0;
            if (!wifiPassEdit[0]) strncpy(wifiPassEdit, OTA_PASS, sizeof wifiPassEdit);
            wifiPassPos = 0; screen = Screen::WIFI_PASS; break;
          case M_VERSION: screen = Screen::VERSION; break;
          case M_HOURS:   screen = Screen::HOURS; break;
          default: screen = Screen::MAIN; break;
        }
}

void loop() {
  ble::runOn = pump.state() != PState::IDLE || pump.pulsing() || cal.active();   // 1.2.0: any controller may stop it
  {   // longest pass since the last RUN start (logged in END): the filters run on time, this shows how slow it got
    static uint32_t lastPass = 0; const uint32_t t = millis();
    if (lastPass && t - lastPass > g_loopMaxMs) g_loopMaxMs = t - lastPass;
    lastPass = t;
  }
  if (settings.wdog) esp_task_wdt_reset();
  sound::quiet = settings.snd == 1 || (settings.snd == 2 && ble::connected() > 0);
  sound::update();
  markAppValid();
  M5.update();
  // ADC2 (G13 sensor, G15 AUX3) can not be read while Wi-Fi is on: keep the last values instead of reading junk
  // (the slow AUX3 filter would otherwise drift to 0 and show NO VOLTAGE for a while after UPDATE)
  if (!ota.running()) { sensor.update(); supply.update(); }
  // idle for the stuck-output checks: nothing of ours drives K1 / K4. Calibration pumps K1 directly (calibration.h),
  // so it must count as busy, or PUMP CHECK sees its rise as "no signal, pressure rising" and stops it.
  {
    const bool calPump = cal.state() == CState::PUMPING;
    GuardIn gi;
    gi.now = millis();
    gi.idle = !pump.busy() && !pump.pulsing() && !cal.active() && !ota.running() && !g_demo;
    gi.fault = sensor.fault(); gi.p = sensor.bar(settings.calA, settings.calB);
    gi.vchkOn = settings.vchk2 && g_valve; gi.pchkOn = settings.pchk;
    gi.pumpBusy = pump.busy(); gi.calActive = cal.active();
    gi.compressorOn = pump.compressorOn() || calPump;
    gi.voltOk = settings.vcheck && supply.fitted(); gi.volts = supply.volts();
    switch (guards.update(gi)) {
      case GuardEv::VALVE_STUCK:
        wlog::ev("VALVE_STUCK", wlog::kv("p", gi.p) + wlog::kv("rate", guards.rate(), 4)); pump.valveStuck(gi.p); break;
      case GuardEv::PUMP_STUCK:
        wlog::ev("PUMP_STUCK", wlog::kv("p", gi.p) + wlog::kv("rise", guards.rise()) + wlog::kv("high", String(guards.high() ? 1 : 0)));
        pump.pumpStuck(gi.p); break;
      case GuardEv::LOW_V:   // run: ERR LOW VOLTAGE; IO TEST / USB "k1 on": output off; calibration: CAL FAILED
        wlog::ev("LOW_VOLTAGE", wlog::kv("aux1", gi.volts, 1) + wlog::kv("in", String(calPump ? "CAL" : pump.busy() ? "RUN" : "PULSE")));
        if (calPump) cal.fail("low_voltage"); else pump.lowVoltage();
        break;
      default: break;
    }
  }
  pump.update();
  if (!pump.busy()) settings.useWheels(4);   // a CUSTOM run on fewer wheels is over: learning back to the 4-wheel volume
  cal.update();
  countHours();
  traceStep();
#if BENCH_USB
  benchLoop();
#endif
  ota.update();

  {   // working rattle while a run pumps or vents (sound.h)
    static uint32_t lastTick = 0;
    if (pump.busy() && (pump.compressorOn() || pump.valveOpen()) && !sound::busy() && millis() - lastTick >= sound::workEveryMs(pump.valveOpen(), workProgress())) {
      lastTick = millis(); sound::work(pump.valveOpen());
    }
    // PURGE: "trrrr" for as long as the knob holds the valve open
    if (purgeOpen && pump.valveOpen() && !sound::busy() && millis() - lastTick >= PURGE_RATTLE_MS) { lastTick = millis(); sound::purge(); }
  }
  int steps; input::Btn b;           // b not const: MAIN swallows the press that stopped a run
  input::take(steps, b);              // knob and (later) phone through one queue (input.h)
  // the phone back key (0.7.2): in a menu group one level up, on the main screen nothing (the app handles it),
  // anywhere else the same as a hold (each screen's own way back)
  if (b == input::Btn::BACK && car::openT) { car::openT = 0; b = input::Btn::NONE; }   // back while a card opens: the choice is dropped
  if (b == input::Btn::BACK) {
    if (screen == Screen::MENU && menuGroup >= 0) { menuPos = topPos(menuGroup); menuGroup = -1; b = input::Btn::NONE; }
    else if (screen == Screen::MAIN) b = input::Btn::NONE;
    // 0.7.7, owner on the phone: "I cannot leave FILTERS CLEANED". On the two HOURS screens a hold is not the way back:
    // it opens the question and then resets the service counter, so the back key looped between them. A press there.
    else if (screen == Screen::HOURS || screen == Screen::HOURS_CONF) b = input::Btn::SHORT;
    else b = input::Btn::LONG;
  }
  // 0.9.0: a card is opening over the screen (OPEN_MS): the knob waits, then what was chosen happens
  if (car::openT) {
    steps = 0; b = input::Btn::NONE;
    if (millis() - car::openT >= car::OPEN_MS) {
      const int k = car::openKind, a = car::openArg; car::openT = 0;
      if (k == 1 && screen == Screen::MAIN && pump.state() == PState::IDLE) { screen = Screen::MENU; menuPos = 0; menuGroup = -1; sound::menuIn(); }
      else if (k == 2 && screen == Screen::MENU) menuSelect(a);
    }
  }
  // input feedback (0.6.2): tick on a turn, click on a press, a lower tone on a hold, a three-note call when the hold opens
  // the menu. Skipped while a result / error sound plays; a turn is silent during a run (it does nothing there).
  if (!sound::busy()) {
    if (b == input::Btn::SHORT) sound::click();
    else if (b == input::Btn::LONG) { if (screen == Screen::MAIN && purgeSel) {} else if (screen == Screen::MAIN && !pump.busy()) sound::menuIn(); else sound::hold(); }   // PURGE: a hold is the valve, no menu call
    else if (steps && !pump.busy()) sound::tick();
  }

  // a run result or an error is announced on every screen (review item 6): VALVE / PUMP CHECK or a failing run used to
  // stay silent while the menu (or SENSOR, HOURS ...) was open. Errors bring the main screen up, except in CAL and OTA.
  {
    static PState prev = PState::IDLE;
    const PState ps = pump.state();
    if (ps != prev) {
      if (ps == PState::ERROR) {
        sound::error(pump.error());
        if (screen != Screen::MAIN && screen != Screen::CAL && screen != Screen::OTA) { screen = Screen::MAIN; b = input::Btn::NONE; steps = 0; }
        disarm("ERROR");
      } else if (ps == PState::DONE) {
        if (pump.inBand()) sound::inBand(); else if (pump.offTarget()) sound::offTarget(); else sound::done();
      }
      prev = ps;
    }
  }

  // PURGE can only hold the valve on the main screen, on its own position (an error brings MAIN up with the position kept,
  // the pulse is already off then; this covers every other way out)
  if (purgeOpen && (screen != Screen::MAIN || !purgeSel)) { pump.pulseOff(); purgeOpen = false; }
  if (screen != Screen::MAIN || !purgeSel) input::phoneHold(false);

  // 1.1.0: the phone asks to update this unit (INPUT 15): the same offer as UPDATE FROM REMOTE, only on the idle main screen
  if (ble::offerAsked) {
    ble::offerAsked = false;
    if (screen == Screen::MAIN && pump.state() == PState::IDLE && !pump.pulsing() && !cal.active()) {
      ble::offerStart(); rupdT = millis(); rupdMsg = ""; rupdPhone = true; screen = Screen::RUPD; wlog::ev("OTA_PHONE", "offer=1;");
    } else sound::refuse();
  }
  switch (screen) {
    case Screen::MAIN: {
      updateNoAir();
      if (armed && steps) { disarm("KNOB"); steps = 0; }               // a turn only cancels the armed start
      if (armed && millis() - armT >= ARM_MS) disarm("TIMEOUT");
      if (purgeSel && !DEFLATE) purgeSel = false;                        // VALVE switched off: no PURGE position
      if (menuSel) purgeSel = false;
      if (steps && !pump.busy() && !purgeOpen) {
        // 0.9.0, owner: the modes are a carousel, one card per step, round: the presets at or above the lowest target
        // (config.h PRESETS, high to low, CUSTOM last), PURGE (valve fitted, 0.8.4), MENU. Clockwise brings the next
        // card, the first of the small ones waiting below (before 0.9.0 clockwise went to the higher pressure).
        int pos[12]; const int n = ringList(pos);
        int cur = 0; for (int k = 0; k < n; k++) if (pos[k] == ringNow()) cur = k;
        cur = ((cur + steps) % n + n) % n;
        menuSel = pos[cur] == POS_MENU; purgeSel = pos[cur] == POS_PURGE;
        if (menuSel) sound::edge();   // the end of the ring
        if (pos[cur] < N_PRESETS) { settings.preset = pos[cur]; settings.target = settings.presetBar(pos[cur]); }
        pump.clearResult();
      }
      static bool dirty = false; static uint32_t lastTurn = 0;
      if (steps) { dirty = true; lastTurn = millis(); }
      if (dirty && millis() - lastTurn > 2000) { settings.save(); dirty = false; }   // spare the flash

      if (purgeSel) {
        // PURGE: the valve is open only while the knob is down (the real pin, not a queued event) or the phone keeps
        // repeating that its knob is held (0.8.5, input.h phoneHold); a phone or USB press alone does nothing here. Opens as an OUTPUT TEST valve pulse capped at PURGE_MAX_MS: compressor forced off,
        // refused during a run, closed by a sensor fault, idle VALVE / PUMP checks paused while it is open.
        disarm("PURGE");
        const bool phone = input::phoneHeld(), any = input::btnDown || phone;
        const bool down = phone || (input::btnDown && millis() - input::btnT >= PURGE_DEBOUNCE_MS);
        if (!any) purgeSpent = false;
        if (down && !purgeOpen && !purgeSpent && pump.state() == PState::IDLE) {
          if (pump.pulse(true, PURGE_MAX_MS)) { purgeOpen = true; wlog::ev("PURGE", wlog::kv("p", sensor.bar(settings.calA, settings.calB)) + wlog::kv("src", String(phone ? "PHONE" : "KNOB"))); }
          else { purgeSpent = true; sound::refuse(); }
        }
        if (purgeOpen && (!any || !pump.pulsing())) {   // released, or the cap / a sensor fault closed the valve
          if (pump.pulsing()) { pump.pulseOff(); pump.update(); }
          purgeOpen = false; purgeSpent = any;
        }
        if (b == input::Btn::SHORT && (pump.state() == PState::DONE || pump.state() == PState::ERROR)) pump.clearResult();
        b = input::Btn::NONE;   // no start and no menu from this position: turn to a preset first
      }
      // stop never needs two presses: while running any press stops, a short or medium one on release, a hold at 2 s
      // (the hold used to fire LONG, which is ignored during a run, and its release then gave nothing: the run went on)
      const bool stopNow = pump.busy() && (b == input::Btn::SHORT || b == input::Btn::MID || b == input::Btn::LONG);
      if (stopNow) { pump.stop(); b = input::Btn::NONE; }   // the same hold must not open the menu right after the stop
      else if (b == input::Btn::SHORT && menuSel && pump.state() == PState::IDLE) { disarm("MENU"); car::open(1, 0); }   // the MENU card opens over the screen, then the menu
      else if (b == input::Btn::SHORT && menuSel) pump.clearResult();
      else if (b == input::Btn::SHORT) {
        if (pump.state() == PState::DONE || pump.state() == PState::ERROR) pump.clearResult();
        else if (startBlocked()) { disarm("NO_AIR"); sound::refuse(); }                  // CONNECT SYSTEM: nothing to start
        else if (armed && armStage == 1 && idleDir(settings.target) == D_UP && engConfirm()) {   // engine off / unknown: confirm first
          armStage = 2; armT = millis(); wlog::ev("ENGINE_CONFIRM", wlog::kv("eng", String(engText(engine()))) + wlog::kv("aux1", supply.volts(), 1));
        }
        else if (armed) {   // second press within ARM_MS: go
          armed = false; armStage = 0;
          settings.useWheels(settings.preset == P_CUSTOM ? settings.wheels : 4);
          pump.start();
        }
        else if (settings.preset == P_CUSTOM) { customEdit = settings.custom; customWheels = settings.wheels; customStep = 0; screen = Screen::CUSTOM; }   // check the value first
        else arm();
      }
      if (b == input::Btn::LONG && !pump.busy()) { disarm("LONG"); screen = Screen::MENU; menuPos = 0; menuGroup = -1; }
      drawMain();
    } break;

    case Screen::MENU:
      if (steps) {
        const int n = menuLen(); menuPos = ((menuPos + steps) % n + n) % n;   // round, at every level
        const int e = menuEntry(menuPos);
        if (e == -1 || e == M_EXIT) sound::edge();   // the end of the ring: BACK in a group, EXIT on the top level
      }
      if (b == input::Btn::LONG) { screen = Screen::MAIN; menuGroup = -1; }          // hold leaves the menu from any level
      if (b == input::Btn::SHORT) {
        const int e = menuEntry(menuPos);
        if (menuOpens(e)) { car::open(2, e); b = input::Btn::NONE; }                 // 0.9.0: the card opens first (carOpenDone)
      }
      if (b == input::Btn::SHORT) menuSelect(menuEntry(menuPos));
      if (screen == Screen::MENU) drawMenuCarousel();
      break;



    case Screen::EDIT:
      if (editItem == M_ENGV) {   // turn: 0.1 V, 1 s press: default, press: save, hold: back
        if (steps) engVEdit = constrain(roundf(engVEdit * 10 + steps) / 10.0f, ENGV_MIN, ENGV_MAX);
        if (b == input::Btn::MID) engVEdit = ENGINE_ON_V;
        if (b == input::Btn::SHORT) {
          wlog::ev("ENGINE_V", wlog::mv("on", settings.engV, engVEdit, 1) + wlog::kv("aux1", supply.volts(), 2));
          settings.engV = engVEdit; settings.save(); supply.setEngineOnV(engVEdit); beep(); screen = Screen::MENU;
        }
        if (b == input::Btn::LONG) screen = Screen::MENU;
        if (screen == Screen::EDIT) drawEngV(engVEdit);
        break;
      }
      if (editItem == M_VTRIM) {   // turn: shown volts +/-0.05 V, press: save, hold: back
        const float raw = supply.rawVolts();
        if (steps && raw > 1) trimEdit = constrain((raw * trimEdit + steps * 0.05f) / raw, VTRIM_MIN, VTRIM_MAX);
        if (b == input::Btn::SHORT) {
          wlog::ev("AUX3_TRIM", wlog::mv("trim", settings.vtrim, trimEdit, 4) + wlog::kv("aux1", raw * trimEdit, 2));
          settings.vtrim = trimEdit; settings.save(); supply.setTrim(trimEdit); beep(); screen = Screen::MENU;
        }
        if (b == input::Btn::LONG) screen = Screen::MENU;
        if (screen == Screen::EDIT) drawTrim(raw * trimEdit, trimEdit);
        break;
      }
      if (steps) editIdx = constrain(editIdx + steps, 0, editItem == M_OFFSET ? OFF_N : editItem == M_OFFMAX ? OMX_N : SET_N);
      if (b == input::Btn::SHORT) {
        if (editItem == M_OFFSET) { settings.offAuto = editIdx == 0; if (editIdx) settings.offManual = offVal(editIdx); }
        else if (editItem == M_OFFMAX) {
          settings.omAuto = editIdx == 0; if (editIdx) settings.omMan = omxVal(editIdx);
          wlog::ev("OFFSET_MAX", wlog::kv("auto", String(settings.omAuto ? 1 : 0)) + wlog::kv("cap", settings.offCap()));
        }
        else                      { settings.settleAuto = editIdx == 0; if (editIdx) settings.settleManual = setVal(editIdx); }
        settings.save(); beep(); screen = Screen::MENU;
      }
      if (b == input::Btn::LONG) screen = Screen::MENU;   // leave without saving
      if (screen == Screen::EDIT) drawEdit();
      break;

    case Screen::PRESET_EDIT: {   // menu PRESETS: turn 0.1 bar (1 psi), press save, 1 s press the factory value, hold back
      if (steps) {
        if (settings.psi) presetEdit = (roundf(presetEdit * PSI_PER_BAR) + steps) / PSI_PER_BAR;
        else presetEdit = roundf(presetEdit * 10 + steps) / 10.0f;
        presetEdit = constrain(presetEdit, (float)TARGET_MIN, TARGET_MAX);
      }
      if (b == input::Btn::MID) presetEdit = settings.presetFactory(presetIdx);   // DEFAULT: shown, saved by the next press
      if (b == input::Btn::SHORT) {
        const float was = settings.presetBar(presetIdx);
        if (settings.setPresetBar(presetIdx, presetEdit, pump.busy() || pump.pulsing() || cal.active())) {
          wlog::ev("PRESET_SET", wlog::kv("name", String(PRESETS[presetIdx].name)) + wlog::kv("tyre", String(TYRES[settings.tyre].name)) +
                                 wlog::mv("bar", was, settings.presetBar(presetIdx), 2) + wlog::kv("target", settings.target, 2));
          beep();
        } else sound::refuse();
        screen = Screen::MENU;
      }
      if (b == input::Btn::LONG) screen = Screen::MENU;   // leave without saving
      if (screen == Screen::PRESET_EDIT) drawPresetEdit();
    } break;

    case Screen::CUSTOM:   // CUSTOM preset: turn 0.1 bar, press = save and arm, long = cancel
      updateNoAir();
      if (customStep == 0) {   // pressure, 0.1 steps
        if (steps) customEdit = roundf(constrain(customEdit + steps * TARGET_STEP, TARGET_MIN, TARGET_MAX) * 10) / 10.0f;
        if (b == input::Btn::SHORT) customStep = 1;
        if (b == input::Btn::LONG) screen = Screen::MAIN;
      } else {                 // number of wheels on the line: the air volume and the learning scale with it
        if (steps) customWheels = constrain((int)customWheels + steps, 1, 4);
        if (b == input::Btn::SHORT) {
          customEdit = constrain(customEdit, (float)TARGET_MIN, TARGET_MAX);   // pressed without turning: still within limits
          settings.custom = settings.target = customEdit; settings.wheels = customWheels; settings.save();
          wlog::ev("CUSTOM_SET", wlog::kv("custom", settings.custom, 2) + wlog::kv("wheels", String(settings.wheels)));
          screen = Screen::MAIN;
          arm();                                                       // then press again to start
        }
        if (b == input::Btn::LONG) customStep = 0;
      }
      if (screen == Screen::CUSTOM) drawCustom();
      break;

    case Screen::LEARN_PICK:   // LEARN INFLATE / LEARN DEFLATE (valve builds) / BACK
      if (steps) { learnPos = constrain(learnPos + steps, 0, LEARN_N - 1); if (learnPos == LEARN_N - 1) sound::edge(); }   // BACK
      if (b == input::Btn::LONG) screen = Screen::MENU;
      if (b == input::Btn::SHORT) {
        const Mode m = learnItem(learnPos);
        const float now = sensor.bar(settings.calA, settings.calB);
        if (m == Mode::NONE) screen = Screen::MENU;
        else if (sensor.fault() || now <= LEARN_MIN_BAR) { learnMsg = "CONNECT SYSTEM"; screen = Screen::LEARN_MSG; }
        else if (m == Mode::DEF && now < LEARN_DEF_MIN_BAR) { learnMsg = String("PUMP UP TO ") + fmt(LEARN_DEF_MIN_BAR) + " FIRST"; screen = Screen::LEARN_MSG; }
        else { learnSel = m; learnArm = false; screen = Screen::LEARN_CONF; }
      }
      if (screen == Screen::LEARN_PICK) drawLearnPick();
      break;

    case Screen::LEARN_CONF:
      if (b == input::Btn::LONG) screen = Screen::LEARN_PICK;
      if (b == input::Btn::SHORT) {
        if (learnSel == Mode::INF && engConfirm() && !learnArm) learnArm = true;    // engine off / unknown: one more press
        else { learnArm = false; pump.learnTest(learnSel); screen = Screen::MAIN; }
      }
      if (b == input::Btn::LONG) learnArm = false;
      if (screen == Screen::LEARN_CONF) drawLearnConf();
      break;

    case Screen::LEARN_MSG:
      if (b == input::Btn::SHORT || b == input::Btn::LONG) screen = Screen::LEARN_PICK;
      else drawLearnMsg(learnMsg);
      break;

    case Screen::CAL:
      if (steps) cal.turn(steps);
      // while the compressor pumps a medium press (0.5-2 s) aborts too, like a stop during a run; elsewhere only SHORT confirms
      if ((b == input::Btn::SHORT || b == input::Btn::MID) && (cal.state() == CState::PUMPING || cal.state() == CState::SETTLING)) cal.abort();
      else if (b == input::Btn::SHORT) {
        if (cal.state() == CState::ZERO_WAIT && engConfirm() && !calEngArm) {   // engine off / unknown: one more press
          calEngArm = true; wlog::ev("ENGINE_CONFIRM", wlog::kv("in", String("CAL")) + wlog::kv("aux1", supply.volts(), 1));
        } else { calEngArm = false; cal.press(); }
      }
      if (b == input::Btn::LONG) cal.abort();
      if (!cal.active()) screen = Screen::MAIN; else drawCal();
      break;

    case Screen::RUPD:   // 1.1.0: UPDATE FROM REMOTE: the remote has the key (OTAKEY) and answers 13 / 14
      if (b == input::Btn::LONG || (b == input::Btn::SHORT && rupdMsg.length())) { ble::offerStop(); screen = Screen::MENU; break; }
      if (!rupdMsg.length()) {
        if (ble::offerReply == 1) {             // go: Bluetooth off, the access point with the one-time password, one upload
          wlog::ev("OTA_REMOTE", "go=1;");
          pump.stop(); otaRemote = true; ble::offerStop(); ble::end();
          ota.start(&settings.psi, ble::offerPass, 120000UL);
          screen = Screen::OTA; break;
        }
        if (ble::offerReply == 0) { ble::offerStop(); rupdMsg = rupdPhone ? "CANCELLED ON THE PHONE" : "THE REMOTE HAS NOTHING NEWER"; wlog::ev("OTA_REMOTE", "none=1;"); }
        else if (millis() - rupdT > (rupdPhone ? 30000UL : 10000UL)) { ble::offerStop(); rupdMsg = rupdPhone ? "NO ANSWER FROM THE PHONE" : "NO ANSWER FROM THE REMOTE"; wlog::ev("OTA_REMOTE", "noanswer=1;"); }
      }
      drawRupd(rupdMsg);
      break;

    case Screen::OTA:
      if (b == input::Btn::LONG) { ota.stop(); screen = Screen::MAIN; }
      else if (!ota.running()) screen = Screen::MAIN;                  // Wi-Fi switched itself off after 10 min without requests
      else drawOta();
      if (screen != Screen::OTA) { otaRemote = false; if (settings.bt) ble::begin(); }   // BLE back after the Wi-Fi session
      break;

    case Screen::BT:   // menu BLUETOOTH: [x] BT ON / PAIR A PHONE / BIND REMOTE / FORGET ALL / BACK
      if (steps) { btPos = ((btPos + steps) % BT_ROWS + BT_ROWS) % BT_ROWS; if (btPos == BT_ROWS - 1) sound::edge(); }
      if (b == input::Btn::LONG) { ble::pairStop(); screen = Screen::MENU; }
      if (b == input::Btn::SHORT) {
        if (ble::pairing()) ble::pairStop();                           // any press closes the PIN window
        else switch (btPos) {
          case 0: settings.bt = !settings.bt; settings.save(); if (settings.bt) ble::begin(); else ble::end(); break;
          case 1: if (!ble::pairStart()) beep(3); break;               // BT off or 3 devices bonded already
          case 2: if (!ble::pairStart(true)) beep(3); break;           // 0.8.8: the hand remote, fixed key, no PIN to type
          case 3:                                                      // two presses within 3 s, like RESET LEARNING
            if (!ble::on) beep(3);
            else if (btForgetArm && millis() - btForgetArm < 3000) { ble::forgetAll(); btForgetArm = 0; beep(); }
            else btForgetArm = millis();
            break;
          default: screen = Screen::MENU; break;
        }
      }
      if (screen == Screen::BT) drawBt();
      break;

    case Screen::VERSION:
      if (b == input::Btn::SHORT || b == input::Btn::LONG) screen = Screen::MENU;
      else drawVersion();
      break;

    case Screen::OUT_TEST:   // IO TEST: COMPRESSOR (K1) / VALVE (K4) / BACK: press = on (up to 30 s) / off, never both
      if (steps) { outPos = constrain(outPos + steps, 0, OUT_N - 1); if (outPos == OUT_N - 1) sound::edge(); }   // BACK
      if (b == input::Btn::LONG) { pump.stop(); screen = Screen::MENU; }
      if (b == input::Btn::MID && pump.pulsing()) pump.stop();          // a medium press switches an output off, never on
      if (b == input::Btn::SHORT) {
        if (outPos == OUT_N - 1) { pump.stop(); screen = Screen::MENU; }
        else {
          const bool v = outPos == 1, wasThis = pump.pulsing() && pump.pulseIsValve() == v;
          pump.pulseOff(); pump.update();                              // whatever was on goes off first
          if (!wasThis && !pump.pulse(v, IO_HOLD_MS)) beep();          // a run is active
        }
      }
      if (screen == Screen::OUT_TEST) drawOutTest();
      break;

    case Screen::HOURS:
      if (b == input::Btn::SHORT) screen = Screen::MENU;
      if (b == input::Btn::LONG) screen = Screen::HOURS_CONF;
      if (screen == Screen::HOURS) drawHours(false);
      break;

    case Screen::HOURS_CONF:   // hold 2 s again: the filter service counter starts from zero
      if (b == input::Btn::SHORT) screen = Screen::HOURS;
      if (b == input::Btn::LONG) {
        wlog::ev("FILTER_RESET", wlog::kv("svc_h", settings.svcHours(), 2) + wlog::kv("cmp_h", settings.cmpSec / 3600.0f, 2));
        settings.svcSec = settings.cmpSec; settings.save(); beep(); screen = Screen::HOURS;
      }
      if (screen == Screen::HOURS_CONF) drawHours(true);
      break;


    case Screen::WIFI_PASS: {   // edit AP password (8 chars, A-Z 0-9), stored in NVS, used by ota.h
      const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
      const int AL = sizeof(alphabet) - 1;
      if (steps) {
        char& ch = wifiPassEdit[wifiPassPos];
        int idx = 0; while (idx < AL && alphabet[idx] != ch) idx++;
        if (idx >= AL) idx = 0;
        idx = (idx + steps) % AL; if (idx < 0) idx += AL;
        ch = alphabet[idx];
      }
      if (b == input::Btn::SHORT) {
        if (wifiPassPos < 7) wifiPassPos++;
        else {
          wifiPassEdit[8] = 0;
          strncpy(settings.wifiPass, wifiPassEdit, sizeof settings.wifiPass);
          settings.wifiPass[sizeof settings.wifiPass - 1] = 0;
          settings.save();
          wlog::ev("WIFI_PASS", "changed=1;");
          beep(); screen = Screen::MENU;
        }
      }
      if (b == input::Btn::LONG) screen = Screen::MENU;
      if (screen == Screen::WIFI_PASS) drawWifiPass(wifiPassEdit, wifiPassPos);
    } break;

    case Screen::SENSOR:
      if (b == input::Btn::SHORT || b == input::Btn::LONG) screen = Screen::MENU;
      else drawSensor();
      break;
  }
  publishUi((int)screen);
  delay(20);
}
