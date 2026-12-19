# Detonator manual (a high-gain guitar amp simulator for the MPC)

[日本語](MANUAL.ja.md)

## Overview

Detonator is an effect plugin for Akai MPC standalone hardware and the MPC Sample. It makes a guitar or bass sound as if it were played through a high-gain amp and cabinet, reaching the heavily distorted sounds that the MPC's own Amp Sim does not.

It is built on Robin E. R. Davies's [ToobAmp](https://github.com/rerdavies/ToobAmp) (MIT license). Detonator uses ToobAmp's tube gain stages, tone stacks (JCM800, Bassman and Baxandall), noise gate and 17 built-in cabinet impulse responses, paired with a power stage with sag and your own WAV IR loading. The screen has two pages: AMP and CAB.

In the MPC's plugin list and folder name it appears as "AMP Detonator" (folder `veltrea - VST - AMP Detonator`), so the amp plugins stay grouped together.

- Free. The source code is public (MIT license)

## Requirements

- MPC OS 3.10.1 or later is required. Older versions ignore the plugin folder
- External plugins must be enabled: Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support
- On the MPC Sample it runs as Knob FX (firmware 1.4.0 or later)
- It has been tested on the MPC One

**Support and disclaimer:** Detonator is an unofficial third-party plugin and is not affiliated with Akai (inMusic) or the author of ToobAmp. Please do not contact Akai support or the author of ToobAmp about Detonator. A faulty plugin can freeze the MPC, so save your work often.

## Installation

Copy the plugin folder to `VST2 Plugins` and turn on two settings on the MPC.

1. Download `detonator-0.9.0-mpc.zip` from [Releases](https://github.com/veltrea/amp-detonator/releases) and unzip it.
2. Copy the `veltrea - VST - AMP Detonator` folder into the `VST2 Plugins` folder on an MPC drive.
   - The drive can be an SD card, a USB drive or the MPC's internal drive
   - `VST2 Plugins` goes at the top level of the drive. Create it if it is not there
   - Do not rename the folder. The MPC finds the plugin by this name
   - The `Content` folder holds the cabinet impulse responses. Copy the whole folder

   ```
   (top of the drive)
   └ VST2 Plugins
      └ veltrea - VST - AMP Detonator
         ├ plugin.json
         ├ version.xml
         ├ Content
         └ VST
   ```

3. On the MPC open **Preferences → ENHANCEMENTS** and turn on both:
   - **ENABLE ENHANCEMENTS**
   - **EXTERNAL PLUGIN SUPPORT**
4. Insert the drive into the MPC. If the plugin does not appear, restart the MPC.

How to check the OS version and these settings is in [Getting the MPC ready for external plugins](https://veltrea.github.io/mpc-plugin-setup-guide/), with pictures.

## Loading onto a track

Detonator is an effect, so you load it in a track's insert slot. Besides an audio track with a recorded guitar or bass, it can also go in the inserts of a program or a pad.

1. Press the hardware **Menu** button, then **TRACK MIXER**.
2. In the Track Mixer, select the track for Detonator and tap the **EFFECTS** tab at the bottom.
3. Double-tap an empty **INSERTS** slot (**NO EFFECT**).
4. The plugin list opens. Choose **External Plugins → veltrea → AMP Detonator** and press **SELECT**.
5. Detonator is loaded in the insert.

To process a guitar plugged into the MPC directly, put it in the inserts of an audio track.

## Opening the plugin screen

Open the Detonator screen from the insert slot that holds Detonator.

The **AMP** and **CAB** buttons at the bottom of the screen switch between the two pages.

## Screen layout and parameters

### The AMP page is styled after the front of an amp head

![AMP page](images/01_amp.png)

From left to right: Gain, Bass, Middle, Treble, Presence, Sag and Gate.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 3 | Gain | 0 to 10 | 6.0 | Amount of distortion |
| 5 | Bass | 0 to 10 | 5.0 | Tone stack bass |
| 6 | Mid | 0 to 10 | 5.0 | Tone stack middle |
| 7 | Treble | 0 to 10 | 5.0 | Tone stack treble |
| 9 | Presence | 0 to 10 | 5.0 | Highs after the power stage (±8 dB at 3 kHz) |
| 10 | Sag | 0 to 10 | 3.0 | How much the sound squashes when played hard |
| 1 | Gate | Off, −80 to −30 dB | −70 dB | Noise gate threshold; all the way down is Off |

### The CAB page holds preamp setup and the cabinet browser

![CAB page](images/02_cab.png)

The upper PREAMP row has Input Trim, Stages, Stack and Low Cut. The lower CABINET section has the folder display (Cab Folder), cabinet display (Cab), Prev/Next buttons (Cab Step), Cab Mode, Cab Level and Output.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 2 | Input Trim | −12 to +12 dB | 0 dB | Level into the amp; higher hits the tubes harder |
| 4 | Stages | 2 Stages / 3 Stages | 3 Stages | Number of tube stages; 2 Stages is lighter and less saturated |
| 8 | Stack | JCM800 / Bassman / Baxandall | JCM800 | Tone stack circuit |
| 13 | Low Cut | 20 to 200 Hz | 80 Hz | Cuts bass before the amp; raise it for a tighter low end |
| 11 | Cab | 17 built-in + user IRs / Off | Modern UK 2 | Cabinet impulse response |
| 12 | Cab Mode | IR / EQ | IR | Convolution, or a light EQ imitation of a cabinet |
| 14 | Cab Level | −12 to +12 dB | 0 dB | Fine level trim after the cabinet |
| 0 | Output | −40 to +6 dB | 0 dB | Output level |
| 15 | Cab Folder | Built-in, My IRs, subfolders, Off | Built-in | Cabinet folder selector |
| 16 | Cab Step | Prev / − / Next | − | Steps one cabinet back or forward |

## Cabinets

Cab offers these 17 cabinets plus Off:

Modern UK 2, Modern US 2, Modern US 3, 80s UK 2, 80s US 2, Vintage UK 2, Vintage US 2, Speaker 2, Speaker 1, Modern UK 1, Modern US 1, Modern US 4, 80s UK 1, 80s US 1, Vintage UK 1, Vintage US 1, Radio

- Cabinets whose names end in "2" keep more mids and highs; those ending in "1" sound darker
- All of the cabinets have a strong low end. If the low end is too big, lower Bass, raise Low Cut, or set Cab Mode to EQ
- Switching cabinets, turning the cabinet off or using the EQ mode does not jump in volume. Use Cab Level to fine-tune what is left
- With Cab Mode set to EQ, a light EQ imitates a cabinet instead of using an impulse response. Use it to save CPU

### Adding your own cabinet IRs

Place your own WAV impulse responses (any sample rate, first channel used; 64-bit float WAV is not supported) in any of these folders on your MPC drive, then reload the plugin:

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/` (kept when you update the plugin)
- `VST2 Plugins/Cab IRs/` (shared with other veltrea amp plugins)
- `Content/IR/User/` inside the plugin folder

There is no limit on the number of files, and only the chosen IR is loaded into memory so adding files does not increase RAM or CPU use. Subfolders up to 8 levels deep are scanned automatically; files placed directly in any of the three folders appear under "My IRs". On the CAB page, pick a folder with **Cab Folder** and step through files one by one with the **PREV / NEXT** buttons. Projects save the cabinet by filename, so adding or moving files later still recalls the same cabinet. Only use IRs you have the right to use.
- This version cannot load your own impulse response files

## On the MPC Sample

On the MPC Sample, effects run as Knob FX.

1. Put a microSD card in the MPC Sample, connect it to the computer with USB, and enter **SD Card Access** mode from the **Project** screen.
2. Copy the `veltrea - VST - AMP Detonator` folder into the `VST2 Plugins` folder at the top level of the SD card shown on the computer.
3. Eject the SD card on the computer, then leave **SD Card Access** mode on the MPC Sample.
4. In **MIDI Config**, under **Dev Enhancements (Beta)**, turn on **Dev Enhancements (Beta)** and **Custom Plug-In Support** (once).
5. Detonator appears as a Knob FX near the bottom of the **FX Select** list.

| Knob | Normal | SHIFT held |
|---|---|---|
| Knob 1 | Gain | Gate |
| Knob 2 | Treble | Bass |
| Knob 3 | Output | Cab |

The MPC Sample has no plugin screen, so the other parameters stay at their initial values.

## Signal flow

Input Trim → Low Cut → noise gate → tube gain stages (2 or 3) → tone stack → power stage (sag) → Presence → cabinet (IR / EQ) → Cab Level → Output

The signal is processed in mono: left and right inputs are mixed together, and the same sound goes to both outputs.

## Uninstalling

Delete `veltrea - VST - AMP Detonator` inside `VST2 Plugins`. Projects that used Detonator still open, but Detonator no longer affects the sound.

If the MPC freezes or the plugin vanishes from the list, delete that folder and restart the MPC.

If a folder with an earlier name, "HiGain Amp" or "AMP HiGain" (for example `veltrea - VST - HiGain Amp`), is still on the drive, projects that used it do not switch to Detonator automatically.

## CPU usage and limitations

- To reduce CPU load, set Stages to 2 Stages or Cab Mode to EQ
- CPU figures measured on an MPC One with Detonator alone will be added here once available
- The data wheel cannot change values; use touch or the Q-Link knobs
- Your own impulse response files cannot be loaded

## License and credits

Detonator is released under the MIT license.

- Detonator: MIT license (Copyright (c) 2026 veltrea)
- Source code: https://github.com/veltrea/amp-detonator

Detonator uses the following open-source software and data.

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT license (Copyright (c) 2020-2023 Robin E. R. Davies). Gain stages, tone stacks, noise gate and oversampling filters
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT license (Copyright (c) 2017 HiFi-LoFi). Cabinet convolution; includes the FFT by Takuya Ooura
- 17 cabinet impulse responses: Kristoffer Ekstrand (Adventure Kid Research & Technology), [CC-BY-4.0](https://creativecommons.org/licenses/by/4.0/)
- MPC Plugin SDK framework: MIT license (Copyright (c) inMusic Brands)
