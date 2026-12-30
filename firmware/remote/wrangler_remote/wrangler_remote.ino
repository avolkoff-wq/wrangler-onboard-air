// Wrangler Air REMOTE (rconfig.h): the main unit's screen and knob on a second DinMeter, on its battery.
//   power on   hold the knob about a second (bar "HOLD: SWITCH ON"); a short press in a pocket switches it off again
//   power off  hold the knob 3 s: at 2 s the bar says "RELEASE: MENU", keep holding and the red bar runs to "OFF"
//   by itself  no main unit for 2 min, or linked and nothing touched for 3 min with no run on
// USB (115200): id, status, flip, sound, rota, check, forget, off. `id` answers "REMOTE", so the two DinMeters on one computer are told apart.
#include <M5Unified.h>
#include <Preferences.h>
#include <esp_mac.h>
#include "rconfig.h"
#include "proto.h"
#include "link.h"
#include "board.h"
#include "render.h"
#include "rsound.h"
#include "lmenu.h"
#include "rota.h"

M5Canvas canvas(&RDISPLAY);   // the main unit's screen size (240 x 135 / 135 x 240); remote 2 shows it in the round
using render::W; using render::H;

// ---------- knob (as the main unit's input.h) ----------
volatile int32_t encCount = 0; volatile uint8_t encPrev = 0;
void IRAM_ATTR encIsr() {
  static const int8_t table[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
  const uint8_t s = (digitalRead(board::ENC_A) << 1) | digitalRead(board::ENC_B);
  encCount += table[(encPrev << 2) | s];
  encPrev = s;
}
int takeSteps() {
  static int32_t last = 0;
  noInterrupts(); const int32_t c = encCount; interrupts();
  const int32_t d = (c - last) / 4;
  last += d * 4;
  return (int)d;
}
inline bool btnPressed() { return board::pressed(); }

// ---------- settings ----------
bool flip = false;   // the screen turned 180 degrees (knob on the other side)
uint8_t offIdx = OFF_MIN_DEFAULT;   // AUTO OFF without a link: OFF_MINUTES[offIdx]
void loadSettings() { Preferences p; p.begin("remote", true); flip = p.getBool("flip", false); sndOn = p.getBool("snd", true); offIdx = p.getUChar("offm", OFF_MIN_DEFAULT); if (offIdx >= sizeof(OFF_MINUTES)) offIdx = OFF_MIN_DEFAULT; p.end(); }
void saveSettings() { Preferences p; p.begin("remote", false); p.putBool("flip", flip); p.putBool("snd", sndOn); p.putUChar("offm", offIdx); p.end(); }

bool wide = true;    // follows the main unit's frame: WIDE 240 x 135 or PORTRAIT 135 x 240
void applyRotation() {
#if defined(BOARD_KNOB18)
  // the round panel does not turn: the canvas takes the main unit's shape, present() turns and zooms it (FLIP: 180)
  canvas.deleteSprite(); canvas.createSprite(wide ? 240 : 135, wide ? 135 : 240);
  return;
#endif
  // owner 30.12: wide with the knob on the LEFT, portrait with the knob at the bottom (as the main unit's rot 3 / 2); FLIP turns either way
  // as the main unit's panelRot: 0 knob up, 1 right, 2 down, 3 left on a panel whose rotation 0 is wide (the DinMeter)
  static int wide0 = -1;
  if (wide0 < 0) { M5.Display.setRotation(0); wide0 = M5.Display.width() > M5.Display.height() ? 1 : 0; }
  static const uint8_t MAP[4] = {1, 0, 3, 2};
  const uint8_t r = wide ? (flip ? 1 : 3) : (flip ? 0 : 2);   // wide: knob left, portrait: knob down; FLIP the other way
  M5.Display.setRotation(wide0 ? MAP[r] : r);
  canvas.deleteSprite();
  canvas.createSprite(M5.Display.width(), M5.Display.height());
}
#if defined(BOARD_KNOB18)
#include "roundview.h"
// remote 2: the round 360 x 360 screen. A carousel is laid out round (roundview.h); any other screen is the canvas,
// zoomed 1.3 x in the middle (240 x 135 at 1.3 fits inside the circle)
M5Canvas screen(&RDISPLAY);
bool roundOn = false;
void present() {
  if (!screen.getBuffer()) { screen.setPsram(true); screen.setColorDepth(16); screen.createSprite(roundv::S, roundv::S); }
  const uint32_t now = millis();
  if (roundOn) {
    roundv::draw(screen, now, [&](const fx::Item& it, float x, float y, float w, float h) {
      (void)h;
      if (it.aux == fx::ICON_PURGE) {   // the tyre is drawn into the canvas (free in this mode) and zoomed onto the screen
        canvas.fillSprite(TFT_BLACK); render::drawPurgeIcon(0, 0, 104, it.col & 1, TFT_BLACK);
        const float z = w / 104.0f, cx = canvas.width() / 2.0f, cy = canvas.height() / 2.0f;
        canvas.pushRotateZoomWithAA(&screen, x + (cx) * z, y + (cy) * z, 0, z, z, TFT_BLACK);
        return true;
      }
      const render::IconEnt* e = render::findIcon(it.col);
      if (!e) return false;
      auto suv = [](float sx, float sy, float s, float ang, uint16_t col) { render::drawSuvOn(screen, sx, sy, s, ang, col); };
      fx::strokes(screen, render::iconPool + e->off, e->n, x, y, e->refW ? w / e->refW : 1.0f, suv);
      return true;
    });
  } else {
    screen.fillSprite(TFT_BLACK);
    canvas.pushRotateZoomWithAA(&screen, roundv::CX, roundv::CY, flip ? 180 : 0, 1.3f, 1.3f);
  }
  if (render::holdFrac >= 0) {   // the hold: an arc along the edge from the top, clockwise, and its words at the bottom
    screen.fillArc(roundv::CX, roundv::CY, 179, 172, -90, -90 + 360 * render::holdFrac, render::holdCol);
    render::Font f = &fonts::Font2; screen.setFont(f); screen.setTextColor(TFT_WHITE); screen.setTextDatum(middle_center);
    screen.drawString(render::holdText, roundv::CX, roundv::S - 34);
  }
  screen.pushSprite(0, 0);
}
void push() { present(); render::holdFrac = -1; roundOn = false; }   // round only for the frame draw() just built
#else
void push() { canvas.pushSprite(0, 0); render::holdFrac = -1; }
#endif

void printId(const char* tail) {
  uint8_t m[6]; esp_read_mac(m, ESP_MAC_BT);
  Serial.printf("# Wrangler Air REMOTE %s  role=REMOTE  bt=%02x:%02x:%02x:%02x:%02x:%02x%s\n", RFW_VERSION, m[0], m[1], m[2], m[3], m[4], m[5], tail);
}

// ---------- power ----------
// Off: the battery is cut by HOLD low. On USB power the chip keeps running, so the screen goes dark and the knob held
// ON_HOLD_MS starts it again; the same wait catches a finger still on the knob, so the remote does not switch itself on again.
void powerOff(const char* why) {
  Serial.printf("# OFF %s\n", why);
#if defined(BOARD_KNOB18)
  lmenu::offScreen(); push(); if (sndOn) board::tone(2200, 160);
  rlink::end(); delay(400);
  board::powerCut();                                                // dark, asleep until the screen is touched
#endif
  lmenu::offScreen();
  push();
  if (sndOn) M5.Speaker.tone(2200, 160);
  rlink::end();
  const uint32_t t0 = millis();
  while (btnPressed() || millis() - t0 < 400) delay(10);            // the finger off the knob first
  M5.Display.setBrightness(0); M5.Display.sleep();
  digitalWrite(PIN_HOLD, LOW);
  uint32_t down = 0;
  for (;;) {                                                        // only reached on USB power
    delay(20);
    if (btnPressed()) { if (!down) down = millis(); if (millis() - down >= ON_HOLD_MS + 500) ESP.restart(); }
    else down = 0;
    if (Serial.available()) {                                       // still told apart from the main unit while dark
      String c = Serial.readStringUntil('\n'); c.trim();
      if (c == "id") printId("  state=OFF (hold the knob or type on)");
      else if (c == "on") ESP.restart();
    }
  }
}
// The switch-on hold. HOLD is already high (setup), so the remote stays up whatever the WAKE circuit does; a knob let go
// before ON_HOLD_MS switches it off again.
void powerOnGate() {
#if defined(BOARD_KNOB18)
  return;                                                           // remote 2 has a power switch: no gate
#endif
  const esp_reset_reason_t rr = esp_reset_reason();
  if (rr != ESP_RST_POWERON) return;                                // a restart (flashing, the off-loop above): just run
  if (!btnPressed()) {
    // power came without the knob: the USB cable. With a computer on it stay up, on a charger alone stay dark
    delay(300);
    if (Serial) return;
    powerOff("usb power, no knob");
  }
  while (btnPressed()) {
    const uint32_t t = millis();
    canvas.fillSprite(TFT_BLACK);
    render::lines({ {"WRANGLER AIR", &fonts::FreeSansBold12pt7b, TFT_WHITE}, {"REMOTE", &fonts::FreeSansBold9pt7b, TFT_LIGHTGREY} }, 0, H() - 20);
    render::holdBar("HOLD: SWITCH ON", "HOLD: ON", (float)t / ON_HOLD_MS, TFT_WHITE);
    push();
    if (t >= ON_HOLD_MS) { if (sndOn) M5.Speaker.tone(3500, 120); return; }
    delay(15);
  }
  powerOff("short press");
}

// ---------- state ----------
proto::Frame frame; bool haveFrame = false; uint32_t frameAt = 0;
proto::State mst;                 // the main unit's state
proto::Button btn; bool btnBlock = true;   // the switch-on press is not an input: wait for the first release
uint32_t lastActive = 0, lastIconAsk = 0, purgeSent = 0; bool purgeHeld = false;
uint16_t missingIcon = 0;
uint32_t sndReportAt = 0;   // 0.9.1: the sound on / off reported to the main unit (its menu REMOTE SOUND), 0 = at once
bool dirty = true; uint32_t lastDraw = 0;
int8_t waitDemo = -1;   // bench (USB "wait N"): show waiting screen N (lmenu.h Wait) whatever the link does, -1 off

// local list, only while there is no link (with a link the knob is the main unit's)
enum class Local : uint8_t { WAIT, MENU } local = Local::WAIT;
int lmPos = 0; uint32_t forgetArm = 0;
constexpr int LM_N = lmenu::N;   // FLIP SCREEN, SOUND, AUTO OFF, FORGET MAIN UNIT, SWITCH OFF, BACK (lmenu.h, a carousel since 0.2.1)

uint32_t offLeftMs() {            // ms until the automatic off; 0 = none pending
  const uint32_t now = millis();
  if (rlink::linked()) return 0;                                   // 0.2.1, owner: never by itself while linked
  // 0.2.1, bench 30.12: on this DinMeter the USB does not keep the chip up once HOLD is low, so an automatic off on a
  // computer dropped the remote off the USB in the middle of the work. A computer on the USB (the CDC port open): never.
  if (Serial) return 0;
  const uint32_t since = now - max(lastActive, rlink::lostAt), limit = OFF_MINUTES[offIdx] * 60000UL;
  return since >= limit ? 1 : limit - since;
}

// ---------- 1.1.0: updates (rota.h) ----------
// the knob held 1 s stops a download, the home Wi-Fi page or the wait for the main unit's Wi-Fi
bool knobCancel() {
  static uint32_t down = 0;
  if (!btnPressed()) { down = 0; return false; }
  if (!down) down = millis();
  return millis() - down > 1000;
}
void showProgress(const char* title, const String& line, float frac) {
  static uint32_t last = 0;
  if (frac >= 0 && frac < 1 && millis() - last < 80) return;   // the bar, not every 4 kB
  last = millis();
  lmenu::progressScreen(wide, title, line, frac, "HOLD THE KNOB: CANCEL");
  push();
}
void showResult(const char* title, uint32_t ms = 3000) {
  lmenu::progressScreen(wide, title, rota::lastMsg, -2, "");
  push(); if (sndOn) sndId(rota::lastMsg.indexOf("FAIL") >= 0 || rota::lastMsg.indexOf("NO ") == 0 ? 11 : 6);
  const uint32_t t0 = millis(); while (millis() - t0 < ms) { sndUpdate(); delay(10); }
}
void homeWifi() {
  rlink::end(); rota::setupHome(); showResult("HOME WIFI", 2000); rlink::begin(); dirty = true;
  while (btnPressed()) delay(10);
}
// CHECK UPDATE: first the versions (GitHub, this remote, the main unit's file it carries), then a press downloads
void checkUpdate() {
  rlink::end();
  bool self = false;
  if (rota::check()) {
    const String line = String("REMOTE " RFW_VERSION "  MAIN FILE ") + (rota::imgVer.length() ? rota::imgVer : String("NONE"));
    const bool any = rota::needMain() || rota::needSelf();
    while (btnPressed()) delay(10);
    lmenu::progressScreen(wide, ("GITHUB " + rota::latest).c_str(), line, any ? -2 : 1, any ? "PRESS: DOWNLOAD   HOLD: BACK" : "UP TO DATE   PRESS: BACK");
    push();
    uint32_t t0 = millis(), down = 0; bool go = false;
    while (millis() - t0 < 60000) {                           // a short press downloads, a hold (or a minute) goes back
      if (btnPressed()) { if (!down) down = millis(); if (millis() - down > 800) break; }
      else if (down) { go = any; break; }
      delay(10);
    }
    if (go) self = rota::fetchAll(); else { rota::wifiOff(); rota::lastMsg = "GITHUB " + rota::latest; }
  }
  showResult("CHECK UPDATE");
  if (self) { Serial.println("# restart into the new remote firmware"); ESP.restart(); }
  rlink::begin(); dirty = true; lastActive = millis();
  while (btnPressed()) delay(10);
}
// PHONE UPDATE: the app uploads the main unit's file and this remote's own (rota.h phoneUpload)
void phoneUpdate() {
  rlink::end();
  const bool self = rota::phoneUpload();
  showResult("PHONE UPDATE");
  if (self) { Serial.println("# restart into the new remote firmware"); ESP.restart(); }
  rlink::begin(); dirty = true; lastActive = millis();
  while (btnPressed()) delay(10);
}
// the main unit opened UPDATE FROM REMOTE: answer 13 (nothing newer) or 14, then push
void mainOffer() {
  String ssid, pass, ver;
  if (!rlink::readKey(ssid, pass, ver) || !ssid.length()) { rlink::send(13, true); return; }
  Serial.printf("# offer: main %s, carried %s\n", ver.c_str(), rota::imgVer.c_str());
  if (!rota::haveImage() || !rota::newer(rota::imgVer, ver)) { rlink::send(13, true); return; }
  rlink::send(14, true); delay(300);
  rlink::end();
  rota::push(ssid, pass);
  Serial.printf("# push: %s\n", rota::lastMsg.c_str());
  showResult("UPDATE MAIN", 4000);
  rlink::begin(); dirty = true; lastActive = millis();
}

void drawWait() {
  if (local == Local::MENU) {
    const uint32_t h = btnBlock ? 0 : btn.held(millis());
    const String wifiVal = rota::homeSsid.length() ? rota::homeSsid : String("NOT SET");
    const String updVal = rota::lastMsg.length() ? rota::lastMsg : rota::haveImage() ? "MAIN " + rota::imgVer : String("NOTHING YET");
    lmenu::draw(wide, lmPos, flip, sndOn, OFF_MINUTES[offIdx], wifiVal, updVal, rlink::bound, forgetArm && millis() - forgetArm < 3000, h > 30 && h < proto::LONG_MS, millis());
#if defined(BOARD_KNOB18)
    roundv::build(lmenu::F); roundOn = true;                         // remote 2: the service menu round too
#endif
    return;
  }
  // 0.2.1, owner "more beauty": the waiting screen as cards, the remote's waves running while it searches
  using lmenu::Wait;
  const Wait w = waitDemo >= 0 ? (Wait)waitDemo : !rlink::bound ? Wait::NOT_BOUND : rlink::why == rlink::Why::REFUSED ? Wait::REFUSED :
                 rlink::st == rlink::St::CONNECTING ? Wait::CONNECTING : rlink::why == rlink::Why::LOST ? Wait::LOST : Wait::SEARCHING;
  const uint32_t left = offLeftMs();
  const bool warn = left && left <= OFF_WARN_MS;
  lmenu::waitScreen(wide, w, warn ? String("OFF IN ") + String((left + 999) / 1000) + " S" : String("PRESS: MENU   HOLD 3 S: OFF"), warn, millis());
}

void draw() {
  const uint32_t now = millis();
  if (rlink::linked() && haveFrame) {
    missingIcon = render::drawFrame(frame, mst.purgeSel && mst.screen == 0, mst.purgeOpen, now);
#if defined(BOARD_KNOB18)
    if (roundv::isCarousel(frame)) { roundv::build(frame); roundOn = true; }   // remote 2: a carousel goes round
#endif
    if (now - frameAt > STALE_MS) render::textAt("NO DATA", W() / 2, 2, &fonts::Font2, TFT_RED, top_center);
    const uint32_t left = offLeftMs();
    if (left && left <= OFF_WARN_MS) {
      canvas.fillRect(0, H() - 20, W(), 20, TFT_BLACK);
      render::textAt(String("OFF IN ") + String((left + 999) / 1000) + " S  TURN: STAY", W() / 2, H() - 19, wide ? (render::Font)&fonts::Font2 : (render::Font)&fonts::Font0, TFT_ORANGE, top_center);
    }
  } else drawWait();
  // the hold bar: white to 2 s like the main unit's HOLD FOR MENU, then red to the power off
  const uint32_t h = btnBlock ? 0 : btn.held(now);
  const bool purgeMode = rlink::linked() && mst.purgeSel && mst.state == proto::IDLE;
  if (h >= proto::BAR_SHOW_MS && !purgeMode && !(rlink::linked() && mst.running())) {
    const bool waitScreen = !rlink::linked() && local == Local::WAIT;   // nothing to open there: one bar straight to the power off
    if (waitScreen)
      render::holdBar("KEEP HOLDING: POWER OFF", "HOLD: OFF", (float)(h - proto::BAR_SHOW_MS) / (proto::OFF_MS - proto::BAR_SHOW_MS), TFT_RED);
    else if (h < proto::LONG_MS)
      render::holdBar(rlink::linked() ? "HOLD FOR MENU" : "HOLD: BACK", rlink::linked() ? "HOLD: MENU" : "HOLD: BACK",
                      (float)(h - proto::BAR_SHOW_MS) / (proto::LONG_MS - proto::BAR_SHOW_MS), TFT_WHITE);
    else
      render::holdBar(rlink::linked() ? "RELEASE: MENU   HOLD: POWER OFF" : "KEEP HOLDING: POWER OFF", "HOLD: OFF",
                      (float)(h - proto::LONG_MS) / (proto::OFF_MS - proto::LONG_MS), TFT_RED);
  }
  push();
}

void usbCommands() {
  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n'); c.trim();
  if (c == "id" || c == "help") {
    printId("  commands: id status flip sound menu next forget off shot");
  } else if (c == "status") {
    Serial.printf("# REMOTE link=%d why=%d bound=%d main=%s frame=%d %dx%d items=%d state=%d screen=%d purge=%d/%d sent=%lu fails=%lu off_in=%lus flip=%d\n",
                  (int)rlink::st, (int)rlink::why, rlink::bound, rlink::bound ? rlink::boundAddr.toString().c_str() : "-", haveFrame, frame.w, frame.h, frame.n,
                  mst.state, mst.screen, mst.purgeSel, mst.purgeOpen, (unsigned long)rlink::sent, (unsigned long)rlink::sendFails, (unsigned long)(offLeftMs() / 1000), flip);
  } else if (c == "menu" && !rlink::linked()) { local = local == Local::MENU ? Local::WAIT : Local::MENU; lmPos = 0; dirty = true;   // bench: the service menu
  } else if (c == "next" && !rlink::linked() && local == Local::MENU) { lmPos = (lmPos + 1) % LM_N; dirty = true;
  } else if (c.startsWith("wait ")) { waitDemo = c.substring(5).toInt(); if (waitDemo > 4) waitDemo = -1; dirty = true;
  } else if (c == "rota") { Serial.printf("# rota home=%s image=%s len=%lu ok=%d last=%s\n", rota::homeSsid.c_str(), rota::imgVer.c_str(), (unsigned long)rota::imgLen, rota::imageOk() ? 1 : 0, rota::lastMsg.c_str());
  } else if (c == "check") { checkUpdate();
  } else if (c == "sound") { sndOn = !sndOn; saveSettings(); sndReportAt = 0; dirty = true; Serial.printf("# sound=%d\n", sndOn);
  } else if (c == "flip") { flip = !flip; saveSettings(); applyRotation(); dirty = true; Serial.printf("# flip=%d\n", flip); }
  else if (c == "forget") { rlink::forget(); haveFrame = false; rlink::startScan(); dirty = true; Serial.println("# forgotten"); }
  else if (c == "off") powerOff("usb");
  else if (c == "shot") {   // the screen for the bench, as the main unit's: "SHOT,w,h" and w x h RGB565, high byte first
    Serial.printf("SHOT,%d,%d\n", canvas.width(), canvas.height());
    for (int y = 0; y < canvas.height(); y++) {
      uint8_t row[480]; const int w = min((int)canvas.width(), 240);
      for (int x = 0; x < w; x++) { const uint16_t v = canvas.readPixel(x, y); row[2 * x] = v >> 8; row[2 * x + 1] = v & 0xFF; }
      Serial.write(row, 2 * w);
    }
    Serial.println();
  }
  lastActive = millis();
}

void setup() {
  board::begin();                                                   // DinMeter: power hold first; remote 2: panel, touch, vibration
  Serial.begin(115200);
  loadSettings();
  rota::load(); rota::progress = showProgress; rota::cancel = knobCancel;
  applyRotation();
  powerOnGate();
  printId("  type id");
  encPrev = (digitalRead(board::ENC_A) << 1) | digitalRead(board::ENC_B);
  attachInterrupt(board::ENC_A, encIsr, CHANGE);
  attachInterrupt(board::ENC_B, encIsr, CHANGE);
  rlink::begin();
  lastActive = millis();
}

void loop() {
#if !defined(BOARD_KNOB18)
  M5.update();
#endif
  const uint32_t now = millis();
  usbCommands();

  // ---------- link: new state, icon, frame ----------
  const bool wasLinked = rlink::linked();
  if (rlink::update()) dirty = true;
  if (wasLinked != rlink::linked()) {
    dirty = true; lastActive = now; local = Local::WAIT; purgeHeld = false;
    if (!rlink::linked()) { haveFrame = false; mst = proto::State(); render::forgetIcons(); }
    else { sndId(7); frameAt = now; sndReportAt = 0; }
  }
  if (rlink::linked()) {
    proto::State s = mst;
    if (rlink::takeState(s)) {
      const bool first = !mst.ok;
      // 0.9.1: REMOTE SOUND pressed in the main menu: a new seq carries the value (the first STATE only sets the seq)
      if (!first && s.rsnd >= 0 && mst.rsnd >= 0 && (s.rsnd >> 1) != (mst.rsnd >> 1) && (bool)(s.rsnd & 1) != sndOn) {
        sndOn = s.rsnd & 1; saveSettings(); sndReportAt = 0; Serial.printf("# sound=%d (main menu)\n", sndOn);
      }
      if (!first && s.roff >= 0 && mst.roff >= 0 && s.roff != mst.roff) { mst = s; powerOff("main menu"); }   // CONNECT > REMOTE OFF
      if (s.offer && (first || !mst.offer)) { mst = s; mainOffer(); return; }   // 1.1.0: CONNECT > UPDATE FROM REMOTE
      if (!first && s.sndSeq != mst.sndSeq) sndId(s.sndId);         // the main unit's result and error sounds
      if (s.purgeSel != mst.purgeSel || s.purgeOpen != mst.purgeOpen || s.running() != mst.running()) dirty = true;
      mst = s;
    }
    if (rlink::takeIcon(render::scratchIcon)) { render::keepIcon(render::scratchIcon); dirty = true; }
    if (rlink::takeFrame(frame)) {
      haveFrame = true; frameAt = now; dirty = true;
      render::tw.frame(frame, now);   // 0.9.0: cards whose rest place moved start gliding
      const bool w = frame.w >= frame.h;
      if (w != wide) { wide = w; applyRotation(); }
    }
    if (!sndReportAt || now - sndReportAt >= 5000) { if (rlink::send(sndOn ? 11 : 10, false)) sndReportAt = now ? now : 1; }
    if (missingIcon && now - lastIconAsk > ICON_ASK_MS) { lastIconAsk = now; rlink::send(9, false); }
  }

  // ---------- knob ----------
  const bool pressed = btnPressed();
#if defined(BOARD_KNOB18)
  { static bool was = false; if (pressed && !was && sndOn) board::haptic(1); was = pressed; }   // owner: a buzz the moment the finger lands
#endif
  if (btnBlock) { if (!pressed) btnBlock = false; }
  const bool linked = rlink::linked();
  const bool purgeMode = linked && mst.purgeSel && mst.state == proto::IDLE;
  int steps = takeSteps();
  proto::Ev ev = btnBlock ? proto::Ev::NONE : btn.update(pressed, now, linked && mst.running(), purgeMode);
  if (steps || ev != proto::Ev::NONE || pressed) { lastActive = now; }
  if (ev == proto::Ev::OFF) powerOff("held");

  if (linked) {
    // turns: one byte per detent, without a response (a burst must not wait on the link)
    for (int i = 0; i < min(abs(steps), 12); i++) rlink::send(steps < 0 ? 1 : 2, false);
    if (steps && !sndBusy()) sndTick();
#if defined(BOARD_KNOB18)
    if (ev == proto::Ev::SHORT) rlink::send(3, true);                // remote 2 already answered the touch-down (below)
#else
    if (ev == proto::Ev::SHORT) { rlink::send(3, true); if (!sndBusy()) sndClick(); }
#endif
    else if (ev == proto::Ev::MID) rlink::send(4, true);
    else if (ev == proto::Ev::LONG) rlink::send(5, true);
    // PURGE: the valve is open only while the knob is down. A dead-man signal, repeated; the main unit closes the valve
    // 0.8 s after the last one, so a lost link or a flat battery closes it too
    const bool hold = purgeMode && !btnBlock && pressed && btn.held(now) >= PURGE_DEBOUNCE_MS;
    if (hold && (!purgeHeld || now - purgeSent >= PURGE_REPEAT_MS)) { rlink::send(7, false); purgeSent = now; purgeHeld = true; }
    if (purgeHeld && !hold) { rlink::send(8, false); purgeHeld = false; }
    static uint32_t rattle = 0;
    if (purgeHeld && mst.purgeOpen && !sndBusy() && now - rattle >= PURGE_RATTLE_MS) { rattle = now; sndRepeat({900, 22, 0}, 1); }
  } else {
    // no link: the remote's own short list
    if (local == Local::WAIT) { if (ev == proto::Ev::SHORT) { local = Local::MENU; lmPos = 0; forgetArm = 0; sndClick(); dirty = true; } }
    else {
      if (steps) { lmPos = ((lmPos + steps) % LM_N + LM_N) % LM_N; if (lmPos == LM_N - 1) sndId(15); else sndTick(); dirty = true; }   // BACK: the end sound
      if (ev == proto::Ev::LONG) { local = Local::WAIT; dirty = true; }
      if (ev == proto::Ev::SHORT) {
        sndClick(); dirty = true;
        switch (lmPos) {
          case lmenu::FLIP: flip = !flip; saveSettings(); applyRotation(); break;
          case lmenu::SOUND: sndOn = !sndOn; saveSettings(); break;
          case lmenu::AUTOOFF: offIdx = (offIdx + 1) % sizeof(OFF_MINUTES); saveSettings(); break;
          case lmenu::FORGET:                                          // two presses within 3 s, like the main unit's FORGET ALL
            if (!rlink::bound) sndId(11);
            else if (forgetArm && now - forgetArm < 3000) { rlink::forget(); rlink::startScan(); forgetArm = 0; sndId(5); local = Local::WAIT; }
            else forgetArm = now;
            break;
          case lmenu::WIFI: homeWifi(); break;
          case lmenu::UPDATE: checkUpdate(); break;
          case lmenu::PHONE: phoneUpdate(); break;
          case lmenu::OFF: powerOff("menu"); break;
          default: local = Local::WAIT; break;
        }
      }
    }
  }
  sndUpdate();

  // ---------- by itself ----------
  if (offLeftMs() == 1) powerOff(rlink::linked() ? "idle" : "no main unit");

  // ---------- screen ----------
  const bool anim = (!btnBlock && btn.held(now) >= proto::BAR_SHOW_MS) || (linked && mst.purgeSel && mst.purgeOpen) ||
                    (linked && haveFrame && render::tw.busy(now)) ||   // 0.9.0: cards gliding
#if defined(BOARD_KNOB18)
                    roundv::tw.busy(now) ||                                 // 1.2.0: the round ring turning
#endif
                    (!linked && local == Local::MENU && (lmenu::tw.busy(now) || btn.down)) ||
                    (!linked && local == Local::WAIT && (rlink::bound || waitDemo >= 2));   // 0.2.1: the waves of SEARCHING

  const uint32_t left = offLeftMs();
  const uint32_t every = anim ? 16 : (!linked || (left && left <= OFF_WARN_MS) || (haveFrame && now - frameAt > STALE_MS)) ? 250 : 0;
  if (dirty || (every && now - lastDraw >= every)) { draw(); dirty = false; lastDraw = now; }
  delay(2);
}
