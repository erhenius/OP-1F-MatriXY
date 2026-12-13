# matriXY

Three pins connect eight sources to eight destinations. A pin’s row picks what you hear or use as modulation. Its column picks where that signal goes.

![A saw modulates pitch, an envelope closes the filter and an LFO moves the crusher](docs/terrain.png)

## Start playing

`shift` + `T1`

On a synth sound, choose **matrixy**. Open **T1**. Start with **init** in the matrixy sound folder. Play a note. You should hear a sine wave.

- `blue` turns X1 to choose the destination of pin 1.
- `ochre` turns Y1 to choose its source.
- `grey` sets Tilt.
- `orange` sets Snap.

Turn either coordinate fully left to switch that pin off. With no pins, you still hear a sine.

## Add two more pins

Hold `shift`

![The top row names the destinations. Sources are on the left](docs/shift.png)

- `blue` sets the destination of pin 2.
- `ochre` sets the source of pin 2.
- `grey` sets the destination of pin 3.
- `orange` sets the source of pin 3.

The white pin is in focus. Release Shift to see all three connections below the terrain.

## Try a moving filter

1. Load **init**. Set X1 to **out** and Y1 to **saw**.
2. Hold `shift`. Turn `blue` to **cut** and `ochre` to **lfo**.
3. Release Shift. Hold a low note and turn `grey` slowly. Listen for changes in the saw pitch, filter speed and sweep depth.
4. Hold `shift` and change Y2 to **env**. Play the note again. The filter now sweeps once for each note.

## Read the terrain

![The envelope peak near the start of the note](docs/attack.png)

Pin 1 is blue, pin 2 ochre and pin 3 orange. The last note to start supplies the live reading. Slow sources move the peaks. Oscillators and noise show the depth of the route. Up to four contour lines show its strength in steps of 20 percent.

When no note sounds, the hills show the patch at its current Tilt. The height is a guide to each connection. Other pins can also affect the same destination.

## Tilt and Snap

**Tilt** selects one of 20 ratios from 1:4 to 9:1. The sine follows the key. The saw follows the ratio with a slight detune. The square sits one octave below the saw. Higher ratios also speed up the modulators and increase depth.

**Snap** lets you move across cells without hearing every connection. It ranges from immediate to about one second. A hollow circle marks a pending move to another cell. Hold the controls still and the route crossfades over about 90 ms. New notes use the new position immediately.

## Sources

- **sine** plays the note.
- **saw** and **sqr** follow Tilt.
- **nois** makes white noise.
- **lfo** produces a triangle wave.
- **env** decays once per note.
- **s+h** gives smoothed random steps.
- **bnce** produces shorter, quieter bounces.

## Destinations

- **out** mixes audio or modulates volume.
- **ptch** bends pitch or applies audio-rate FM to the sine.
- **fold** folds the sine wave.
- **cut** moves the low-pass cutoff.
- **res** changes filter resonance.
- **ring** multiplies signals for ring modulation.
- **crsh** lowers sample rate and bit depth.
- **rate** changes the speed of the modulation sources.

## Twelve sounds

Start with **init**, **kick drum**, **noise snare**, **pew pew** or **bouncing ball**. For sustained notes try **glass bell**, **wobble bass**, **slow drone** or **growl**. For rougher textures try **broken radio**, **chaos garden** and **chiptune**.
