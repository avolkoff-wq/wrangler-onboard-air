// The main unit's tones by their ids (main sound.h), played from loop() without blocking. The main unit publishes the id of
// every sound in the STATE packet; the remote plays the result, error and working sounds from it and makes the knob's own
// tick and click itself (ids 1 and 2), so they are not late.
#pragma once
#include <M5Unified.h>

struct Note { uint16_t f, ms, gap; };
// 0.2.1, owner: the remote's own SOUND ON / OFF (its menu without a link, USB "sound"). Off: nothing from its buzzer.
inline bool sndOn = true;
inline Note sq[12]; inline int sqN = 0, sqI = 0; inline uint32_t sqNext = 0;
inline void sndRepeat(Note n, int k) { sqN = 0; sqI = 0; sqNext = 0; for (int i = 0; i < k && sqN < 12; i++) sq[sqN++] = n; }
inline void sndUpdate() {
  if (sqI >= sqN) return;
  const uint32_t now = millis();
  if (sqNext && (int32_t)(now - sqNext) < 0) return;
  if (sndOn) board::tone(sq[sqI].f, sq[sqI].ms);   // 1.2.0: the buzzer, or the vibration of remote 2
  sqNext = now + sq[sqI].ms + sq[sqI].gap; if (!sqNext) sqNext = 1;
  sqI++;
}
inline bool sndBusy() { return sqI < sqN; }
inline void sndTick()  { sndRepeat({2600, 15, 0}, 1); }
inline void sndClick() { sndRepeat({3500, 45, 0}, 1); }
inline void sndId(uint8_t id) {
  switch (id) {
    case 3:  sndRepeat({2200, 160, 0}, 1); break;                                   // hold
    case 4:  sqN = 0; sqI = 0; sqNext = 0; sq[sqN++] = {2400, 70, 25}; sq[sqN++] = {3000, 70, 25}; sq[sqN++] = {3700, 130, 0}; break;   // menu
    case 5:  sndRepeat({3500, 120, 60}, 1); break;
    case 7:  sndRepeat({3500, 120, 60}, 2); break;
    case 14: sndRepeat({3500, 120, 60}, 3); break;
    case 6:  sndRepeat({3500, 1500, 0}, 1); break;                                  // target reached
    case 8: case 9: sndRepeat({1800, 120, 100}, 3); break;                          // off target, amber error
    case 10: sndRepeat({1800, 90, 110}, 10); break;                                 // red error
    case 11: sndRepeat({1800, 110, 90}, 2); break;                                  // refused
    case 12: sndRepeat({2800, 15, 0}, 1); break;                                    // compressor tick
    case 13: sndRepeat({1000, 60, 0}, 1); break;                                    // valve knock
    case 15: sqN = 0; sqI = 0; sqNext = 0; sq[sqN++] = {1300, 22, 40}; sq[sqN++] = {1300, 30, 0}; break;   // end of a carousel (0.9.0)
    default: break;                                                                 // 1 tick, 2 click: played here on the own knob
  }
}

