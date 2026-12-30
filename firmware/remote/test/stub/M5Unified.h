// Desk-test stand-in for M5Unified: just enough for the main firmware's dlist.h to record and encode a frame on the PC.
#pragma once
#include <Arduino.h>
#include <cmath>
namespace lgfx { struct IFont { int h; }; }
namespace fonts { inline lgfx::IFont Font0{8}, Font2{16}, FreeSans9pt7b{22}, FreeSansBold9pt7b{22}, FreeSansBold12pt7b{29}, FreeSansBold18pt7b{42}, Font7{48}; }
enum textdatum_t : uint8_t { top_left = 0, top_center = 1, top_right = 2, middle_left = 4, middle_center = 5, bottom_right = 10 };
struct TextStyle { uint32_t fore_rgb888 = 0xFFFFFF; textdatum_t datum = top_left; };
struct M5Canvas {
  int w = 240, h = 135; TextStyle st; const lgfx::IFont* f = &fonts::Font2;
  int width() { return w; } int height() { return h; }
  void fillSprite(uint16_t) {} void drawString(const String&, int, int) {}
  const TextStyle& getTextStyle() { return st; }
  int textWidth(const String& t) { return (int)t.size() * 9; } int fontHeight() { return f->h; }
  const lgfx::IFont* getFont() { return f; }
  void fillRect(int, int, int, int, uint16_t) {} void fillRoundRect(int, int, int, int, int, uint16_t) {}
  void drawRect(int, int, int, int, uint16_t) {} void fillCircle(int, int, int, uint16_t) {}
  void fillTriangle(int, int, int, int, int, int, uint16_t) {}
};
