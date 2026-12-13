// Liminal Operator matriXY for Open-Field. Uses the public level 10 card API.
#ifdef MX_TEST
#include "../tests/host.h"
#else
#include "build_r6e_card.h"
#endif
#include "engine.h"

extern "C" const Op1fCard op1f_card_matrixy OP1F_NAMED("op1f_card_matrixy");
extern "C" void mx_render(const Op1fVoiceBlock*) OP1F_NAMED("mx_render");
extern "C" void mx_reset(unsigned, unsigned, void*) OP1F_NAMED("mx_reset");
extern "C" void mx_shown(unsigned, unsigned) OP1F_NAMED("mx_shown");
extern "C" void mx_frame(const Op1fFrame*) OP1F_NAMED("mx_frame");

namespace matrixy {
struct FieldVoice {
    Voice core;
    u32 serial, active;
    u32 step[64];
    i32 history[5];
    i32 samples[64];
};
static_assert(sizeof(FieldVoice) <= 2560, "increase recipe voice_bytes");

// Single audio writer. Each visible voice publishes at most once per display
// request. The display checks the sequence twice, and never waits on the writer.
struct Meter {
    volatile u32 stamp, serial, pins[3], values[4], depth;
};
static Meter meters[6];
static volatile u32 request;
static u32 nextSerial = 1;

static inline void publish(FieldVoice& v, unsigned slot, unsigned index) {
    u32 ticket = request;
    if (!ticket || (ticket & 7) != slot || index >= 6) return;
    Meter& m = meters[index];
    if (m.stamp == ticket && m.serial == v.serial) return;
    m.stamp = 0;
    m.serial = v.serial;
    for (unsigned i = 0; i < 3; ++i) {
        const Pin& p = v.core.pins[i];
        m.pins[i] = p.x | (p.y << 4) | ((unsigned)p.fade << 8);
    }
    for (unsigned i = 0; i < 4; ++i) m.values[i] = (u32)v.core.src[lfo+i];
    m.depth = (u32)v.core.depth;
    m.stamp = ticket;
}

// Half-band interpolation. Each even sample is the original delayed three
// samples. The six-tap midpoint branch has unity DC gain. Its absolute tap
// sum is 50576, so half-scale Q15 input fits a signed 32-bit accumulator.
static void expand(FieldVoice& v, int* out) {
    i32 a=v.history[0], b=v.history[1], c=v.history[2], d=v.history[3], e=v.history[4];
    for (u32 k=0; k<64; ++k) {
        i32 f=v.samples[k] >> 15;
        out[2*k]=c*32768;
        out[2*k+1]=(a+f)*802 - (b+e)*4452 + (c+d)*20034;
        a=b; b=c; c=d; d=e; e=f;
    }
    v.history[0]=a; v.history[1]=b; v.history[2]=c; v.history[3]=d; v.history[4]=e;
}

static void silence(int* out, u32 n) {
    for (u32 i=0; i<n; ++i) out[i]=0;
}
static void process(const Op1fVoiceBlock& now) {
    if (!now.out) return;
    if (now.bytes < 52 || now.rate!=88200 || now.frames!=128 || !now.state || !now.values) {
        silence(now.out, now.frames < 128 ? now.frames : 128);
        return;
    }
    FieldVoice& v=*static_cast<FieldVoice*>(now.state);
    if (now.events & OP1F_VOICE_FRESH) v.active=0;
    Shared shared;
    if (now.events & OP1F_VOICE_BEGINS) {
        if (!v.active) {
            initialize(v.core,shared,now.voice+1);
            for (u32 i=0; i<5; ++i) v.history[i]=0;
        } else start(v.core,shared,now.voice+1);
        v.serial=++nextSerial;
        v.active=1;
    }
    // The host applies velocity and ADSR, including releases after VOICE_ENDS.
    if (!v.active) { silence(now.out,128); return; }
    i32 params[8];
    for (u32 i=0; i<8; ++i) params[i]=clamp(now.values[i],0,32767)*65536;
    const u32 step=now.step>0x3fff8000u ? clip : now.step*2u;
    for (u32 i=0; i<64; ++i) v.step[i]=step;
    render(v.core,shared,now.voice+1,v.samples,params,v.step);
    expand(v,now.out);
    publish(v,now.slot,now.voice);
}
}

extern "C" void mx_render(const Op1fVoiceBlock* now) {
    if (now) matrixy::process(*now);
}
extern "C" void mx_reset(unsigned, unsigned, void* state) {
    if (state) static_cast<matrixy::FieldVoice*>(state)->active=0;
}

#include "screen.h"
