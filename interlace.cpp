// SPDX-License-Identifier: EUPL-1.2
// Interlace: groups of LEDs crawl along the segment. Inside a group the odd LEDs (1st, 3rd, ...)
// show Colour 1 and the even ones Colour 2, and every so often the two swap places. Between the
// groups a gap of a few LEDs blinks in the Gap colour, odd LEDs and even LEDs in turn, at its own
// rate, so the pattern never quite repeats.
//
// Controls: Speed (the crawl, still at 0, else 0.25 to 20 LEDs a second, in whole steps), Swap
// (how often the group's colours swap: never at 0, else every 20 s down to 0.3 s), Gap swap (the
// same for the gap), Softness (swaps from instant to a slow fade over the whole period), Group
// (LEDs in a group, 1-31), Gap +1, +2, +4 (LEDs between the groups, 0-7, added up).
// Colours: Colour 1, Colour 2, Gap (black: the gap stays dark).
#include "studio_util.h"

using namespace studio;

namespace {

struct InterlaceState {
  float crawl;   // LEDs moved, wrapped
  float swap;    // the group's swaps, 0..2 (odd: swapped)
  float gap;     // the gap's swaps, 0..2
};

float swap_rate(uint8_t v) { return v ? 1.0f / expmap(v, 20000.0f, 300.0f) : 0.0f; }   // per ms

// which state a swap counter is in (0 or 1), and how far it has gone towards the other
float swapped(float phase, float soft, unsigned* state) {
  const unsigned k = unsigned(phase) & 1;
  *state = k;
  return transition(phase - floorf(phase), soft);
}

}  // namespace

void mode_interlace(void) {
  const unsigned len = SEGLEN;
  if (len < 1) return;
  if (!SEGENV.allocateData(sizeof(InterlaceState))) { SEGMENT.fill(SEGCOLOR(0)); return; }
  InterlaceState* s = reinterpret_cast<InterlaceState*>(SEGENV.data);
  if (SEGENV.call == 0) { *s = {0, 0, 0}; SEGENV.step = strip.now; }
  const float dt = frame_dt();

  const unsigned group = SEGMENT.custom3 ? SEGMENT.custom3 : 1;
  const unsigned gaps = (SEGMENT.check1 ? 1 : 0) + (SEGMENT.check2 ? 2 : 0) + (SEGMENT.check3 ? 4 : 0);
  const unsigned period = group + gaps;
  const float soft = SEGMENT.custom2 / 255.0f;

  const float speed = SEGMENT.speed ? expmap(SEGMENT.speed, 0.25f, 20.0f) : 0.0f;   // LEDs a second
  s->crawl = fmodf(s->crawl + speed * dt / 1000.0f, float(period) * 16);
  s->swap = fmodf(s->swap + swap_rate(SEGMENT.intensity) * dt, 2.0f);
  s->gap = fmodf(s->gap + swap_rate(SEGMENT.custom1) * dt, 2.0f);

  unsigned gs, ps;
  const float gt = swapped(s->swap, soft, &gs);
  const float pt = swapped(s->gap, soft, &ps);
  const uint32_t a = SEGCOLOR(0), b = SEGCOLOR(1), gold = SEGCOLOR(2);
  // the colour of an odd LED in a group (even LEDs get the other), and of a lit gap LED
  const uint32_t odd = swap_fade(gs ? b : a, gs ? a : b, gt);
  const uint32_t even = swap_fade(gs ? a : b, gs ? b : a, gt);
  const uint32_t gap_odd = swap_fade(ps ? 0 : gold, ps ? gold : 0, pt);
  const uint32_t gap_even = swap_fade(ps ? gold : 0, ps ? 0 : gold, pt);

  const unsigned shift = unsigned(s->crawl);
  for (unsigned i = 0; i < len; i++) {
    const unsigned j = (i + period * 16 - shift % (period * 16)) % period;   // place in the pattern
    uint32_t c;
    if (j < group) c = (j & 1) ? even : odd;
    else c = ((j - group) & 1) ? gap_even : gap_odd;
    SEGMENT.setPixelColor(i, c);
  }
}
