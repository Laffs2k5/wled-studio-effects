// SPDX-License-Identifier: EUPL-1.2
// Sparkle Field: a soft base of two colours, drifting slowly, with sparkles that flare up at
// random spots and fade, many at once.
//
// Controls: Drift (how fast the base moves: still at 0, up to 10 LEDs a second), Amount (how many
// sparkles: none at 0, up to about 30 a second per 100 LEDs), Base (its brightness), Life (how
// long a sparkle lasts, 0.2 to 4 s), Waves (pairs of Base 1 and Base 2 round the segment, 1-31;
// 0 is Base 1 alone), Overlay (no base: for a layer over another segment, with the blend mode
// Screen or Lighten), Dim too (about half the sparkles dim the base towards dark and back
// instead of flaring up: a field that twinkles both ways).
// Colours: Base 1, Base 2, Sparkle (gold if black).
#include <string.h>
#include "studio_util.h"

using namespace studio;

namespace {

constexpr uint16_t kIdle = 0xffff;
constexpr uint16_t kDark = 0x8000;   // flag on a sparkle's age: it dims instead (ages stay < 4001 ms)

struct FieldState {
  float shift;   // LEDs the base has drifted
  float due;     // sparkles owed to the next frames, fractional
};

}  // namespace

void mode_sparkle_field(void) {
  const unsigned len = SEGLEN;
  if (len < 1) return;
  const size_t bytes = sizeof(FieldState) + sizeof(uint16_t) * len;
  if (!SEGENV.allocateData(bytes)) { SEGMENT.fill(SEGCOLOR(0)); return; }
  FieldState* s = reinterpret_cast<FieldState*>(SEGENV.data);
  uint16_t* age = reinterpret_cast<uint16_t*>(SEGENV.data + sizeof(FieldState));   // ms (+ kDark), or idle
  if (SEGENV.call == 0) {
    s->shift = 0;
    s->due = 0;
    for (unsigned i = 0; i < len; i++) age[i] = kIdle;
    SEGENV.step = strip.now;
  }
  const float dt = frame_dt();

  const float drift = SEGMENT.speed ? expmap(SEGMENT.speed, 0.1f, 10.0f) : 0.0f;   // LEDs a second
  s->shift = fmodf(s->shift + drift * dt / 1000.0f, float(len));
  const float life = expmap(SEGMENT.custom2, 200.0f, 4000.0f);
  const float attack = fmaxf(40.0f, life * 0.12f);

  // new sparkles, at random idle LEDs
  const float rate = SEGMENT.intensity ? expmap(SEGMENT.intensity, 0.0005f, 0.3f) : 0.0f;   // per LED a second
  s->due += rate * len * dt / 1000.0f;
  unsigned tries = 0;
  while (s->due >= 1.0f && tries++ < 64) {
    s->due -= 1.0f;
    const unsigned i = hw_random16(len);
    if (age[i] == kIdle) age[i] = (SEGMENT.check2 && (hw_random8() & 1)) ? kDark : 0;
  }
  if (s->due > 4) s->due = 4;

  const uint32_t a = SEGMENT.check1 ? 0 : scale(SEGCOLOR(0), SEGMENT.custom1 / 255.0f);
  const uint32_t b = SEGMENT.check1 ? 0 : scale(SEGCOLOR(1), SEGMENT.custom1 / 255.0f);
  const uint32_t spark = or_default(SEGCOLOR(2), RGBW32(255, 150, 0, 40));
  for (unsigned i = 0; i < len; i++) {
    uint32_t c = two_tone(i, len, SEGMENT.custom3, -s->shift, a, b);
    if (age[i] != kIdle) {
      const uint16_t dark = age[i] & kDark;
      const float t = age[i] & ~kDark;
      const float lvl = t < attack ? smooth(t / attack) : powf(1.0f - (t - attack) / (life - attack), 2.0f);
      c = dark ? scale(c, 1.0f - lvl) : lerp(c, spark, lvl);
      const float next = t + dt;
      age[i] = next >= life ? kIdle : uint16_t(uint16_t(next) | dark);
    }
    SEGMENT.setPixelColor(i, c);
  }
}
