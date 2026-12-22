# Detonator manual (a high-gain guitar amp simulator for the MPC)

[日本語](MANUAL.ja.md)

## Overview

Detonator is an effect plugin for Akai MPC standalone hardware and the MPC Sample. It makes a guitar or bass sound as if it were played through a high-gain amp and cabinet, reaching the heavily distorted sounds that the MPC's own Amp Sim does not.

It is built on Robin E. R. Davies's [ToobAmp](https://github.com/rerdavies/ToobAmp) (MIT license). Detonator uses ToobAmp's tube gain stages, tone stacks (JCM800, Bassman and Baxandall), noise gate and 17 built-in cabinet impulse responses, paired with a power stage with sag and your own WAV IR loading.

On top of the amp it has a booster in front of the amp (five types: TS9, DS-1, Dist+, RAT and Eb) and a stereo delay and plate reverb after the cabinet. The screen has six pages: AMP, BOOST, FX, CAB, EQ and FOOTSW.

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

1. Download the latest zip file from [Releases](https://github.com/veltrea/amp-detonator/releases) and unzip it.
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

If you are updating from an earlier version and the screen does not change, restart the MPC. The MPC keeps plugin screen images in a cache, so replacing the folder alone can leave the old screen showing.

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

The **AMP**, **BOOST**, **FX**, **CAB**, **EQ** and **FOOTSW** buttons at the bottom of the screen switch between the six pages.

## Screen layout and parameters

### The AMP page is styled after the front of an amp head

![AMP page](images/01_amp.png)

The top row has the Gain, Bass, Middle, Treble, Presence, Sag, Gate and Reverb knobs. The bottom row has three up/down levers: BOOST (up Off, down On), STAGES (up 2 Stages, down 3 Stages) and STACK (up JCM800, middle Bassman, down Baxandall). Tap the place a lever should point to. The STANDBY and POWER switches at the lower left are decoration.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 3 | Gain | 0 to 10 | 6.0 | Amount of distortion |
| 5 | Bass | 0 to 10 | 5.0 | Tone stack bass |
| 6 | Mid | 0 to 10 | 5.0 | Tone stack middle |
| 7 | Treble | 0 to 10 | 5.0 | Tone stack treble |
| 9 | Presence | 0 to 10 | 5.0 | Highs after the power stage (±8 dB at 3 kHz) |
| 10 | Sag | 0 to 10 | 3.0 | How much the sound squashes when played hard |
| 1 | Gate | Off, −80 to −30 dB | −70 dB | Noise gate threshold; all the way down is Off |
| 31 | Rev Mix | 0 to 10 | 0.0 | Reverb amount; the same control as MIX under PLATE REVERB on the FX page |
| 18 | Boost | Off / On | Off | Booster on/off; choose the pedal and its sound on the BOOST page |
| 4 | Stages | 2 Stages / 3 Stages | 3 Stages | Number of tube stages; 2 Stages is lighter and less saturated |
| 8 | Stack | JCM800 / Bassman / Baxandall | JCM800 | Tone stack circuit |

### The BOOST page chooses the pedal in front of the amp

![BOOST page](images/02_boost.png)

This page puts one drive pedal between the guitar and the amp, to push the amp harder or to tighten its low end. It is heard when Boost on the AMP page is On. While Boost is Off, the pedal stops processing and uses no CPU.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 37 | Boost Type | TS9 / DS-1 / Dist+ / RAT / Eb | TS9 | Pedal type |
| 19 | Boost Drive | 0 to 10 | 2.0 | Pedal drive |
| 20 | Boost Tone | 0 to 10 | 5.0 | Pedal tone; 10 is brightest. Dist+ has no tone control, so it does nothing there. On Eb it replaces the Bright switch |
| 21 | Boost Level | −12 to +18 dB | +6 dB | Level from the pedal into the amp; higher drives the amp harder |

All five pedals are circuit simulations of real pedals. The left of the page shows a picture of the chosen pedal. The buttons show DS-1 as D3-1 and RAT as MOUSE.

- **TS9:** an overdrive with a mid hump
- **DS-1:** a hard, bright distortion
- **Dist+:** a simple distortion with no tone control
- **RAT:** a thick, rough distortion
- **Eb:** a clean boost after the EP Booster. Drive is its one knob (about +4 to +16 dB); Tone 0 is its Bright switch off and 10 is on

### The FX page holds the delay and the reverb

![FX page](images/03_fx.png)

The top section is STEREO DIGITAL DELAY and the bottom section is PLATE REVERB. Both come after the cabinet.

Delay, Delay Mode and Reverb are up/down levers, as on the EQ and CAB pages. Up is Off (Mono for Delay Mode) and down is On (Stereo). Tap the upper or lower half of a lever to move it.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 22 | Delay | Off / On | Off | Delay on/off |
| 23 | Delay Time | 20 to 2000 ms | 380 ms | Delay time; the left delay in Stereo |
| 24 | Feedback | 0 to 90 % | 30 % | Repeats; the left delay in Stereo |
| 26 | Delay Tone | 0 to 10 | 5.0 | Brightness of the repeats |
| 32 | Delay Mode | Mono / Stereo | Stereo | Mono is one delay; Stereo is separate left and right delays |
| 33 | Time R | 20 to 2000 ms | 285 ms | Right delay time in Stereo |
| 34 | Feedback R | 0 to 90 % | 30 % | Right delay repeats in Stereo |
| 35 | Cross | 0 to 100 % | 100 % | 0 % keeps left and right separate; 100 % bounces between them (ping-pong) |
| 25 | Delay Mix | 0 to 100 % | 30 % | Delay level |
| 27 | Reverb | Off / On | On | Reverb on/off |
| 28 | Rev PreDelay | 0 to 500 ms | 30 ms | Time before the reverb starts |
| 29 | Rev Decay | 0.5 to 8 s | 2.5 s | Length of the reverb tail |
| 30 | Rev Tone | 0 to 10 | 5.0 | Brightness of the tail |
| 31 | Rev Mix | 0 to 10 | 0.0 | Reverb amount; the same control as Reverb on the AMP page |

Reverb is On from the start, but Rev Mix is 0, so no reverb is heard until you raise Rev Mix.

When the delay or the reverb is Off, it stops processing and uses no CPU, so Detonator runs lighter. Leave them Off when you do not need them.

### The CAB page sets the input and output levels and the cabinet

![CAB page](images/04_cab.png)

The top row has Input Trim and Output. The CABINET section below has the folder display (Cab Folder), cabinet display (Cab), Prev/Next buttons (Cab Step) and Cab Mode.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 2 | Input Trim | −12 to +12 dB | 0 dB | Level into the amp; higher hits the tubes harder |
| 0 | Output | −40 to +6 dB | 0 dB | Output level |
| 14 | Cab Folder | Built-in, My IRs, subfolders, Off | Built-in | Cabinet folder selector |
| 11 | Cab | 17 built-in + user IRs / Off | Modern UK 2 | Cabinet impulse response |
| 15 | Cab Step | Prev / − / Next | − | Steps one cabinet back or forward |
| 12 | Cab Mode | IR / Emulated | IR | Convolution, or a light filter imitation of a cabinet (Emulated). An up/down lever: up is IR, down is EMULATED; tap its upper or lower half |

### The EQ page is a graphic EQ after the cabinet

![EQ page](images/05_eq.png)

A seven-band graphic EQ after the cabinet, with the same bands as a Boss GE-7, with Low Cut and High Cut. Low Cut and High Cut are part of the EQ and work only while EQ is On. When EQ is Off, the EQ stops processing and uses no CPU.

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 39 | EQ | Off / On | Off | Graphic EQ on/off |
| 40 | Low Cut | 20 to 300 Hz | 20 Hz | Cuts lows after the cabinet (24 dB/oct); 20 Hz is off |
| 41–47 | 100 Hz, 200 Hz, 400 Hz, 800 Hz, 1.6 kHz, 3.2 kHz, 6.4 kHz | −15 to +15 dB | 0 dB | Raises or lowers each band |
| 36 | High Cut | 2000 to 20000 Hz | 20000 Hz | Cuts highs after the cabinet (12 dB/oct); 20000 Hz is off |

### The FOOTSW page turns Boost on and off from a MIDI footswitch

![FOOTSW page](images/06_footsw.png)

Effects on the MPC receive no MIDI, so the plugin cannot listen to a CC itself. The MPC's MIDI Learn can link a CC from your controller to Sw Boost on this page (suggested CC 108).

| # | Name | Range | Default | What it does |
|---|---|---|---|---|
| 38 | Sw Boost | Off / On | Off | A value of 64 or more flips Boost; the switch then turns itself off |

Use momentary footswitches (127 on press, 0 on release). A latching footswitch works only on every second press; it can instead be linked directly to Boost. Linking a real footswitch with the MPC's MIDI Learn is not yet checked.

## Cabinets

Cab offers these 17 cabinets plus Off:

Modern UK 2, Modern US 2, Modern US 3, 80s UK 2, 80s US 2, Vintage UK 2, Vintage US 2, Speaker 2, Speaker 1, Modern UK 1, Modern US 1, Modern US 4, 80s UK 1, 80s US 1, Vintage UK 1, Vintage US 1, Radio

- Cabinets whose names end in "2" keep more mids and highs; those ending in "1" sound darker
- All of the cabinets have a strong low end. If the low end is too big, lower Bass, turn EQ On and raise Low Cut (EQ page), or set Cab Mode to Emulated
- Highs and lows often get in the way when recording. On the EQ page, turn EQ On, then lower High Cut to cut the highs and raise Low Cut to cut the lows
- Switching cabinets, turning the cabinet off or using Emulated does not jump in volume
- With Cab Mode set to Emulated, a light filter imitates a cabinet instead of using an impulse response. It has nothing to do with the graphic EQ. Use it to save CPU

### Adding your own cabinet IRs

Place your own WAV impulse responses (any sample rate, first channel used; 64-bit float WAV is not supported) in any of these folders on your MPC drive, then reload the plugin:

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/` (kept when you update the plugin)
- `VST2 Plugins/Cab IRs/` (shared with other veltrea amp plugins)
- `Content/IR/User/` inside the plugin folder

There is no limit on the number of files, and only the chosen IR is loaded into memory so adding files does not increase RAM or CPU use. Subfolders up to 8 levels deep are scanned automatically; files placed directly in any of the three folders appear under "My IRs". On the CAB page, pick a folder with **FOLDER** and step through files one by one with the **PREV / NEXT** buttons. Projects save the cabinet by filename, so adding or moving files later still recalls the same cabinet. Only use IRs you have the right to use.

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

The MPC Sample has no plugin screen, so the other parameters stay at their initial values. The booster and the delay stay Off, and the reverb's Rev Mix stays at 0, so none of them is heard on the MPC Sample.

## Signal flow

Input Trim → noise gate → booster (when Boost is On) → tube gain stages (2 or 3) → tone stack → power stage (sag) → Presence → cabinet (IR / Emulated) → graphic EQ (when EQ is On: Low Cut, seven bands, High Cut) → delay → reverb → Output

Everything up to the cabinet is processed in mono: left and right inputs are mixed together. The delay and the reverb are stereo and send different sounds to left and right. Without them, the same sound goes to both outputs.

## Projects saved with an earlier version sound slightly different

Projects saved with a version before the EQ page was added open with the same settings, but two things sound different:

- The Low Cut on the CAB page, which cut lows before the amp (80 Hz by default), has been removed. The low end is a little bigger than before. To cut lows, turn EQ On on the EQ page and raise Low Cut there; it cuts after the cabinet
- High Cut is now part of the graphic EQ and works only while EQ is On. If you lowered High Cut in a saved project, turn EQ On on the EQ page to get the same highs as before

## Uninstalling

Delete `veltrea - VST - AMP Detonator` inside `VST2 Plugins`. Projects that used Detonator still open, but Detonator no longer affects the sound.

If the MPC freezes or the plugin vanishes from the list, delete that folder and restart the MPC.

If a folder with an earlier name, "HiGain Amp" or "AMP HiGain" (for example `veltrea - VST - HiGain Amp`), is still on the drive, projects that used it do not switch to Detonator automatically.

## CPU usage and limitations

- To reduce CPU load, set Stages to 2 Stages or Cab Mode to Emulated
- The booster, delay and reverb stop processing and use no CPU when they are Off, so Detonator runs lighter. Leave them Off when you do not need them. The reverb also does not run while Rev Mix is 0
- CPU figures measured on an MPC One with Detonator alone will be added here once available
- The data wheel cannot change values; use touch or the Q-Link knobs

## License and credits

Detonator is released under the MIT license.

- Detonator: MIT license (Copyright (c) 2026 veltrea)
- Source code: https://github.com/veltrea/amp-detonator
- The five booster pedals, the delay and the reverb are copied from other veltrea plugins (Green Nine, Orange DS, Mustard Dist, Acid Line, AMP Quad Stack, Obsidian Stack and AMP Brown Hot Rod), all under the MIT license

Detonator uses the following open-source software and data.

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT license (Copyright (c) 2020-2023 Robin E. R. Davies). Gain stages, tone stacks, noise gate and oversampling filters
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT license (Copyright (c) 2017 HiFi-LoFi). Cabinet convolution; includes the FFT by Takuya Ooura
- 17 cabinet impulse responses: Kristoffer Ekstrand (Adventure Kid Research & Technology), [CC-BY-4.0](https://creativecommons.org/licenses/by/4.0/)
- MPC Plugin SDK framework: MIT license (Copyright (c) inMusic Brands)

"JCM800", "Marshall", "Bassman", "Fender", "Tube Screamer", "TS9", "Ibanez", "BOSS", "DS-1", "MXR", "Distortion+", "RAT", "ProCo", "Xotic", "EP Booster" and "Echoplex" are trademarks of their respective owners. They are used only to name the circuits these models are based on. Detonator is not affiliated with these companies.
