// Draws what the main unit recorded (dlist.h): the same texts, bars and boxes at the same pixels in the same fonts, and
// the preset icons from their strokes. The DinMeter has the same 240 x 135 panel, so nothing is scaled.
#pragma once
#include <M5Unified.h>
#include "rconfig.h"
#include "proto.h"
#include "../../wrangler_air/suv_bitmap.h"   // the one SUV mask, shared with the main firmware

extern M5Canvas canvas;

namespace render {
using Font = const lgfx::IFont*;
inline Font font(uint8_t id) {
  switch (id) {
    case 0: return &fonts::Font0;              case 1: return &fonts::Font2;
    case 2: return &fonts::FreeSans9pt7b;      case 3: return &fonts::FreeSansBold9pt7b;
    case 4: return &fonts::FreeSansBold12pt7b; case 5: return &fonts::FreeSansBold18pt7b;
    case 6: return &fonts::Font7;              default: return &fonts::Font2;
  }
}
inline int W() { return canvas.width(); }
inline int H() { return canvas.height(); }
inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return canvas.color565(r, g, b); }

// ---------- icons: the last few the main unit sent, by key ----------
constexpr int ICONS = 6;
inline proto::Icon icons[ICONS]; inline uint8_t iconAt = 0;
inline proto::Icon scratchIcon;
inline void keepIcon(const proto::Icon& ic) {
  for (auto& k : icons) if (k.key == ic.key) { k = ic; return; }
  icons[iconAt++ % ICONS] = ic;
}
inline const proto::Icon* findIcon(uint16_t key) {
  if (!key) return nullptr;
  for (auto& k : icons) if (k.key == key) return &k;
  return nullptr;
}
inline void forgetIcons() { for (auto& k : icons) k.key = 0; }

inline M5Canvas suvSpr(&canvas);
inline void drawSuv(float x, float y, float s, float ang, uint16_t col) {
  if (!suvSpr.getBuffer()) {
    suvSpr.setColorDepth(1);
    suvSpr.createSprite(SUV_BMP_W, SUV_BMP_H);
    suvSpr.fillSprite(0);
    suvSpr.drawBitmap(0, 0, SUV_BMP, SUV_BMP_W, SUV_BMP_H, 1);
    suvSpr.setPivot(SUV_PIVOT_X, SUV_PIVOT_Y);
  }
  suvSpr.setPaletteColor(0, TFT_BLACK); suvSpr.setPaletteColor(1, col);
  const float z = 40.0f * s / SUV_BMP_W;                                  // ui_draw.h SUV_LEN
  suvSpr.pushRotateZoomWithAA(&canvas, x, y, ang, z, z, 0);
}
// the strokes are in 1/8 px from the top left of the icon box
inline void drawIcon(const proto::Icon& ic, int ox, int oy) {
  auto X = [&](int16_t v) { return ox + v / 8.0f; };
  auto Y = [&](int16_t v) { return oy + v / 8.0f; };
  for (int i = 0; i < ic.n; i++) {
    const proto::IItem& it = ic.it[i];
    switch (it.k) {
      case proto::I_LINE:
        if (it.e <= 1) canvas.drawLine(lroundf(X(it.a)), lroundf(Y(it.b)), lroundf(X(it.c)), lroundf(Y(it.d)), it.col);
        else canvas.drawWideLine(lroundf(X(it.a)), lroundf(Y(it.b)), lroundf(X(it.c)), lroundf(Y(it.d)), it.e / 2.0f, it.col);
        break;
      case proto::I_TRI:
        canvas.fillTriangle(lroundf(X(it.a)), lroundf(Y(it.b)), lroundf(X(it.c)), lroundf(Y(it.d)), lroundf(X(it.f)), lroundf(Y(it.g)), it.col);
        break;
      case proto::I_CIRCLE: canvas.fillCircle(lroundf(X(it.a)), lroundf(Y(it.b)), max(1L, lroundf(it.c / 8.0f)), it.col); break;
      case proto::I_RING:
        for (int k = 0; k < max(1, (int)it.e); k++) canvas.drawCircle(lroundf(X(it.a)), lroundf(Y(it.b)), lroundf(it.c / 8.0f) - k, it.col);
        break;
      case proto::I_RECT: {
        const int a = lroundf(X(it.a)), b = lroundf(Y(it.b));
        canvas.fillRect(a, b, lroundf(X(it.c)) - a + 1, lroundf(Y(it.d)) - b + 1, it.col);
        break;
      }
      case proto::I_RRECT: {
        const int a = lroundf(X(it.a)), b = lroundf(Y(it.b));
        canvas.fillRoundRect(a, b, lroundf(X(it.c)) - a + 1, lroundf(Y(it.d)) - b + 1, lroundf(it.f / 8.0f), it.col);
        break;
      }
      case proto::I_SUV: drawSuv(X(it.a), Y(it.b), it.c / 256.0f, it.d / 100.0f, it.col); break;
    }
  }
}

// PURGE picture: the main unit does not record it for the link (a moving icon would be a new blob every pass), the phone
// has its own. This is the main unit's drawPurgeIcon (ui_draw.h), so the remote shows the same tyre.
inline void drawPurgeIcon(float ox, float oy, float w, bool open, uint16_t bg) {
  const float s = w / 52.0f, cx = ox + 16.5f * s, cy = oy + 16.2f * s, R = 13.6f * s;
  auto disc = [&](float x, float y, float r, uint16_t c) { canvas.fillSmoothCircle(lroundf(x), lroundf(y), max(1L, lroundf(r)), c); };
  auto mix = [&](uint16_t a, uint16_t b, float k) {
    auto m = [&](int x, int y) { return (int)lroundf(x + (y - x) * k); };
    return (uint16_t)((m(a >> 11, b >> 11) << 11) | (m((a >> 5) & 63, (b >> 5) & 63) << 5) | m(a & 31, b & 31));
  };
  const uint16_t rubber = rgb(88, 90, 98), side = rgb(58, 60, 67), rim = rgb(205, 208, 214), dark = rgb(22, 23, 27);
  for (int k = 0; k < 18; k++) {
    const float a = k * 20 * DEG_TO_RAD, da = 6.2f * DEG_TO_RAD, r0 = R * 0.9f, r1 = R * 1.13f;
    const float q[][2] = { {cx + r0 * cosf(a - da), cy + r0 * sinf(a - da)}, {cx + r1 * cosf(a - da), cy + r1 * sinf(a - da)},
                           {cx + r1 * cosf(a + da), cy + r1 * sinf(a + da)}, {cx + r0 * cosf(a + da), cy + r0 * sinf(a + da)} };
    canvas.fillTriangle(q[0][0], q[0][1], q[1][0], q[1][1], q[2][0], q[2][1], rubber);
    canvas.fillTriangle(q[0][0], q[0][1], q[2][0], q[2][1], q[3][0], q[3][1], rubber);
  }
  disc(cx, cy, R, rubber); disc(cx, cy, R * 0.9f, side); disc(cx, cy, R * 0.62f, rim); disc(cx, cy, R * 0.53f, dark);
  for (int k = 0; k < 5; k++) {
    const float a = (k * 72 - 90) * DEG_TO_RAD;
    canvas.drawWideLine(lroundf(cx), lroundf(cy), lroundf(cx + R * 0.54f * cosf(a)), lroundf(cy + R * 0.54f * sinf(a)), max(1.2f, 1.15f * s), rim);
  }
  disc(cx, cy, R * 0.17f, rim); disc(cx, cy, R * 0.08f, dark);
  const float vx = cx + R * 0.6f, vy = cy - R * 0.16f, ex = cx + R * 1.22f, ey = cy - R * 0.3f;
  canvas.drawWideLine(lroundf(vx), lroundf(vy), lroundf(ex), lroundf(ey), max(1.0f, 0.9f * s), rgb(255, 190, 60));
  constexpr int N = 7;
  const float t = open ? (millis() % 1400) / 1400.0f : 0.35f;
  const uint16_t air = open ? rgb(235, 246, 255) : rgb(150, 158, 170);
  for (int j = N - 1; j >= 0; j--) {
    const float ph = (j + fmodf(t * N, 1.0f)) / N;
    const int id = (j - (int)(t * N) + 4 * N) % N;
    const float x = ex + (1.5f + 17.5f * ph) * s, y = ey - (6.0f * ph - 2.2f * sinf(id * 2.4f) * ph) * s, r = (1.1f + 4.6f * ph) * s;
    const uint16_t c = mix(air, bg, 0.08f + 0.85f * ph * ph), sh = mix(c, bg, 0.3f);
    disc(x + r * 0.25f, y + r * 0.45f, r * 0.85f, sh);
    disc(x - r * 0.6f, y + r * 0.1f, r * 0.62f, c); disc(x + r * 0.65f, y - r * 0.05f, r * 0.66f, c); disc(x, y - r * 0.35f, r * 0.8f, c);
  }
}

// one frame on the canvas. Returns the key of an icon the frame names and the remote does not hold (0 = all there).
inline uint16_t drawFrame(const proto::Frame& f, bool purgeSel, bool purgeOpen) {
  uint16_t missing = 0;
  canvas.fillSprite(f.bg);
  for (int i = 0; i < f.n; i++) {
    const proto::Item& it = f.it[i];
    switch (it.kind) {
      case proto::TEXT:
        canvas.setFont(font(it.aux)); canvas.setTextColor(it.col); canvas.setTextDatum((textdatum_t)it.datum);
        canvas.drawString(it.t, it.x, it.y);
        break;
      case proto::FILL_RECT:   canvas.fillRect(it.x, it.y, it.w, it.h, it.col); break;
      case proto::FILL_RRECT:  canvas.fillRoundRect(it.x, it.y, it.w, it.h, it.aux, it.col); break;
      case proto::DRAW_RECT:   canvas.drawRect(it.x, it.y, it.w, it.h, it.col); break;
      case proto::FILL_CIRCLE: canvas.fillCircle(it.x, it.y, it.w, it.col); break;
      case proto::ARROW:
        if (it.aux == 0) canvas.fillTriangle(it.x, it.y + it.h, it.x + it.w, it.y + it.h, it.x + it.w / 2, it.y, it.col);
        else             canvas.fillTriangle(it.x, it.y, it.x + it.w, it.y, it.x + it.w / 2, it.y + it.h, it.col);
        break;
      case proto::ICON: {
        const proto::Icon* ic = findIcon(it.col);                       // the colour field carries the icon key
        if (ic) drawIcon(*ic, it.x, it.y); else if (it.col) missing = it.col;
        break;
      }
    }
  }
  if (purgeSel) drawPurgeIcon(6, 4, H() > W() ? 123 : 104, purgeOpen, f.bg);   // ui_screens.h drawPurge
  return missing;
}

// ---------- the remote's own pictures, in the main unit's style ----------
inline void textAt(const String& t, int x, int y, Font f, uint16_t c, textdatum_t d) {
  canvas.setFont(f); canvas.setTextColor(c); canvas.setTextDatum(d); canvas.drawString(t, x, y);
}
// centred lines spread evenly between top and bottom (ui_draw.h drawLines, without the wrapping)
struct Ln { String t; Font f; uint16_t c; };
inline void lines(std::initializer_list<Ln> ls, int top, int bottom) {
  int total = 0, n = 0;
  for (const Ln& l : ls) { canvas.setFont(l.f); total += canvas.fontHeight(); n++; }
  const float gap = max(2.0f, (float)(bottom - top - total) / (n + 1));
  float y = top + gap;
  for (const Ln& l : ls) {
    Font f = l.f; canvas.setFont(f);
    if (canvas.textWidth(l.t) > W() - 6) { f = &fonts::Font2; canvas.setFont(f); }   // portrait: a size down
    textAt(l.t, W() / 2, (int)y, f, l.c, top_center);
    canvas.setFont(l.f); y += canvas.fontHeight() + gap;
  }
}
// the hold bar of the main unit (ui_screens.h drawHoldBar): a black strip at the bottom, the text, a 3 px bar that fills.
// narrow = the text for the 135 px wide portrait screen
inline void holdBar(const char* wide, const char* narrow, float f, uint16_t barCol) {
  const int top = H() - 20;
  canvas.fillRect(0, top, W(), 20, TFT_BLACK);
  canvas.setFont(&fonts::Font2);
  textAt(canvas.textWidth(wide) > W() - 4 ? narrow : wide, W() / 2, H() - 19, &fonts::Font2, TFT_WHITE, top_center);
  canvas.fillRect(0, H() - 3, (int)(W() * constrain(f, 0.0f, 1.0f)), 3, barCol);
}
}  // namespace render
