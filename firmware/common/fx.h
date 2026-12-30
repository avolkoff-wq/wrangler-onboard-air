// Shared by the main unit (firmware/wrangler_air) and the remote (firmware/remote): the moving cards of the carousels
// (0.9.0, owner: "like the stock M5 menu"). Plain C++, no Arduino calls, so the desk tests build it on the PC.
//
// The main unit records every screen as a display list (dlist.h). A screen with cards records them where they come to
// REST, and tags them: the card's rounded box carries its id (1..127), the icon and texts on it carry id | CHILD.
// Whoever draws the frame (the main unit itself, the remote, the phone) keeps a Tweener: a card whose rest place
// changed glides there from where it is now, its children ride along and scale with it. So the knob step is one frame
// over Bluetooth, and the glide is drawn on each screen at its own frame rate.
//
// How a frame moves (frame header byte "anim", one per frame, set by the screen that recorded it):
//   A_SPRING  carousel step: position easeOutBack 600 ms (the overshoot of the stock menu), size easeOutQuad 400 ms
//   A_LIST    a list moving under the cursor: 220 ms easeOutCubic
//   A_PRESS   the knob is down on a card: it squeezes, 200 ms easeOutQuad
//   A_OPEN    a card opens over the whole screen before its screen comes: 300 ms easeOutQuad
//   A_NONE    jump
// A card id seen for the first time appears at its rest place. A card missing from the new frame is forgotten.
// Texts on a card are drawn only when the card is within 4 % of its rest size (the stock menu hides them in motion).
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace fx {

enum Kind : uint8_t { TEXT = 1, FILL_RECT, FILL_RRECT, DRAW_RECT, FILL_CIRCLE, ARROW, ICON };
constexpr int MAXI = 80, MAXT = 40;
struct Item { uint8_t kind, aux, datum, len, tag; int16_t x, y; uint8_t w, h; uint16_t col; char t[MAXT + 1]; };
struct Frame { uint8_t w = 0, h = 0, anim = 0; uint16_t bg = 0; int n = 0; Item it[MAXI]; };

enum Anim : uint8_t { A_NONE = 0, A_SPRING, A_LIST, A_PRESS, A_OPEN };
constexpr uint8_t CHILD = 0x80;
// a frame background that render() leaves alone: the caller has drawn its own (1.2.0, remote 2); one step above black
constexpr uint16_t BG_KEEP = 0x0001;
// ICON aux values beyond the icon ids: the PURGE tyre, drawn live by each side (col bit 0 = valve open)
constexpr uint8_t ICON_PURGE = 0xFE;

// ---------- easing ----------
inline float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
inline float easeOutQuad(float t)  { return 1 - (1 - t) * (1 - t); }
inline float easeOutCubic(float t) { const float u = 1 - t; return 1 - u * u * u; }
inline float easeOutBack(float t)  { const float c1 = 1.70158f, c3 = c1 + 1, u = t - 1; return 1 + c3 * u * u * u + c1 * u * u; }

inline void timing(uint8_t a, uint16_t& posMs, uint16_t& sizeMs) {
  switch (a) {
    case A_SPRING: posMs = 600; sizeMs = 400; break;
    case A_LIST:   posMs = 220; sizeMs = 220; break;
    case A_PRESS:  posMs = 200; sizeMs = 200; break;
    case A_OPEN:   posMs = 300; sizeMs = 300; break;
    default:       posMs = 0;   sizeMs = 0;   break;
  }
}
inline float easePos(uint8_t a, float t)  { return a == A_SPRING ? easeOutBack(t) : a == A_LIST ? easeOutCubic(t) : easeOutQuad(t); }
inline float easeSize(uint8_t a, float t) { return a == A_LIST ? easeOutCubic(t) : easeOutQuad(t); }

struct Rect { float x = 0, y = 0, w = 0, h = 0; };
inline bool same(const Rect& a, const Rect& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }

struct Move { uint8_t id = 0, anim = 0; bool seen = false; Rect from, to; uint32_t t0 = 0; };

struct Tweener {
  static constexpr int N = 64;
  Move m[N]; int n = 0;

  Move* find(uint8_t id) { for (int i = 0; i < n; i++) if (m[i].id == id) return &m[i]; return nullptr; }
  const Move* find(uint8_t id) const { for (int i = 0; i < n; i++) if (m[i].id == id) return &m[i]; return nullptr; }

  static Rect value(const Move& k, uint32_t now) {
    uint16_t pm, sm; timing(k.anim, pm, sm);
    const uint32_t dt = now - k.t0;
    const float tp = pm ? clamp01((float)dt / pm) : 1, ts = sm ? clamp01((float)dt / sm) : 1;
    const float ep = easePos(k.anim, tp), es = easeSize(k.anim, ts);
    Rect r;
    r.x = k.from.x + (k.to.x - k.from.x) * ep; r.y = k.from.y + (k.to.y - k.from.y) * ep;
    r.w = k.from.w + (k.to.w - k.from.w) * es; r.h = k.from.h + (k.to.h - k.from.h) * es;
    if (r.w < 1) r.w = 1;
    if (r.h < 1) r.h = 1;
    return r;
  }
  Rect at(const Move& k, uint32_t now) const { return value(k, now); }

  // a new rest frame
  void frame(const Frame& f, uint32_t now) {
    for (int i = 0; i < n; i++) m[i].seen = false;
    for (int i = 0; i < f.n; i++) {
      const Item& it = f.it[i];
      if (!it.tag || (it.tag & CHILD)) continue;
      Rect to; to.x = it.x; to.y = it.y; to.w = it.w; to.h = it.h;
      Move* k = find(it.tag);
      if (!k) {
        if (n >= N) continue;
        k = &m[n++]; k->id = it.tag; k->from = to; k->to = to; k->t0 = now; k->anim = A_NONE;
      } else if (!same(k->to, to)) {
        k->from = f.anim == A_NONE ? to : value(*k, now);
        k->to = to; k->t0 = now; k->anim = f.anim;
      }
      k->seen = true;
    }
    int j = 0;
    for (int i = 0; i < n; i++) if (m[i].seen) m[j++] = m[i];
    n = j;
  }
  bool busy(uint32_t now) const {
    for (int i = 0; i < n; i++) {
      uint16_t pm, sm; timing(m[i].anim, pm, sm);
      const uint32_t d = pm > sm ? pm : sm;
      if (d && now - m[i].t0 < d) return true;
    }
    return false;
  }
  void clear() { n = 0; }
};

// where an item is drawn now. scale = how much a child is scaled with its card (1 = rest size); show = false for a
// text on a card that is not near its rest size
struct Place { float x, y, w, h, k; bool show; };
inline Place place(const Item& it, const Tweener& tw, uint32_t now) {
  Place p{(float)it.x, (float)it.y, (float)it.w, (float)it.h, 1, true};
  if (!it.tag) return p;
  const Move* k = tw.find(it.tag & ~CHILD);
  if (!k) return p;
  const Rect c = tw.at(*k, now), r = k->to;
  if (!(it.tag & CHILD)) { p.x = c.x; p.y = c.y; p.w = c.w; p.h = c.h; p.k = r.w > 0 ? c.w / r.w : 1; return p; }
  const float kx = r.w > 0 ? c.w / r.w : 1, ky = r.h > 0 ? c.h / r.h : 1;
  p.x = c.x + (it.x - r.x) * kx; p.y = c.y + (it.y - r.y) * ky;
  p.w = it.w * kx; p.h = it.h * ky; p.k = kx;
  p.show = fabsf(kx - 1) < 0.04f && fabsf(ky - 1) < 0.04f;
  return p;
}

// ---------- icon strokes (dlist.h icAdd): 1/8 px from the top left of the icon box at its reference width ----------
enum IKind : uint8_t { I_LINE = 1, I_TRI, I_CIRCLE, I_RING, I_RECT, I_RRECT, I_SUV };
struct IItem { uint8_t k, e; int16_t a, b, c, d, f, g; uint16_t col; };

// 'I' blob: 'I', 1, key u16, count u8, count x 16 bytes, then (0.9.0) the reference width u8: the box width the strokes
// were drawn for. A frame's ICON item names the key and the box it is shown in; strokes are scaled by box w / ref w.
// The trailing width is ignored by older readers (app 0.9.4, remote 0.1.0), which draw the strokes unscaled.
constexpr size_t I_HEAD = 5, I_ITEM = 16;

// ---------- frame bytes: the dlist.h encoding plus the 0.9.0 tail ----------
// After the items (older readers stop at the item count): 'X', anim, tag count, then per tag (item index, tag).
inline int16_t i16(const uint8_t* p) { return (int16_t)(p[0] | (p[1] << 8)); }
inline uint16_t u16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

inline bool parseFrame(const uint8_t* b, size_t len, Frame& out) {
  if (len < 8 || b[0] != 'D' || b[1] != 1) return false;
  static Frame t; t = Frame(); t.w = b[3]; t.h = b[4]; t.bg = u16(b + 5);
  const int cnt = b[7]; size_t n = 8;
  for (int i = 0; i < cnt; i++) {
    if (n + 11 > len || t.n >= MAXI) return false;
    Item& it = t.it[t.n];
    it.kind = b[n]; it.x = i16(b + n + 1); it.y = i16(b + n + 3); it.w = b[n + 5]; it.h = b[n + 6];
    it.col = u16(b + n + 7); it.aux = b[n + 9]; it.datum = b[n + 10]; it.len = 0; it.t[0] = 0; it.tag = 0;
    n += 11;
    if (it.kind == TEXT) {
      if (n + 1 > len) return false;
      const uint8_t L = b[n++];
      if (n + L > len) return false;
      it.len = L > MAXT ? MAXT : L; memcpy(it.t, b + n, it.len); it.t[it.len] = 0;
      n += L;
    }
    t.n++;
  }
  if (n + 3 <= len && b[n] == 'X') {
    t.anim = b[n + 1]; const int tc = b[n + 2]; n += 3;
    for (int i = 0; i < tc && n + 2 <= len; i++, n += 2) if (b[n] < t.n) t.it[b[n]].tag = b[n + 1];
  }
  out = t;
  return true;
}

}  // namespace fx
