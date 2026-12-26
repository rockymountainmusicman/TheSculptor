# The Sculptor

An impulse-response loader with a dry/IR mix, attack, decay and gate shaping of the IR, and a passive-style program EQ
with a gentle tube stage. Mono and stereo VST3 (mono in -> stereo out also works, so a stereo IR can widen a mono
source). Made to sit inside a plugin chain such as NamChain, but it works in any host.

This is an independent design. It is not affiliated with or endorsed by any hardware or software maker.

## Impulse response
* **Load IR** (or drop a WAV / AIFF / FLAC onto the window). Mono and stereo files both work; a mono IR is used on both
  channels, a stereo IR keeps its left/right difference. Only the first two channels of a multichannel file are used,
  and only the first 20 seconds. Any sample rate: it is converted automatically.
* **Left / right pairs**: a file named like `Cab_L.wav` / `Cab_R.wav`, `Hall Left.wav` / `Hall Right.wav`, `Room-L` / `Room-R` or
  `Room (L)` / `Room (R)` loads together with its partner as one stereo IR. **Load L+R** (or dropping two files) joins any two
  mono files: the one named right goes right, otherwise the first goes left. Different sample rates are matched.
* **Folder...** (or drop a folder) lists every IR in a folder and its sub-folders, with left / right files already joined
  into pairs. Pick one from the list or step through them with **<** and **>**. The folder is remembered in the session.
* **Store IR in session** (on by default) keeps the impulse response itself in the session and in presets (compressed,
  lossless), so they open with the same sound on another computer or after the file has moved. Turn it off to keep
  sessions small; then only the file path is saved.
* **Force mono IR** sums a stereo IR to mono.
* **IR Mix**: 0 % = original signal only, 100 % = IR only.
* **IR Level**: level of the IR path before the mix.

## Shaping and time (applied to a copy of the IR, never to your file)
* **Start**: trims 0 to 500 ms off the start of the IR (removes silence or a pre-delay that is in the file).
* **Length**: how much of the IR is used, 10 ms to 20 s, with a short fade at the end. *Full* uses all of it.
* **Size**: 50 to 200 %. Stretches or squeezes the IR in time, like a bigger or smaller room or cabinet (it also moves
  the resonances down or up, as a real bigger or smaller space would).
* **Attack**: fades the start of the IR in over 0 to 100 ms (softens the first transient).
* **Decay**: 100 % = natural tail. Lower values add a faster decay and shorten the tail (5 % is roughly 13 ms to -60 dB).
* **Gate**: turns the decay into a wall. At 0 % the decay is natural (as above). Turning it up evens out the tail
  and shuts it off at the time set by **Decay** (10 ms to 2 s; about 140 ms at 50 %, 530 ms at 75 %, 2 s at 100 %).
  At 100 % the tail is held flat and closes with a hard 3 ms edge: the classic gated reverb. In between, the tail
  still falls a little and the gate closes more softly. Factory presets *Gated Wall* and *Half Gate* are a starting point.
* **Pre-delay**: silence in front of the IR, 0 to 250 ms.
The waveform view shows the shaped IR. The result is level-normalised so shaping does not change the loudness much.

## Presets
The bar at the top holds the factory presets and your own. **Save** stores the current settings (with the IR, when
*Store IR in session* is on) under a name of your choice in *Documents / Umberfield Presets / The Sculptor*; **Delete** moves the
selected one of your own to the recycle bin; **<** and **>** step through all of them. Preset files can be copied to
another computer.

## Program EQ (passive style)
* **Low boost / Low atten** share one corner: 20, 30, 60 or 100 Hz. Using both at once gives the classic shape: a
  bump in the lows with a dip just above it.
* **High boost**: 3, 4, 5, 8, 10, 12 or 16 kHz, with **Bandwidth** from sharp to broad.
* **High atten**: shelf at 5, 10 or 20 kHz (20 kHz needs a sample rate above 44.1 kHz).
* **Tube**: soft, slightly asymmetric saturation after the EQ.
* **EQ position**: before the IR, on the IR path only, or on the final output (default).
Knobs run 0 to 10 and map to roughly +13.5 dB (low boost), -16 dB (low atten), +18 dB (high boost), -16 dB (high atten).
This is a style model built from standard filters, not a component-level emulation.

## Build
Push to GitHub. The Actions workflow builds Windows, macOS and Linux VST3s with JUCE 8 and runs the DSP tests; the
Windows run also produces `TheSculptor-installer` (unsigned, so SmartScreen will warn).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **TheSculptor-Windows** (from *Build*): run `TheSculptor-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`, the app to
  `C:\Program Files\Umberfield Audio`, with a Desktop shortcut if you want one.
  A copy from before the Umberfield Audio folder is removed. The bare VST3 is in the download too.
- **TheSculptor-Mac** (from *Build Mac*): open `TheSculptor-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It installs the VST3, the Audio
  Unit (Logic, GarageBand), and the app in *Applications / Umberfield Audio* with a Desktop shortcut if you want one. It is not signed with an Apple developer account, so the first time macOS
  blocks it: open *System Settings > Privacy & Security* and click *Open Anyway*.
- **TheSculptor-Linux** (from *Build*): unpack `TheSculptor-Linux.tar.gz` and run `./install.sh`. The VST3 goes to `~/.vst3/Umberfield Audio`, the app to
  the applications menu, with a Desktop shortcut if you want one.
  `./install.sh --uninstall` removes it. Built on Ubuntu 24.04 (needs glibc 2.39 or later).

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor in front and a Fetzer Valve JFET stage behind, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
