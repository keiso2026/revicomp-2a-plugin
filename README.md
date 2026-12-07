# ReviComp 2A

Optical levelling amplifier by keiso, in the style of a classic
LA-2A-type hardware compressor. The product name and GUI do not use
any hardware trademark; the classic unit is the sonic model only.

- Fixed ~10 ms attack (part of the model, not a knob)
- Two-stage, history-dependent release: a fast component that
  recovers about half the reduction in ~60 ms plus a slow component
  (0.5 s to several seconds) whose length grows with how long and
  how deeply the compressor has been working (optical memory)
- Controls: Peak Reduction (0-100 %), Gain (0 to +40 dB),
  Compress / Limit mode, Mix (default 100 %), ON/OFF with a ~40 ms
  crossfade (DSP keeps running while bypassed)
- Gentle tube-style saturation, applied in a 2x oversampled stage
  only; stereo-linked gain reduction; VU-like GR meter
- 12 factory presets, user preset save/delete ("User: <name>"),
  A/B comparison with A->B copy (persisted in the DAW project)

Formats: VST3 / AU / Standalone (JUCE 8.0.10).
Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later
(deployment target 10.13, verified with vtool after a Mac build).

Status: v1.0.0 source implemented and Linux-checked locally.
The Mac build has NOT been run yet; it starts on a separate
instruction. See SPEC.md and PROGRESS.md.

## Install (after a Mac build)

1. Copy the `.vst3` into `~/Library/Audio/Plug-Ins/VST3/` and the
   `.component` into `~/Library/Audio/Plug-Ins/Components/`.
2. Remove the quarantine attribute:
   `xattr -dr com.apple.quarantine <path to the plugin>`
3. Rescan plugins in your DAW.

## Licence

AGPLv3. See LICENSE.
