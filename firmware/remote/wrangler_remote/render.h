// Draws what the main unit recorded (dlist.h): the same texts, bars and boxes at the same pixels in the same fonts, and
// the preset icons from their strokes. The DinMeter has the same 240 x 135 panel, so nothing is scaled.
#pragma once
#include <M5Unified.h>
#include "rconfig.h"
#include "proto.h"
#include "../../common/fx_draw.h"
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

// ---------- icons the main unit sent, by key (0.9.0: a pool for the carousel pictures, about 50 icons) ----------
struct IconEnt { uint16_t key; uint8_t refW; uint16_t off, n; };
constexpr int ICON_ENTS = 80, ICON_POOL = 3200;
inline proto::IItem iconPool[ICON_POOL]; inline int iconPoolN = 0;
inline IconEnt icons[ICON_ENTS]; inline int nIcons = 0;
inline proto::Icon scratchIcon;
inline void forgetIcons() { nIcons = 0; iconPoolN = 0; }
inline void keepIcon(const proto::Icon& ic) {
  for (int i = 0; i < nIcons; i++) if (icons[i].key == ic.key) return;
  if (nIcons >= ICON_ENTS || iconPoolN + ic.n > ICON_POOL) forgetIcons();   // full: start again, a missing one is asked for (INPUT 9)
  icons[nIcons++] = {ic.key, ic.refW, (uint16_t)iconPoolN, (uint16_t)ic.n};
  memcpy(iconPool + iconPoolN, ic.it, sizeof(proto::IItem) * ic.n); iconPoolN += ic.n;
}
inline const IconEnt* findIcon(uint16_t key) {
  if (!key) return nullptr;
  for (int i = 0; i < nIcons; i++) if (icons[i].key == key) return &icons[i];
  return nullptr;
}

inline M5Canvas suvSpr(&canvas);
// dst: the sprite it goes on (1.2.0: the round screen of the knob board draws on its own 360 x 360 sprite)
inline void drawSuvOn(M5Canvas& dst, float x, float y, float s, float ang, uint16_t col) {
  if (!suvSpr.getBuffer()) {
    suvSpr.setColorDepth(1);
    suvSpr.createSprite(SUV_BMP_W, SUV_BMP_H);
    suvSpr.fillSprite(0);
    suvSpr.drawBitmap(0, 0, SUV_BMP, SUV_BMP_W, SUV_BMP_H, 1);
    suvSpr.setPivot(SUV_PIVOT_X, SUV_PIVOT_Y);
  }
  suvSpr.setPaletteColor(0, TFT_BLACK); suvSpr.setPaletteColor(1, col);
  const float z = 40.0f * s / SUV_BMP_W;                                  // ui_draw.h SUV_LEN
  suvSpr.pushRotateZoomWithAA(&dst, x, y, ang, z, z, 0);
}
inline void drawSuv(float x, float y, float s, float ang, uint16_t col) { drawSuvOn(canvas, x, y, s, ang, col); }
// PURGE picture: the main unit does not record it for the link (a moving icon would be a new blob every pass), the phone
// has its own. This is the main unit's drawPurgeIcon (ui_draw.h), so the remote shows the same tyre.
inline void drawPurgeIcon(float ox, float oy, float w, bool open, uint16_t bg) {
  const float s = w / 52.0f, cx = ox + 12.5f * s, cy = oy + 17 * s, R = 11 * s;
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
  // 0.9.1, owner: no smoke and no burst (a cigarette, then a puncture): the tyre, a hose and the deflate valve itself, a
  // brass body with the coil on top. Open: the coil lit blue and air streaming out of the valve's outlet; closed: grey.
  auto line = [&](float x0, float y0, float x1, float y1, float lw, uint16_t c) { canvas.drawWideLine(x0, y0, x1, y1, max(0.5f, lw / 2), c); };
  auto box = [&](float x0, float y0, float x1, float y1, float r, uint16_t c) {
    canvas.fillSmoothRoundRect(lroundf(x0), lroundf(y0), max(1L, lroundf(x1 - x0)), max(1L, lroundf(y1 - y0)), max(0L, lroundf(r)), c);
  };
  const float vy = oy + 24 * s, X0 = ox;
  const uint16_t brass = rgb(214, 170, 72), brassD = mix(brass, 0, 0.45f), coil = open ? rgb(124, 200, 240) : rgb(96, 100, 108);
  line(cx + R * 0.62f, cy + R * 0.2f, X0 + 30 * s, vy, 2.2f * s, rgb(46, 48, 54));                               // the hose
  box(X0 + 29 * s, vy - 3.2f * s, X0 + 41 * s, vy + 3.2f * s, 1.2f * s, brass);                                  // the body
  canvas.fillTriangle(X0 + 31 * s, vy - 2.2f * s, X0 + 35 * s, vy, X0 + 31 * s, vy + 2.2f * s, brassD);          // the valve sign
  canvas.fillTriangle(X0 + 39 * s, vy - 2.2f * s, X0 + 35 * s, vy, X0 + 39 * s, vy + 2.2f * s, brassD);
  box(X0 + 34.2f * s, vy - 6 * s, X0 + 35.8f * s, vy - 3 * s, 0.3f * s, rgb(150, 150, 150));                   // the stem
  box(X0 + 31 * s, vy - 15 * s, X0 + 39 * s, vy - 6 * s, 1.6f * s, coil);                                       // the coil
  for (int k = 0; k < 3; k++) line(X0 + 31.8f * s, vy - (13 - 3 * k) * s, X0 + 38.2f * s, vy - (13 - 3 * k) * s, 0.6f * s, mix(coil, 0, 0.3f));
  box(X0 + 41 * s, vy - 1.6f * s, X0 + 43 * s, vy + 1.6f * s, 0.4f * s, mix(brass, 0, 0.2f));                   // the outlet
  if (!open) return;
  const float t = (millis() % 900) / 900.0f;
  const uint16_t air = rgb(228, 242, 255);
  for (int k = 0; k < 5; k++) {                                                                                  // the air
    const float a = (-36 + 18 * k) * DEG_TO_RAD, u = fmodf(t + k * 0.37f, 1.0f), ox2 = X0 + 43 * s;
    const float d0 = (1 + 5 * u) * s, d1 = d0 + (3 + 2 * u) * s;
    line(ox2 + d0 * cosf(a), vy + d0 * sinf(a), ox2 + d1 * cosf(a), vy + d1 * sinf(a), 1.1f * s, mix(air, bg, 0.1f + 0.65f * u * u));
  }
}

// one frame on the canvas, the cards where the glide has them now (../../common/fx_draw.h, the same code as the main
// unit's carousels). Returns the key of an icon the frame names and the remote does not hold (0 = all there).
// purgeSel: a main unit before 0.9.0 does not put the PURGE tyre in its frame, the remote draws it at the old place.
inline fx::Tweener tw;
inline uint16_t drawFrame(const proto::Frame& f, bool purgeSel, bool purgeOpen, uint32_t now) {
  bool tags = false, purgeCard = false;
  for (int i = 0; i < f.n; i++) { if (f.it[i].tag) tags = true; if (f.it[i].kind == proto::ICON && f.it[i].aux == fx::ICON_PURGE) purgeCard = true; }
  auto suv = [](float x, float y, float s, float ang, uint16_t col) { drawSuv(x, y, s, ang, col); };
  const uint16_t missing = fx::render(canvas, f, tw, now, [&](const fx::Item& it, float x, float y, float w, float h) {
    (void)h;
    if (it.aux == fx::ICON_PURGE) { drawPurgeIcon(x, y, w, it.col & 1, f.bg); return true; }
    const IconEnt* e = findIcon(it.col);
    if (!e) return false;
    fx::strokes(canvas, iconPool + e->off, e->n, x, y, e->refW ? w / e->refW : 1.0f, suv);
    return true;
  });
  if (purgeSel && !tags && !purgeCard) drawPurgeIcon(6, 4, H() > W() ? 123 : 104, purgeOpen, f.bg);   // ui_screens.h drawPurge, before 0.9.0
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
// 1.2.0: the round screen draws the hold as an arc along its edge: the last bar of this pass, for it
inline float holdFrac = -1; inline uint16_t holdCol = 0; inline const char* holdText = "";
inline void holdBar(const char* wide, const char* narrow, float f, uint16_t barCol) {
  holdFrac = constrain(f, 0.0f, 1.0f); holdCol = barCol; holdText = narrow;
  const int top = H() - 20;
  canvas.fillRect(0, top, W(), 20, TFT_BLACK);
  canvas.setFont(&fonts::Font2);
  textAt(canvas.textWidth(wide) > W() - 4 ? narrow : wide, W() / 2, H() - 19, &fonts::Font2, TFT_WHITE, top_center);
  canvas.fillRect(0, H() - 3, (int)(W() * constrain(f, 0.0f, 1.0f)), 3, barCol);
}
}  // namespace render
