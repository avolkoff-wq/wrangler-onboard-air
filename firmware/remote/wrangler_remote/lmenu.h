// The remote's own service menu (no link to the main unit), drawn as the main unit's menu carousel (owner 30.12: "there
// should be the nice carousel"): the chosen card big with its picture, the next ones small below, the panel with the
// title and n/N, the spring of ../../common/fx.h. Same card places as the main unit's ui_carousel.h car::slot / panel.
// The frame is built here as a display list (fx::Frame) and drawn by the shared fx::render; the pictures are the
// remote's own, drawn straight on the canvas (no icon blobs without a link).
#pragma once
#include "render.h"

namespace lmenu {

enum Entry : uint8_t { FLIP, SOUND, FORGET, OFF, BACK, N };
constexpr uint16_t CARD = 0x18E3;   // rgb(28, 28, 30), the main unit's card grey
constexpr uint8_t ID = 100;         // card ids 100.. (the main unit's frames use 1..60, the remote forgets them without a link)
struct R { int x, y, w, h; };

inline fx::Tweener tw;
inline fx::Frame F;

inline R slot(bool wide, int k, int n) {   // k = 0 the chosen card, 1.. the next ones, n - 1 the one before
  if (wide) {
    if (k == 0) return {4, 4, 232, 74};
    if (k == n - 1 && n > 2) return {244, 4, 64, 46};
    return {90 + 68 * (k - 1), 86, 64, 46};
  }
  if (k == 0) return {4, 4, 127, 140};
  if (k == n - 1 && n > 2) return {140, 4, 58, 48};
  return {4 + 62 * (k - 1), 148, 58, 48};
}
inline R panel(bool wide) { return wide ? R{0, 84, 84, 51} : R{0, 200, 135, 40}; }

// ---------- the display list ----------
inline uint8_t fontId(render::Font f) {
  return f == &fonts::Font0 ? 0 : f == &fonts::Font2 ? 1 : f == &fonts::FreeSansBold9pt7b ? 3 : f == &fonts::FreeSansBold12pt7b ? 4 : f == &fonts::FreeSansBold18pt7b ? 5 : 1;
}
inline fx::Item& add(uint8_t kind, int x, int y, int w, int h, uint16_t col, uint8_t tag) {
  static fx::Item spare;
  if (F.n >= fx::MAXI) return spare;
  fx::Item& it = F.it[F.n++];
  it = fx::Item(); it.kind = kind; it.x = x; it.y = y; it.w = (uint8_t)constrain(w, 0, 255); it.h = (uint8_t)constrain(h, 0, 255);
  it.col = col; it.tag = tag;
  return it;
}
inline void rrect(int x, int y, int w, int h, int r, uint16_t col, uint8_t tag) { add(fx::FILL_RRECT, x, y, w, h, col, tag).aux = r; }
inline void text(const String& t, int x, int y, render::Font f, uint16_t col, textdatum_t d, uint8_t tag) {
  fx::Item& it = add(fx::TEXT, x, y, 0, 0, col, tag);
  it.aux = fontId(f); it.datum = d; it.len = min((int)t.length(), fx::MAXT); memcpy(it.t, t.c_str(), it.len); it.t[it.len] = 0;
}
inline void icon(uint8_t e, int x, int y, int s, uint8_t tag) { add(fx::ICON, x, y, s, s, 1, tag).aux = e; }

// ---------- the pictures: 48 x 48 like the main unit's menu pictures (icons.h), scaled to the box ----------
inline uint16_t color(uint8_t e, bool bound) {
  switch (e) {
    case FLIP: case SOUND: return render::rgb(255, 176, 32);     // the main unit's SETUP amber
    case FORGET: return bound ? render::rgb(255, 106, 74) : render::rgb(110, 110, 110);
    case OFF: return render::rgb(255, 69, 58);
    default: return render::rgb(200, 200, 200);
  }
}
inline void drawIcon(uint8_t e, float ox, float oy, float s, bool on, bool bound) {
  M5Canvas& g = ::canvas;
  const float k = s / 48.0f, w = max(1.5f, 3.2f * k);
  const uint16_t c = color(e, bound);
  auto X = [&](float v) { return ox + v * k; };
  auto Y = [&](float v) { return oy + v * k; };
  auto L = [&](std::initializer_list<float> p) {
    const float* a = p.begin();
    for (size_t i = 0; i + 3 < p.size(); i += 2) g.drawWideLine(X(a[i]), Y(a[i + 1]), X(a[i + 2]), Y(a[i + 3]), w / 2, c);
  };
  auto arc = [&](float cx, float cy, float r, float a0, float a1) {
    const int n = max(2, (int)ceilf(fabsf(a1 - a0) / 15));
    for (int i = 0; i < n; i++) {
      const float p = (a0 + (a1 - a0) * i / n) * DEG_TO_RAD, q = (a0 + (a1 - a0) * (i + 1) / n) * DEG_TO_RAD;
      g.drawWideLine(X(cx + r * cosf(p)), Y(cy + r * sinf(p)), X(cx + r * cosf(q)), Y(cy + r * sinf(q)), w / 2, c);
    }
  };
  switch (e) {
    case FLIP:     // the screen turning round
      g.fillSmoothRoundRect(lroundf(X(12)), lroundf(Y(14)), lroundf(24 * k), lroundf(20 * k), lroundf(3 * k), c);
      g.fillRect(lroundf(X(15)), lroundf(Y(17)), lroundf(18 * k), lroundf(14 * k), CARD);
      arc(24, 24, 20, 200, 300); L({38, 4, 41, 9, 35, 11}); arc(24, 24, 20, 20, 120); L({10, 44, 7, 39, 13, 37});
      break;
    case SOUND:    // a speaker, the waves only when on
      L({8, 19, 16, 19, 26, 10, 26, 38, 16, 29, 8, 29, 8, 19});
      if (on) { arc(26, 24, 9, 300, 420); arc(26, 24, 16, 300, 420); } else { L({32, 17, 44, 31}); L({44, 17, 32, 31}); }
      break;
    case FORGET:   // a bin: the main unit thrown out of the remote's memory
      L({8, 12, 40, 12}); L({19, 12, 19, 7, 29, 7, 29, 12}); L({13, 17, 16, 41, 32, 41, 35, 17}); L({21, 21, 21, 35}); L({27, 21, 27, 35});
      break;
    case OFF:      // the power sign
      arc(24, 26, 15, -60, 240); L({24, 6, 24, 24});
      break;
    default:       // BACK: the arrow out
      L({26, 8, 10, 8, 10, 40, 26, 40}); L({20, 24, 42, 24}); L({34, 16, 42, 24, 34, 32});
      break;
  }
}

// ---------- one menu frame ----------
inline const char* label(uint8_t e, bool armed) {
  switch (e) {
    case FLIP: return "FLIP SCREEN"; case SOUND: return "SOUND"; case FORGET: return armed ? "PRESS AGAIN" : "FORGET MAIN UNIT";
    case OFF: return "SWITCH OFF"; default: return "BACK";
  }
}
// two lines split at the space that balances them (ui_carousel.h car::split2)
inline void split2(const String& t, String& a, String& b) {
  a = t; b = "";
  int best = 1 << 30;
  for (int i = 0; i < (int)t.length(); i++) if (t[i] == ' ') {
    const int w = max(canvas.textWidth(t.substring(0, i)), canvas.textWidth(t.substring(i + 1)));
    if (w < best) { best = w; a = t.substring(0, i); b = t.substring(i + 1); }
  }
}
inline const char* shortLabel(uint8_t e) {
  switch (e) { case FLIP: return "FLIP"; case SOUND: return "SOUND"; case FORGET: return "FORGET"; case OFF: return "OFF"; default: return "BACK"; }
}

// pos = the chosen entry; flip / snd = the two switches; bound = a main unit is remembered; armed = FORGET waits for
// the second press. Builds the rest layout, starts the glide of what moved, draws it as it is now.
inline void draw(bool wide, int pos, bool flip, bool snd, bool bound, bool armed, uint32_t now) {
  using namespace render;
  const Font F_TEXT = &fonts::FreeSansBold9pt7b, F_MID = &fonts::FreeSansBold12pt7b, F_LARGE = &fonts::FreeSansBold18pt7b;
  const uint16_t grey = rgb(200, 200, 200);
  F = fx::Frame(); F.w = W(); F.h = H(); F.bg = TFT_BLACK; F.anim = fx::A_SPRING;
  const R P = panel(wide);
  rrect(P.x, P.y, P.w, P.h, 8, CARD, 0);
  const String at = String(pos + 1) + "/" + String((int)N);
  if (wide) {
    text("REMOTE", P.x + 6, P.y + 6, &fonts::Font2, grey, top_left, 0);
    text(at, P.x + 6, P.y + 24, F_MID, TFT_WHITE, top_left, 0);
    text(RFW_VERSION, P.x + P.w - 5, P.y + P.h - 3, &fonts::Font0, rgb(140, 140, 140), bottom_right, 0);
  } else {
    text("REMOTE " RFW_VERSION, P.x + 6, P.y + P.h / 2, &fonts::Font2, grey, middle_left, 0);
    text(at, P.x + P.w - 6, P.y + P.h / 2, F_TEXT, TFT_WHITE, middle_right, 0);
  }
  const int n = N;
  for (int k = n - 1; k >= 0; k--) {
    const uint8_t e = (pos + k) % n, id = ID + e, ch = id | fx::CHILD;
    const R s = slot(wide, k, n);
    rrect(s.x, s.y, s.w, s.h, k == 0 ? 12 : 8, CARD, id);
    if (s.x >= W() || s.y >= H()) continue;   // waiting off the screen: its box only, for the glide
    const bool sw = e == FLIP || e == SOUND, on = e == FLIP ? flip : snd;
    if (k > 0) {   // a small card: the picture and a short name (Font2, as the main unit's miniLabel)
      const int h = s.h - 21;
      icon(e, s.x + (s.w - h) / 2, s.y + 3, h, ch);
      text(shortLabel(e), s.x + s.w / 2, s.y + s.h - 9, &fonts::Font2, rgb(200, 200, 200), middle_center, ch);
      continue;
    }
    const uint16_t lc = e == FORGET && armed ? (uint16_t)TFT_RED : e == FORGET && !bound ? rgb(120, 120, 120) : (uint16_t)TFT_WHITE;
    const char* lb = label(e, armed);
    if (wide) {
      icon(e, s.x + 10, s.y + 11, 52, ch);
      const int textW = s.w - 76;
      canvas.setFont(F_LARGE);
      Font f = canvas.textWidth(lb) <= textW ? F_LARGE : F_MID;
      String a = lb, b = "";
      canvas.setFont(f);
      if (canvas.textWidth(lb) > textW) { split2(lb, a, b); if (max(canvas.textWidth(a), canvas.textWidth(b)) > textW) f = F_TEXT; }
      const int y0 = b.length() ? s.y + 4 : sw ? s.y + 9 : s.y + 22;
      text(a, s.x + s.w - 8, y0, f, lc, top_right, ch);
      if (b.length()) text(b, s.x + s.w - 8, y0 + 21, f, lc, top_right, ch);
      if (sw) {
        const int pw = 46, ph = 19, px = s.x + s.w - 8 - pw, vb = s.y + s.h - 4;
        rrect(px, vb - ph, pw, ph, 9, on ? rgb(48, 209, 88) : rgb(72, 72, 74), ch);
        text(on ? "ON" : "OFF", px + pw / 2, vb - ph / 2, F_TEXT, TFT_WHITE, middle_center, ch);
      } else if (e == FORGET && !bound) text("NONE BOUND", s.x + s.w - 8, s.y + s.h - 3, F_TEXT, grey, bottom_right, ch);
    } else {
      icon(e, s.x + (s.w - 54) / 2, s.y + 5, 54, ch);
      const int textW = s.w - 8;
      canvas.setFont(F_MID);
      String a = lb, b = "";
      if (canvas.textWidth(lb) > textW) split2(lb, a, b);
      Font f = F_MID; canvas.setFont(f);
      if (max(canvas.textWidth(a), canvas.textWidth(b)) > textW) f = F_TEXT;
      text(a, s.x + s.w / 2, s.y + 64, f, lc, top_center, ch);
      if (b.length()) text(b, s.x + s.w / 2, s.y + 87, f, lc, top_center, ch);
      if (sw) {
        const int pw = 48, ph = 21, px = s.x + (s.w - pw) / 2, vy = s.y + s.h - 6;
        rrect(px, vy - ph, pw, ph, 10, on ? rgb(48, 209, 88) : rgb(72, 72, 74), ch);
        text(on ? "ON" : "OFF", px + pw / 2, vy - ph / 2, F_TEXT, TFT_WHITE, middle_center, ch);
      }
    }
  }
  tw.frame(F, now);
  fx::render(canvas, F, tw, now, [&](const fx::Item& it, float x, float y, float w, float) {
    drawIcon(it.aux, x, y, w, it.aux == FLIP ? flip : snd, bound);
    return true;
  });
}

}  // namespace lmenu
