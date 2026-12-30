// Remote 2 (the round 360 x 360 knob board, 1.2.0, owner): the carousels laid out for a round screen. "The icons stand
// on an arc, the chosen one grows": every card of the carousel is a circle on a ring along the edge, the chosen one at the
// top and bigger; the middle shows the chosen card large: its picture, name, value or ON / OFF, and the panel's line.
// The carousel comes from the same frame the main unit sends (and from the remote's own service menu, lmenu.h): the
// tagged cards (fx.h) and what is on them. Where each card sits in the main unit's layout gives its place in the ring:
// the big card is the chosen one (0), the small ones follow by x (1, 2, ...), the one parked top right is the one before
// (n - 1). The same fx Tweener glides the circles, so a knob step turns the ring with the spring of the stock menu.
// Frames without cards (errors, a run, edit screens) are not carousels: the caller shows them zoomed in the middle.
#pragma once
#include "render.h"

namespace roundv {

constexpr int S = 360, CX = 180, CY = 180;
constexpr int RING = 136, DSEL = 64, DOTHER = 46;      // ring radius, circle diameters chosen / others (the scenes need room)
constexpr uint8_t TAG_CENTER = 120;                     // the middle card (grows on a press, opens over the screen)

struct Card { uint8_t id = 0; int k = 0; int icon = -1; uint16_t col = 0; int names = 0; int text[6]; int pill = -1; bool on = false; };

inline bool isCarousel(const fx::Frame& f) {
  for (int i = 0; i < f.n; i++) if (f.it[i].kind == fx::FILL_RRECT && f.it[i].tag && !(f.it[i].tag & fx::CHILD)) return true;
  return false;
}

inline fx::Frame R;            // the round frame (rest layout) built from the source
// the picture of each card once seen: the main unit sends the pictures of the cards on its screen only, the far ones of
// the ring come as a bare box; the ring shows what it learned (card id -> icon id and key)
inline uint8_t seenAux[128]; inline uint16_t seenKey[128]; inline bool seen[128];
inline bool pop = false;       // the chosen card changed: the middle card grows into place (200 ms, no overshoot)
inline fx::Tweener tw;
inline M5Canvas* out = nullptr;

inline void addItem(uint8_t kind, int x, int y, int w, int h, uint16_t col, uint8_t aux, uint8_t tag, const char* t = nullptr, uint8_t datum = 0) {
  if (R.n >= fx::MAXI) return;
  fx::Item& it = R.it[R.n++];
  it = fx::Item(); it.kind = kind; it.x = x; it.y = y; it.w = (uint8_t)constrain(w, 0, 255); it.h = (uint8_t)constrain(h, 0, 255);
  it.col = col; it.aux = aux; it.tag = tag; it.datum = datum;
  if (t) { it.len = min((int)strlen(t), fx::MAXT); memcpy(it.t, t, it.len); it.t[it.len] = 0; }
}
// a TEXT of the source frame: its font id (0 small .. 6 digits); the biggest one on a card is its name or value
inline int fontRank(uint8_t f) { return f == 6 ? 7 : f == 5 ? 6 : f == 4 ? 5 : f == 3 ? 4 : f == 2 ? 3 : f == 1 ? 2 : 1; }

// builds R from the main unit's (or the service menu's) frame f; panel = the untagged box of the panel (texts in it)
inline void build(const fx::Frame& f) {
  // the cards and their place in the ring
  Card c[24]; int n = 0, big = -1; long bigA = -1;
  for (int i = 0; i < f.n && n < 24; i++) {
    const fx::Item& it = f.it[i];
    if (it.kind != fx::FILL_RRECT || !it.tag || (it.tag & fx::CHILD)) continue;
    c[n] = Card(); c[n].id = it.tag; c[n].col = it.col;
    const long a = (long)it.w * it.h; if (a > bigA) { bigA = a; big = n; }
    c[n].k = i;   // the item index for now
    n++;
  }
  if (n == 0) return;
  const fx::Item& B = f.it[c[big].k];
  int prev = -1;
  for (int j = 0; j < n; j++) { const fx::Item& it = f.it[c[j].k]; if (j != big && it.y < B.y + B.h / 2 && it.x > B.x + B.w / 2) prev = j; }
  // the small ones by x: 1, 2, ...
  int order[24], m = 0;
  for (int j = 0; j < n; j++) if (j != big && j != prev) order[m++] = j;
  for (int a = 0; a < m; a++) for (int b = a + 1; b < m; b++) if (f.it[c[order[b]].k].x < f.it[c[order[a]].k].x) { const int t = order[a]; order[a] = order[b]; order[b] = t; }
  int kOf[24]; kOf[big] = 0; for (int a = 0; a < m; a++) kOf[order[a]] = a + 1; if (prev >= 0) kOf[prev] = n - 1;
  // what is on each card
  for (int j = 0; j < n; j++) {
    const uint8_t ch = c[j].id | fx::CHILD;
    for (int i = 0; i < f.n; i++) {
      const fx::Item& it = f.it[i];
      if (it.tag != ch) continue;
      if (it.kind == fx::ICON && c[j].icon < 0) { c[j].icon = i; const uint8_t id = c[j].id & 0x7F; seen[id] = true; seenAux[id] = it.aux; seenKey[id] = it.col; }
      else if (it.kind == fx::TEXT) {
        if (!strcmp(it.t, "ON") || !strcmp(it.t, "OFF")) { c[j].on = !strcmp(it.t, "ON"); c[j].pill = i; }
        else if (c[j].names < 6) c[j].text[c[j].names++] = i;
      }
    }
  }
  R = fx::Frame(); R.w = S; R.h = S; R.bg = f.bg; R.anim = f.anim;
  // owner: "an animation when an icon is chosen, in moderation": a new choice pops the middle card from 90 % (draw())
  static uint8_t lastSel = 0;
  if (c[big].id != lastSel) { pop = lastSel != 0; lastSel = c[big].id; }
  // the middle: the chosen card large (a press squeezes it, an opening card fills the screen: the main unit's rect)
  const Card& sel = c[big];
  const bool opening = B.w >= f.w;                      // the main unit's open rect is wider than its screen
  const int md = opening ? 255 : (B.w < (f.w > f.h ? 232 : 127) - 8 ? 206 : 222);   // squeezed: smaller; opening: the largest an item holds
  addItem(fx::FILL_RRECT, CX - md / 2, CY - md / 2, md, md, sel.col, md / 2, TAG_CENTER);
  const uint8_t cc = TAG_CENTER | fx::CHILD;
  if (sel.icon >= 0) {
    const fx::Item& ic = f.it[sel.icon];
    const bool scene = ic.aux < 8 || ic.aux == fx::ICON_PURGE;
    const int w = scene ? 112 : 70, h = scene ? 70 : 70;
    addItem(fx::ICON, CX - w / 2, CY - 94, w, h, ic.col, ic.aux, cc);
  }
  // the texts of the chosen card, biggest first: the name (or the digits), then the rest smaller
  int idx[6]; const int nt = sel.names; for (int a = 0; a < nt; a++) idx[a] = sel.text[a];
  for (int a = 0; a < nt; a++) for (int b = a + 1; b < nt; b++) if (fontRank(f.it[idx[b]].aux) > fontRank(f.it[idx[a]].aux)) { const int t = idx[a]; idx[a] = idx[b]; idx[b] = t; }
  int y = CY + 16;
  for (int a = 0; a < nt && a < 3; a++) {
    const fx::Item& t = f.it[idx[a]];
    uint8_t font = a == 0 ? (t.aux == 6 ? 6 : max<uint8_t>(t.aux, 4)) : (t.aux >= 4 ? 3 : t.aux);
    // the middle circle is about 200 px wide where the texts go: a smaller font until it fits (REMOTE SOUND)
    for (const uint8_t smaller : {(uint8_t)4, (uint8_t)3, (uint8_t)1}) {
      canvas.setFont(fx::font(font)); if (canvas.textWidth(t.t) <= 196 || font == 6) break;
      if (smaller < font) font = smaller;
    }
    addItem(fx::TEXT, CX, y, 0, 0, t.col, font, cc, t.t, middle_center);
    y += font == 6 ? 50 : font >= 4 ? 30 : 22;
  }
  if (sel.pill >= 0) {
    const uint16_t pc = sel.on ? 0x3EAB : 0x4A49;      // rgb(48, 209, 88) / rgb(72, 72, 74)
    addItem(fx::FILL_RRECT, CX - 30, y - 4, 60, 26, pc, 13, cc);
    addItem(fx::TEXT, CX, y + 9, 0, 0, TFT_WHITE, 3, cc, sel.on ? "ON" : "OFF", middle_center);
  }
  // the panel's line (MENU 3/8, the pressure now, CONNECT SYSTEM): untagged texts, at the bottom inside the ring
  String panel;
  for (int i = 0; i < f.n; i++) {
    const fx::Item& it = f.it[i];
    if (it.kind != fx::TEXT || it.tag) continue;
    if (panel.length() < 30) { if (panel.length()) panel += "  "; panel += it.t; }
  }
  if (panel.length() && !opening) addItem(fx::TEXT, CX, CY + 104, 0, 0, 0xC618, 1, 0, panel.c_str(), middle_center);
  // the ring: the chosen one at the top, the next ones clockwise, the ones before counter-clockwise
  if (!opening) {
    const float step = 360.0f / max(n, 7);
    for (int j = 0; j < n; j++) {
      const int k = kOf[j], s = k <= n / 2 ? k : k - n;
      const float a = (-90 + s * step) * DEG_TO_RAD;
      const int d = k == 0 ? DSEL : DOTHER;
      const int x = CX + lroundf(RING * cosf(a)) - d / 2, yy = CY + lroundf(RING * sinf(a)) - d / 2;
      if (k == 0) addItem(fx::FILL_RRECT, x - 4, yy - 4, d + 8, d + 8, 0xFD20, (d + 8) / 2, 0);   // the chosen one: an amber ring
      addItem(fx::FILL_RRECT, x, yy, d, d, c[j].col, d / 2, c[j].id);
      const uint8_t cid = c[j].id & 0x7F;
      if (c[j].icon >= 0 || seen[cid]) {                     // the profile's picture: from this frame, or remembered
        const uint8_t aux = c[j].icon >= 0 ? f.it[c[j].icon].aux : seenAux[cid];
        const uint16_t key = c[j].icon >= 0 ? f.it[c[j].icon].col : seenKey[cid];
        const bool scene = aux < 8 || aux == fx::ICON_PURGE;
        const int w = scene ? d * 0.86f : d * 0.64f, h = scene ? w * 0.62f : w;
        addItem(fx::ICON, x + (d - w) / 2, yy + (d - h) / 2, w, h, key, aux, c[j].id | fx::CHILD);
      }
    }
  }
}

// owner: "a background like the tread of an off-road tyre on sand": dark sand with grain and one track across the
// circle, staggered chevron lugs pressed in with a rim of pushed-up sand. Drawn once into its own sprite (PSRAM),
// subdued so the cards and the texts stay first.
inline M5Canvas* bg = nullptr;
inline void makeBackground(M5Canvas& b) {
  const uint16_t sand = b.color565(44, 36, 27), lug = b.color565(27, 22, 16), rim = b.color565(66, 55, 40);
  b.fillSprite(sand);
  uint32_t r = 12345;
  auto rnd = [&]() { r = r * 1103515245u + 12345u; return (r >> 16) & 0x7FFF; };
  for (int i = 0; i < 5200; i++) {                                    // grain
    const int x = rnd() % S, y = rnd() % S, v = rnd() % 3;
    b.drawPixel(x, y, v == 0 ? b.color565(58, 48, 36) : v == 1 ? b.color565(35, 29, 22) : b.color565(52, 44, 33));
  }
  const float ang = -32 * DEG_TO_RAD, ux = cosf(ang), uy = sinf(ang), vx = -uy, vy = ux;   // along / across the track
  auto P = [&](float a, float c, int& x, int& y) { x = lroundf(CX + a * ux + c * vx); y = lroundf(CY + a * uy + c * vy); };
  auto quad = [&](float a0, float c0, float a1, float c1, float a2, float c2, float a3, float c3, uint16_t col) {
    int x0, y0, x1, y1, x2, y2, x3, y3; P(a0, c0, x0, y0); P(a1, c1, x1, y1); P(a2, c2, x2, y2); P(a3, c3, x3, y3);
    b.fillTriangle(x0, y0, x1, y1, x2, y2, col); b.fillTriangle(x0, y0, x2, y2, x3, y3, col);
  };
  for (float a = -260; a < 260; a += 36) {                            // the lugs: a chevron, the two halves staggered
    for (int side = -1; side <= 1; side += 2) {
      const float o = side < 0 ? 0 : 18, c0 = side * 8, c1 = side * 70;
      quad(a + o - 2, c0 - side * 2, a + o + 12, c1 + side * 2, a + o + 26, c1 + side * 2, a + o + 12, c0 - side * 2, rim);   // pushed-up sand
      quad(a + o, c0, a + o + 13, c1, a + o + 24, c1, a + o + 11, c0, lug);
    }
  }
  for (int i = 0; i < 1400; i++) {                                    // grain over the imprint too
    const float a = (int)(rnd() % 520) - 260, c = (int)(rnd() % 160) - 80; int x, y; P(a, c, x, y);
    if (x >= 0 && y >= 0 && x < S && y < S) b.drawPixel(x, y, rnd() & 1 ? b.color565(40, 33, 25) : b.color565(31, 25, 19));
  }
}

// draws the round frame as the glide has it now; icon(item, x, y, w, h) as fx::render's (the caller's icon store)
template <class IconFn>
uint16_t draw(M5Canvas& g, uint32_t now, IconFn icon) {
  R.bg = fx::BG_KEEP;
  if (!bg) { bg = new M5Canvas(&g); bg->setPsram(true); bg->setColorDepth(16); if (bg->createSprite(S, S)) makeBackground(*bg); }
  if (bg && bg->getBuffer()) bg->pushSprite(&g, 0, 0); else g.fillSprite(TFT_BLACK);
  tw.frame(R, now);
  if (pop) {
    pop = false;
    if (fx::Move* m = tw.find(TAG_CENTER)) {
      const fx::Rect to = m->to; fx::Rect from = to;
      from.w = to.w * 0.9f; from.h = to.h * 0.9f; from.x = to.x + (to.w - from.w) / 2; from.y = to.y + (to.h - from.h) / 2;
      m->from = from; m->t0 = now; m->anim = fx::A_PRESS;   // its texts show again when it is within 4 % of its size
    }
  }
  return fx::render(g, R, tw, now, icon);
}

}  // namespace roundv
