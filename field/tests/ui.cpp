// SPDX-License-Identifier: MIT
// Host-only UI test. The PC may have 64-bit pointers: no device structs
// are serialized here, so silence the SDK's 32-bit ABI assertions only
// in this translation unit. Native build checks the real ABI separately.
#include <cstdlib>
#include <cstring>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"UI check failed, line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
#define OP1F_HOST
#define static_assert(...)
#include "build_r6e_card.h"
#undef static_assert
#include "engine.cpp"
extern "C" const Op1fCard op1f_card_vl1field = {};
static const Op1fCard other = {};
static int vals[12]={0,0,4,5,3,2,0,0,0,0,4,80};
static bool clipped, hit, help;
static const char* expected = "";
extern "C" unsigned op1f_mask(){return 0;}
extern "C" void op1f_unmask(unsigned){}
extern "C" int op1f_note_on(const Op1fCard*,unsigned,unsigned,unsigned){CHECK(false);return 0;}
extern "C" int op1f_note_off(const Op1fCard*,unsigned,unsigned){CHECK(false);return 0;}
extern "C" const volatile Op1fExtraState* op1f_extra_state(){static const Op1fExtraState s={};return &s;}
extern "C" int op1f_page_stand_in(const Op1fCard*,unsigned,void*){return 1;}
extern "C" void op1f_paint_box(void*,int x,int y,int w,int h,unsigned){
    clipped |= x<0 || y<0 || x+w>480 || y+h>224;
}
extern "C" int op1f_paint_text(void* c,int x,int y,const char* s,unsigned color,int size){
    if (!std::strcmp(s,expected)) hit=true;
    if (!std::strcmp(s,"ENCODER HELP") || !std::strcmp(s,"VL-1 ONEKEY HELP")) help=true;
    int w=6*int(std::strlen(s))*size;
    op1f_paint_box(c,x,y,w,7*size,color);
    return w;
}
extern "C" int op1f_param_get(const Op1fCard*,unsigned,unsigned,unsigned i,int* v){*v=vals[i];return 0;}
extern "C" int op1f_param_heard(const Op1fCard* c,unsigned a,unsigned p,unsigned i,int* v){return op1f_param_get(c,a,p,i,v);}
extern "C" int op1f_param_set(const Op1fCard*,unsigned,unsigned,unsigned i,int v){vals[i]=v<0?0:v>9?9:v;return 0;}
extern "C" int op1f_more_get(const Op1fCard*,unsigned,unsigned,unsigned i,int* v){*v=vals[8+i];return 0;}
extern "C" int op1f_more_heard(const Op1fCard* c,unsigned a,unsigned p,unsigned i,int* v){return op1f_more_get(c,a,p,i,v);}
extern "C" int op1f_more_set(const Op1fCard*,unsigned,unsigned,unsigned i,int v){const int lo[]={-1,-50,-9,0},hi[]={1,50,9,100};vals[8+i]=v<lo[i]?lo[i]:v>hi[i]?hi[i]:v;return 0;}
static bool key(unsigned k,unsigned what,unsigned mode=0,unsigned mine=1,unsigned shift=0,int delta=0){
    Op1fInput e={};e.bytes=sizeof(e);e.key=k;e.what=what;e.mode=mode;e.mine=mine;e.shift=shift;e.turn=delta;return dz_input(&e);
}
static void frame(unsigned ms,unsigned mode=0,const Op1fCard* c=&op1f_card_vl1field,unsigned shift=0){
    hit=help=false;
    Op1fFrame f={};f.bytes=sizeof(f);f.ms=ms;f.mode=mode;f.page=c;f.canvas=&f;f.shift=shift;dz_frame(&f);
    CHECK(!clipped);
}
int main(){
    dz_shown(0,OP1F_SHOWN_UP);
    unsigned ms=100;
    for(unsigned i=0;i<12;++i){
        if (i==8) {CHECK(key(57,OP1F_DOWN));CHECK(key(57,OP1F_DOWN));}
        expected=labels[i];
        unsigned shift=i>=4&&i<8;
        frame(ms,0,&op1f_card_vl1field,shift);
        CHECK(!hit);
        CHECK(key(i&3,OP1F_TURN,0,1,shift,1024));
        frame(ms+10,0,&op1f_card_vl1field,shift);CHECK(hit && popupIndex==i);
        frame(ms+1509,0,&op1f_card_vl1field,shift);CHECK(hit);
        CHECK(key(i&3,OP1F_TURN,0,1,shift,1024)); // also at the upper limit
        frame(ms+1510,0,&op1f_card_vl1field,shift);CHECK(hit);
        frame(ms+3010,0,&op1f_card_vl1field,shift);CHECK(!hit);
        ms+=4000;
    }
    CHECK(key(0,OP1F_DOWN));frame(ms);CHECK(help);
    CHECK(key(0,OP1F_UP));frame(ms);CHECK(!help);
    CHECK(!key(0,OP1F_DOWN_SHIFT,0,1,1));
    CHECK(!key(0,OP1F_DOWN,0,0));
    expected=labels[8];CHECK(key(0,OP1F_TURN,0,1,0,1024));frame(ms);CHECK(hit);
    CHECK(key(57,OP1F_DOWN));frame(ms+1);CHECK(!hit);
    // Verify unsigned millisecond rollover and hidden-page clearing.
    expected=labels[0];CHECK(key(0,OP1F_TURN,0,1,0,1024));frame(0xffffff00u);CHECK(hit);
    frame(0x100u);CHECK(hit);frame(0x600u);CHECK(!hit);
    CHECK(key(0,OP1F_TURN,0,1,0,1024));frame(ms);CHECK(hit);
    frame(ms+1,0,&other);frame(ms+2);CHECK(!hit);
    dz_seq_shown(0,OP1F_SHOWN_UP);
    frame(ms+3,7);CHECK(!help);
    CHECK(key(0,OP1F_DOWN,7));frame(ms+4,7);CHECK(help);
    CHECK(key(0,OP1F_UP,7));frame(ms+5,7);CHECK(!help);
    CHECK(!key(0,OP1F_DOWN,7,0));
    puts("12 encoder popups, retrigger, timeout, rollover, page reset, help scope and drawing bounds OK");
}
