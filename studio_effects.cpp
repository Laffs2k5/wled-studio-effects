// SPDX-License-Identifier: EUPL-1.2
// wled-studio-effects: registers this library's effects, each at a fixed effect id.
//
// A fixed id keeps presets that store it working across builds, whatever WLED adds. WLED's
// addEffect() appends at the end of its list whatever id is asked for, so the list is padded with
// hidden placeholders ("RSVD", which WLED's UI and setMode() skip) up to each id. That only works
// upwards, so the effects are registered here, in one place, in ascending id order. This file is
// also what wled-studio-builder reads for its effect manifest: keep each effect's id, metadata and
// addEffect() call in this shape.
#include "studio_effects.h"

namespace {

constexpr uint8_t kStudioVuId = 240;
const char kStudioVuData[] PROGMEM =
    "Studio VU@Sensitivity,Fall,Peak hold,Yellow at,Red at,Smooth;Low,Mid,High;;1v;sx=128,ix=128,c1=128,c2=153,c3=26";

constexpr uint8_t kSkyLightningId = 241;
const char kSkyLightningData[] PROGMEM =
    "Sky Lightning@Strikes,Size,Afterglow,Flicker,Lean,Overlay,On sound;Flash,Base,Afterglow;;1;sx=96,ix=160,c1=128,c2=128,c3=16";

constexpr uint8_t kBandChaseId = 242;
const char kBandChaseData[] PROGMEM =
    "Band Chase@Speed,Length,Softness;Band 1,Band 2,Background;;1;sx=128,ix=172,c1=40";

constexpr uint8_t kInterlaceId = 243;
const char kInterlaceData[] PROGMEM =
    "Interlace@Speed,Swap,Gap swap,Softness,Group,Gap +1,Gap +2,Gap +4;Colour 1,Colour 2,Gap;;1;sx=96,ix=96,c1=150,c2=96,c3=7,o1=1,o2=1";

constexpr uint8_t kSparkleFieldId = 244;
const char kSparkleFieldData[] PROGMEM =
    "Sparkle Field@Drift,Amount,Base,Life,Waves,Overlay,Dim too;Base 1,Base 2,Sparkle;;1;sx=48,ix=128,c1=96,c2=128,c3=3";

constexpr uint8_t kCometStarId = 245;
const char kCometStarData[] PROGMEM =
    "Comet Star@Speed,Tail,Base,Glitter,Waves,Flare;Star,Base 1,Base 2;;1;sx=96,ix=64,c1=64,c2=128,c3=3,o1=1";

// The placeholder name must contain "RSVD" (hidden by WLED's UI) and must not be empty.
const char kPadName[] PROGMEM = "RSVD";
void mode_pad(void) { SEGMENT.fill(SEGCOLOR(0)); }

// Pad up to the id, then add the effect; false if WLED already has that many effects.
// fn as a plain function pointer: WLED's own type for it is nested (WS2812FX::mode_ptr)
bool add_fixed(uint8_t id, void (*fn)(void), const char* data) {
  if (strip.getModeCount() > id) return false;
  while (strip.getModeCount() < id)
    if (strip.addEffect(strip.getModeCount(), &mode_pad, kPadName) == 255) return false;
  return strip.addEffect(id, fn, data) == id;
}

}  // namespace

class StudioEffects : public Usermod {
 public:
  void setup() override {
    // in ascending id order
    registered_ = 0;
    if (add_fixed(kStudioVuId, &mode_studio_vu, kStudioVuData)) registered_++;
    if (add_fixed(kSkyLightningId, &mode_sky_lightning, kSkyLightningData)) registered_++;
    if (add_fixed(kBandChaseId, &mode_band_chase, kBandChaseData)) registered_++;
    if (add_fixed(kInterlaceId, &mode_interlace, kInterlaceData)) registered_++;
    if (add_fixed(kSparkleFieldId, &mode_sparkle_field, kSparkleFieldData)) registered_++;
    if (add_fixed(kCometStarId, &mode_comet_star, kCometStarData)) registered_++;
  }

  void loop() override {}  // WLED's Usermod requires it

  void addToJsonInfo(JsonObject& root) override {
    JsonObject user = root["u"];
    if (user.isNull()) user = root.createNestedObject("u");
    JsonArray arr = user.createNestedArray(F("Studio effects"));
    arr.add(String(registered_) + " of 6 registered");
  }

 private:
  int registered_ = 0;
};

static StudioEffects studio_effects;
REGISTER_USERMOD(studio_effects);
