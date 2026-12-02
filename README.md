# Vega Productions — Bass (VB-3)

![Vega Bass](docs/screenshot.png)

A monophonic three-oscillator bass synth for round, resonant house basslines, with a 24 dB ladder filter.

| Section | Controls |
|---|---|
| **Osc 1–3** | **Range** (32' / 16' / 8' / 4'), **Wave** (Triangle, Saw, Square, Pulse), **Detune** (osc 2 and 3, ±7 semitones), **Level**; **Noise** level |
| **Filter** | **Cutoff**, **Emphasis** (resonance, self-oscillates at the top), **Contour** (envelope amount, up to 6 octaves), **Key Track**, filter **Attack / Decay / Sustain**, **Velocity** to cutoff |
| **Amp** | **Attack / Decay / Sustain / Release** |
| **Glide** | **Glide** time and **Legato** (on: glide and no envelope retrigger only while keys overlap; off: always glide and retrigger) |
| **Output** | **Drive**, **Output** |

Last-note priority, like the original: hold a note, tap another, and release it to fall back to the first one.

**Factory presets:** Vega Deep House Bass · Round Sub · Funky Pluck · Squelch · Fat Three Saws · Disco Octave · Chicago Lead · Soft Pad Bass

## Install (FL Studio on Windows)
1. Open the **Releases** page of this repo (right side of the GitHub page) and download **VegaBass-Windows-VST3.zip**.
2. Unzip it and copy the **Vega Productions Bass.vst3** folder to `C:\Program Files\Common Files\VST3\`.
3. In FL Studio: **Options > Manage plugins > Find more plugins**. It shows up under **Vega Productions**.

There is also a **Standalone** `.exe` in the build artifacts, so you can play it without opening FL Studio.

## Build it yourself (optional)
```
cmake -B build -A x64 -DVEGA_TESTS=ON
cmake --build build --config Release --target VegaBass_VST3
```
Every push to `main` builds Windows + macOS on GitHub Actions, runs the offline self-test (every preset, checking for NaNs, runaway levels and silence) and publishes a release.

Part of the **Vega Productions House Suite**: Keys, Bass, Organ and Tube EQ.
