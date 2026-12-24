# Big Puff - Fuzzstortion

A fuzz pedal with ten circuits inside, behind the front of a bar-top fruit machine. Big Puff simulates ten versions of the classic American and Russian fuzz, from a hand-wired 1970 unit to the 2000 New York reissue, from their schematics. The knobs are slot reels.

![Big Puff](docs/img/main.png)

## Download

Get the latest build from **[Releases](https://github.com/LexLongcoding/BigPuff/releases/latest)**: Windows, macOS and Linux, each with the VST3 and a standalone app for playing live without a DAW.
The **[User Manual (PDF)](docs/BigPuff-User-Manual.pdf)** covers installation, every control, settings to try and the full component tables.

## The pedals

| Pedal | Year | Circuit |
|---|---|---|
| Proto Triangle | 1970 | V1 perf board |
| Triangle | 1971 | V1 |
| Ram's Head | 1973 | V2 "47" |
| Violet Ram | 1973 | V2 violet, second version |
| Op-Amp | 1978 | IC version with tone bypass |
| Red + Black | 1979 | V3 with tone bypass |
| Civil War | 1991 | V7, first edition |
| Green Russian | 1994 | V7C, tall font |
| Black Russian | 1998 | V7C / V8 |
| NYC Reissue | 2000 | V9, 3003 board (default) |

## Features

- Sustain, Tone and Volume reels, plus a tone bypass switch on every pedal
- Click-free switching between pedals, level-matched at the default volume
- 11 factory presets, and your own presets shared between plugin and standalone
- SPIN for a random sustain, tone and pedal, and PARTS to see every component value
- 4x oversampling with zero reported latency
- Standalone app with device, channel, buffer and WASAPI exclusive settings

## How it works

Each gain stage is solved as a complete circuit for every sample: trapezoidal capacitors, an Ebers-Moll transistor, antiparallel diodes and a Newton solver (`dsp/Stage.h`). Every stage carries the next stage's input network as its load (`dsp/Engine.h`). `test/validate.py` and `test/validate_op.py` compare the engine with ngspice running the whole schematic. The transistor pedals came within about 5%, usually closer.

## Building

| System | Command |
|---|---|
| Linux | `make` (needs OpenGL, X11, Xext, Xrandr and Xcursor headers) |
| macOS | `make MACOS_UNIVERSAL=true` |
| Windows, cross-compiled from Linux | `make WINDOWS=true CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar` |

Results go to `bin/`. To rebuild the manual, run `python3 docs/build_manual.py`.

Builds and releases are made by GitHub Actions (`.github/workflows/build.yml`), which also runs [pluginval](https://github.com/Tracktion/pluginval) on Windows, macOS and Linux. To publish a new release, bump the number in `VERSION`, update `docs/RELEASE_NOTES.md` and push to `main`.

## License

The Big Puff source code is under the [MIT license](LICENSE). These parts keep their own terms: the libraries in `dpf/` and `third_party/`, and the font8x8 font.

## Credits

Nine pedals use component values from Kit Rae's traces of original units at [bigmuffpage.com](https://www.bigmuffpage.com). The 1978 op-amp pedal uses the stock values in [Aion FX's](https://aionfx.com/project/corvus-distortion-sustainer/) schematic of that circuit, checked against mirosol's layout at tagboardeffects.blogspot.com.
Built with [DPF](https://github.com/DISTRHO/DPF) and pugl (ISC), [miniaudio](https://miniaud.io) (public domain or MIT-0) and font8x8 (public domain).

Not affiliated with or endorsed by Electro-Harmonix, Sovtek or the makers of Cherry Master. Names are used only to identify the circuits that were studied.
