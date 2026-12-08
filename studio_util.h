// SPDX-License-Identifier: EUPL-1.2
// Small helpers shared by the effects: colour arithmetic, slider mappings, hard-to-soft switches
// and a two-colour base.
#pragma once
#include <math.h>
#include "studio_effects.h"

namespace studio {

inline float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline float smooth(float x) { x = clamp01(x); return x * x * (3 - 2 * x); }

// A slider (0..255) mapped exponentially from lo to hi: even steps feel even for rates and times.
inline float expmap(uint8_t v, float lo, float hi) { return lo * powf(hi / lo, v / 255.0f); }

// How far a switch has gone, 0..1, at progress f (0..1) through its period. Softness s (0..1):
// 0 switches at the end of the period (hard), 1 blends over the whole period.
inline float transition(float f, float s) {
  if (s <= 0.002f) return 0;
  return smooth((f - (1 - s)) / s);
}

inline uint8_t ch(uint32_t c, int shift) { return (c >> shift) & 255; }

inline uint32_t scale(uint32_t c, float k) {
  k = clamp01(k);
  return RGBW32(uint8_t(ch(c, 16) * k + 0.5f), uint8_t(ch(c, 8) * k + 0.5f), uint8_t(ch(c, 0) * k + 0.5f),
                uint8_t(ch(c, 24) * k + 0.5f));
}

inline uint32_t lerp(uint32_t a, uint32_t b, float t) {
  t = clamp01(t);
  auto m = [&](int s) { return uint8_t(ch(a, s) + (int(ch(b, s)) - int(ch(a, s))) * t + 0.5f); };
  return RGBW32(m(16), m(8), m(0), m(24));
}

// a crossfade that dips in brightness halfway, so two colours don't pass through a muddy mix
inline uint32_t swap_fade(uint32_t a, uint32_t b, float t) {
  t = clamp01(t);
  return scale(lerp(a, b, t), 1.0f - 2.0f * t * (1 - t));
}

inline uint32_t or_default(uint32_t c, uint32_t fallback) { return c ? c : fallback; }

// Two colours alternating round the segment, `waves` pairs of them, as broad lobes with short
// dark dips between (never a blend of the two). shift moves the pattern, in LEDs.
inline uint32_t two_tone(unsigned i, unsigned len, unsigned waves, float shift, uint32_t a, uint32_t b) {
  if (!waves || !len) return a;
  const float v = cosf(6.2831853f * (float(i) + shift) * waves / len);
  return v >= 0 ? scale(a, smooth(v * 2.0f)) : scale(b, smooth(-v * 2.0f));
}

// Time since the last frame in ms, kept in SEGENV.step; capped so a stall doesn't jump.
inline float frame_dt() {
  const float dt = fminf(200.0f, float(strip.now - SEGENV.step));
  SEGENV.step = strip.now;
  return dt;
}

}  // namespace studio
