# wled-studio-effects

Own effects for [WLED](https://github.com/wled/WLED), made with
[wled-studio](https://github.com/Laffs2k5/wled-studio) and built into firmware with
[wled-studio-builder](https://github.com/Laffs2k5/wled-studio-builder). One WLED usermod
(`wled-studio-effects`) that registers each effect at a **fixed effect id**, so presets that store
the id keep working across firmware builds.

> **No warranty, no liability, no support.** These effects are provided "as is" under the EUPL-1.2
> (Articles 7 and 8: no warranty, limited liability). Firmware built with them can fail to flash or
> to start, and an effect can misbehave on your hardware. You use them entirely at your own risk;
> the authors accept no liability for failed flashes, bricked devices or any other damage or loss,
> and offer no support of any kind. See also
> [wled-studio-builder's DISCLAIMER.md](https://github.com/Laffs2k5/wled-studio-builder/blob/main/DISCLAIMER.md).

| Id | Effect | What it does |
|---|---|---|
| 240 | **Studio VU** | A classic VU meter on the mic: a bar grows from the segment's start with the volume, coloured by position from Low through Mid to High (green, yellow, red by default). It rises at once, falls at an adjustable rate, and a peak dot holds before it drops. Two segments running it on the same sound stay in step. |
| 241 | **Sky Lightning** | Lightning as it looks on a cloudy sky: a strike's light spreads outwards from a spot, flickers in a few return strokes, then leaves an afterglow that fades slowly, brightest where the flash was. Overlay mode draws no base, for a layer over another segment (blend mode Screen or Lighten); On sound makes loud sounds set off the strikes. |
| 242 | **Band Chase** | Two coloured bands on opposite sides of the segment glide round it together, the background in the gaps. Made for a strip that loops round a room. |
| 243 | **Interlace** | Groups of LEDs crawl along: odd LEDs one colour, even LEDs another, and the two swap now and then. Between the groups a short gap blinks odd and even LEDs in a third colour, at its own rate, so the pattern seems alive. Swaps from hard to soft. |
| 244 | **Sparkle Field** | A soft, slowly drifting base of two colours, with many sparkles flaring up at random spots and fading. |
| 245 | **Comet Star** | A bright star laps the segment over a dim two-colour base, its tail leaving glitter behind; now and then it flares. |

Plus one usermod that isn't an effect:

**Studio cue** (`studio_cue.cpp`): a short gauge drawn on top of whatever the strip shows, for a few
seconds, **without a segment**. It's drawn in WLED's overlay hook, after the segments are blended,
so the looks underneath keep their segments and current preset, and nothing watching the segment
list (a home automation integration) sees segments come and go. Brightness and the current limiter
apply as usual. Set it through the JSON API:

```json
POST /json/state
{"cue": {"start": 30, "len": 9, "lit": 3, "rev": true, "on": [255, 200, 0], "off": [0, 0, 0, 24], "ms": 3000}}
```

- `start`: first LED (absolute index); `len`: 1-64 LEDs (default 9); `lit`: how many are lit from
  the gauge's first LED; `rev`: the gauge's first LED is the last of the range.
- `on`: colour of the lit LEDs (default white); `off`: colour of the others, or leave it out to let
  the strip show through. As `[r,g,b]`, `[r,g,b,w]`, `"RRGGBB"` or `"WWRRGGBB"`.
- `ms`: how long, up to 60000 (default 3000). `{"cue": {"ms": 0}}` clears it; a new cue replaces
  the running one. `/json/info` lists "Studio cue": showing or idle.
- Not in the effect preview or the virtual twin (WebAssembly has no strip output to draw over).

## Controls

**Studio VU** (`1v`: 1D, sound-reactive)
- Sensitivity: the gain (128 = 1).
- Fall: how fast the bar falls, 0.2 to 5 bar lengths a second.
- Peak hold: 0 to 2 s; 0 shows no peak dot.
- Yellow at, Red at: where the Mid and High zones start.
- Smooth: blend between the zone colours instead of hard steps.
- Colours Low, Mid, High: a black slot means the classic green, yellow, red.
- As a layer over another segment it needs no Overlay option: unlit LEDs are black, and with the
  blend mode Lighten or Screen black leaves what's beneath unchanged. (Sky Lightning needs the
  option only because its Base colour would otherwise paint over the layer below.)

**Sky Lightning** (`1`: 1D)
- Strikes: how often, from about every 20 s down to every 1.5 s (with random spread).
- Size: how far a flash spreads.
- Afterglow: how long it stays, 0.2 to 3 s.
- Flicker: 1 to 4 return strokes.
- Lean (0-31): how lopsided strikes may be. 0 keeps every flash centred on where it struck; higher
  values let each strike lean at random, up to the full range at 31, from a bolt running only left
  through centred to one running only right. A flash keeps its length (Size), so a one-sided bolt
  runs twice as far its one way. The draw is weighted towards the ends, so lopsided strikes look
  lopsided.
- Overlay: draw no base colour.
- On sound: strikes come from the mic instead of the timer. A strike goes off when the volume
  (AudioReactive's smoothed level) rises past a threshold, and the next one waits until the level
  has dropped back below 80 % of it and the strokes are over, so one loud bang is one strike. Strikes
  is then the sensitivity: 0 reacts only to the loudest sounds (level 230 of 255), 255 to quiet ones
  (30). Spot, Size, Lean and Flicker stay random as without it. Without a mic it follows WLED's
  sound simulation.
- Colours Flash (white if black), Base (the sky between strikes), Afterglow (a cool white if black).

**Band Chase** (`1`: 1D)
- Speed: one lap in 2 min (0) down to 5 s (255).
- Length: each band's share of half the segment; 255 leaves no gap.
- Softness: the edges, from a 1-LED fade up to an eighth of the segment.
- Colours Band 1, Band 2, Background. Reverse the segment to run the other way.

**Interlace** (`1`: 1D)
- Speed: the crawl, in whole steps: still at 0, else 0.25 to 20 LEDs a second.
- Swap: how often a group's two colours change places: never at 0, else every 20 s down to 0.3 s.
- Gap swap: the same for the gap (odd LEDs lit, then even LEDs). A rate different from Swap gives
  the "living" look.
- Softness: from an instant swap (0) to a fade over the whole period (255). The fade dips in
  brightness halfway, so two colours don't pass through a muddy mix.
- Group: LEDs in a group, 1-31.
- Gap +1, Gap +2, Gap +4: LEDs between the groups, 0-7, added up.
- Colours 1 and 2 (odd and even LEDs), Gap (black: the gap stays dark).

**Sparkle Field** (`1`: 1D)
- Drift: how fast the base moves; still at 0, up to 10 LEDs a second.
- Amount: how many sparkles; none at 0, up to about 30 a second per 100 LEDs.
- Base: the base's brightness.
- Life: how long a sparkle lasts, 0.2 to 4 s (a quick rise, a slower fade).
- Waves: pairs of Base 1 and Base 2 round the segment, as broad lobes with a short dark dip
  between them (never a mix of the two); 0 is Base 1 alone.
- Overlay: no base, for a layer over another segment (blend mode Screen or Lighten).
- Dim too: about half the sparkles dim the base towards dark and back instead of flaring up, so the
  field twinkles both ways (off by default).
- Colours Base 1, Base 2, Sparkle (gold if black).

**Comet Star** (`1`: 1D)
- Speed: one lap in 60 s (0) down to 3 s (255).
- Tail: 2 LEDs up to half the segment.
- Base: the base's brightness.
- Glitter: how much the tail leaves behind, twinkling as it fades; none at 0.
- Waves: as in Sparkle Field.
- Flare: every 6 to 16 s, at random, the star swells, brightens and throws sparks.
- Colours Star (gold if black), Base 1, Base 2. Reverse the segment to run the other way.

## Use

- **In a firmware build:** pass this folder to wled-studio-builder,
  `studio/gate.py pins/<release>.json --target <board> --usermod <path to this repo>`, or use the
  wled-studio app's Firmware view with this repo cloned into its `effects/` folder. The builder's
  effect manifest reads `studio_effects.cpp` to know where each effect lands.
- **In the browser:** clone it into wled-studio's `effects/` folder and open the Effect studio;
  the effects compile to WebAssembly and run with their own controls, and can be streamed to a
  strip before anything is flashed.
- **Ids:** 240 and up are this library's. Don't build it together with other fixed-id usermods
  (such as the builder's example at 254): the order in which usermods set up isn't defined, and the
  padding only works upwards, so whichever registers second can be refused.

## Test

The tests run each effect frame by frame in wled-studio-builder's preview (WebAssembly in Node):

```bash
source ~/emsdk/emsdk_env.sh                       # Emscripten 7.0.1
../wled-studio-builder/preview/build.sh /tmp/fx .
PREVIEW_DIR=/tmp/fx node --test test/*.test.mjs
```

CI does the same, with the builder at a pinned commit (`.github/workflows/ci.yml`), and again
with WLED's own colour code (`WLED_SRC=<WLED checkout>`: the builder's exact colours).

**In real firmware:** `.github/workflows/gate.yml` builds the effects into QuinLED's Dig-Next-2
16.0.1 image through wled-studio-builder's gate (the stock image checked first, only this usermod's
objects added, the image within the app slot) and checks that the image's effect list holds them at
240 and 241. It keeps the reports and the effect list; it publishes no firmware.
It passed on 2026-11-23: only this library's three objects are new, and the image is
1,338,496 bytes. Keep the gate's work folder outside this repo's folder (the workflow uses
`RUNNER_TEMP`): PlatformIO compiles every source file under a library's folder, a toolchain
included. A pass in the preview doesn't prove the real build; the gate does.

## Ideas, not built yet

**Sky Lightning: lean one way only?** For a strip whose one end is "up", a checkbox that lets
strikes lean only towards it. Not built: wait until Lean has been seen on a wall.

## Licence

EUPL-1.2 ([LICENSE](LICENSE)), the same as WLED. The effects are written against WLED's effect
API; no WLED code is copied.

<!-- First push from wled-studio on docker1, 2026-11-24 (a test commit; safe to remove). -->
