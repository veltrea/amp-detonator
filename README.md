**Read this in other languages:** [日本語](README.ja.md)

# Detonator

A high-gain guitar amp simulator for Akai MPC standalone hardware and the MPC Sample. It makes the heavily distorted guitar sounds that the MPC's own Amp Sim does not reach.

It is built on Robin E. R. Davies's [ToobAmp](https://github.com/rerdavies/ToobAmp) (MIT license). Detonator uses ToobAmp's tube gain stages, tone stacks (JCM800, Bassman and Baxandall), noise gate and 17 built-in cabinet impulse responses, paired with a power stage with sag and your own WAV IR loading across two pages (AMP and CAB).

In the MPC's plugin list and folder name it appears as "AMP Detonator" (folder `veltrea - VST - AMP Detonator`), so the amp plugins stay grouped together.

- [Website and manual](https://veltrea.github.io/amp-detonator/)

## Screenshots

![AMP page](docs/manual/images/01_amp.png)

![CAB page](docs/manual/images/02_cab.png)

## Requirements

- MPC OS 3.10.1 or later, with external plugins enabled: Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support.
- On the MPC Sample it runs as Knob FX (firmware 1.4.0 or later; MIDI Config → Dev Enhancements (Beta) → Custom Plug-In Support).

**Support and disclaimer:** Detonator is an unofficial third-party plugin and is not affiliated with Akai (inMusic) or the author of ToobAmp. Please do not contact Akai support or the author of ToobAmp about Detonator. A faulty plugin can freeze the MPC, so save your work often.

## Features

- **High-gain distortion:** two or three tube stages in a row, from crunch to high-gain lead.
- **Three tone stacks:** switch between the JCM800, Bassman and Baxandall circuits included in ToobAmp.
- **Power stage sag:** the slight squash of a tube amp when you play hard.
- **17 built-in cabinets plus user IRs:** load your own WAV cabinet impulse responses alongside the 17 built-in cabinets, or switch to a light EQ cabinet mode.
- **Matched cabinet levels:** switching cabinets, turning the cabinet off or using the EQ mode does not jump in volume.
- **Noise gate:** keeps down the noise that comes with high gain, before the signal reaches the amp.

## Screen

The screen has two pages, switched with the buttons at the bottom.

- **AMP:** styled after the front of an amp head: Gain, Bass, Middle, Treble, Presence, Sag and Gate.
- **CAB:** preamp setup and cabinet browser. PREAMP row: Input Trim, Stages, Stack, Low Cut. CABINET section: folder display (Cab Folder), cabinet display (Cab), Prev/Next buttons (Cab Step), Cab Mode, Cab Level and Output.

## Signal flow

Input Trim → Low Cut → noise gate → tube gain stages (2 or 3) → tone stack → power stage (sag) → Presence → cabinet (IR / EQ) → Cab Level → Output

The signal is processed in mono, and the same sound goes to both outputs.

## Parameters

| # | Name | Range | What it does |
|---|---|---|---|
| 0 | Output | −40 to +6 dB | Output level |
| 1 | Gate | Off, −80 to −30 dB | Noise gate threshold; all the way down is Off |
| 2 | Input Trim | −12 to +12 dB | Level into the amp; higher hits the tubes harder |
| 3 | Gain | 0 to 10 | Amount of distortion |
| 4 | Stages | 2 Stages / 3 Stages | Number of tube stages; 2 Stages is lighter and less saturated |
| 5 | Bass | 0 to 10 | Tone stack bass |
| 6 | Mid | 0 to 10 | Tone stack middle |
| 7 | Treble | 0 to 10 | Tone stack treble |
| 8 | Stack | JCM800 / Bassman / Baxandall | Tone stack circuit |
| 9 | Presence | 0 to 10 | Highs after the power stage (±8 dB at 3 kHz) |
| 10 | Sag | 0 to 10 | How much the sound squashes when played hard |
| 11 | Cab | 17 built-in + user IRs / Off | Cabinet impulse response |
| 12 | Cab Mode | IR / EQ | Convolution, or a light EQ imitation of a cabinet |
| 13 | Low Cut | 20 to 200 Hz | Cuts bass before the amp; raise it for a tighter low end |
| 14 | Cab Level | −12 to +12 dB | Fine level trim after the cabinet |
| 15 | Cab Folder | Built-in, My IRs, subfolders, Off | Cabinet folder selector |
| 16 | Cab Step | Prev / − / Next | Steps one cabinet back or forward |

The 17 built-in impulse responses are by Kristoffer Ekstrand (Adventure Kid). Cabinets whose names end in "2" keep more mids and highs; those ending in "1" sound darker. If the low end is too big, lower Bass, raise Low Cut, or set Cab Mode to EQ.

To add your own cabinet IRs (WAV, any sample rate, first channel used; 64-bit float WAV is not supported), place them in any of these folders on your MPC drive and reload the plugin. Subfolders up to 8 levels deep are scanned with no file limit, only the active IR is loaded into memory, and projects remember cabinets by filename.

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/` (kept when you update the plugin)
- `VST2 Plugins/Cab IRs/` (shared with other veltrea amp plugins)
- `Content/IR/User/` inside the plugin folder

## On the MPC Sample

On the MPC Sample, Detonator runs as Knob FX. The three knobs control Gain, Treble and Output, and with SHIFT held they control Gate, Bass and Cab. The MPC Sample has no plugin screen, so the other parameters stay at their initial values.

## CPU load

To reduce CPU load, set Stages to 2 Stages or Cab Mode to EQ. CPU figures measured on an MPC One with Detonator alone will be added here once available.

## License and credits

Detonator is released under the MIT license. See `LICENSE` for details.

- Detonator: MIT license (Copyright (c) 2026 veltrea)
- Source code: https://github.com/veltrea/amp-detonator

Detonator uses the following open-source software and data. See `THIRD_PARTY_LICENSES.md` for details.

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT license (Copyright (c) 2020-2023 Robin E. R. Davies). Gain stages, tone stacks, noise gate and oversampling filters
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT license (Copyright (c) 2017 HiFi-LoFi). Cabinet convolution; includes the FFT by Takuya Ooura
- 17 cabinet impulse responses: Kristoffer Ekstrand (Adventure Kid Research & Technology), CC-BY-4.0
- MPC Plugin SDK framework: MIT license (Copyright (c) inMusic Brands)

## Source layout

- `src/HiGainAmp.cpp`: the MPC plugin
- `src/third_party/toobamp/`: the ToobAmp source
- `src/third_party/fftconvolver/`: the FFTConvolver source
- `Content/cab/`: the cabinet impulse responses
- `art/`: draws the screen art
- `ui.json`: the screen layout
