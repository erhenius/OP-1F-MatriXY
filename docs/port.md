# Port notes

## Signal path

The reference is [erhenius/matrixy at e1ad5cf](https://github.com/erhenius/matrixy/tree/e1ad5cfa96ec1a26ba111aa259cfe857d22ab503). The fixed-point oscillators, routing, modulation, filter, wavefolder, crusher, DC blocker and Snap latch live in [engine.h](../src/engine.h). The port moves scratch arrays into each voice, replaces compiler runtime arithmetic helpers and uses the Field’s eight native parameters. All eleven named patches keep their eight original values. Init comes from the original defaults. The Field supplies its own amp envelope, velocity, pan and mix.

The adapter renders 64 frames at 44.1 kHz per voice. It doubles the incoming phase increment and uses a six-tap half-band interpolator to return the required 128 mono frames at 88.2 kHz. Even output samples reproduce the core after three core samples of delay, about 68 microseconds. The Field supplies one pitch value per block. The core comparison stops before interpolation and native envelope processing.

## Screen cost

T1 uses the public stand-in page and RGB565 paint primitives. The audio callback supplies a short snapshot on request with no drawing or allocation. The newest voice on the visible slot supplies the reading. The model samples at 50 ms intervals and immediately on view changes. Coordinates and colours are rebuilt on change. Open-Field clears the canvas, so the display callback replays the cached lines each frame.

A fixed mesh and up to four contours per pin need at most 436 cached segments. Text, focus circles and markers use separate calls. Define MX_WIRE_ONLY to omit contours for a timing comparison. Hiding T1 stops display requests. A voice uses 2,424 bytes of the 2,560 reserved for each of the six slots. The recipe declares 40,000 cycles per voice as a provisional ceiling. Actual peak load and frame rate need hardware measurements.

## Build the pack

Use Python 3.12. Clone [Open-Field](https://github.com/LaP0573/open-field) beside this repository and use the checkout below. The Open-XY checkout provides build tools. Keep it inside Open-Field. These commands produce a pack without an OS file.

```sh
git clone https://github.com/LaP0573/open-field ../open-field
git -C ../open-field checkout --detach 4c3f408cb63a356295971354ff3aa857a8bae1c3
git clone https://github.com/etcetc000/open-xy ../open-field/open-xy
git -C ../open-field/open-xy checkout --detach f10f6bdc397b2766bb02ee68041687fcc478bdd1
python3.12 ../open-field/open-xy/sdk.py toolchain fetch
python3.12 -IB build.py --open-field ../open-field --out build/matrixy.pack
```

The standard compiler is distributed for macOS and Windows. See the [upstream instructions](https://github.com/LaP0573/open-field/blob/4c3f408cb63a356295971354ff3aa857a8bae1c3/docs/build.md). The script generates the card from the recipe and presets in a temporary directory, checks the base 76 digest, resolves the pack imports, verifies N2 relocation against a second link and runs the upstream pack checker.

The initial Linux test build used ADI 2014R1-RC2 GCC 4.3.5 in open-xy/local/toolchain with Open-XY at 1059d7ae510f6615bb988b99433f5817a9c36d83. Use `--legacy-adi` only with that compiler. It lacks the standard BF707 options. This path substitutes one equivalent unsigned constant in a temporary header for an enum the older compiler cannot parse. The original SDK and its ABI checks stay intact. Different compiler versions can produce different pack bytes.

## Host regression

Use a Linux C++ compiler with C++20, UBSan and 32-bit syntax support. The reference comparison needs the original machine. Omit `--reference` for standalone tests.

```sh
git clone https://github.com/erhenius/matrixy ../matrixy
git -C ../matrixy checkout --detach e1ad5cfa96ec1a26ba111aa259cfe857d22ab503
python3.12 -IB tests/run.py --open-field ../open-field --reference ../matrixy --preview build/screens
```

The tests cover all 64 cells at three Tilt settings, decay, retriggering, Snap, stacked routes, fresh voices, pitch, release, output bounds, all presets, 2,400 randomized six-voice blocks, both views and the screen cache. The reference run compares 1,280,000 samples before interpolation. The host uses Open-Field’s paint implementation with a test canvas. Preview files are 480 × 224 PPM images.

## First check on a Field

1. Record OS, Open-Field base, other packs and USB audio state. Select matrixy with Shift + T1. Check init, all twelve sounds and a saved patch after reload.
2. Hold a note. Move all three pins with Snap at zero, then near a second. Listen for glitches during a sweep. Check the pending circle, the numbered pins and the Shift labels.
3. Play chords in chaos garden and broken radio. Sweep Tilt while switching between T1 and another page. Listen for dropouts, stuck notes or an engine shutdown.
4. Compare peak and average voice cycles and overruns with T1 open and closed. Repeat with USB audio active. Use the same patch and notes for both runs. Check six-voice behavior before making a CPU or polyphony claim.
