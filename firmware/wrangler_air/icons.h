// Icons of the carousels (0.9.0): the preset scenes and one small picture per menu entry, built once at boot into the
// display-list icon pool (dlist.h poolAdd) at a reference size, then shown scaled on big and small cards here, on the
// remote and on the phone (each gets the strokes once per connection). The menu pictures are 48 x 48, drawn with the
// stroke kinds of dlist.h (lines, filled circles, rings, triangles, rounded boxes); their colour is the group's.
// Same drawings as the browser emulator ui/screens/carousel_sim.html.
#pragma once
#include <initializer_list>

constexpr uint8_t IC_MENU = 9, IC_ITEM = 16, IC_GROUP = 64, IC_BACK = 80, IC_SUB = 81, IC_N = 96;
// 0.9.1: the cards of the lists inside the menu (LEARN TEST, OUTPUT TEST, BLUETOOTH)
enum SubIcon : uint8_t { SI_LEARN_INF, SI_LEARN_DEF, SI_COMP, SI_VALVE, SI_BT_ON, SI_PAIR, SI_BIND, SI_FORGET, SI_N };
// group index (GROUPS in the .ino): SETUP 0, SERVICE 1, CONNECT 2, SAFETY 3, PUMP TUNING 4, PRESETS 5
inline uint16_t icKeys[IC_N];

namespace icons {
constexpr uint16_t C(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
constexpr uint16_t CARD = C(28, 28, 30), AMBER = C(255, 176, 32), BLACK = 0;
constexpr uint16_t GCOL[] = { C(255, 176, 32), C(124, 200, 240), C(91, 140, 255), C(255, 106, 74), C(95, 208, 104), C(180, 240, 60) };
inline uint16_t col = 0xFFFF;

inline void L(std::initializer_list<float> p, float w = 3) {
  const float* v = p.begin(); const int n = (int)p.size() / 2;
  for (int i = 0; i + 1 < n; i++) dl::icAdd(dl::I_LINE, v[2 * i], v[2 * i + 1], v[2 * i + 2], v[2 * i + 3], 0, 0, (uint8_t)w, col);
}
inline void disc(float x, float y, float r, uint16_t c) { dl::icAdd(dl::I_CIRCLE, x, y, r, 0, 0, 0, 0, c); }
inline void ring(float x, float y, float r, uint8_t w = 3) { dl::icAdd(dl::I_RING, x, y, r + w / 2.0f, 0, 0, 0, w, col); }   // centred on r like a stroke
inline void tri(float a, float b, float c, float d, float e, float f, uint16_t k) { dl::icAdd(dl::I_TRI, a, b, c, d, e, f, 0, k); }
inline void box(float x, float y, float w, float h, float r, uint16_t k) { dl::icAdd(dl::I_RRECT, x, y, x + w - 1, y + h - 1, r, 0, 0, k); }
inline void arc(float x, float y, float r, float a0, float a1, float w = 3) {   // degrees, clockwise from +x (y down)
  const int n = max(2, (int)ceilf(fabsf(a1 - a0) / 15));
  for (int i = 0; i < n; i++) {
    const float p = (a0 + (a1 - a0) * i / n) * DEG_TO_RAD, q = (a0 + (a1 - a0) * (i + 1) / n) * DEG_TO_RAD;
    dl::icAdd(dl::I_LINE, x + r * cosf(p), y + r * sinf(p), x + r * cosf(q), y + r * sinf(q), 0, 0, (uint8_t)w, col);
  }
}
inline void bolt(float dx, float dy, float s, uint16_t k) {   // lightning, two triangles
  tri(dx + 28 * s, dy + 4 * s, dx + 12 * s, dy + 27 * s, dx + 25 * s, dy + 27 * s, k);
  tri(dx + 23 * s, dy + 19 * s, dx + 36 * s, dy + 19 * s, dx + 19 * s, dy + 44 * s, k);
}
inline void warn() {   // the small amber warning sign, bottom right
  tri(34, 25, 47, 47, 21, 47, AMBER);
  box(32.8f, 31, 2.6f, 9, 0, BLACK); box(32.8f, 42, 2.6f, 2.8f, 0, BLACK);
}
inline void bowtie(float x0, float x1, float y, float h, uint16_t k) {   // valve symbol
  const float m = (x0 + x1) / 2;
  tri(x0, y - h, m, y, x0, y + h, k); tri(x1, y - h, m, y, x1, y + h, k);
}

// one picture by icon id
inline void draw(uint8_t id) {
  if (id == IC_MENU) { col = AMBER; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) box(6 + i * 13, 6 + j * 13, 10, 10, 2.5f, col); return; }
  if (id == IC_BACK) { col = C(200, 200, 200); L({40, 24, 10, 24}); L({20, 14, 10, 24, 20, 34}); return; }
  if (id >= IC_SUB && id < IC_SUB + SI_N) {
    const uint16_t orange = C(255, 149, 0), sky = GCOL[1], blue = GCOL[2], red = GCOL[3];
    switch (id - IC_SUB) {
      case SI_LEARN_INF: col = orange; ring(24, 30, 13); L({24, 3, 24, 16}); L({17, 10, 24, 3, 31, 10}); break;   // tyre, air in
      case SI_LEARN_DEF: col = sky;    ring(24, 30, 13); L({24, 3, 24, 16}); L({17, 9, 24, 16, 31, 9}); break;    // tyre, air out
      case SI_COMP:      col = orange; box(6, 14, 36, 24, 5, col); box(10, 18, 28, 16, 3, CARD); bolt(4, 6, 0.75f, col); break;
      case SI_VALVE:     col = sky;    L({4, 24, 12, 24}); L({36, 24, 44, 24}); bowtie(12, 36, 24, 10, col); L({24, 24, 24, 8}); L({16, 8, 32, 8}); break;
      case SI_BT_ON:     col = blue;   L({15, 15, 33, 32, 24, 41, 24, 7, 33, 16, 15, 33}); break;                 // the Bluetooth rune
      case SI_PAIR:      col = blue;   box(14, 4, 20, 40, 4, col); box(17, 9, 14, 27, 2, CARD); disc(24, 40, 1.8f, CARD); break;   // a phone
      case SI_BIND:      col = blue;   box(14, 4, 20, 40, 5, col); box(17, 8, 14, 12, 2, CARD); disc(24, 32, 7, CARD); disc(24, 32, 4.5f, col); break;   // the remote
      case SI_FORGET:    col = red;    L({8, 12, 40, 12}); L({19, 12, 19, 7, 29, 7, 29, 12}); L({13, 17, 16, 41, 32, 41, 35, 17}); L({21, 21, 21, 35}); L({27, 21, 27, 35}); break;   // a bin
    }
    return;
  }
  if (id >= IC_GROUP && id < IC_GROUP + 6) {
    const int g = id - IC_GROUP; col = GCOL[g];
    switch (g) {
      case 0:   // SETUP: gear
        ring(24, 24, 9);
        for (int a = 0; a < 360; a += 45) { const float r = a * DEG_TO_RAD; L({24 + cosf(r) * 13, 24 + sinf(r) * 13, 24 + cosf(r) * 19, 24 + sinf(r) * 19}, 6); }
        ring(24, 24, 15);
        break;
      case 1:   // SERVICE: wrench
        L({12, 38, 28, 22}, 6); ring(32, 16, 9); box(31, 4, 10, 10, 0, CARD);
        break;
      case 2:   // CONNECT: radio waves
        arc(24, 34, 22, 225, 315); arc(24, 34, 14, 225, 315); disc(24, 34, 3, col);
        break;
      case 3:   // SAFETY: shield with a tick
        L({24, 5, 40, 11, 40, 24, 24, 43, 8, 24, 8, 11, 24, 5}); L({16, 24, 22, 30, 32, 18});
        break;
      case 4:   // PUMP TUNING: three sliders
        L({12, 8, 12, 40}); L({24, 8, 24, 40}); L({36, 8, 36, 40});
        box(7, 26, 10, 6, 2, col); box(19, 12, 10, 6, 2, col); box(31, 30, 10, 6, 2, col);
        break;
      case 5:   // PRESETS: a gauge
        arc(24, 30, 18, 180, 360); L({24, 30, 13, 18}); disc(24, 30, 3, col); L({6, 30, 10, 30}); L({38, 30, 42, 30}); L({24, 12, 24, 16});
        break;
    }
    return;
  }
  const int m = id - IC_ITEM;
  // colour = the group the entry sits in
  switch (m) {
    case M_CAL: case M_LEARN: case M_UNITS: case M_SCREEN: case M_SOUND: case M_RSOUND: case M_DEMO: col = GCOL[0]; break;
    case M_SENSOR: case M_OUTPUT: case M_HOURS: case M_RESET: case M_VERSION: col = GCOL[1]; break;
    case M_BT: case M_ROFF: case M_RUPDATE: case M_UPDATE: case M_WIFIPASS: col = GCOL[2]; break;
    case M_OFFSET: case M_OFFMAX: case M_SETTLE: col = GCOL[4]; break;
    case M_PRESET_RESET: col = GCOL[5]; break;
    case M_TYRE: col = C(232, 232, 232); break;
    case M_EXIT: col = C(200, 200, 200); break;
    default: col = GCOL[3]; break;   // SAFETY
  }
  switch (m) {
    case M_TYRE:
      ring(24, 24, 19); ring(24, 24, 9);
      for (int a = 0; a < 360; a += 30) { const float r = a * DEG_TO_RAD; L({24 + cosf(r) * 19, 24 + sinf(r) * 19, 24 + cosf(r) * 23, 24 + sinf(r) * 23}); }
      break;
    case M_EXIT:    L({26, 8, 10, 8, 10, 40, 26, 40}); L({20, 24, 42, 24}); L({34, 16, 42, 24, 34, 32}); break;
    case M_CAL:     arc(24, 28, 18, 180, 360); L({24, 28, 34, 16}); L({8, 28, 40, 28}); break;
    case M_LEARN:   L({6, 40, 16, 28, 26, 32, 42, 10}); disc(16, 28, 2.5f, col); disc(26, 32, 2.5f, col); disc(42, 10, 2.5f, col); break;
    case M_UNITS:   L({8, 16, 40, 16}); L({32, 9, 40, 16, 32, 23}); L({40, 32, 8, 32}); L({16, 25, 8, 32, 16, 39}); break;
    case M_SCREEN:  box(8, 12, 32, 22, 4, col); box(11, 15, 26, 16, 2, CARD); arc(24, 24, 20, 200, 250); break;
    case M_RUPDATE: box(4, 8, 14, 32, 4, col); box(7, 12, 8, 8, 4, CARD); L({22, 24, 38, 24}); L({32, 18, 38, 24, 32, 30}); box(40, 14, 6, 20, 2, col); break;   // remote -> main
    case M_ROFF:    box(4, 8, 14, 32, 4, col); box(7, 12, 8, 8, 4, CARD); arc(33, 26, 11, -60, 240); L({33, 10, 33, 24}); break;
    case M_RSOUND:  box(30, 8, 14, 32, 4, col); box(33, 12, 8, 8, 4, CARD); L({6, 20, 12, 20, 19, 13, 19, 35, 12, 28, 6, 28, 6, 20}); arc(19, 24, 7, 300, 420); break;
    case M_SOUND:   L({8, 19, 16, 19, 26, 10, 26, 38, 16, 29, 8, 29, 8, 19}); arc(26, 24, 9, 300, 420); arc(26, 24, 16, 300, 420); break;
    case M_DEMO:    tri(16, 10, 38, 24, 16, 38, col); break;
    case M_SENSOR:  L({4, 26, 12, 26, 17, 12, 24, 38, 30, 18, 34, 26, 44, 26}); break;
    case M_OUTPUT:  box(6, 14, 15, 20, 3, col); box(27, 14, 15, 20, 3, col); disc(13.5f, 24, 3, CARD); disc(34.5f, 24, 3, CARD); break;
    case M_HOURS:   ring(24, 24, 18); L({24, 12, 24, 24, 32, 30}); break;
    case M_RESET:   L({10, 14, 38, 14}); L({20, 14, 20, 9, 28, 9, 28, 14}); L({13, 14, 16, 40, 32, 40, 35, 14}); L({21, 20, 21, 34}); L({27, 20, 27, 34}); break;
    case M_VERSION: ring(24, 24, 18); disc(24, 15, 2.5f, col); L({24, 22, 24, 34}); break;
    case M_BT:      L({14, 15, 32, 32, 24, 40, 24, 8, 32, 16, 14, 33}); break;
    case M_UPDATE:  arc(24, 30, 20, 225, 315); arc(24, 30, 12, 225, 315); L({24, 22, 24, 44}); L({17, 37, 24, 44, 31, 37}); break;
    case M_WIFIPASS: ring(15, 24, 8); L({23, 24, 42, 24}); L({36, 24, 36, 31}); L({42, 24, 42, 30}); break;
    case M_VALVE:   bowtie(6, 42, 24, 12, col); L({24, 24, 24, 8}); L({16, 8, 32, 8}); break;
    case M_HOSECHK: {
      float px = 6, py = 34;   // a hose: cubic curve as a polyline, coupler at the end
      for (int i = 1; i <= 12; i++) {
        const float t = i / 12.0f, u = 1 - t;
        const float x = u * u * u * 6 + 3 * u * u * t * 14 + 3 * u * t * t * 30 + t * t * t * 38, y = u * u * u * 34 + 3 * u * u * t * 8 + 3 * u * t * t * 44 + t * t * t * 16;
        L({px, py, x, y}, 5); px = x; py = y;
      }
      box(34, 8, 10, 9, 2, col);
    } break;
    case M_RUNCHK:  arc(24, 28, 18, 180, 360); L({24, 28, 32, 16}); L({14, 40, 20, 46, 32, 34}); break;
    case M_VSTUCK:  bowtie(4, 30, 20, 10, col); warn(); break;
    case M_PSTUCK:  box(4, 10, 24, 18, 4, col); L({28, 19, 34, 19}); L({8, 28, 8, 34}); L({24, 28, 24, 34}); warn(); break;
    case M_VCHECK:  bolt(0, 0, 1, col); break;
    case M_ECONF:   box(8, 16, 26, 18, 3, col); L({34, 22, 40, 22, 40, 30, 34, 30}); L({14, 16, 14, 10, 24, 10}); L({21, 10, 21, 16}); break;
    case M_ENGV:    box(6, 14, 32, 22, 3, col); L({38, 21, 42, 21, 42, 29, 38, 29}); bolt(9, 12, 0.55f, CARD); break;
    case M_WDOG:    arc(24, 24, 16, 40, 330); L({40, 14, 40, 24, 30, 24}); break;
    case M_VTRIM:   bolt(-6, 0, 0.8f, col); L({30, 40, 44, 40}); box(34, 35, 6, 10, 2, col); break;
    case M_OFFSET:  L({6, 34, 42, 34}); L({10, 26, 36, 10}); L({28, 10, 36, 10, 36, 18}); L({10, 34, 10, 26}); break;
    case M_OFFMAX:  L({6, 30, 30, 30}); L({24, 24, 30, 30, 24, 36}); L({38, 10, 38, 40}); break;
    case M_SETTLE:  L({12, 6, 36, 6}); L({12, 42, 36, 42}); L({14, 6, 34, 24, 14, 42}); L({34, 6, 14, 24, 34, 42}); break;
    case M_PRESET_RESET: arc(24, 24, 16, 60, 340); L({38, 10, 40, 20, 30, 22}); break;
    default: ring(24, 24, 16); break;
  }
}
}  // namespace icons

// the icon id of a menu entry code (menuEntry: >= 0 MenuItem, -1 BACK, <= -2 group)
inline uint8_t entryIcon(int e) {
  if (e == -1) return IC_BACK;
  if (e <= -2) return IC_GROUP + (-2 - e);
  if (e >= M_P0 && e <= M_P7) return (uint8_t)(e - M_P0);
  return IC_ITEM + e;
}

// build the pool: the presets at 104 px (their own drawing, ui_draw.h), the menu pictures at 48. Draws on the canvas
// while it records; the canvas is cleared after.
static_assert(IC_ITEM + M_COUNT <= IC_GROUP, "menu entry icons run into the group icons");
inline void iconsBuild() {
  const bool on = dl::on; dl::on = true;
  for (int p = 0; p < N_PRESETS && p < 8; p++) { drawPresetIcon(p, 0, 0, 104); icKeys[p] = dl::poolAdd(104, 64); }
  auto one = [](uint8_t id) { dl::icBegin(0, 0); icons::draw(id); dl::icEnd(); icKeys[id] = dl::poolAdd(48, 48); };
  one(IC_MENU); one(IC_BACK);
  for (int g = 0; g < 6; g++) one(IC_GROUP + g);
  for (int m = 0; m < M_COUNT; m++) if (m < M_P0 || m > M_P7) one(IC_ITEM + m);   // 0.9.1: every entry (SOUND.. had none)
  for (int k = 0; k < SI_N; k++) one(IC_SUB + k);
#if BENCH_USB
  Serial.printf("# icons: %d of %d, strokes %d of %d\n", dl::nPic, dl::POOL_IC, dl::poolN, dl::POOL_N);
#endif
  canvas.fillSprite(TFT_BLACK); dl::nCur = 0; dl::on = on;
}
