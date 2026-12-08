// SPDX-License-Identifier: EUPL-1.2
// Band Chase: two coloured bands on opposite sides of the segment glide round it together, with
// the background showing in the gaps between them. Made for a strip that runs round a room: on a
// loop the bands chase each other for ever.
//
// Controls: Speed (one lap in 2 min down to 5 s), Length (each band's share of half the segment:
// 255 leaves no gap), Softness (the edges, from a 1-LED fade up to an eighth of the segment).
// Colours: Band 1, Band 2, Background. Reverse the segment to run the other way.
#include "studio_util.h"

using namespace studio;

namespace {

struct BandState {
  float pos;   // LEDs: where band 1 starts
};

// how much of a band (centred at c, length b, edge width w) covers LED x, on a loop of length l
float cover(float x, float c, float b, float w, float l) {
  float d = fmodf(x - c, l);
  if (d < 0) d += l;
  if (d > l / 2) d = l - d;
  return smooth((b / 2 - d) / w + 0.5f);
}

}  // namespace

void mode_band_chase(void) {
  const unsigned len = SEGLEN;
  if (len < 2) { SEGMENT.fill(SEGCOLOR(0)); return; }
  if (!SEGENV.allocateData(sizeof(BandState))) { SEGMENT.fill(SEGCOLOR(2)); return; }
  BandState* s = reinterpret_cast<BandState*>(SEGENV.data);
  if (SEGENV.call == 0) { s->pos = 0; SEGENV.step = strip.now; }
  const float dt = frame_dt();

  const float l = float(len);
  const float lap_ms = expmap(SEGMENT.speed, 120000.0f, 5000.0f);
  s->pos = fmodf(s->pos + l * dt / lap_ms, l);

  const float band = l / 2 * SEGMENT.intensity / 255.0f;
  const float edge = 1.0f + (l / 8) * SEGMENT.custom1 / 255.0f;
  const float c1 = s->pos + band / 2;
  const float c2 = c1 + l / 2;
  for (unsigned i = 0; i < len; i++) {
    const float x = float(i) + 0.5f;
    uint32_t c = SEGCOLOR(2);
    c = lerp(c, SEGCOLOR(0), cover(x, c1, band, edge, l));
    c = lerp(c, SEGCOLOR(1), cover(x, c2, band, edge, l));
    SEGMENT.setPixelColor(i, c);
  }
}
