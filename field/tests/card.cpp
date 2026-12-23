// SPDX-License-Identifier: MIT
// Linux i386 harness. Link the actual callbacks and the SDK's persistence
// implementation with the mock hooks that OP1F_HOST requires.
#include "build_r6e_card.h"
#include "build_r5_base.h"
#include "dsp.h"

static unsigned mock_mask_off() { return 0; }
static void mock_mask_on(unsigned) {}
static unsigned mock_cycles() { return 1; }
static int (*mock_keeps_more_set)(unsigned,const char*);
static void (*mock_lfo_more_frame)();
static int (*mock_lfo_more_fits_now)(unsigned,unsigned);
Op1fCards2 op1f_cards_2;
extern "C" void op1f_cards_lists() {}
extern "C" int op1f_cards_verdict(unsigned) { return 0; }
extern "C" unsigned op1f_cards_calling() { return 1; }
extern "C" int op1f_cards_inside(const Op1fCard*) { return 0; }
extern "C" void op1f_log(int,const char*,int,const char*,...) {}
#include "build_b64_more.cpp"

static Op1fEngineMore table;
static const Op1fAsk ask = {8,sizeof(table),&table};
static const Op1fParam extra[] = {
    {"octave",-1,1,0},{"cents",-50,50,0},{"clock",-9,9,4},{"output",0,100,80}
};
extern "C" void dz_render(const Op1fVoiceBlock*);
extern "C" void dz_shown(unsigned,unsigned);
extern "C" int dz_input(const Op1fInput*);
extern "C" void dz_frame(const Op1fFrame*);
extern "C" const Op1fCard op1f_card_vl1field = {
    OP1F_CARD_MARK,64,10,1,"vl1field",dz_frame,0,0,dz_input,0,0,&ask,1
};

static int knobs[8], drawings, clipped;
extern "C" int op1f_page_stand_in(const Op1fCard*,unsigned,void*) { return 1; }
extern "C" void op1f_paint_box(void*,int x,int y,int w,int h,unsigned) {
    ++drawings;
    if (x<0 || y<0 || x+w>480 || y+h>224) ++clipped;
}
extern "C" int op1f_paint_text(void* c,int x,int y,const char* text,unsigned col,int size) {
    int n = 0;
    while (text[n]) ++n;
    op1f_paint_box(c,x,y,6*n*size,7*size,col);
    return 6*n*size;
}
extern "C" int op1f_param_get(const Op1fCard*,unsigned,unsigned,unsigned i,int* v) {
    *v = knobs[i];
    return 0;
}
extern "C" int op1f_param_heard(const Op1fCard* c,unsigned a,unsigned p,unsigned i,int* v) {
    return op1f_param_get(c,a,p,i,v);
}
extern "C" int op1f_param_set(const Op1fCard*,unsigned,unsigned,unsigned i,int v) {
    knobs[i] = v < 0 ? 0 : v > 9 ? 9 : v;
    return 0;
}

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
static int run() {
    table.engine.head.bytes = sizeof(table);
    const char name[] = "vl1field";
    for (int i=0;i<6;++i) table.engine.head.name[i] = name[i];
    table.engine.count = 8;
    for (int i=0;i<8;++i) {
        table.engine.params[i].name[0] = 'a'+i;
        table.engine.params[i].high = 9;
    }
    table.more.count = 4;
    table.more.values = extra;
    op1f_cards_2.count = 1;
    op1f_cards_2.slots[0].card = &op1f_card_vl1field;
    op1f_cards_2.slots[0].first = 8;
    op1f_cards_2.slots[0].end = 0xfffffff0u;
    op1f_more_ride(0,0,&table,OP1F_MORE_PICKED);
    dz_shown(0,OP1F_SHOWN_UP);
    Op1fFrame frame = {};
    frame.bytes = sizeof(frame);
    frame.page = &op1f_card_vl1field;
    frame.canvas = &frame;
    Op1fInput e = {};
    e.bytes = sizeof(e);
    e.what = OP1F_TURN;
    e.turn = 1024;
    CHECK(!dz_input(&e));
    e.mine = 1;
    for (unsigned i=0;i<8;++i) {
        e.key = i&3;
        e.shift = frame.shift = i>>2;
        e.turn = (i+1)*1024;
        CHECK(dz_input(&e));
        dz_frame(&frame);
        CHECK(knobs[i]==int(i)+1);
    }
    e.shift = frame.shift = 0;
    e.what = OP1F_DOWN;
    e.key = 57;
    for (int i=0;i<2;++i) { CHECK(dz_input(&e)); dz_frame(&frame); }
    e.what = OP1F_TURN;
    const int delta[] = {-4,23,-12,32};
    for (e.key=0;e.key<4;++e.key) { e.turn = 1024*delta[e.key]; CHECK(dz_input(&e)); }
    dz_frame(&frame);
    char saved[256];
    CHECK(op1f_more_member_text(0,saved,sizeof(saved))>0);
    op1f_more_member_taken(1,saved);
    op1f_more_ride(1,0,&table,OP1F_MORE_LOADED);
    int m[4];
    CHECK(op1f_more_hand(1,0,&table,1,m)==4);
    CHECK(m[0]==-1 && m[1]==23 && m[2]==-8 && m[3]==100);
    e.what = OP1F_DOWN_SHIFT;
    e.key = 54;
    for (int i=0;i<100;++i) {
        CHECK(dz_input(&e));
        dz_frame(&frame);
        CHECK(knobs[3]>=5 && knobs[4]>0 && !(knobs[6] && knobs[7]));
    }
    CHECK(drawings>500 && !clipped);
    Op1fVoiceBlockMore b = {};
    vl::Voice voice[6] = {};
    int data[130] = {};
    data[0] = data[129] = 123;
    b.block = {60,1,0,128,88200,data+1,knobs,21426141,0,OP1F_VOICE_FRESH,0,0,voice};
    b.more = m;
    b.more_count = 4;
    for (int i=1;i<=128;++i) data[i] = 34;
    dz_render(&b.block);
    for (int i=1;i<=128;++i) CHECK(data[i]==0);
    for (int i=0;i<8;++i) knobs[i] = vl::factory[8+i];
    for (unsigned n=0;n<7;++n) {
        unsigned idx = n==6 ? 0 : n;
        b.block.voice = idx;
        b.block.state = &voice[idx];
        b.block.step += 500000;
        b.block.events = OP1F_VOICE_BEGINS | (n<6 ? OP1F_VOICE_FRESH : 0);
        dz_render(&b.block);
        CHECK(voice[idx].env.stage==vl::Hold);
        CHECK(data[0]==123 && data[129]==123);
    }
    CHECK(voice[0].phase != voice[1].phase);
    b.block.events = OP1F_VOICE_ENDS;
    dz_render(&b.block);
    CHECK(voice[0].env.stage==vl::Tail && voice[1].env.stage==vl::Hold);
    b.block.events = 0;
    for (int i=0;i<1500;++i) dz_render(&b.block);
    CHECK(voice[0].env.stage==vl::Idle);
    b.block.events = OP1F_VOICE_BEGINS | OP1F_VOICE_ENDS;
    dz_render(&b.block);
    CHECK(voice[0].env.stage==vl::Tail);
    b.block.bytes = 52;
    dz_render(&b.block);
    for (int i=1;i<=128;++i) CHECK(data[i]==0);
    return 0;
}
extern "C" void _start() {
    int status = run();
    asm volatile("int $0x80" : : "a"(1), "b"(status));
}

// No active sequencer in this harness. Transport tests use the base's real
// note ledger separately in transport.cpp.
extern "C" unsigned op1f_mask() { return 0; }
extern "C" void op1f_unmask(unsigned) {}
extern "C" int op1f_note_on(const Op1fCard*,unsigned,unsigned,unsigned) { __builtin_trap(); }
extern "C" int op1f_note_off(const Op1fCard*,unsigned,unsigned) { __builtin_trap(); }
extern "C" const volatile Op1fExtraState* op1f_extra_state() {
    static const Op1fExtraState state = {};
    return &state;
}
