// The remote's hardware, two boards (1.2.0, owner: "remote 2"):
//   BOARD_DINMETER  M5Stack DinMeter: 1.14" 240 x 135 screen, encoder with push (the WAKE button), buzzer, power hold
//   BOARD_KNOB18    Waveshare ESP32-S3-Knob-Touch-LCD-1.8: round 360 x 360 QSPI panel, CST816 touch, encoder without a
//                   push the S3 can read (a tap on the screen is the press; the BOOT button too), DRV2605 vibration
//                   motor instead of a buzzer, a power switch on the side (no hold pin)
// Pins of the knob board from public examples (VolosR/Knob18Meters, EmbeddedWizardGUI/ESP32-S3-Knob-Touch-LCD-1.8-EN):
// QSPI CS 14, CLK 13, D0-D3 15-18, RST 21, backlight 47 (PWM); touch SDA 11, SCL 12, INT 9, RST 10 (addr 0x15);
// DRV2605 0x5A on the same I2C; encoder A 8, B 7. Not checked on a device yet; the battery ADC pin is unknown.
// Everything else (link, frames, menus) is the same code for both.
#pragma once
#include <M5Unified.h>

#if defined(BOARD_KNOB18)
#include <lgfx/v1/panel/Panel_AMOLED.hpp>
#include <lgfx/v1/touch/Touch_CSTxxx.hpp>
#include "knob18_init.h"

// the panel: the AMOLED QSPI command frame (0x02 command, 0x32 pixels) that this controller speaks too
struct Panel_Knob18 : public lgfx::Panel_AMOLED {
  Panel_Knob18() {
    _cfg.memory_width = _cfg.panel_width = 360; _cfg.memory_height = _cfg.panel_height = 360;
    _write_depth = lgfx::color_depth_t::rgb565_2Byte; _read_depth = lgfx::color_depth_t::rgb565_2Byte;
  }
  const uint8_t* getInitCommands(uint8_t listno) const override { return listno == 0 ? KNOB18_INIT : nullptr; }
};
class LGFX_Knob18 : public lgfx::LGFX_Device {
  Panel_Knob18 _panel; lgfx::Bus_SPI _bus; lgfx::Light_PWM _light; lgfx::Touch_CST816S _touch;
 public:
  LGFX_Knob18() {
    { auto c = _bus.config();
      c.spi_host = SPI2_HOST; c.spi_mode = 0; c.freq_write = 40000000; c.freq_read = 16000000;
      c.pin_sclk = 13; c.pin_io0 = 15; c.pin_io1 = 16; c.pin_io2 = 17; c.pin_io3 = 18; c.pin_dc = -1;
      c.dma_channel = SPI_DMA_CH_AUTO;
      _bus.config(c); _panel.setBus(&_bus); }
    { auto c = _panel.config();
      c.pin_cs = 14; c.pin_rst = 21; c.pin_busy = -1;
      c.panel_width = c.memory_width = 360; c.panel_height = c.memory_height = 360;
      c.offset_x = 0; c.offset_y = 0; c.readable = false; c.invert = false; c.rgb_order = false; c.bus_shared = false;
      _panel.config(c); }
    { auto c = _light.config();
      c.pin_bl = 47; c.invert = false; c.freq = 50000; c.pwm_channel = 1;
      _light.config(c); _panel.setLight(&_light); }
    { auto c = _touch.config();
      c.x_min = 0; c.x_max = 359; c.y_min = 0; c.y_max = 359;
      c.pin_int = 9; c.pin_rst = 10; c.bus_shared = false; c.offset_rotation = 0;
      c.i2c_port = 0; c.i2c_addr = 0x15; c.pin_sda = 11; c.pin_scl = 12; c.freq = 400000;
      _touch.config(c); _panel.setTouch(&_touch); }
    setPanel(&_panel);
  }
};
inline LGFX_Knob18 display;
#define RDISPLAY display
#else
#define RDISPLAY M5.Display
#endif

namespace board {

#if defined(BOARD_KNOB18)
constexpr bool ROUND = true;
constexpr int ENC_A = 8, ENC_B = 7, BTN = 0;          // BTN: the BOOT button (the knob press is not on the S3)
constexpr int SIZE = 360;                             // the round panel
// ---- DRV2605 vibration: library effects by number (ERM library 1) ----
constexpr uint8_t DRV = 0x5A;
inline void drvWrite(uint8_t reg, uint8_t v) { const uint8_t b[2] = {reg, v}; lgfx::i2c::transactionWrite(0, DRV, b, 2, 400000); }
inline void hapticInit() {
  drvWrite(0x01, 0x00);   // MODE: out of standby, internal trigger
  drvWrite(0x03, 0x01);   // LIBRARY: ERM library A
  drvWrite(0x1A, 0x36);   // FEEDBACK: ERM, default gains
}
inline void haptic(uint8_t effect) { drvWrite(0x04, effect); drvWrite(0x05, 0); drvWrite(0x0C, 1); }
#else
constexpr bool ROUND = false;
constexpr int ENC_A = PIN_ENC_A, ENC_B = PIN_ENC_B, BTN = PIN_BTN;
#endif

inline void begin() {
#if defined(BOARD_KNOB18)
  pinMode(ENC_A, INPUT_PULLUP); pinMode(ENC_B, INPUT_PULLUP); pinMode(BTN, INPUT_PULLUP);
  RDISPLAY.init(); RDISPLAY.setBrightness(BRIGHTNESS); RDISPLAY.fillScreen(TFT_BLACK);
  hapticInit();
#else
  pinMode(PIN_HOLD, OUTPUT); digitalWrite(PIN_HOLD, HIGH);           // first of all: stay on
  pinMode(ENC_A, INPUT_PULLUP); pinMode(ENC_B, INPUT_PULLUP); pinMode(BTN, INPUT_PULLUP);
  auto cfg = M5.config(); M5.begin(cfg);
  M5.Speaker.setVolume(255);
  M5.Display.setBrightness(BRIGHTNESS);
#endif
}

// the knob press: DinMeter the encoder push; knob board a finger on the screen (or the BOOT button)
inline bool pressed() {
#if defined(BOARD_KNOB18)
  if (digitalRead(BTN) == LOW) return true;
  static uint32_t at = 0; static bool last = false;
  if (millis() - at >= 15) { at = millis(); lgfx::touch_point_t tp; last = RDISPLAY.getTouchRaw(&tp, 1) > 0; }
  return last;
#else
  return digitalRead(BTN) == LOW;
#endif
}

// a tone of the main unit's sound list: DinMeter the buzzer; knob board a vibration that matches its length
inline void tone(uint16_t f, uint16_t ms) {
#if defined(BOARD_KNOB18)
  haptic(ms <= 20 ? 26 : ms <= 60 ? (f >= 2000 ? 1 : 4) : ms <= 200 ? (f >= 2000 ? 10 : 14) : 47);   // light tick (60 %), click, double, buzz
#else
  M5.Speaker.tone(f, ms);
#endif
}

// switched off: DinMeter cuts the battery (HOLD low); the knob board has a power switch, so the screen goes dark and
// the chip sleeps until the screen is touched
[[noreturn]] inline void powerCut() {
#if defined(BOARD_KNOB18)
  RDISPLAY.setBrightness(0); RDISPLAY.sleep();
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_9, 0);                       // touch INT low = a finger
  esp_deep_sleep_start();
#else
  M5.Display.setBrightness(0); M5.Display.sleep();
  digitalWrite(PIN_HOLD, LOW);
  for (;;) delay(1000);                                              // on USB power the chip keeps running: the caller loops
#endif
}

}  // namespace board
