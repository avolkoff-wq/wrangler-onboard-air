// Wrangler Onboard Air (schematic C: compressor relay, deflate valve, sensor on G13, AUX1 voltage on G15)
// All tunable numbers live here.
#pragma once
#include <Arduino.h>

// One build for everything (since 0.5.0). What used to be build variants is now in the menu:
//   VALVE (deflate valve fitted, schematic C), DEMO (virtual tyres for the desk, never saved, off at every power-up).
// The USB serial log, LIVE stream and commands are always on.
#define BENCH_USB 1
#define FW_VERSION "1.1.0"   // owner 30.12: one number for the main unit, the remote and the app; 1.0.0 the first release of the three together (before: 0.9.1)
inline bool g_valve = true;     // menu VALVE, saved (Settings::valve)
inline bool g_demo  = false;    // menu DEMO, RAM only
inline float g_fakeV = -1;      // USB "fake <bar>": pin voltage the sensor pretends to read (< 0 = off), RAM only
#define DEFLATE   (g_valve)
#define BENCH_SIM (g_demo)

// ---------- hardware: schematic C only ----------
// 0-3.3 V sensor straight on G13 (PORT.A yellow), Unit 2Relay on PORT.B (G2 compressor, G1 valve), 0-25 V module on G15.
// The old stage-1 wiring (0.5-4.5 V sensor on G1 through a divider) is no longer supported: it swaps G1 and G13, and a wrong
// choice in a menu would drive the pin the sensor output is wired to.

// ---------- pins (M5Stack DinMeter v1.1, StampS3A) ----------
constexpr int PIN_K1       = 2;   // G2, PORT.B yellow: M5 Mini Relay (DIN) / K1 -> compressor
constexpr int PIN_SENSOR   = 13;  // G13, PORT.A yellow: sensor output 0-3.3 V (ADC2: not read while Wi-Fi is on, OTA only)
constexpr int PIN_K4       = 1;   // G1, PORT.B white: Unit 2Relay relay 1 (far end) -> deflate valve -Y1; kept LOW without VALVE
#define SENSOR_PIN_NAME "G13"
constexpr int PIN_VBAT     = 15;  // G15, PORT.A white: module 0-25 V (-A3) on AUX1, divider 1:5. ADC2 like G13
constexpr int PIN_ENC_A    = 41;
constexpr int PIN_ENC_B    = 40;
constexpr int PIN_BTN      = 42;  // encoder push, active LOW
constexpr int PIN_HOLD     = 46;  // power hold, HIGH = stay on

// ---------- supply voltage (AUX1) ----------
constexpr float VBAT_DIV     = 5.0f;   // module 0-25 V: 7.5k / 30k
constexpr float VBAT_MIN_V   = 6.0f;   // below: no module fitted, engine state unknown -> plain "ENGINE ON?" reminder
constexpr float VTRIM_MIN = 0.85f, VTRIM_MAX = 1.15f;   // menu AUX1 TRIM range (module + ADC tolerance is a few %)
constexpr float ENGINE_HYST  = 0.2f;   // engine counts as off again only below ENGINE_ON_V - this (no flicker at the threshold)
constexpr float SENSOR_TAU_MS = 90.0f;  // sensor filter time constant (was 0.2 per 20 ms pass), from the measured pass time
constexpr float VBAT_TAU_MS   = 390.0f; // AUX1 filter (was 0.05 per 20 ms pass): ignores cranking dips and relay clicks
inline volatile uint8_t g_sndSeq = 0, g_sndId = 0;   // the last sound started (sound.h ids), +1 per sound: the phone plays the same (0.7.6)
inline uint32_t g_loopMaxMs = 0;        // longest main-loop pass since the last RUN start, logged in END
constexpr float ENGINE_ON_V  = 13.0f;  // default of menu ENGINE ON VOLTS (0.8.2): at or above, alternator charging, engine runs -> no question before inflating (13.2 until 0.8.1: the module reads 0.1-0.3 V low)
constexpr float ENGV_MIN = 12.6f, ENGV_MAX = 14.0f;   // menu ENGINE ON VOLTS range, 0.1 V steps
constexpr float LOW_V        = 11.5f;  // while the compressor runs (VOLT CHECK, module fitted): below this for LOW_V_MS = stop, ERR LOW VOLTAGE
constexpr uint32_t LOW_V_MS  = 2000;
// valve stuck open (menu VALVE CHECK): idle, outputs off, line above VCHK_MIN_BAR and falling steadily at VCHK_MIN..VCHK_MAX
// bar/s over VCHK_WINDOW_S. A stuck valve on 4 tyres falls ~0.01-0.03 bar/s; pulling a hose off is a fast step (ignored),
// a slow puncture is far below 0.008 bar/s (ignored).
constexpr float    VCHK_MIN_BAR  = 0.30f;
constexpr float    VCHK_MIN      = 0.008f;
constexpr float    VCHK_MAX      = 0.10f;
constexpr int      VCHK_WINDOW_S = 15;
constexpr uint32_t VCHK_QUIET_MS = 10000;  // after any run, pulse or start: let the line settle first
// compressor stuck on (menu PUMP CHECK): the controller gives no signal (idle, outputs off), yet the line rose more than
// PCHK_RISE over PCHK_WINDOW_S in at least PCHK_UP rising seconds, and no single second carries most of it
// (connecting a hose to a tyre is one step). A running ARB adds ~0.05 bar/s on 4 tyres, so 0.5 bar takes ~10 s.
constexpr int      PCHK_WINDOW_S = 20;
constexpr float    PCHK_RISE     = 0.50f;
constexpr int      PCHK_UP       = 6;
constexpr float    PCHK_HIGH     = 5.0f;
constexpr int      PCHK_REARM_S  = 30;     // after an alarm: the line must hold still this long before the next one   // or: idle and the line above this for 3 s (hoses off, the ARB fills the closed manifold fast)
// 0.8.3, owner 10.12: the ARB manifold has quick couplers with shut-off valves, so with the hoses off it still holds air
// (the last tyre pressure, or the ARB cut-out after AUX2). ~0.2 L instead of ~210 L: everything runs 1000x faster.
// HOSE CHECK (menu, default on): before any start with air on the line, open the valve PROBE_MS, close it, settle, measure.
// Tyres on the line lose ~0.005 bar; the manifold alone empties. Fell more than PROBE_DROP: ERR NO_HOSE, compressor never on.
constexpr float    PROBE_MIN_BAR = 0.15f;   // below this there is nothing to probe (the "no air" screen covers presets)
constexpr uint32_t PROBE_MS      = 300;
constexpr float    PROBE_DROP    = 0.20f;
// HOSE CHECK, start from an empty line (CUSTOM, flat tyre): the closed manifold alone (~0.2 L) fills at ~10 bar/s, a single
// tyre at ~0.2 bar/s. Between HOSE_T0_MS and HOSE_JUMP_MS after a compressor start (past the flow-offset step) a rise faster
// than HOSE_RATE is ERR NO_HOSE; so is the line cap (ERR OVER) within HOSE_JUMP_MS of a start from below HOSE_LOW_START.
constexpr uint32_t HOSE_T0_MS     = 500;
constexpr uint32_t HOSE_JUMP_MS   = 1500;
constexpr float    HOSE_RATE      = 1.5f;   // bar/s
constexpr float    HOSE_LOW_START = 1.5f;   // bar
// RUN CHECK (menu, default on), checked every 250 ms while the compressor runs and the rise rate is valid:
//  HOSE_OFF  the line falls (rate below -RUN_FALL) for RUN_HITS checks: air leaves through an open hose end
//  WHEEL_OFF (MAIN) the rate rose above WHEEL_RATIO x the rate WHEEL_LAG_MS earlier (from WHEEL_REF_MS on), RUN_HITS checks:
//            the volume shrank, a closed chuck came off a tyre (4 -> 3 wheels = +33 %). The rate only falls as pressure builds.
//  VENT_FAST after a vent: tau measured below VENT_FAST_K x the learned tauD (and a drop above VENT_FAST_MIN): air left too fast
constexpr float    RUN_FALL      = 0.010f;  // bar/s
constexpr int      RUN_HITS      = 8;       // x 250 ms = 2 s
constexpr float    WHEEL_RATIO   = 1.20f;   // vs the rate WHEEL_LAG_MS ago: 4 -> 3 wheels is +33 %
constexpr uint32_t WHEEL_LAG_MS  = 5000;    // > RATE_WINDOW_MS: the two slopes share no samples; < 8 s (ring of 32)
constexpr uint32_t WHEEL_REF_MS  = 4500;    // RATE_VALID_MS + 1.5 s: past the spin-up
constexpr float    VENT_FAST_K   = 0.80f;
constexpr float    VENT_FAST_MIN = 0.10f;   // bar
// PUMP CHECK in a run (0.8.3): during a settle pause both outputs are off, the line only relaxes down (flow offset) or
// recovers a little after a vent. Rising faster than AUX_RISE for AUX_HITS checks after AUX_AFTER_MS: the compressor runs
// without us (AUX2, welded relay): ERR PUMP_ON. The pause before the start counts too (AUX2 already on).
constexpr float    AUX_RISE      = 0.030f;  // bar/s; the ARB on 4 tyres adds ~0.05
constexpr int      AUX_HITS      = 8;       // x 250 ms = 2 s
constexpr uint32_t AUX_AFTER_MS  = 2000;
constexpr uint32_t WDT_MS    = 5000;  // main loop watchdog: longest normal block is ~2 s (ERR OVER sound), so 5 s never fires by itself

// ---------- sensor ----------
// G1/8 ceramic sensor 0-1.2 MPa, 5 V supply, output 0-3.3 V (AliExpress 1005004559608411, "output 0-3.3V")
constexpr float DIVIDER      = 1.0f;   // no divider
constexpr float SENSOR_V0    = 0.0f;   // 0 bar = 0 V: a broken wire cannot be told from 0 bar by voltage,
constexpr float SENSOR_SPAN  = 3.3f;   //   so the pin has a pull-down and the pump checks plausibility (DEAD_*)
constexpr float SENSOR_FS    = 12.0f;  // 1.2 MPa full scale, bar
constexpr float G1_MIN_V     = -1.0f;  // no low limit
constexpr float G1_MAX_V     = 3.10f;  // ADC ceiling at 11 dB (~11.3 bar): above = fault
constexpr int      ADC_MIN_OK = 6;      // of 8 sensor samples per pass the driver must confirm (radio shares ADC2)
constexpr uint32_t ADC_BAD_MS = 500;    // fewer confirmed for this long -> ERR SENSOR
// plausibility while the compressor runs: the line is never near 0 bar once air flows into the tyres
constexpr uint32_t DEAD_AFTER_MS = 3000;   // compressor on this long...
constexpr float    DEAD_BAR      = 0.10f;  // ...and the sensor still reads below this: wire broken, stop

// ---------- control ----------
constexpr float TARGET_MAX       = 3.0f;   // bar, hard cap for the program
#define TARGET_MIN (DEFLATE ? 0.5f : 0.0f)   // bar, lowest target (with the valve: 0.5)
constexpr float TARGET_LOW_WARN  = 0.8f;   // below this the screen shows LOW: bead may come off without beadlocks
constexpr float START_BAND       = 0.10f;  // at start: within +/-0.1 bar of the target nothing is done
constexpr float TARGET_STEP      = 0.1f;
constexpr float PSI_PER_BAR      = 14.5038f;
// Typical pressures: the knob steps through these instead of 0.1 bar. Latin names only (screen font).
// 255/75R17 without beadlocks. Below 0.8 bar the screen shows LOW.
struct Preset { const char* name; float bar; };
constexpr Preset PRESETS[] = {      // owner's list, 18.11.2026, high to low; index 0 = default
  {"HIGHWAY",    2.5f}, // 255/75R17: 2.5 bar = factory door placard 37 psi. 285/70R17: HIGHWAY_BY_TYRE below
  {"ROUGH ROAD", 1.8f}, // 26 psi: broken asphalt, comfort
  {"GRAVEL",     1.5f}, // 22 psi: gravel, dirt roads, washboard
  {"TRAIL",      1.2f}, // 17 psi: trails, mud, snow
  {"ROCK",       1.0f}, // 15 psi: rocks, slow crawling
  {"SAND",       0.8f}, // 12 psi: sand, dunes
  {"RECOVERY",   0.5f}, //  7 psi: stuck in soft sand, walking pace only
  {"CUSTOM",     2.0f}, // own value, set with the knob in 0.1 bar steps (NVS "custom"); 2.0 is only the default
  // 0.8.0, owner: these are the factory values. The values in use live in NVS per tyre size (storage.h ptab, menu PRESETS)
};
constexpr int N_PRESETS = sizeof(PRESETS) / sizeof(PRESETS[0]);
constexpr int P_CUSTOM  = N_PRESETS - 1;   // the last preset is CUSTOM
constexpr float STOP_MARGIN      = 0.10f;  // stop margin before anything is learned
constexpr float MARGIN_MIN       = 0.03f;  // adaptive margin limits
constexpr float MARGIN_MAX       = 0.15f;
constexpr float DONE_TOL         = 0.05f;  // static result within this is "done" (gauge accuracy)
constexpr uint32_t SETTLE_MS     = 2000;   // default manual settle time
constexpr uint32_t SETTLE_MIN_MS = 1000;   // auto settle: never shorter
constexpr uint32_t SETTLE_MAX_MS = 6000;   // auto settle: never longer
constexpr float    SETTLE_SLOPE  = 0.005f; // auto settle: steady when slower than this, bar/s
constexpr uint32_t SETTLE_WIN_MS = 1000;   // auto settle: slope = least squares over this window (noise-proof)
constexpr int      SETTLE_HITS   = 2;      // auto settle: checks in a row below SETTLE_SLOPE
constexpr uint32_t MEASURE_MS    = 800;    // averaging window for a static measurement
constexpr uint32_t RATE_WINDOW_MS= 2500;   // window for the live rise rate while pumping
constexpr uint32_t RATE_VALID_MS = 3000;   // rate is trusted this long after the compressor starts
// Cap on the AUTO flow offset (pump.h offsetNow), menu OFFSET MAX: AUTO or a fixed value.
// Why: too large a learned c x a fast rise (fewer tyres than set, blocked line) hides the real pressure; desk test with
// c x4: 3.16 bar uncapped, 2.71 with 0.6 (target 2.5). A cap below the real offset is safe: the stop comes early,
// a top-up finishes, the learned bias moves the next stops.
// AUTO: the cap follows the offset measured at every stop (line at stop minus the static after it, independent of c):
//   cap = OFFMAX_K x learned offset + OFFMAX_ADD, within OFFMAX_LO..OFFMAX_HI; OFFMAX_DEFAULT until something is learned.
// The raw line while / after pumping is capped at TARGET_MAX + cap + 0.1 bar (pump.h lineMax): ERR OVER.
constexpr float    OFFMAX_DEFAULT = 0.6f;   // bar, before the first learned stop (default offset 0.40 x 1.5)
constexpr float    OFFMAX_K       = 1.5f;   // room above the measured offset: it grows with flow, i.e. at low pressure
constexpr float    OFFMAX_ADD     = 0.1f;   // bar
constexpr float    OFFMAX_LO      = 0.3f;   // bar, also the lowest manual value
constexpr float    OFFMAX_HI      = 1.5f;   // bar, also the highest manual value (= the OFFSET menu maximum)
// CALIBRATE: worst gauge point off the fitted line above this = CALIBRATION FAILED, old one kept (dial step 0.05 bar,
// a 4-point fit of a ceramic sensor against a dial gauge lands within ~0.05)
constexpr float    CAL_FIT_MAX   = 0.10f;
constexpr uint32_t CAL_PULSE_MS  = 15000;  // first-ever run: calibration pulse
constexpr float    FILTER_SERVICE_H = 10.0f; // compressor hours between filter services: then idle shows CLEAN FILTERS
constexpr uint32_t OUTPUT_PULSE_MS = 1000;  // USB "pulse k1 / pulse valve": one pulse on K1 or K4, then off
constexpr uint32_t IO_HOLD_MS      = 30000; // menu IO TEST / USB "k1 on", "valve on": an output stays on at most this long
// PURGE (0.8.4, owner): one more position on the main screen, after CUSTOM. The valve is open while the knob is held.
constexpr uint32_t PURGE_MAX_MS      = 60000; // one hold opens the valve at most this long, then the knob must be released
constexpr uint32_t PURGE_DEBOUNCE_MS = 80;    // the knob must be down this long before the valve opens
constexpr uint32_t PURGE_PHONE_MS    = 800;   // 0.8.5: the phone repeats "held" every 200 ms; nothing for this long = released (link lost, app gone)
// 0.8.8, the hand remote (firmware/remote): the passkey both ends use while menu BLUETOOTH > BIND REMOTE is open. It is in a
// public repository and is NOT a secret: the protection is the 60 s window, opened from this menu only. The same number
// is in remote/wrangler_remote/rconfig.h.
constexpr uint32_t REMOTE_BIND_KEY   = 482913;
constexpr uint32_t PURGE_RATTLE_MS   = 55;    // "trrrr" while the valve is open: one short low tick this often
constexpr uint32_t LEARN_DEF_MS  = 20000;  // menu LEARN DEFLATE: valve open exactly this long
constexpr float    LEARN_DEF_MIN_BAR = 1.5f; // LEARN DEFLATE needs at least this static pressure
constexpr float    LEARN_MIN_BAR = 0.15f;   // LEARN needs air in the system
constexpr uint32_t LEAK_WINDOW_MS= 60000;  // must rise 0.1 bar within this
constexpr float    LEAK_MIN_RISE = 0.10f;
constexpr uint32_t RUN_TIMEOUT_MS= 8UL*60UL*1000UL;
constexpr int      MAX_TOPUPS    = 3;
constexpr float    TOPUP_MIN_S   = 0.6f;
constexpr float    TOPUP_MAX_S   = 20.0f;
constexpr uint32_t TOPUP_EST_MIN_MS = 1500;  // top-up may stop on the estimate only after this (spin-up skews the offset)
constexpr float    CAP_GUARD     = 0.02f;   // MAIN / TOPUP always stop by TARGET_MAX - this (est above the cap = ERR OVER)
constexpr float    LEARN_ALPHA   = 0.3f;   // new = 0.7*old + 0.3*measured

// ---------- air model: start values from the tyre size, then the learning takes over ----------
// Two tyre sizes, picked in the menu (TYRE). Air volume ~ annulus x width x fill factor: 255/75R17 ~52 L, 285/70R17 ~62 L each.
struct TyreSize { const char* name; float w, ar, rim; };
constexpr TyreSize TYRES[] = { {"255/75R17", 255, 75, 17}, {"285/70R17", 285, 70, 17} };
// HIGHWAY per tyre size (index = TYRES): 255/75R17 2.5 bar (placard 37 psi); 285/70R17 2.3 bar (owners of C-load
// 285/70 on JL / JK run 30-35 psi on the road; fine-tune with a chalk test). Checked 24.11.2026.
constexpr float HIGHWAY_BY_TYRE[] = { 2.5f, 2.3f };   // factory HIGHWAY per tyre size (0.8.0: the table in NVS starts from it)
constexpr int   N_TYRE_SIZES = sizeof(TYRES) / sizeof(TYRES[0]);
constexpr int   N_TYRES     = 4;
constexpr float TYRE_FILL   = 0.55f;                       // torus shape vs the full annulus box
constexpr float airVL(int i) {                             // all 4 tyres, litres
  return N_TYRES * TYRE_FILL * 3.14159f / 4 *
         (((TYRES[i].rim * 25.4f + 2 * TYRES[i].w * TYRES[i].ar / 100) / 1000) * ((TYRES[i].rim * 25.4f + 2 * TYRES[i].w * TYRES[i].ar / 100) / 1000)
          - (TYRES[i].rim * 25.4f / 1000) * (TYRES[i].rim * 25.4f / 1000)) * (TYRES[i].w / 1000) * 1000;
}
constexpr float AIR_V_L     = airVL(0);                    // default size, ~210 L
// ARB CKMTA12: 174.3 L/min free air at 0 bar, 131.7 L/min at 2 bar (ARB data), linear in between
constexpr float ARB_Q0_LPM  = 174.3f, ARB_Q2_LPM = 131.7f;
constexpr float P_ATM       = 1.013f;                      // bar
constexpr float inflRate(float p, float vL) { return (ARB_Q0_LPM + (ARB_Q2_LPM - ARB_Q0_LPM) * p / 2) / 60 * P_ATM / vL; }  // bar/s
// Deflate: 4 valve cores in parallel and the 4 mm valve in series, choked flow -> p_abs(t) = p_abs0 * exp(-t / tau)
constexpr float DEFL_AREA_MM2 = 5.9f;                      // effective flow area (cores ~8 mm2 with the valve ~8.8 mm2 in series)
constexpr float tauModel(float vL) { return (vL / 1000) / (0.0404f * DEFL_AREA_MM2 * 1e-6f * 287 * 17.12f); }   // s
constexpr float TAU_D_DEFAULT = tauModel(AIR_V_L);
// split of that area for fewer wheels (CUSTOM): one valve core with the chuck ~2 mm2, vent valve + nipple + muffler ~7 mm2,
// both assumptions (valve Cv from 0.23 to 0.6 in seller tables). Only the ratio is used: tau(n) / tau(4).
constexpr float DEFL_CORE_MM2 = 2.0f, DEFL_VALVE_MM2 = 7.1f;
inline float defSeries(float a, float b) { return 1.0f / sqrtf(1.0f / (a * a) + 1.0f / (b * b)); }
inline float tauWheels(int n) { return (n / 4.0f) * defSeries(4 * DEFL_CORE_MM2, DEFL_VALVE_MM2) / defSeries(n * DEFL_CORE_MM2, DEFL_VALVE_MM2); }         // ~170 s for 4 x 255/75R17
constexpr float VENT_FIRST_FRAC = 0.6f;    // first vent before anything is learned: only 60 % of the drop
constexpr float VENT_MIN_S    = 0.3f;
constexpr float VENT_MAX_S    = 90.0f;     // one valve opening never longer than this
constexpr int   MAX_VENTS     = 4;

// defaults until the first run teaches better values (4 tyres at once)
constexpr float DEFAULT_OFFSET = 0.40f;    // bar, dynamic minus static
constexpr float DEFAULT_RATE   = inflRate(1.5f, AIR_V_L);   // bar/s, ~0.011 from the air model

// ---------- bench simulation ----------
// 1 = no sensor needed: a virtual 4-tyre system answers K1. For desk testing only.
// physics of the virtual system (see sensor.h)
constexpr float SIM_START_BAR = 1.0f;   // tyres at power-up
constexpr float SIM_RATE      = 0.07f;  // bar/s at 0 bar with full flow, 4 tyres
constexpr float SIM_PMAX      = 7.5f;   // flow falls linearly to zero at this pressure
constexpr float SIM_C         = 7.0f;   // flow offset = SIM_C * rise rate (hose + valve cores)
constexpr float SIM_TAU_D     = 140.0f; // virtual deflate time constant (differs from the model on purpose: learning test)
constexpr float SIM_C_D       = 25.0f;  // sensor reads low while venting: tyres - SIM_C_D * fall rate
constexpr float SIM_SPINUP_S  = 0.7f;   // compressor spin-up / run-down time constant
constexpr float SIM_NOISE     = 0.004f; // sensor noise, bar

// ---------- OTA access point ----------
#define OTA_SSID "WranglerAir"
#define OTA_PASS "jeepjeep"
constexpr size_t LOG_MAX_BYTES = 200000;  // log.csv is moved to log_old.csv at this size (flash partition, survives power-off)
