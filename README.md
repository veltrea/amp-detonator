**Read this in other languages:** [日本語](README.ja.md)

# Detonator

A high-gain guitar amp simulator for Akai MPC standalone hardware and the MPC Sample. It makes the heavily distorted guitar sounds that the MPC's own Amp Sim does not reach.

It is built on Robin E. R. Davies's [ToobAmp](https://github.com/rerdavies/ToobAmp) (MIT license). Detonator uses ToobAmp's tube gain stages, tone stacks (JCM800, Bassman and Baxandall), noise gate and 17 built-in cabinet impulse responses, paired with a power stage with sag and your own WAV IR loading.

On top of the amp it has a booster in front of the amp (four types: TS9, DS-1, Dist+ and RAT) and a stereo delay and plate reverb after the cabinet. The screen has four pages: AMP, BOOST, FX and CAB.

In the MPC's plugin list and folder name it appears as "AMP Detonator" (folder `veltrea - VST - AMP Detonator`), so the amp plugins stay grouped together.

- [Website and manual](https://veltrea.github.io/amp-detonator/)

## Screenshots

![AMP page](docs/manual/images/01_amp.png)

![BOOST page](docs/manual/images/02_boost.png)

![FX page](docs/manual/images/03_fx.png)

![CAB page](docs/manual/images/04_cab.png)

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
- **Four boosters:** put one circuit-simulated pedal in front of the amp: TS9, DS-1, Dist+ or RAT.
- **Stereo delay and plate reverb:** after the cabinet. The delay can use different left and right times, or ping-pong.
- **High Cut:** cuts highs after the cabinet. With Low Cut, it removes the highs and lows that often get in the way when recording.

## Screen

The screen has four pages, switched with the buttons at the bottom.

- **AMP:** styled after the front of an amp head: the Gain, Bass, Middle, Treble, Presence, Sag, Gate and Reverb knobs, the booster on/off switch, Stages and Stack.
- **BOOST:** the pedal in front of the amp: the pedal type (TS9, DS-1, Dist+, RAT), Drive, Tone and Level.
- **FX:** the stereo delay and the plate reverb.
- **CAB:** Input Trim, Output, Low Cut and High Cut, and the cabinet browser (folder, cabinet, Prev/Next buttons, Cab Mode).

## Signal flow

Input Trim → Low Cut → noise gate → booster (when Boost is On) → tube gain stages (2 or 3) → tone stack → power stage (sag) → Presence → cabinet (IR / EQ) → High Cut → delay → reverb → Output

Everything up to the cabinet is processed in mono. The delay and the reverb are stereo.

## Parameters

The number, range and default of every parameter are in the per-page tables of the [manual](docs/manual/MANUAL.md).

The 17 built-in impulse responses are by Kristoffer Ekstrand (Adventure Kid). Cabinets whose names end in "2" keep more mids and highs; those ending in "1" sound darker. If the low end is too big, lower Bass, raise Low Cut, or set Cab Mode to EQ.

To add your own cabinet IRs (WAV, any sample rate, first channel used; 64-bit float WAV is not supported), place them in any of these folders on your MPC drive and reload the plugin. Subfolders up to 8 levels deep are scanned with no file limit, only the active IR is loaded into memory, and projects remember cabinets by filename.

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/` (kept when you update the plugin)
- `VST2 Plugins/Cab IRs/` (shared with other veltrea amp plugins)
- `Content/IR/User/` inside the plugin folder

## On the MPC Sample

On the MPC Sample, Detonator runs as Knob FX. The three knobs control Gain, Treble and Output, and with SHIFT held they control Gate, Bass and Cab. The MPC Sample has no plugin screen, so the other parameters stay at their initial values. The booster, delay and reverb are not heard.

## CPU load

To reduce CPU load, set Stages to 2 Stages or Cab Mode to EQ, and turn the booster, delay and reverb Off when you do not need them. CPU figures measured on an MPC One with Detonator alone will be added here once available.

## License and credits

Detonator is released under the MIT license. See `LICENSE` for details.

- Detonator: MIT license (Copyright (c) 2026 veltrea)
- Source code: https://github.com/veltrea/amp-detonator
- The four booster pedals, the delay and the reverb are copied from other veltrea plugins (Green Nine, Orange DS, Mustard Dist, Acid Line, AMP Quad Stack and Obsidian Stack), all under the MIT license

Detonator uses the following open-source software and data. See `THIRD_PARTY_LICENSES.md` for details.

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT license (Copyright (c) 2020-2023 Robin E. R. Davies). Gain stages, tone stacks, noise gate and oversampling filters
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT license (Copyright (c) 2017 HiFi-LoFi). Cabinet convolution; includes the FFT by Takuya Ooura
- 17 cabinet impulse responses: Kristoffer Ekstrand (Adventure Kid Research & Technology), CC-BY-4.0
- MPC Plugin SDK framework: MIT license (Copyright (c) inMusic Brands)

"JCM800", "Marshall", "Bassman", "Fender", "Tube Screamer", "TS9", "Ibanez", "BOSS", "DS-1", "MXR", "Distortion+", "RAT" and "ProCo" are trademarks of their respective owners. They are used only to name the circuits these models are based on. Detonator is not affiliated with these companies.

## Source layout

- `src/HiGainAmp.cpp`: the MPC plugin
- `src/third_party/toobamp/`: the ToobAmp source
- `src/third_party/fftconvolver/`: the FFTConvolver source
- `src/TubeScreamer.h`, `src/DS1.h`, `src/DistPlus.h`, `src/RatDSP.h`: the booster pedals
- `src/StereoDelay.h`, `src/PlateReverb.h`: the delay and the reverb
- `Content/cab/`: the cabinet impulse responses
- `art/`: draws the screen art
- `ui.json`: the screen layout
