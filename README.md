# BodeMXA

A single-sideband frequency shifter (after Harald Bode): every frequency moves by the same number of hertz, not semitones — harmonic ratios break, the timbre turns bell-like and metallic; tiny shifts give the endless barber-pole phasing.

![BodeMXA — the sheet](Captures/BodeMXA.png)

Audio plugin (AU / VST3 / Standalone) built with [JUCE](https://juce.com). Part of the [MXA plugin suite](https://mxaudio.mescalina.fr/). macOS 11+ and Windows — Windows builds (VST3 + Standalone) are available in [Releases](https://github.com/uprod/BodeMXA/releases).

## Build

```sh
git clone --recurse-submodules https://github.com/uprod/BodeMXA.git
cd BodeMXA
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

If you already have the MXA suite checked out with a shared `../JUCE` folder, the submodule is optional — the build falls back to the sibling folder automatically.
