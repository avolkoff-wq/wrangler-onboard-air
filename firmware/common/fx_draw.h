// Draws a display-list frame (fx.h) with its cards where the Tweener has them now. Shared by the main unit (its
// carousel screens) and the remote (every frame), so both show the same pixels. LovyanGFX canvas, any type with the
// usual calls (M5Canvas).
#pragma once
#include <M5Unified.h>
#include "fx.h"

namespace fx {

using Font = const lgfx::IFont*;
inline Font font(uint8_t id) {   // dlist.h fontId
  switch (id) {
    case 0: return &fonts::Font0;              case 1: return &fonts::Font2;
    case 2: return &fonts::FreeSans9pt7b;      case 3: return &fonts::FreeSansBold9pt7b;
    case 4: return &fonts::FreeSansBold12pt7b; case 5: return &fonts::FreeSansBold18pt7b;
    case 6: return &fonts::Font7;              default: return &fonts::Font2;
  }
}

// icon strokes (It: any struct with k, e, a, b, c, d, f, g, col) at (ox, oy), scaled by s.
// suv(x, y, scale, angleDeg, colour) draws the SUV bitmap.
template <class G, class It, class Suv>
void strokes(G& g, const It* it, int n, float ox, float oy, float s, Suv suv) {
  auto X = [&](int16_t v) { return ox + v * s / 8.0f; };
  auto Y = [&](int16_t v) { return oy + v * s / 8.0f; };
  auto R = [](float v) { return (int32_t)lroundf(v); };
  for (int i = 0; i < n; i++) {
    const It& q = it[i];
    switch (q.k) {
      case I_LINE: {
        const float w = q.e * s;
        if (w <= 1.2f) g.drawLine(R(X(q.a)), R(Y(q.b)), R(X(q.c)), R(Y(q.d)), q.col);
        else g.drawWideLine(X(q.a), Y(q.b), X(q.c), Y(q.d), w / 2.0f, q.col);
        break;
      }
      case I_TRI: g.fillTriangle(R(X(q.a)), R(Y(q.b)), R(X(q.c)), R(Y(q.d)), R(X(q.f)), R(Y(q.g)), q.col); break;
      case I_CIRCLE: { const float r = q.c * s / 8.0f; g.fillSmoothCircle(R(X(q.a)), R(Y(q.b)), r < 1 ? 1 : R(r), q.col); break; }
      case I_RING: {
        const int r = R(q.c * s / 8.0f), e = R(q.e * s) < 1 ? 1 : R(q.e * s);
        for (int k = 0; k < e && r - k > 0; k++) g.drawCircle(R(X(q.a)), R(Y(q.b)), r - k, q.col);
        break;
      }
      case I_RECT: { const int a = R(X(q.a)), b = R(Y(q.b)); g.fillRect(a, b, R(X(q.c)) - a + 1, R(Y(q.d)) - b + 1, q.col); break; }
      case I_RRECT: {
        const int a = R(X(q.a)), b = R(Y(q.b));
        g.fillRoundRect(a, b, R(X(q.c)) - a + 1, R(Y(q.d)) - b + 1, R(q.f * s / 8.0f), q.col);
        break;
      }
      case I_SUV: suv(X(q.a), Y(q.b), q.c / 256.0f * s, q.d / 100.0f, q.col); break;
    }
  }
}

// One frame. icon(item, x, y, w, h) draws an ICON item in that box and returns false if it does not have it;
// render returns the key of an icon it could not draw (0 = none missing).
template <class G, class IconFn>
uint16_t render(G& g, const Frame& f, const Tweener& tw, uint32_t now, IconFn icon) {
  uint16_t missing = 0;
  if (f.bg != BG_KEEP) g.fillSprite(f.bg);   // 1.2.0: BG_KEEP = the caller drew a background (remote 2's sand)
  const int W = g.width(), H = g.height();
  for (int i = 0; i < f.n; i++) {
    const Item& it = f.it[i];
    const Place p = place(it, tw, now);
    const int32_t x = lroundf(p.x), y = lroundf(p.y), w = lroundf(p.w), h = lroundf(p.h);
    if (it.kind != TEXT && (x > W || y > H || x + w < 0 || y + h < 0)) continue;   // off the screen (cards waiting their turn)
    switch (it.kind) {
      case TEXT:
        if (!p.show) break;
        g.setFont(font(it.aux)); g.setTextColor(it.col); g.setTextDatum((textdatum_t)it.datum);
        g.drawString(it.t, x, y);
        break;
      case FILL_RECT:  g.fillRect(x, y, w, h, it.col); break;
      case FILL_RRECT:
        if (it.tag && !(it.tag & CHILD)) g.fillSmoothRoundRect(x, y, w, h, lroundf(it.aux * (p.k < 1 ? p.k : 1)), it.col);   // a card
        else g.fillRoundRect(x, y, w, h, lroundf(it.aux * p.k), it.col);
        break;
      case DRAW_RECT:  g.drawRect(x, y, w, h, it.col); break;
      case FILL_CIRCLE: g.fillCircle(x, y, lroundf(it.w * p.k), it.col); break;
      case ARROW:
        if (it.aux == 0) g.fillTriangle(x, y + h, x + w, y + h, x + w / 2, y, it.col);
        else             g.fillTriangle(x, y, x + w, y, x + w / 2, y + h, it.col);
        break;
      case ICON:
        if (!icon(it, p.x, p.y, p.w, p.h) && it.col && it.aux != ICON_PURGE) missing = it.col;
        break;
    }
  }
  return missing;
}

}  // namespace fx
