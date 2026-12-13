// Compare the entire original signal path before the final rate conversion.
#include <cassert>
#include <cstdio>
#include <random>
#define matrixy original
#include <engine.cpp>
#undef matrixy
#include "../src/engine.h"
int main() {
    std::mt19937 rand(541);
    matrixy::Voice next={}; original::Voice ref={};
    matrixy::Shared a; original::Shared b;
    int x[64], y[64], p[8]; unsigned step[64];
    for (unsigned n=0;n<20000;++n) {
        if (n%400==0) {
            matrixy::initialize(next,a,n+1);
            original::initialize(ref,b,n+1);
        } else if (n%137==0) {
            matrixy::start(next,a,1);
            original::start(ref,b,1);
        }
        if (n%23==0 || n%400==0) {
            for (auto& v:p) v=static_cast<int>(rand()&0x7fffffffu);
            p[3]=0;
        }
        unsigned start=1000000+rand()%160000000;
        for (auto& v:step) { v=start; start+=1234; }
        matrixy::render(next,a,1,x,p,step);
        original::render(ref,b,1,y,p,step);
        for(unsigned j=0;j<64;++j) {
            if(x[j]!=y[j]) {std::printf("Mismatch in block %u frame %u: %d / %d\n",n,j,x[j],y[j]);return 1;}
        }
    }
    std::puts("PASS 1,280,000 identical samples before interpolation against the OP-XY core");
}
