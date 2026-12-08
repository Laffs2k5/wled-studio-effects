// SPDX-License-Identifier: EUPL-1.2
// Comet Star: a bright star laps the segment over a dim two-colour base, trailing a fading tail
// that leaves glitter behind it. Now and then it flares: it swells, brightens and throws sparks.
//
// Controls: Speed (one lap in 60 s down to 3 s), Tail (2 LEDs up to half the segment), Base (its
// brightness), Glitter (how much the tail leaves behind: none at 0), Waves (pairs of Base 1 and
// Base 2 round the segment, 1-31; 0 is Base 1 alone), Flare (every 6 to 16 s, at random).
// Colours: Star (gold if black), Base 1, Base 2. Reverse the segment to run the other way.
#include "studio_util.h"

using namespace studio;

namespace {

constexpr uint32_t kFlareMs = 900;

struct StarState {
  float pos;          // LEDs: the head
  uint32_t flare;     // when the current or last flare started
  uint32_t next;      // when the next one starts
};

uint32_t flare_gap() { return 6000 + hw_random16(10000); }
float rnd() { return hw_random16() / 65535.0f; }

// signed distance from a to b round a loop of length l, in -l/2..l/2
float wrapped(float b, float a, float l) {
  float d = fmodf(b - a, l);
  if (d < -l / 2) d += l;
  if (d >= l / 2) d -= l;
  return d;
}

}  // namespace

void mode_comet_star(void) {
  const unsigned len = SEGLEN;
  if (len < 2) { SEGMENT.fill(SEGCOLOR(0)); return; }
  const size_t bytes = sizeof(StarState) + sizeof(float) * len;
  if (!SEGENV.allocateData(bytes)) { SEGMENT.fill(SEGCOLOR(1)); return; }
  StarState* s = reinterpret_cast<StarState*>(SEGENV.data);
  float* glitter = reinterpret_cast<float*>(SEGENV.data + sizeof(StarState));
  if (SEGENV.call == 0) {
    s->pos = 0;
    s->flare = strip.now - kFlareMs;
    s->next = strip.now + flare_gap() / 2;
    for (unsigned i = 0; i < len; i++) glitter[i] = 0;
    SEGENV.step = strip.now;
  }
  const float dt = frame_dt();
  const float l = float(len);
  const float lap_ms = expmap(SEGMENT.speed, 60000.0f, 3000.0f);
  s->pos = fmodf(s->pos + l * dt / lap_ms, l);

  // the flare: a swell over kFlareMs, peaking early
  if (SEGMENT.check1 && int32_t(strip.now - s->next) >= 0) {
    s->flare = strip.now;
    s->next = strip.now + flare_gap();
  }
  const uint32_t since = strip.now - s->flare;
  const float fl = since < kFlareMs ? sinf(3.14159265f * powf(since / float(kFlareMs), 0.6f)) : 0.0f;

  const float tail = 2.0f + (l / 2 - 2) * SEGMENT.intensity / 255.0f;
  const float radius = 1.0f + 4.0f * fl;
  const float shimmer = 0.85f + 0.15f * rnd() + 0.15f * fl;
  const float glit = SEGMENT.custom2 / 255.0f;
  const float keep = expf(-dt / 700.0f);
  const float base_k = SEGMENT.custom1 / 255.0f;
  const uint32_t star = or_default(SEGCOLOR(0), RGBW32(255, 150, 0, 40));
  const uint32_t core = RGBW32(255, 210, 120, 255);
  const uint32_t a = scale(SEGCOLOR(1), base_k), b = scale(SEGCOLOR(2), base_k);

  for (unsigned i = 0; i < len; i++) {
    const float x = float(i) + 0.5f;
    const float d = wrapped(x, s->pos, l);          // > 0: ahead of the head
    const float head = expf(-d * d / (2 * radius * radius));
    const float behind = d <= 0 ? -d : l - d;       // 0..l behind the head
    const float t = behind < tail ? powf(1.0f - behind / tail, 2.0f) * 0.7f : 0.0f;
    // the tail drops glitter, the flare throws sparks round the head
    const float p = glit * t * dt / 120.0f + fl * head * dt / 60.0f;
    if (rnd() < p) glitter[i] = 0.6f + 0.4f * rnd();
    glitter[i] *= keep;
    const float g = glitter[i] * (0.5f + 0.5f * rnd());   // twinkling while it fades
    float lvl = fmaxf(fmaxf(head * shimmer, t), g);
    uint32_t c = lerp(two_tone(i, len, SEGMENT.custom3, 0, a, b), star, lvl);
    if (head > 0.5f) c = lerp(c, core, (head - 0.5f) * (0.6f + fl));
    SEGMENT.setPixelColor(i, c);
  }
}
