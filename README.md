# matriXY for OP-1 field

**Liminal Operator · Open-Field synth · v1**

Patch three pins on an 8 × 8 grid. Each pin connects a source to a destination. Turn Tilt to change the intervals and movement. Snap gives you time to cross other cells before a new route takes effect.

[Download matrixy.pack](https://github.com/erhenius/OP-1F-MatriXY/raw/main/matrixy.pack) · [Player guide](manual.md) · [Build and test](docs/port.md)

**Hardware test candidate.** Built for OP-1 field OS 1.7.3 with Open-Field 0.50, base 76. The [standard BF707 build and SDK tests](https://github.com/erhenius/OP-1F-MatriXY/actions/runs/49173664390) passed. Playback, peak CPU use and display performance still need a check on a physical Field.

![Three pins route saw to pitch, envelope to cutoff and LFO to crush](docs/terrain.png)

On a synth sound, hold **Shift + T1** and select **matrixy**. Open **T1**. Try **glass bell** or **chaos garden** from the matrixy folder in the sound browser.

| Knob | Turn | Hold Shift and turn |
| --- | --- | --- |
| Blue | Pin 1 destination | Pin 2 destination |
| Ochre | Pin 1 source | Pin 2 source |
| Grey | Tilt | Pin 3 destination |
| Orange | Snap | Pin 3 source |

![The Shift view shows the source rows and destination columns at 480 × 224](docs/shift.png)

The peaks show each route’s contribution for the most recent voice. A slow modulation source moves its peak. Fast audio sources show their routing depth. Hold **Shift** to see the matrix from above. Both images come from the Field drawing code running on a host.

## Installation

Use the [Open-Field installer](https://lap0573.github.io/open-field/), select **+ add your own** and choose **matrixy.pack**. Follow the installer’s instructions for your device. This repository contains the synth and its twelve sounds. It contains no OS image.

## Pack verification

The checked-in pack comes from the Windows BF707 job on [a21fe0c](https://github.com/erhenius/OP-1F-MatriXY/commit/a21fe0cb87f6b282d19947ad6ea569a64a5af2a1). The optional Linux build uses a different compiler.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| matrixy.pack | 22,260 | `03ea4068b1d77150881341799d53c97206555358dad01ca8f887419f09e25be5` |

## Credits

The sound engine and patches come from [matriXY for OP-XY](https://github.com/erhenius/matrixy/tree/e1ad5cfa96ec1a26ba111aa259cfe857d22ab503) by frankoooooooo. This port uses the [Open-Field synth API](https://github.com/LaP0573/open-field/blob/4c3f408cb63a356295971354ff3aa857a8bae1c3/docs/level-9.md), native Field controls, envelopes and preset storage. [MIT license](LICENSE).
