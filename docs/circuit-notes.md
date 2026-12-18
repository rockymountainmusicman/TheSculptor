# The Sculptor: design notes

DSP lives in `Source/dsp/SculptDsp.h` (no JUCE dependency, tested by `tests/DspTest.cpp`).

## IR shaping
`shapeIr` copies the loaded IR, optionally sums it to mono, multiplies it by a raised-sine fade-in (attack) and an
exponential decay envelope, then prepends silence (pre-delay). Decay percentage p maps to a 60 dB time of
2 s * 0.005^(1 - p/100); p >= 99.9 means no envelope. Shaping runs on the message thread, 80 ms after a knob stops
moving, and the result is handed to juce::dsp::Convolution, which swaps it in without blocking the audio thread.

## Program EQ
Four RBJ biquads per channel:
* low boost: low shelf, Q 1.0 (slightly resonant), 0 to +13.5 dB
* low attenuation: low shelf, Q 0.55, same corner, 0 to -16 dB
* high boost: peaking, Q 2.0 (sharp) down to 0.35 (broad), 0 to +18 dB
* high attenuation: high shelf, Q 0.7, 0 to -16 dB
With low boost and attenuation both at 7 and 60 Hz the curve is +1.4 dB at 39 Hz and -3.1 dB at 91 Hz.
The tube stage is tanh with a small bias: unity small-signal gain, about 32 dB 2nd-harmonic-to-fundamental at drive 60 %.

## Hosting safety
Audio is processed in chunks no larger than the block size given to prepareToPlay, so hosts that send bigger blocks
cannot overrun the convolution or the dry buffer. The IR always has as many channels as the audio path.

## Tests
Flat EQ at zero, shelf and bell gains, the boost+cut shape, bandwidth, filter stability, tube behaviour, and the
attack / pre-delay / decay / mono-sum shaping.
