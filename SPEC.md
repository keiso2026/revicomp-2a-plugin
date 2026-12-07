# ReviComp 2A - Specification v0.1 (draft)

Status: APPROVED by the user on 2026-12-03 ("おすすめのまま進めて" -
proceed as recommended). v1.0.0 source implemented locally and
Linux-checked on 2026-12-03 (see PROGRESS.md). The Mac build has
NOT started and waits for a separate user instruction.
Split from the combined "Simple Vintage Comp" draft: the user
decided on 2026-12-03 that FET (1176-type) and Opto (LA-2A-type)
compressors have different uses and must be separate plugins,
named ReviComp 76 and ReviComp 2A. Series name: ReviComp.
Date: 2026-12-03

## 1. Basic Information
- Name: ReviComp 2A
- Series: ReviComp (compressor series)
  - Other member: ReviComp 76 (code RC76, 1176 type, separate plugin / separate side chat)
- Type: Optical (Opto) compressor / levelling amplifier (LA-2A type).
  The product name and GUI do NOT use "LA-2A" or "Universal Audio" /
  "UA" (trademarks); the LA-2A is the sonic model only, mentioned
  only in this internal specification.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RC2A (proposed)
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
  (macos-15-intel; if that runner fails to start, do not re-queue the
  same runner indefinitely)
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later,
  fixed in both CMakeLists.txt (before project()) and the workflow;
  verified with vtool after the build. An empty/unparseable vtool
  result counts as unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.revicomp2a
- Repository (proposed): keiso2026/revicomp-2a-plugin (Public, needed
  for free GitHub Actions builds)
- Version display: small version label in the bottom-right corner of
  the GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 from the start (LICENSE file and README licence
  section, same as all other keiso plugins)

## 2. What is modelled from the LA-2A
- Gain reduction element is an optical cell (light source + photo
  resistor, the T4B behaviour). This is the whole character:
  - Attack is slow by compressor standards, about 10 ms, fixed.
    Transients pass through; the levelling is smooth, not grabby.
  - Release is two-stage AND history-dependent: roughly half the
    reduction recovers in about 60 ms, the remainder takes 0.5 s to
    several seconds, and how long / how hard the compressor was
    working changes how slowly the tail recovers (optical memory).
    Modelling this memory effect is the core of this plugin.
- Only two main controls on the hardware, kept as-is:
  Peak Reduction (how much levelling) and Gain (make-up).
- Compress / Limit switch (hardware rear panel): Limit raises the
  effective ratio (approx. 3:1 in Compress, much higher / near
  infinite in Limit, as a levelling amplifier rather than a true
  brick-wall limiter).
- Gentle tube / transformer style colouration, weaker than the 76's
  FET saturation. Warmth, not aggression.
- Use case (why this is a separate plugin from the 76): vocals,
  bass, smooth levelling of sustained sources. It evens out level
  without audible pumping when set moderately. Not for transient
  shaping or drum smash - that is ReviComp 76's job.

## 3. Signal flow / DSP
```
Input -> Peak Reduction (amount of levelling)
      -> Opto level detector (fixed ~10 ms attack)
      -> Gain reduction with two-stage, history-dependent release
         (fast component ~60 ms to half recovery +
          slow component 0.5 s to several seconds, weighted by
          how long / deep GR has been active - the optical memory)
      -> GR meter (VU-like ballistics, not peak)
      -> Gentle saturation stage (tube-style, weak, 2x oversampled)
      -> Mix (dry/wet, default 100 %) -> Gain / Output -> Out
```
- Optical memory implementation: two smoothing branches (fast / slow)
  for the release, with the slow branch's remaining charge driven by
  the accumulated depth x duration of recent gain reduction. This is
  the section to test most carefully.
- Saturation: only the saturation stage is 2x oversampled (not the
  whole signal path), same approach as ReviComp 76.
- Stereo: stereo in / stereo out, linked gain reduction (link fixed;
  no link switch in v1.0).
- Sample rates: 44.1 kHz to 192 kHz (coefficients / oversampling
  recomputed per rate).
- Latency: reported honestly if the oversampler adds latency
  (compensated / reported to host, not hidden).
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).
- Parameter smoothing: Peak Reduction / Gain / Mix smoothed over a
  few ms so moving them while playing does not click.

## 4. Parameters
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Peak Reduction | 0-100 % | 30 % | The amount of levelling itself |
| Gain | 0 to +40 dB | 0 dB | Make-up gain (hardware-style control; doubles as output trim) |
| Mode | Compress / Limit | Compress | Hardware rear-switch equivalent |
| Mix | 0-100 % | 100 % | Lower for parallel use (modern addition, kept for consistency with ReviComp 76) |
| ON/OFF | - | ON | 40 ms crossfade |
| GR meter | 0 to -20 dB approx. | - | Gain reduction display, VU-like ballistics |
| (fixed) Attack | approx. 10 ms | - | Not a knob - it is part of the model |
| (fixed) Release | two-stage + history-dependent | - | Fast ~60 ms half-recovery + slow 0.5 s to several seconds |

Not in v1.0: external sidechain input, sidechain high-pass, stereo
link switch, Attack / Release knobs (adding them would break the
model - the fixed time behaviour IS the LA-2A). Candidates for v1.1
are the sidechain items only.

## 5. Presets (10 or more from v1.0 - standing user rule)
Factory presets, applied only on selection:
1. Init - Compress, Peak Reduction 30 %, Gain 0 dB
2. Vocal Smooth - Compress, Peak Reduction 40 %
3. Vocal Upfront - Compress, Peak Reduction 60 %
4. Bass Levelling - Compress, Peak Reduction 50 %
5. Bass Firm - Limit, Peak Reduction 45 %
6. Acoustic Guitar Gentle - Compress, Peak Reduction 25 %
7. Piano Even - Compress, Peak Reduction 35 %
8. String Pad Smooth - Compress, Peak Reduction 30 %
9. Voiceover Steady - Limit, Peak Reduction 55 %
10. Broadcast Limit - Limit, Peak Reduction 70 %
11. Parallel Vocal Glow - Compress, deep Peak Reduction, Mix 50 %
12. Barely There - Compress, Peak Reduction 15 %

Plus the series-standard features (standing user rule, 2026-12-03):
- User presets: save current settings under a user-given name, shown
  in the same preset menu below a separator as "User: <name>", with
  save / delete. Stored as one JSON file per preset in the user's
  application data folder under keiso/ReviComp 2A/User Presets.
  No file IO on the audio thread.
- A/B comparison: two snapshots A and B, edits auto-kept in the
  selected side, one-button toggle, A->B copy button, contents stored
  in the plugin state so they survive DAW project save/load.

## 6. GUI (draft)
```
        ReviComp 2A                         [ ON/OFF ]
        Preset [________ v]   [A] [->] [B]   GR [======----] -6 dB

        [ Peak Reduction ]    [ Gain ]
        Mode  [ Compress | Limit ]

        [ Mix ]
                                            v1.0.0
```
- Title: "ReviComp 2A" only (no developer name, no "LA-2A").
- Deliberately sparse, like the hardware: two big main knobs.
- Window size to be fixed at implementation and verified
  arithmetically so nothing overflows (FM Synth lesson).
- GR meter always visible.

## 7. Confirmed decisions (2026-12-03)
1. FET and Opto are SEPARATE plugins (user decision, this date).
   This plugin is only the LA-2A type.
2. Name is ReviComp 2A, series ReviComp. Code RC2A (proposed).
3. Dedicated side chat for this plugin only.
4. No Attack / Release knobs - fixed optical behaviour is the model.

## 8. Open points carried from the combined draft
- 2x oversampling on the saturation stage only: recommended YES -
  included above; user approval of this spec confirms it.
- (The ALL-buttons question applied only to the 1176, so it lives
  only in the ReviComp 76 spec.)

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity checks, centred on the optical release: after a short
  GR burst the recovery is mostly fast; after a long, deep GR burst
  the slow component visibly lingers (history dependence actually
  measurable); bypass is dry-only; no divergence / NaN.
- GUI layout budget verified arithmetically before the Mac build.
- Mac build on GitHub Actions; vtool minos reported separately for
  Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user is still required after delivery; do not call
  the plugin finished before that confirmation.
