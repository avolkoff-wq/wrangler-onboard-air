// Wrangler Air REMOTE: a second M5Stack DinMeter on its battery, in the hand. It shows the main unit's screen and sends
// the knob to it over Bluetooth LE, exactly like the phone app does. No logic of its own: every run, limit and protection
// stays in the main unit, and a lost link changes nothing in a run.
#pragma once
#include <Arduino.h>

// owner 30.12: one number for the main unit, the remote and the app (before: remote 0.2.1); they go up together,
// tools/check_links.py refuses a commit where they differ
#define RFW_VERSION "1.1.0"

// ---------- pins (M5Stack DinMeter, StampS3), as the main unit ----------
constexpr int PIN_ENC_A = 41;
constexpr int PIN_ENC_B = 40;
constexpr int PIN_BTN   = 42;   // encoder push = the WAKE button, active LOW
constexpr int PIN_HOLD  = 46;   // power hold: HIGH = stay on, LOW = the battery is cut

// ---------- power ----------
constexpr uint32_t ON_HOLD_MS     = 1000;     // after the boot the knob must stay down this long, else off again (pocket presses)
// 0.2.1, owner: linked to the main unit the remote never switches itself off (the main menu CONNECT > REMOTE OFF, or
// the knob held 3 s). Without a link it goes off after AUTO OFF minutes (its service menu), 2 by default.
constexpr uint8_t OFF_MINUTES[] = {1, 2, 5, 10, 30};
constexpr int OFF_MIN_DEFAULT = 1;   // index: 2 min
constexpr uint32_t OFF_WARN_MS    = 10000;    // the last seconds before an automatic off are counted down on the screen
constexpr uint8_t  BRIGHTNESS     = 255;      // full, as the main unit (sunlight)

// ---------- link ----------
constexpr char MAIN_NAME[]   = "WranglerAir";
constexpr char SVC_UUID[]    = "7a1f0001-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char STATE_UUID[]  = "7a1f0002-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char INPUT_UUID[]  = "7a1f0003-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char SCREEN_UUID[] = "7a1f0004-5c0e-4b6a-9d2f-57a1e5a1c0de";
constexpr char OTAKEY_UUID[] = "7a1f0005-5c0e-4b6a-9d2f-57a1e5a1c0de";   // 1.1.0: the one-time Wi-Fi key of UPDATE FROM REMOTE
// 1.1.0: where CHECK UPDATE looks (rota.h): the releases of this repository, public
#define GH_REPO "avolkoff-wq/wrangler-onboard-air"
// The passkey both ends use while the main unit's BIND REMOTE window is open (main config.h, the same number).
// It is in a public repository and is NOT a secret: what protects the link is that the window is open for 60 s only,
// after a choice in the main unit's own menu. Once bonded the two keep their own keys and this number is not used again.
constexpr uint32_t REMOTE_BIND_KEY = 482913;
constexpr uint32_t PURGE_REPEAT_MS = 200;     // "PURGE held" is repeated this often (the main unit drops it after 800 ms)
constexpr uint32_t PURGE_DEBOUNCE_MS = 80;    // as the main unit
constexpr uint32_t PURGE_RATTLE_MS = 55;
constexpr uint32_t ICON_ASK_MS = 1500;        // a frame names an icon the remote does not hold: ask again at most this often
constexpr uint32_t STALE_MS = 6000;           // linked but no screen for this long (the main unit sends one every 2 s): say so
