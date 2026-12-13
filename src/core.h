#pragma once
// OP-XY matriXY voice and scratch storage, adapted under the MIT license.

namespace matrixy {
typedef int i32;
typedef unsigned u32;
typedef short i16;
const unsigned block_frames = 64;
typedef int* Output;
typedef const int* Parameters;
typedef const unsigned* Pitch;

// One patch cable. Positions are enum indices: 0 is off, 1..8 a column or row.
// A settled move crossfades from the previous route to the new one.
struct Pin {
    u32 x, y;    // the route fading in (or playing)
    u32 px, py;  // the route fading out
    u32 wx, wy;  // where the knobs are now
    i32 still;   // blocks the knobs have held
    i32 fade;    // Q15 weight of x, y; px, py get the rest
};

// A pin's route as heard this block: either its current or its fading route.
// Modulators ramp from `from` by `delta` across the block.
struct Route { u32 s, d; i32 gain, amount, from, delta; };
// One column's modulation for a block: a ramp from all its modulators plus
// up to six audio rows.
struct Lane { i32 from, delta; u32 count; u32 s[6]; i32 amount[6]; };
struct Voice {
    Route routes[6];
    Lane lanes[8];
    Pin pins[3];
    u32 sine, saw, sub, lfo, hold, noise;
    i32 src[8];       // latest value of each source row, Q15
    i32 previous[4];  // modulator rows at the last block, for per-sample ramps
    i32 hold_target, env, bounce, bounce_height, bounce_gap, bounce_wait;
    i32 pitch_scale, previous_pitch_scale;  // Q16 pitch multiplier from modulators
    i32 low, band, crushed, crush_phase, dc_in, dc_out;
    i32 depth, last_sine;
    u32 fresh;
    // Block scratch: each audio row's samples and the pitch steps. Kept here,
    // not on the stack, which the audio thread keeps small.
    i16 bus[4][64];
    u32 steps[64], tuned[64];
};
// Voices share nothing.
struct Shared {};
}
