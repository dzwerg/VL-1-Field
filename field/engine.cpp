// SPDX-License-Identifier: MIT
#include "build_r6e_card.h"
#include "dsp.h"

using namespace vl;
extern "C" const Op1fCard op1f_card_dzvl1 OP1F_NAMED("op1f_card_dzvl1");
extern "C" void dz_render(const Op1fVoiceBlock*) OP1F_NAMED("dz_render");
extern "C" void dz_shown(unsigned, unsigned) OP1F_NAMED("dz_shown");
extern "C" void dz_frame(const Op1fFrame*) OP1F_NAMED("dz_frame");
extern "C" int dz_input(const Op1fInput*) OP1F_NAMED("dz_input");

static_assert(sizeof(Voice) <= 64 && alignof(Voice) <= 4, "recipe voice storage");
extern "C" void dz_render(const Op1fVoiceBlock* b) {
    unsigned count;
    const int* extra = op1f_more_of_voice(b, &count);
    if (!extra || count < 4 || !b->state || b->frames != 128 || b->rate != 88200) {
        for (unsigned i = 0; i < b->frames; ++i) b->out[i] = 0;
        return;
    }
    Voice& voice = *static_cast<Voice*>(b->state);
    if (b->events & OP1F_VOICE_FRESH) voice.reset();
    if (b->events & OP1F_VOICE_BEGINS) voice.begin(b->values, electroTicks[extra[TEMPO]+9]);
    if (b->events & OP1F_VOICE_ENDS) voice.env.up();
    voice.render(b->out, b->values, extra, b->step);
}

namespace {
const Op1fCard* const card = &op1f_card_dzvl1;
const unsigned ink = OP1F_COLOUR(219,226,228), dim = OP1F_COLOUR(111,126,133);
const unsigned colors[] = {OP1F_COLOUR(98,172,226), OP1F_COLOUR(222,160,79),
                           OP1F_COLOUR(188,195,198), OP1F_COLOUR(249,85,62)};
const char names[][10] = {"PIANO","FANTASY","VIOLIN","FLUTE","GUITAR 1","GUITAR 2",
                          "HORN","ELECTRO 1","ELECTRO 2","ELECTRO 3"};
const char labels[][10] = {"WAVE","ATTACK","DECAY","SUSTAIN","TIME","RELEASE",
                            "VIBRATO","TREMOLO","OCTAVE","CENTS","CLOCK","OUTPUT"};
const char pages[][10] = {"01 SHAPE","02 MOTION","03 PATCH"};
// Input publishes cumulative counters. The frame reader never clears a
// producer word, so a turn arriving during a redraw survives to the next.
volatile unsigned turns[12], rolls, slot, flags, page;
unsigned seen[12], rolled, seed = 0x564c3101u;
bool stood;

unsigned bank(unsigned shift) {
    unsigned p = page;
    return shift && p < 2 ? 1-p : p;
}
unsigned randomWord() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}
int pick(int n) { return int((randomWord() >> 16) * n >> 16); }

bool randomise(unsigned place) {
    // Short plucks, articulate keys or slow reeds. Keep a useful sustain,
    // a bounded release, and at most one strongly audible modulator.
    int style = pick(3), mod = pick(4);
    int d[] = {pick(10), style == 2 ? 3+pick(4) : pick(2), style == 0 ? 1+pick(3) : pick(6),
               5+pick(5), style == 0 ? 1+pick(2) : 5+pick(5), 1+pick(5),
               mod == 1 ? 1+pick(3) : 0, mod == 2 ? 4+pick(6) : 0};
    for (unsigned i = 0; i < 8; ++i)
        if (op1f_param_set(card,0,place,i,d[i])) return false;
    return true;
}

bool edit(unsigned place, unsigned ms, int* values) {
    unsigned r = rolls;
    if (rolled != r) {
        rolled = r;
        seed ^= r ^ ms;
        if (!seed) seed = 1;
        if (!randomise(place)) return false;
    }
    for (unsigned i = 0; i < 12; ++i) {
        unsigned n = turns[i];
        int delta = int(n - seen[i]);
        seen[i] = n;
        if (delta) {
            int value;
            if (i < 8) {
                if (op1f_param_get(card,0,place,i,&value) ||
                    op1f_param_set(card,0,place,i,value+delta)) return false;
            } else if (op1f_more_get(card,0,place,i-8,&value) ||
                       op1f_more_set(card,0,place,i-8,value+delta)) return false;
        }
        int status = i < 8 ? op1f_param_heard(card,0,place,i,values+i)
                           : op1f_more_heard(card,0,place,i-8,values+i);
        if (status) return false;
    }
    return true;
}

void number(char* out, int x) {
    if (x < 0) { *out++ = '-'; x = -x; }
    bool hundred = x >= 100;
    if (hundred) { *out++ = '1'; x -= 100; }
    int tens = 0;
    while (x >= 10) { x -= 10; ++tens; }
    if (hundred || tens) *out++ = '0'+tens;
    *out++ = '0'+x;
    *out = 0;
}

void draw(void* c, unsigned p, const int* d) {
    op1f_paint_text(c,16,12,"DZ VL1 FIELD",ink,2);
    op1f_paint_text(c,350,12,pages[p],dim,2);
    op1f_paint_box(c,16,36,448,1,dim);
    // One period of the actual pulse train, and the eight heard digits.
    int wave = d[0] < 7 ? d[0] : d[0]-7;
    int last = 0;
    for (int i = 0; i < 64; ++i) {
        int y = pulses[(wave << 9) + (i << 3)] ? 54 : 86;
        int x = 16 + 3*i;
        if (i && last != y) op1f_paint_box(c,x,54,2,34,colors[0]);
        op1f_paint_box(c,x,y,3,2,colors[0]);
        last = y;
    }
    op1f_paint_text(c,16,98,names[d[0]],ink,2);
    for (int i = 0; i < 8; ++i) {
        char digit[] = {char('0'+d[i]),0};
        int x = 240 + 28*i;
        bool active = int(p) == (i >> 2);
        op1f_paint_text(c,x,55,digit,active ? colors[i&3] : ink,4);
        if (active) op1f_paint_box(c,x,92,20,3,colors[i&3]);
    }
    op1f_paint_text(c,240,105,"VL1 PROGRAM",dim,1);
    for (int k = 0; k < 4; ++k) {
        int x = 16 + 116*k, i = 4*p+k;
        op1f_paint_box(c,x,128,100,3,colors[k]);
        op1f_paint_text(c,x,142,labels[i],colors[k],2);
        char value[6];
        number(value,d[i]);
        op1f_paint_text(c,x,166,value,ink,3);
    }
    op1f_paint_text(c,16,204,"SHIFT + BLUE CLICK   RANDOM",dim,1);
    op1f_paint_text(c,350,204,"RED CLICK   PAGE",dim,1);
}
} // namespace

extern "C" void dz_shown(unsigned where, unsigned how) {
    if (!(how & OP1F_SHOWN_UP) || where != slot) {
        for (unsigned i = 0; i < 12; ++i) seen[i] = turns[i];
        rolled = rolls;
        page = 0;
    }
    slot = where;
    flags = how;
}

extern "C" int dz_input(const Op1fInput* e) {
    if (e->bytes < 36 || !e->mine || !(flags & OP1F_SHOWN_UP)) return 0;
    if (e->what == OP1F_TURN && e->key < 4) {
        turns[4*bank(e->shift)+e->key] += unsigned(e->turn / 1024);
        return 1;
    }
    if (e->what != OP1F_DOWN && e->what != OP1F_DOWN_SHIFT) return 0;
    bool shifted = e->shift || e->what == OP1F_DOWN_SHIFT;
    if (e->key == 54 && shifted) { ++rolls; return 1; }
    if (e->key != 57) return 0;
    unsigned next = page + (shifted ? 2 : 1);
    page = next >= 3 ? next-3 : next;
    return 1;
}

extern "C" void dz_frame(const Op1fFrame* now) {
    if (now->bytes < 40) return;
    if (!stood) stood = op1f_page_stand_in(card,0,0) != 0;
    if (now->page != card || !now->canvas || !(flags & OP1F_SHOWN_UP)) return;
    int values[12];
    if (flags & OP1F_SHOWN_OFF)
        op1f_paint_text(now->canvas,20,90,"DZ VL1 FIELD OFF",colors[3],3);
    else if (edit(slot,now->ms,values)) draw(now->canvas,bank(now->shift),values);
}
