// Pressure sensor 0-3.3 V straight on G13; in DEMO a virtual 4-tyre system answers the outputs instead
#pragma once
#include <Arduino.h>
#include "config.h"
#include <driver/gpio.h>
#include "adc2.h"

// EMA factor for the time since the last call (review item 8): the old fixed factors were per loop pass, so a slower
// loop (portrait redraw, BLE) made every filter slower. First call or a gap over 1 s: 20 ms assumed / clamped.
inline float emaK(uint32_t& last, float tauMs) {
  const uint32_t now = millis();
  uint32_t dt = last ? now - last : 20; last = now;
  if (dt > 1000) dt = 1000;
  return 1.0f - expf(-(float)dt / tauMs);
}

class Sensor {
 public:
  void begin() {
    adc2::begin();                                      // attach G13 / G15 to ADC2 first...
    gpio_pulldown_en((gpio_num_t)PIN_SENSOR);           // ...then pull it down: a broken signal wire reads 0 V, not noise
    gpio_pullup_dis((gpio_num_t)PIN_SENSOR);
  }
  // call every loop: running average with a time constant of SENSOR_TAU_MS, whatever the loop pass time
  void update() {
    if (g_fakeV >= 0) { vG1_ = g_fakeV; badSince_ = 0; }   // USB bench: a typed pressure instead of the pin
    else if (BENCH_SIM) { vG1_ = simTyre(); badSince_ = 0; }
    else {
      // average only the samples the driver confirmed; a failed sample is not a 0 V reading
      int ok = 0; float mv = 0;
      for (int i = 0; i < 8; i++) { int v; if (adc2::readMv(PIN_SENSOR, v)) { mv += v; ok++; } }
      if (ok) vG1_ = (mv / ok) / 1000.0f;               // none confirmed: keep the last value
      const uint32_t now = millis();
      if (ok >= ADC_MIN_OK) badSince_ = 0;
      else if (!badSince_) badSince_ = now ? now : 1;
    }
    filt_ = (filt_ < 0) ? vG1_ : filt_ + emaK(lastT_, SENSOR_TAU_MS) * (vG1_ - filt_);
  }
  float vG1() const { return filt_; }
  void  resetFilter() { filt_ = -1; }                   // after DEMO on / off
  static void simReset() { simP = SIM_START_BAR; simFlow = 0; simLast = 0; }
  // out of range, or the ADC confirmed fewer than ADC_MIN_OK of 8 samples for ADC_BAD_MS -> ERR SENSOR
  bool  fault() const { return filt_ < G1_MIN_V || filt_ > G1_MAX_V || adcFault(); }
  bool  adcFault() const { return badSince_ && millis() - badSince_ >= ADC_BAD_MS; }
  // raw bar from the datasheet line, before calibration
  float rawBar() const { return (filt_ * DIVIDER - SENSOR_V0) / SENSOR_SPAN * SENSOR_FS; }
  float bar(float a, float b) const { return a * rawBar() + b; }

 public:
  // Virtual 4-tyre system. Flow ramps up/down with the compressor (spin-up),
  // falls as the tyres fill, and the sensor reads tyres + SIM_C * rise rate.
  static inline float simP = SIM_START_BAR;  // real tyre pressure, bar (harness may set it)
  static inline float simFlow = 0;           // 0..1 compressor flow
  static inline uint32_t simLast = 0;
  static inline float simK = 1.0f;           // desk test: 4 = a quarter of the air volume (one wheel on the line)
  // 0.8.3 desk tests: offset from the flow (physical: the same for any volume) instead of SIM_C x rise; an open hose end
  // (simLeak, 1/s of the gauge pressure); the compressor running without K1 (simAux = AUX2)
  static inline bool  simFlowOff = false;
  static inline float simLeak = 0;
  static inline bool  simAux = false;
  static inline float simNoise = SIM_NOISE;
 private:
  float simTyre() {
    const uint32_t now = millis();
    if (!simLast) simLast = now;
    const float dt = (now - simLast) / 1000.0f; simLast = now;
    const bool on = digitalRead(PIN_K1) == HIGH || simAux;
    simFlow += ((on ? 1.0f : 0.0f) - simFlow) * min(1.0f, dt / SIM_SPINUP_S);
    const float rise = SIM_RATE * simK * simFlow * max(0.0f, 1.0f - simP / SIM_PMAX);
    simP += rise * dt;
    // deflate valve (K4): choked outflow, absolute pressure falls exponentially; the line reads low while it flows
    const bool vent = PIN_K4 >= 0 && digitalRead(PIN_K4) == HIGH;
    const float fall = vent ? (simP + P_ATM) / SIM_TAU_D * simK : 0;
    simP = max(0.0f, simP - fall * dt - simLeak * simP * dt);
    const float noise = simNoise * ((float)random(-1000, 1000) / 1000.0f);
    const float offs = simFlowOff ? SIM_C * SIM_RATE * simFlow * max(0.0f, 1.0f - simP / SIM_PMAX) : SIM_C * rise;
    const float reading = max(0.0f, simP + offs - SIM_C_D * fall) + noise;
    return (reading / SENSOR_FS * SENSOR_SPAN + SENSOR_V0) / DIVIDER;
  }
 private:
  float vG1_ = 0, filt_ = -1;
  uint32_t badSince_ = 0, lastT_ = 0;
};

// Averages bar readings over a window (static measurement with the compressor off)
class Averager {
 public:
  void start() { sum_ = 0; n_ = 0; }
  void add(float v) { sum_ += v; n_++; }
  float value() const { return n_ ? sum_ / n_ : 0; }
 private:
  float sum_ = 0; int n_ = 0;
};

// AUX1 voltage through the 0-25 V module on G15. Tells the engine state before the compressor starts.
class Supply {
 public:
  void begin() { if (PIN_VBAT >= 0) adc2::begin(); }
  void update() {
    if (PIN_VBAT < 0) return;
    int ok = 0; float mv = 0;
    for (int i = 0; i < 4; i++) { int m; if (adc2::readMv(PIN_VBAT, m)) { mv += m; ok++; } }
    if (!ok) return;                                    // radio holds ADC2: keep the last value (stale after 1 s, see fitted)
    lastOk_ = millis(); if (!lastOk_) lastOk_ = 1;
    const float v = mv / ok / 1000.0f * VBAT_DIV * trim_;
    filt_ = (filt_ < 0) ? v : filt_ + emaK(lastT_, VBAT_TAU_MS) * (v - filt_);   // slow: ignores cranking dips and relay clicks
    // hysteresis: on at onV_ (menu ENGINE ON VOLTS), off only below onV_ - ENGINE_HYST (resting battery near the threshold used to flicker)
    if (filt_ >= onV_) engOn_ = true; else if (filt_ < onV_ - ENGINE_HYST) engOn_ = false;
  }
  // menu AUX1 TRIM: volts x trim; rawVolts() is the untrimmed value the trim editor starts from
  void  setTrim(float t) { if (t > 0) { if (filt_ > 0) filt_ *= t / trim_; trim_ = t; } }
  float trim() const { return trim_; }
  void  setEngineOnV(float v) { onV_ = v; if (filt_ >= onV_) engOn_ = true; else if (filt_ < onV_ - ENGINE_HYST) engOn_ = false; }
  float engineOnV() const { return onV_; }
  float rawVolts() const { return fitted() ? filt_ / trim_ : 0; }
  // no confirmed reading for 1 s counts as "no module": the start asks for the extra press, the guard does not fire
  bool  fitted() const { return PIN_VBAT >= 0 && filt_ >= VBAT_MIN_V && lastOk_ && millis() - lastOk_ < 1000; }
  float volts() const { return fitted() ? filt_ : 0; }
  bool  engineOn() const { return fitted() && engOn_; }
  // line shown before inflating: "" engine runs, "ENGINE OFF" measured off, "ENGINE ON?" no module
  const char* engineText() const { return !fitted() ? "ENGINE ON?" : engineOn() ? "" : "ENGINE OFF"; }

 private:
  float filt_ = -1, trim_ = 1.0f, onV_ = ENGINE_ON_V;
  uint32_t lastOk_ = 0, lastT_ = 0;
  bool engOn_ = false;
};

enum class Eng { RUN, OFF, NOMOD, NOCHECK };   // engine state before inflating (wrangler_air.ino engine())
