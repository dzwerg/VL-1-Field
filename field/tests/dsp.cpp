// SPDX-License-Identifier: MIT
#include "dsp.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <ctime>

using namespace vl;
static unsigned mix;
static int buf[128];

static void checkEnvelope() {
    for (int j=0;j<10;++j) {
        int d[] = {3,j,j,j,9,j,0,0};
        Envelope e = {};
        e.down(d);
        for (int i=0;i<200;++i) e.tick(d);
        // Decay 1 can drop two steps on its last tick before sustain.
        assert(e.stage==Hold && e.level==(j==1 ? 1 : holdLevel[j]));
        e.up();
        for (int i=0;i<240;++i) if (e.stage!=Idle) e.tick(d);
        assert(e.stage==Idle);
        d[DECAY] = 0;
        d[TIME] = j;
        e.down(d);
        for (int i=0;i<680;++i) if (e.stage!=Idle) e.tick(d);
        assert(e.stage==(j==9 ? Hold : Idle));
    }
    int d[] = {0,9,0,9,9,1,0,0};
    Envelope e = {};
    e.down(d);
    e.up();
    assert(e.stage==Rise);
    for (int n=0;n<25;++n) e.tick(d);
    assert(e.stage==Tail);
}

static void sweep(int* d) {
    Voice voice = {};
    int extra[] = {0,0,4,80};
    voice.begin(d,electroTicks[13]);
    bool audible = false;
    for (int i=0;i<1024;++i) {
        if (i==650) voice.env.up();
        voice.render(buf,d,extra,21426141);
        for (int x : buf) {
            assert(x>=-1800000000 && x<=1800000000);
            audible |= x!=0;
        }
    }
    assert(audible);
}

static void checkExtras() {
    int d[] = {3,0,0,9,9,2,0,0};
    int extra[] = {0,0,4,0};
    Voice v = {};
    v.begin(d,electroTicks[13]);
    v.render(buf,d,extra,10000000);
    assert(v.phase==1280000000u);
    for (int x : buf) assert(x==0);
    extra[GAIN] = 100;
    for (int i=0;i<8;++i) v.render(buf,d,extra,10000000);
    assert(*std::max_element(buf,buf+128)!=0);
    for (int octave=-1;octave<=1;++octave) {
        extra[OCTAVE] = octave;
        unsigned prev = 0;
        for (int cents=-50;cents<=50;++cents) {
            extra[CENTS] = cents;
            v.reset();
            v.begin(d,electroTicks[13]);
            v.render(buf,d,extra,10000000);
            assert(v.phase>prev);
            if (!cents) assert(v.phase==(640000000u<<(octave+1)));
            prev = v.phase;
        }
    }
    d[WAVE] = 9;
    for (int tempo=-9;tempo<=9;++tempo) {
        extra[TEMPO] = tempo;
        int period = electroTicks[tempo+9];
        v.reset();
        v.begin(d,period);
        int blocks = 0;
        while (!v.half && blocks<18) { v.render(buf,d,extra,21426141); ++blocks; }
        assert(v.half && blocks == 1+((period>>3)>>15));
    }
}

static void checkPianoEdges() {
    // Continuous note across every harmonic-bank boundary, plus phase
    // wrap and both octave extremes with tuning and LFOs enabled.
    Voice v = {};
    int d[] = {0,0,0,9,9,4,0,0};
    int extra[] = {0,0,4,100};
    v.begin(d,electroTicks[13]);
    for (unsigned band=2; band<=64; ++band) {
        for (int delta=-1; delta<=1; ++delta) {
            unsigned step = (band << 24) + delta;
            v.phase = 0xffffffffu;
            v.render(buf,d,extra,step);
            assert(v.phase==0xffffffffu+128u*step);
            assert(v.cap>=0 && v.cap<(1<<23));
        }
    }
    for (int instrument : {0,7}) {
        d[WAVE] = instrument;
        d[VIBRATO] = d[TREMOLO] = 9;
        for (int octave=-1; octave<=1; ++octave) {
            extra[OCTAVE] = octave;
            for (int cents : {-50,50}) {
                extra[CENTS] = cents;
                for (int i=0; i<512; ++i) {
                    v.render(buf,d,extra,610832681u);
                    assert(v.cap>=0 && v.cap<(1<<23));
                    for (int x : buf) assert(x>-1800000000 && x<1800000000);
                }
            }
        }
    }
}

static void stress() {
    Voice voices[6] = {};
    unsigned seed = 12;
    auto next = [&]() { seed = seed*1664525u+1013904223u; return seed>>16; };
    for (int n=0;n<20000;++n) {
        int d[8];
        for (int& v : d) v = next()%10;
        int extra[] = {int(next()%3)-1,int(next()%101)-50,int(next()%19)-9,int(next()%101)};
        for (auto& v : voices) {
            if (n%47==0) v.begin(d,electroTicks[extra[TEMPO]+9]);
            if (n%47==39) v.env.up();
            v.render(buf,d,extra,next()*9000u);
            assert(v.env.level>=0 && v.env.level<=15);
            assert(v.cap>=0 && v.cap < (1<<23));
            mix ^= unsigned(buf[42]);
        }
    }
}

static void benchmark(int count, bool active, bool piano=false) {
    const int blocks = 50000;
    static long long times[blocks];
    Voice voices[6] = {};
    int d[] = {9,0,0,9,9,5,9,1};
    int extra[] = {1,35,9,100};
    if (piano) {
        d[WAVE] = d[VIBRATO] = d[TREMOLO] = 0;
        extra[OCTAVE] = extra[CENTS] = 0;
    }
    const unsigned startStep = piano ? 500000000u : 10500000u;
    if (active) for (auto& v : voices) v.begin(d,electroTicks[18]);
    auto start = std::clock();
    for (int j=0;j<blocks;++j) {
        auto a = std::chrono::steady_clock::now();
        for (int i=0;i<count;++i) {
            voices[i].render(buf,d,extra,startStep+i*2500000u);
            mix ^= unsigned(buf[j&127]);
        }
        times[j] = std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::steady_clock::now()-a).count();
    }
    double cpu = 1e9*(std::clock()-start)/CLOCKS_PER_SEC/blocks;
    std::sort(times,times+blocks);
    std::printf("%d %s cpu ns/voice %.1f ns/block %.1f wall p50 %lld p99 %lld max %lld\n",
        count,piano ? "piano" : active ? "electro3" : "idle",cpu/count,cpu,times[blocks/2],times[blocks*99/100],times[blocks-1]);
}

int main(int argc, char** argv) {
    checkEnvelope();
    checkExtras();
    checkPianoEdges();
    for (int i=0;i<8;++i) for (int j=0;j<10;++j) {
        int d[] = {3,2,2,8,9,3,2,4};
        d[i]=j;
        sweep(d);
    }
    for (int n=1;n<argc;++n) {
        int d[8];
        for (int j=0;j<8;++j) {
            d[j]=argv[n][j]-'0';
            if (n<=6) assert(d[j]==factory[(n-1)*8+j]);
        }
        if (n!=6) sweep(d);
    }
    stress();
    benchmark(1,false);
    benchmark(1,true);
    benchmark(6,true);
    benchmark(1,true,true);
    benchmark(6,true,true);
    std::printf("mix %u\n",mix);
}
