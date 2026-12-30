// What the screen shows, as one plain struct (review item 4). loop() fills it once per pass (publishUi in the .ino);
// USB `io` / `ui` print it, and the planned BLE notify sends it, so the phone shows the same screen as the DinMeter.
// Readers in other tasks (BLE) take a copy under a short critical section and never touch the UI globals.
#pragma once
#include <Arduino.h>

struct UiSnapshot {
  uint32_t seq = 0;        // +1 per pass, the phone can drop stale notifies
  uint8_t  screen = 0;     // Screen enum value (.ino)
  uint8_t  menuPos = 0;
  uint8_t  preset = 0;
  uint8_t  state = 0;      // PState
  uint8_t  err = 0;        // PErr
  uint8_t  armStage = 0;   // 0 not armed, 1 armed, 2 engine confirmed
  bool     k1 = false, valve = false, noAir = false, inBand = false, offTarget = false, fake = false, demo = false;
  float    bar = 0;        // calibrated line pressure
  float    est = 0;        // tyre estimate while pumping
  float    target = 0;
  float    staticBar = 0;  // last static measurement
  float    p0 = 0;         // start pressure of the run (phone progress ring)
  float    customEdit = 0; // CUSTOM editor: the value being set, its step (0 value, 1 wheels) and the wheels (0.7.4)
  uint8_t  customStep = 0, customWheels = 4;
  float    aux1 = 0;       // AUX3 volts (0 = no module)
  uint32_t runMs = 0, phaseMs = 0;
  uint32_t adcFails = 0;
  bool     psi = false;     // display units (0.8.0)
  // 0.8.5, the phone mirrors all of the main screen: the PURGE position (fitted / selected / valve open / release first),
  // seconds left of the hold, the CLEAN FILTERS note, the wheels of CUSTOM, the engine line while armed (0 none, 1 ENGINE OFF, 2 NO VOLTAGE, 3 ENGINE ON?)
  bool     menuSel = false;   // 0.9.0: the MENU card is chosen on the main screen (STATE byte 58 bit 32)
  bool     purgeAvail = false, purgeSel = false, purgeOpen = false, purgeSpent = false, filters = false;
  uint8_t  purgeLeft = 0, wheels = 4, engLine = 0;
  float    presets[8] = {}; // the preset pressures of the tyre size in use, bar (0.8.0, menu PRESETS)
};

inline UiSnapshot g_ui;
inline portMUX_TYPE g_uiMux = portMUX_INITIALIZER_UNLOCKED;
inline void uiPublish(const UiSnapshot& s) { portENTER_CRITICAL(&g_uiMux); g_ui = s; portEXIT_CRITICAL(&g_uiMux); }
inline UiSnapshot uiRead() { portENTER_CRITICAL(&g_uiMux); const UiSnapshot s = g_ui; portEXIT_CRITICAL(&g_uiMux); return s; }
