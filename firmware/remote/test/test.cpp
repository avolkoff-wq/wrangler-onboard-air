// Desk test of the remote's protocol code (proto.h) against the main firmware's real encoder (wrangler_air/dlist.h):
// a frame and an icon are recorded and encoded by the main code, cut into chunks the way ble.h queueBlob / pumpOut do,
// and must come out of the remote's joiner and parsers unchanged. Then the STATE fields and the button timing.
#include <Arduino.h>
#include <cstdio>
#include <cstring>
#include <vector>
uint32_t g_ms = 0;
#include "M5Unified.h"
M5Canvas canvas;
#include "dlist.h"
#include "proto.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("  [FAIL] %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

// ble.h queueBlob + pumpOut: [id, index, count] + up to room bytes
static std::vector<std::vector<uint8_t>> chunks(const uint8_t* b, size_t n, uint8_t id, size_t room) {
  std::vector<std::vector<uint8_t>> out;
  const uint8_t cnt = (n + room - 1) / room;
  for (uint8_t i = 0; i < cnt; i++) {
    const size_t off = i * room, len = std::min(room, n - off);
    std::vector<uint8_t> c{ id, i, cnt }; c.insert(c.end(), b + off, b + off + len); out.push_back(c);
  }
  return out;
}

int main() {
  // ---------- a frame through the real encoder ----------
  dl::on = true;
  dlClear(0x0841);
  canvas.f = &fonts::Font7; canvas.st.fore_rgb888 = 0xADFF2F; canvas.st.datum = top_right;
  dlString("2.4", 232, 2);
  canvas.f = &fonts::FreeSansBold9pt7b; canvas.st.fore_rgb888 = 0xFFFFFF; canvas.st.datum = top_center;
  dlString("PRESS: START  HOLD: MENU", 120, 117);
  dlFillRect(10, 94, 220, 2, 0x39E7);
  dlFillRRect(3, 20, 234, 20, 4, 0x03E0);
  dlDrawRect(-5, 300, 40, 30, 0xF800);                      // off-screen and negative coordinates survive
  dlFillCircle(60, 60, 7, 0x07FF);
  dlArrow(100, 50, 12, 10, false, 0xFD20);
  dl::Item* ref = dl::add(dl::ICON, 6, 4, 104, 64, 0, 3);
  dl::icBegin(6, 4);
  dl::icAdd(dl::I_LINE, 6, 60, 110, 60, 0, 0, 2, 0x9492);
  dl::icAdd(dl::I_TRI, 20, 50, 30, 40, 40, 50, 0, 0x2BE7);
  dl::icAdd(dl::I_CIRCLE, 50, 30, 4.5f, 0, 0, 0, 0, 0xFE40);
  dl::icAdd(dl::I_RING, 90, 20, 11, 0, 0, 0, 2, 0x07FF);
  dl::icAdd(dl::I_RECT, 10, 10, 14.5f, 30, 0, 0, 0, 0x6B4D);
  dl::icAdd(dl::I_RRECT, 40, 10, 46, 30, 2.5f, 0, 0, 0x4D6A);
  dl::icAdd(dl::I_SUV, 30, 58, 2.0f * 256 / 8, -22 * 100, 0, 0, 0, 0xFFFF);
  const uint16_t key = dl::icEnd(); ref->col = key;
  dl::finish();
  uint8_t fb[1200]; const size_t fn = dl::encode(fb, sizeof fb, 7);
  uint8_t ib[3300]; const size_t in = dl::icEncode(ib, sizeof ib);
  CHECK(fn > 8 && in > 5);

  proto::Joiner j; proto::Frame f; proto::Icon ic;
  for (size_t room : { (size_t)17, (size_t)180, (size_t)511 }) {       // smallest MTU, a usual one, the largest
    bool got = false;
    for (auto& c : chunks(fb, fn, 41, room)) got = j.feed(c.data(), c.size());
    CHECK(got && j.n == fn && !memcmp(j.buf, fb, fn));
    CHECK(proto::parseFrame(j.buf, j.n, f));
    got = false;
    for (auto& c : chunks(ib, in, 42, room)) got = j.feed(c.data(), c.size());
    CHECK(got && j.n == in);
    CHECK(proto::parseIcon(j.buf, j.n, ic));
  }
  CHECK(f.w == 240 && f.h == 135 && f.bg == 0x0841 && f.n == 8);
  CHECK(f.it[0].kind == proto::TEXT && !strcmp(f.it[0].t, "2.4") && f.it[0].x == 232 && f.it[0].y == 2 && f.it[0].aux == 6 && f.it[0].datum == top_right);
  CHECK(f.it[0].col == dl::to565(0xADFF2F));
  CHECK(!strcmp(f.it[1].t, "PRESS: START  HOLD: MENU") && f.it[1].aux == 3 && f.it[1].datum == top_center);
  CHECK(f.it[2].kind == proto::FILL_RECT && f.it[2].x == 10 && f.it[2].y == 94 && f.it[2].w == 220 && f.it[2].h == 2 && f.it[2].col == 0x39E7);
  CHECK(f.it[3].kind == proto::FILL_RRECT && f.it[3].aux == 4);
  CHECK(f.it[4].kind == proto::DRAW_RECT && f.it[4].x == -5 && f.it[4].y == 300);
  CHECK(f.it[5].kind == proto::FILL_CIRCLE && f.it[5].w == 7);
  CHECK(f.it[6].kind == proto::ARROW && f.it[6].aux == 1);
  CHECK(f.it[7].kind == proto::ICON && f.it[7].col == key && f.it[7].aux == 3 && f.it[7].w == 104);
  CHECK(ic.key == key && ic.n == 7);
  CHECK(ic.it[0].k == proto::I_LINE && ic.it[0].a == 0 && ic.it[0].b == 56 * 8 && ic.it[0].c == 104 * 8 && ic.it[0].e == 2);
  CHECK(ic.it[2].k == proto::I_CIRCLE && ic.it[2].c == 36);            // radius 4.5 px in 1/8 px
  CHECK(ic.it[5].k == proto::I_RRECT && ic.it[5].f == 20);             // radius 2.5 px
  CHECK(ic.it[6].k == proto::I_SUV && ic.it[6].c == 512 && ic.it[6].d == -2200);   // 2 px per unit x 256, -22.00 degrees
  printf("  [%s] frame %zu bytes, icon %zu bytes: main encoder -> chunks -> remote parser\n", fails ? "FAIL" : "ok", fn, in);

  // ---------- a lost chunk drops that blob only ----------
  { auto cs = chunks(fb, fn, 50, 60); bool got = false;
    for (size_t i = 0; i < cs.size(); i++) if (i != 1) got = j.feed(cs[i].data(), cs[i].size()) || got;
    CHECK(!got);
    got = false; for (auto& c : chunks(fb, fn, 51, 60)) got = j.feed(c.data(), c.size());
    CHECK(got && proto::parseFrame(j.buf, j.n, f)); }
  // a cut or foreign blob is refused and the last good frame stays
  { proto::Frame keep = f; CHECK(!proto::parseFrame(fb, fn - 5, f)); CHECK(f.n == keep.n);
    uint8_t m[8] = { 'M', 1, 255, 0, 0, 0, 0, 0 }; CHECK(!proto::parseFrame(m, 8, f)); }
  { uint8_t big[4000] = {0}; bool got = false;                           // more than the buffer: refused, no overrun
    for (auto& c : chunks(big, sizeof big, 60, 200)) got = j.feed(c.data(), c.size()) || got;
    CHECK(!got); }
  printf("  [%s] lost chunk, cut frame, foreign and oversize blobs are refused\n", fails ? "FAIL" : "ok");

  // ---------- STATE (ble.h pack) ----------
  { uint8_t b[62] = {0}; b[0] = 1; b[1] = 0; b[4] = proto::MAIN_RUN; b[5] = 0; b[40] = 9; b[41] = 6; b[58] = 2 | 4;
    proto::State s; CHECK(proto::parseState(b, 62, s) && s.running() && s.sndSeq == 9 && s.sndId == 6 && s.purgeSel && s.purgeOpen && !s.menuSel);
    b[58] = 32; CHECK(proto::parseState(b, 62, s) && s.menuSel && !s.purgeSel); b[58] = 2 | 4;
    b[4] = proto::DONE; CHECK(proto::parseState(b, 62, s) && !s.running());
    b[4] = proto::ERROR_; CHECK(proto::parseState(b, 62, s) && !s.running());
    b[4] = proto::PROBE; CHECK(proto::parseState(b, 62, s) && s.running());
    CHECK(proto::parseState(b, 62, s) && s.rsnd == -1);                       // an older main unit: no remote sound byte
  }
  { uint8_t b[63] = {0}; b[0] = 1; b[62] = 5 << 1 | 1;                       // 0.9.1: REMOTE SOUND, seq 5, wanted on
    proto::State s; CHECK(proto::parseState(b, 63, s) && s.rsnd >> 1 == 5 && (s.rsnd & 1));
    CHECK(s.roff == -1);
    uint8_t c[64] = {0}; c[0] = 1; c[63] = 7; CHECK(proto::parseState(c, 64, s) && s.roff == 7);
    proto::State o; CHECK(proto::parseState(b, 58, o) && !o.purgeSel);   // an older main unit, 58 bytes: no PURGE flags
    b[0] = 2; proto::State x; CHECK(!proto::parseState(b, 62, x)); }
  printf("  [%s] STATE fields\n", fails ? "FAIL" : "ok");

  // ---------- the button ----------
  using proto::Ev;
  auto press = [](uint32_t holdMs, bool immediate, bool purge, uint32_t stepMs = 10) {
    proto::Button b; std::vector<Ev> got; uint32_t t = 1000;
    for (; t <= 1000 + holdMs; t += stepMs) { Ev e = b.update(true, t, immediate, purge); if (e != Ev::NONE) got.push_back(e); }
    Ev e = b.update(false, 1000 + holdMs + 1, immediate, purge); if (e != Ev::NONE) got.push_back(e);
    return got;
  };
  CHECK(press(10, false, false).empty());                                          // contact bounce
  CHECK(press(200, false, false) == std::vector<Ev>{Ev::SHORT});
  CHECK(press(1200, false, false) == std::vector<Ev>{Ev::MID});
  CHECK(press(2500, false, false) == std::vector<Ev>{Ev::LONG});                   // menu, on the release
  CHECK(press(4900, false, false) == std::vector<Ev>{Ev::LONG});
  CHECK(press(5200, false, false) == std::vector<Ev>{Ev::OFF});                    // power off, and nothing sent after it
  CHECK(press(9000, false, false) == std::vector<Ev>{Ev::OFF});
  CHECK(press(200, true, false) == std::vector<Ev>{Ev::SHORT});                    // a run is on: stop at the press
  CHECK(press(6000, true, false) == std::vector<Ev>{Ev::SHORT});                   // ... and no power off from that hold
  CHECK(press(6000, false, true).empty());                                         // PURGE: the button is the valve
  { proto::Button b; uint32_t t = 0; std::vector<uint32_t> at;                     // the stop goes out within 30-40 ms
    for (; t < 500; t += 5) if (b.update(true, t, true, false) == Ev::SHORT) at.push_back(t);
    CHECK(at.size() == 1 && at[0] <= 40); }
  { proto::Button b; b.update(true, 0, false, false); CHECK(b.held(1500) == 1500); b.update(true, 5000, false, false); CHECK(b.held(5100) == 0); }
  printf("  [%s] button: short, medium, menu on release, power off at 5 s, stop at once in a run, PURGE\n", fails ? "FAIL" : "ok");


  // ---------- 0.9.0: card tags, glide class and pooled icons, main encoder -> remote parser -> Tweener ----------
  {
    dl::on = true;
    dlClear(0);
    dl::animCur = fx::A_SPRING;
    { DlTag t(5); dlFillRRect(4, 4, 232, 74, 12, 0x18E3); }
    { DlTag t(5 | fx::CHILD); canvas.f = &fonts::Font7; dlString("2.5", 228, 6); dlIcon(3, 0x1234, 10, 8, 100, 62); }
    { DlTag t(6); dlFillRRect(90, 86, 54, 46, 8, 0x18E3); }
    // a squeezed card: its layout made for 232 x 74 mapped into the smaller box
    dl::xfSet(4, 4, 232, 74, 12, 10, 216, 62); { DlTag t(7 | fx::CHILD); dlFillRect(4, 4, 232, 74, 1); } dl::xfOff();
    dlFillRect(0, 0, 10, 10, 2);                               // untagged
    dl::finish();
    uint8_t b[1600]; const size_t n = dl::encode(b, sizeof b, 1);
    fx::Frame g; CHECK(proto::parseFrame(b, n, g));
    CHECK(g.anim == fx::A_SPRING && g.n == 6);
    CHECK(g.it[0].tag == 5 && g.it[1].tag == (5 | fx::CHILD) && g.it[2].tag == (5 | fx::CHILD) && g.it[3].tag == 6 && g.it[5].tag == 0);
    CHECK(g.it[2].kind == fx::ICON && g.it[2].col == 0x1234 && g.it[2].aux == 3);
    CHECK(g.it[4].x == 12 && g.it[4].y == 10 && g.it[4].w == 216 && g.it[4].h == 62);
    // an older reader stops at the item count: the same 6 items, the tail ignored
    CHECK(b[7] == 6);

    // the glide: card 5 moves from the big slot to a small one
    fx::Tweener tw; tw.frame(g, 1000);
    CHECK(tw.n == 2 && !tw.busy(1000));
    fx::Place p0 = fx::place(g.it[1], tw, 1000); CHECK(p0.show && p0.x == 228 && p0.y == 6);
    fx::Frame h = g; h.it[0].x = 90; h.it[0].y = 86; h.it[0].w = 54; h.it[0].h = 46;   // the rest place changed
    h.it[1].x = 90 + 50; h.it[1].y = 86 + 2;
    tw.frame(h, 2000);
    CHECK(tw.busy(2000) && tw.busy(2599) && !tw.busy(2600));
    const fx::Move* m = tw.find(5);
    fx::Rect r0 = tw.at(*m, 2000), r1 = tw.at(*m, 2600);
    CHECK(r0.x == 4 && r0.w == 232 && r1.x == 90 && r1.w == 54);
    bool over = false; for (uint32_t t = 2000; t <= 2600; t += 10) if (tw.at(*m, t).x > 90.5f) over = true;   // easeOutBack overshoots
    CHECK(over);
    fx::Place pm = fx::place(h.it[1], tw, 2100); CHECK(!pm.show);           // a text on a card in motion is hidden
    fx::Place pe = fx::place(h.it[1], tw, 2600); CHECK(pe.show && fabsf(pe.x - 140) < 0.01f);
    fx::Place pi = fx::place(h.it[2], tw, 2200); CHECK(pi.k > 1.2f && pi.k < 232.0f / 54);   // the icon scales with its card (still bigger than its small rest size)
    // a card no longer in the frame is forgotten; a new one appears at its rest place
    fx::Frame k = h; k.it[3].tag = 9; tw.frame(k, 3000);
    CHECK(!tw.find(6) && tw.find(9) && !tw.busy(3000));
    // A_NONE: a jump
    fx::Frame j2 = k; j2.anim = fx::A_NONE; j2.it[0].x = 4; tw.frame(j2, 4000); CHECK(!tw.busy(4000) && tw.at(*tw.find(5), 4000).x == 4);
  }
  // pooled icon: strokes plus the reference width
  {
    dl::poolN = 0; dl::nPic = 0;
    dl::icBegin(0, 0); dl::icAdd(dl::I_LINE, 0, 0, 48, 48, 0, 0, 3, 0xFFFF); dl::icAdd(dl::I_CIRCLE, 24, 24, 5, 0, 0, 0, 0, 0xF800);
    dl::icEnd(); const uint16_t pk = dl::poolAdd(48, 48);
    CHECK(pk && dl::poolFind(pk) && dl::poolFind(pk)->n == 2);
    uint8_t b[400]; const size_t n = dl::poolEncode(pk, b, sizeof b);
    proto::Icon pi; CHECK(proto::parseIcon(b, n, pi) && pi.key == pk && pi.n == 2 && pi.refW == 48);
    CHECK(proto::parseIcon(b, n - 1, pi) && pi.refW == 0);                // an icon without the tail: unscaled
  }
  printf("  [%s] 0.9.0 card tags, glide (spring overshoot, children, hidden texts), pooled icons\n", fails ? "FAIL" : "ok");

  printf("==== remote proto: %s (%d failed)\n", fails ? "FAILED" : "all ok", fails);
  return fails ? 1 : 0;
}
