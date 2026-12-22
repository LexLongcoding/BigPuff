BIG PUFF - FUZZSTORTION  v1.0.1

INSTALL (Windows 64-bit)
  VST3:       copy the whole BigPuff.vst3 folder to  C:\Program Files\Common Files\VST3
              then rescan plugins in your DAW.
  Standalone: run BigPuffStandalone.exe from anywhere.
  Neither file is code-signed, so Windows SmartScreen may warn you: More info > Run anyway.

PLAYING LIVE
  In a DAW:   put Big Puff on an audio track, choose your guitar input, turn on input monitoring.
              The plugin reports zero latency; your DAW buffer size sets the delay.
  Standalone: AUDIO picks input, channel, output and buffer. Then press LIVE (it always starts off).
              WINDOWS MODE > EXCLUSIVE gives the lowest delay if your interface allows it.
  Run it into an amp or an amp/cab sim. Like the pedal, on its own it is raw and fizzy.

CONTROLS
  Reels: drag up/down or scroll; Shift = fine; double-click = 5.   TONE = tone stack in / bypassed.
  POWER = effect on / bypass.  SPIN = random sustain, tone and pedal (volume is never touched).
  PARTS = component values of the selected pedal.  INPUT trim: aim for the yellow on hard hits.
  Presets are saved in  %APPDATA%\Big Puff\Presets  and shared by the plugin and the standalone.

THE MODELS
  Every resistor and capacitor in the signal path is simulated from the schematic at 4x oversampling.
  Nine pedals: values from Kit Rae's traces of EHX/Sovtek originals (bigmuffpage.com). The 1978 op-amp:
  stock values from AionFX's schematic of it, cross-checked against the tagboardeffects '78 layout.
  Judgment calls: transistor gains are typical figures for each type, since the schematics give none.
  The op-amp's volume pot is linear (original: log), and all versions are level-matched at default volume.
  Civil War / Green / Black Russian differ only in three small caps (430/500/470 pF), so they sound close.

BUILD FROM SOURCE
  Linux: make    Windows (cross): make CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix \
                                       AR=x86_64-w64-mingw32-ar WINDOWS=true
  macOS: make   (add MACOS_UNIVERSAL=true for Apple Silicon + Intel)

Not affiliated with Electro-Harmonix, Sovtek or the makers of Cherry Master.
Uses DPF (ISC), pugl (ISC), miniaudio (public domain / MIT-0), font8x8 (public domain).
