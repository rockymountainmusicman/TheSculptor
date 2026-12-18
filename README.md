# The Sculptor

An impulse-response loader with a dry/IR mix, attack and decay shaping of the IR, and a passive-style program EQ
with a gentle tube stage. Mono and stereo VST3 (mono in -> stereo out also works, so a stereo IR can widen a mono
source). Made to sit inside a plugin chain such as NamChain, but it works in any host.

This is an independent design. It is not affiliated with or endorsed by any hardware or software maker.

## Impulse response
* **Load IR** (or drop a WAV / AIFF / FLAC onto the window). Mono and stereo files both work; a mono IR is used on both
  channels, a stereo IR keeps its left/right difference. Only the first two channels of a multichannel file are used,
  and only the first 20 seconds. Any sample rate: it is converted automatically.
* **Force mono IR** sums a stereo IR to mono.
* The window remembers the IR file path in your project. If the file moves, load it again.
* **IR Mix**: 0 % = original signal only, 100 % = IR only.
* **IR Level**: level of the IR path before the mix.

## Shaping (applied to a copy of the IR, never to your file)
* **Attack**: fades the start of the IR in over 0 to 100 ms (softens the first transient).
* **Decay**: 100 % = natural tail. Lower values add a faster decay and shorten the tail (5 % is roughly 13 ms to -60 dB).
* **Pre-delay**: silence in front of the IR, 0 to 250 ms.
The waveform view shows the shaped IR. The result is level-normalised so shaping does not change the loudness much.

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
