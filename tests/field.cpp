#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <random>
#define MX_TEST
#include "../src/matrixy.cpp"
#include "presets.h"
using namespace matrixy;

const Op1fCard op1f_card_matrixy={};
static unsigned short canvas[480*256];
static int k[8];
extern "C" unsigned op1f_cards_calling() {return 1;}
extern "C" void* op1f_cards_canvas() {return canvas;}
extern "C" void op1f_paint_take(unsigned,unsigned*,unsigned*);
int op1f_page_stand_in(const Op1fCard* c,unsigned ask,void*) {
    assert(c==&op1f_card_matrixy && !ask); return 1;
}
int op1f_param_get(const Op1fCard*,unsigned,unsigned,unsigned i,int* v) {
    assert(i<8);*v=k[i];return 0;
}
int op1f_param_heard(const Op1fCard* c,unsigned a,unsigned s,unsigned i,int* v) {
    return op1f_param_get(c,a,s,i,v);
}
static Op1fFrame ctx={40,0,0,0,0,0,0,&op1f_card_matrixy,0,canvas};
static void screen(bool shift,unsigned dt=51) {
    std::memset(canvas,0,sizeof canvas);
    ctx.ms+=dt;ctx.shift=shift;++ctx.frame;
    mx_frame(&ctx);
    unsigned n,bad;
    op1f_paint_take(0,&n,&bad);
    assert(!bad && n<800);
    for (unsigned x=0;x<480;++x)
        for (unsigned y=224;y<256;++y) assert(!canvas[256*x+y]);
}
static void save(const char* name) {
    auto f=std::fopen(name,"wb"); assert(f);
    std::fprintf(f,"P6\n480 224\n255\n");
    for (int y=0;y<224;++y) for (int x=0;x<480;++x) {
        unsigned q=canvas[(479-x)*256+y];
        std::fputc((q>>11)*255/31,f);std::fputc(((q>>5)&63)*255/63,f);std::fputc((q&31)*255/31,f);
    }
    std::fclose(f);
}
struct Guard {
    unsigned pad[8]; FieldVoice s; unsigned end;
    int data[130]; Op1fVoiceBlock b;
    explicit Guard(unsigned i=0): s{}, end(0x7142904f) {
        b={52,0,i,128,88200,data+1,k,21426141u,0x6f000000,0,0,0,&s};
        data[0]=42; data[129]=43;
    }
    void run(unsigned events=0) {
        b.events=events;
        std::fill(data+1,data+129,0x7fffffff);
        mx_render(&b);
        assert(data[0]==42 && data[129]==43 && end==0x7142904f);
        for (int j=1;j<=128;++j) assert(std::abs((long long)data[j])<=1657270000LL);
    }
};
static int pos(int i) {return (2*i+1)*32768/18;}
int main() {
    Guard v;
    std::copy(bank[0],bank[0]+8,k);
    v.run(OP1F_VOICE_FRESH);
    for (int i=1;i<=128;++i) assert(!v.data[i]);
    v.run(OP1F_VOICE_BEGINS);
    int crossings=0,previous=0;
    for (int block=0;block<689;++block) {
        v.run();
        for(int i=1;i<=128;++i) {
            crossings+=previous<0 && v.data[i]>=0;previous=v.data[i];
        }
    }
    assert(crossings>=439 && crossings<=441);
    std::printf("A4 zero crossings %d in 88192 frames. Voice %zu bytes.\n",crossings,sizeof(FieldVoice));
    v.run(OP1F_VOICE_ENDS);assert(v.s.active);
    mx_reset(0,0,&v.s);v.run();assert(!v.s.active);
    for (const auto& patch : bank) {
        std::copy(patch,patch+8,k);
        double energy=0;
        for(int b=0;b<300;++b) {
            v.run(b==0?5:0);
            for (int j=1;j<=128;++j) energy+=std::abs((double)v.data[j]);
        }
        assert(energy>1e8);
    }
    std::puts("PASS 12 presets, format, bounds, fresh voice, release and reset");
    mx_shown(0,1);screen(false);
    int demo[]={pos(2),pos(2),13926,13107,pos(4),pos(6),pos(7),pos(5)};
    std::copy(demo,demo+8,k);
    v.b.step=3575025; v.run(5);
    for (int b=1;b<=10;++b) {
        for(int j=0;j<35;++j) v.run();
        screen(false);
        if(b==2) save("attack.ppm");
    }
    assert(ui::view.model.live && ui::view.model.m[0].height==37);
    save("terrain.ppm");
    for (int j=0;j<35;++j) v.run();
    screen(true);save("shift.ppm");
    for (int j=0;j<35;++j) v.run();
    screen(false);
    unsigned last=request;screen(false,15);assert(last==request);
    k[0]=pos(5);
    for (int j=0;j<40;++j) v.run();
    screen(false);
    assert(ui::view.model.m[0].moving() && ui::view.model.m[0].x==2);
    for(int h=0;h<12;++h) {
        for(int j=0;j<35;++j) v.run();
        screen(false);
    }
    assert(!ui::view.model.m[0].moving() && ui::view.model.m[0].x==5);
    mx_shown(0,0); screen(false); assert(!request && !ui::view.valid);
    mx_shown(0,3); screen(false); assert(!request);
    mx_shown(0,1);screen(false);
    std::mt19937 prng(42);
    Guard voices[6];
    for (int i=0;i<6;++i) voices[i].b.voice=i;
    int peak=0;
    for(int iter=0;iter<2400;++iter) {
        for(int& value:k) value=prng()&32767;
        for(int i=0;i<6;++i) {
            auto& g=voices[i];
            g.b.step=(prng()&0x3fffffffU)+1;
            g.run(iter==0?5:iter%11==0?1:0);
        }
        screen(iter%4==0);
        assert(ui::view.count<=436);
        if (!ctx.shift) for(int i=0;i<3;++i) {
            if (!ui::view.model.m[i].on()) continue;
            const auto& p=ui::view.pin[i];
            assert(p.y-12>43 && p.y+12<203 && p.x>=12 && p.x<468);
        }
        assert(ui::view.model.live);
        for(int i=0;i<3;++i) {
            const auto& pin=voices[5].s.core.pins[i];
            assert(ui::view.model.m[i].x==(int)pin.x && ui::view.model.m[i].y==(int)pin.y);
        }
        peak=std::max(peak,(int)ui::view.count);
    }
    std::printf("PASS newest voice, screen, pending Snap, Shift, bounded geometry (%d segments max observed), 2400 six-voice blocks\n",peak);
}
