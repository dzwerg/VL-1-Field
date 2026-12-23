// SPDX-License-Identifier: MIT
// Link the generated card, actual engine callbacks and the SDK sequencer
// and painter. Only the hardware, input dispatch and knob storage are mocked.
#include <cassert>
#include "build_r6_seq.cpp"
extern "C" volatile u32 op1f_usage_seq[256];
volatile u32 op1f_usage_seq[256];
#include "seq_sim_r5.h"

extern "C" const Op1fCard op1f_card_dzvl1;
extern "C" const unsigned op1f_level_10 = 1, op1f_more_1 = 1;
static const Op1fCard& pack = op1f_card_dzvl1;
static const Op1fEngine& engine = *static_cast<const Op1fEngine*>(pack.asks[0].what);
static const Op1fSequencer& keys = *static_cast<const Op1fSequencer*>(pack.asks[1].what);
static const Op1fNotes& rec = *static_cast<const Op1fNotes*>(pack.asks[2].what);
static unsigned short screen[480*256];
static bool masked;
extern "C" unsigned op1f_mask() { assert(!masked); masked=true; return 0; }
extern "C" void op1f_unmask(unsigned) { assert(masked); masked=false; }
extern "C" unsigned op1f_cards_calling() { return 1; }
extern "C" void* op1f_cards_canvas() { return screen; }
extern "C" int op1f_page_stand_in(const Op1fCard*,unsigned,void*) { return 1; }
static int values[12] = {0,0,4,5,3,2,0,0,0,0,4,80};
extern "C" int op1f_param_get(const Op1fCard*,unsigned,unsigned,unsigned i,int* v) { *v=values[i]; return 0; }
extern "C" int op1f_param_heard(const Op1fCard*,unsigned,unsigned,unsigned i,int* v) { *v=values[i]; return 0; }
extern "C" int op1f_param_set(const Op1fCard*,unsigned,unsigned,unsigned i,int v) { values[i]=v; return 0; }
extern "C" int op1f_more_get(const Op1fCard*,unsigned,unsigned,unsigned i,int* v) { *v=values[8+i]; return 0; }
extern "C" int op1f_more_heard(const Op1fCard*,unsigned,unsigned,unsigned i,int* v) { *v=values[8+i]; return 0; }
extern "C" int op1f_more_set(const Op1fCard*,unsigned,unsigned,unsigned i,int v) { values[8+i]=v; return 0; }

static void picture(const char* name, unsigned mode=0) {
    Op1fFrame f = {};
    f.bytes=sizeof(f); f.page=&pack; f.canvas=screen; f.mode=mode;
    pack.frame(&f);
    FILE* file=fopen(name,"wb");
    assert(file);
    fprintf(file,"P6\n480 224\n255\n");
    for (int y=0;y<224;++y) for (int x=0;x<480;++x) {
        unsigned rgb=screen[(479-x)*256+y];
        fputc((rgb>>11)*255/31,file);
        fputc(((rgb>>5)&63)*255/63,file);
        fputc((rgb&31)*255/31,file);
    }
    fclose(file);
}

static int press(unsigned key, unsigned what=OP1F_DOWN, unsigned mode=0, unsigned mine=1) {
    Op1fInput e={};
    e.bytes=sizeof(e); e.key=key; e.what=what; e.mode=mode; e.mine=mine;
    e.thread=key<13 || key>53 ? OP1F_KEY_THREAD : 0;
    Op1fCallKept kept;
    op1f_cards_call_in(OP1F_CALL_INPUT,0,&kept);
    int took=pack.input(&e);
    op1f_cards_call_out(OP1F_CALL_INPUT,&kept);
    assert(!masked);
    return took;
}
static void hear(unsigned pitch, unsigned velocity=0, unsigned host=0) {
    Op1fNote n={24,velocity?1u:0u,host,pitch,velocity,0};
    rec.note(&n);
}
static void expect(const char* events) {
    std::string got=sim_seq_played();
    if (got!=events) fprintf(stderr,"Wanted [%s], got [%s]\n",events,got.c_str());
    assert(events==got && !masked && !refused[0]);
}
static void pulses(int n) { while(n-->0) sim_seq_pulse(); }

int main() {
    assert(pack.ask_count==3 && pack.version==3 && keys.head.flags==3);
    int seq=sim_seq_add(&pack,1);
    engine.head.shown(0,OP1F_SHOWN_UP);
    picture("build/off.ppm");
    assert(!press(33) && !press(34) && !press(35));
    sim_seq_choose(0,seq);
    assert(!press(10) && !press(11) && !press(33,OP1F_DOWN_SHIFT));
    assert(press(33));
    assert(!sim_seq_key(7,93,1)); // native instrument receives the key
    hear(32,90,1); hear(128,70); hear(0,140);
    pulses(2); hear(60,93); pulses(3); hear(60);
    pulses(2); hear(67,110); pulses(4);
    picture("build/rec.ppm");
    assert(press(35)); // held final note ends at STOP
    picture("build/stop.ppm");
    assert(press(34) && keys.playing(0) && !press(10));
    pulses(2); expect("");
    pulses(1); expect("+60/93");
    pulses(2); expect("");
    pulses(1); expect("-60");
    pulses(2); expect("+67/110");
    picture("build/play.ppm");
    pulses(3); expect("");
    pulses(1); expect("-67");
    pulses(2); expect("+60/93");
    assert(press(35)); expect("-60");
    assert(!keys.playing(0) && press(10)); expect("+60/93");
    picture("build/key.ppm");
    pulses(120); expect("");
    assert(press(10)); expect(""); // duplicate down
    assert(press(11)); expect("-60 +67/110");
    press(10,OP1F_UP); expect("");
    press(11,OP1F_UP); expect("-67");
    assert(press(11)); expect("+60/93"); // wrap
    press(11,OP1F_UP); expect("-60");
    assert(press(10)); expect("+67/110");
    assert(!press(4)); expect("-67"); // leave via Tape
    engine.head.shown(0,0);
    press(10,OP1F_UP,2,0);
    keys.head.shown(0,OP1F_SHOWN_UP);
    picture("build/seq.ppm",7);
    for (unsigned key : {10,11,33,34,35}) assert(!press(key,OP1F_DOWN,7));
    keys.head.shown(0,0);
    engine.head.shown(0,OP1F_SHOWN_UP);
    for (unsigned key : {10,11,33,34,35}) {
        for (unsigned mode : {1,2,3,7}) assert(!press(key,OP1F_DOWN,mode));
        assert(!press(key,OP1F_DOWN,0,0));
    }
    assert(press(10)); expect("+60/93");
    engine.head.shown(1,OP1F_SHOWN_UP);
    pulses(1); expect("-60");
    assert(press(10)); expect("+60/93");
    engine.head.shown(1,OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    pulses(1); expect("-60");
    assert(!press(34));
    engine.head.shown(0,OP1F_SHOWN_UP);
    assert(press(33));
    hear(0,1); hear(127,127); pulses(1); hear(127);
    pulses(1); hear(0); pulses(1); assert(press(34));
    pulses(1); expect("+0/1 +127/127");
    pulses(1); expect("-127");
    pulses(1); expect("-0");
    pulses(1); expect("+0/1 +127/127");
    sim_seq_stop(); expect("-0 -127");
    assert(!press(33) && !press(10));
    sim_seq_choose(0,seq);
    assert(press(33));
    for (unsigned i=0;i<101;++i) { hear(i,99); hear(i); pulses(1); }
    for (unsigned i=0;i<101;++i) {
        assert(press(11)); assert(press(11,OP1F_UP));
        auto note=std::to_string(i%100);
        expect(("+"+note+"/99 -"+note).c_str());
    }
    assert(press(33)); assert(press(35)); assert(!press(11));
    assert(press(34)); pulses(30); expect("");
    puts("Generated card, SDK sequencer, transport, 100-note memory and LCD OK");
}
