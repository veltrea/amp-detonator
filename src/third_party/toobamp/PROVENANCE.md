# Where these files come from

- Upstream: https://github.com/rerdavies/ToobAmp
- Commit: 814e1ea42295d1c83bc0e672169f503523a188df (2026-11-08)
- Upstream paths: `src/` (GainStage, NoiseGate, WaveShapes, db.h, std.h, InputPort.h),
  `src/Filters/`, `src/LsNumerics/`.
- Licence: MIT, (c) 2020-2023 Robin E. R. Davies. See LICENSE.md in this folder
  (copied unchanged from the same commit).
- Changes: none. The files are compiled unmodified, each through a `src/tp_toobamp_*.cpp`
  wrapper that only silences compiler warnings. The LV2 plugin code around these parts
  is not included.
