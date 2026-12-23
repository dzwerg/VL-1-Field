// SPDX-License-Identifier: MIT
#include "build_r6e_card.h"
#include "dsp.h"
#include "melody.h"

using namespace vl;
extern "C" const Op1fCard op1f_card_vl1field OP1F_NAMED("op1f_card_vl1field");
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

extern "C" void dz_tick(const Op1fTick*) OP1F_NAMED("dz_tick");
extern "C" void dz_hear(const Op1fNote*) OP1F_NAMED("dz_hear");
extern "C" void dz_run(unsigned,unsigned) OP1F_NAMED("dz_run");
extern "C" int dz_playing(unsigned) OP1F_NAMED("dz_playing");
extern "C" void dz_seq_shown(unsigned,unsigned) OP1F_NAMED("dz_seq_shown");

namespace {
const Op1fCard* const card = &op1f_card_vl1field;
Melody song;
volatile unsigned seqFlags, playing;
bool outside, pendingOff;
int lastSound = -1; // display thread only
bool seqStood;
const char names[][10] = {"PIANO","FANTASY","VIOLIN","FLUTE","GUITAR 1","GUITAR 2",
                          "HORN","ELECTRO 1","ELECTRO 2","ELECTRO 3"};
const char labels[][10] = {"WAVE","ATTACK","DECAY","SUSTAIN","TIME","RELEASE",
                            "VIBRATO","TREMOLO","OCTAVE","CENTS","CLOCK","OUTPUT"};
const char pages[][10] = {"01 SHAPE","02 MOTION","03 PATCH"};
// Input publishes cumulative counters. The frame reader never clears a
// producer word, so a turn arriving during a redraw survives to the next.
volatile unsigned turns[12], rolls, slot, flags, page;
unsigned seen[12], rolled, seed = 0x564c3101u;
// One producer word: upper bits count turns, low nibble identifies the
// last parameter. Frame reads it without clearing producer state.
volatile unsigned turnMark, popupReset, resetMark, helpHeld;
unsigned drawnTurn, drawnReset, popupAt, popupIndex = 12;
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

// Mode 0 includes every synth and every T1-T4 page. Mode 7 is shared
// with drum sequencers, so only our own synth sequencer page qualifies.
bool synthMode(unsigned mode, bool mine) {
    return mode == 0 || (mode == 7 && mine && seqFlags == OP1F_SHOWN_UP);
}

// Called under the mask. Only input/tick may drain the remaining gates.
// No synth page or slot state is consulted by the sequencer.
void cancelTransport(bool preserveStep) {
    if (song.mode != Stopped || song.held) {
        unsigned next = song.step;
        song.stop();
        if (preserveStep) song.step = next;
        pendingOff = true;
        playing = 0;
    }
}

// One dispatcher owns the note API even if a key interrupts a tick. The
// interrupted dispatcher sees the new gates after returning from the base.
void dispatch() {
    unsigned mask = op1f_mask();
    playing = song.mode == Playing || song.held;
    if (song.dispatching) { op1f_unmask(mask); return; }
    song.dispatching = true;
    for (unsigned i=0; i<4*Melody::Voices; ++i) {
        bool on;
        unsigned word = song.next(on);
        if (!word) break;
        op1f_unmask(mask);
        if (on) op1f_note_on(card,word&127,(word>>8)&127,OP1F_NOTE_NO_MIDI);
        else op1f_note_off(card,word&127,OP1F_NOTE_NO_MIDI);
        mask = op1f_mask();
    }
    pendingOff = false;
    song.dispatching = false;
    op1f_unmask(mask);
}

#include "lcd.h"
} // namespace

extern "C" void dz_shown(unsigned where, unsigned how) {
    if (!(how & OP1F_SHOWN_UP) || where != slot) {
        for (unsigned i = 0; i < 12; ++i) seen[i] = turns[i];
        rolled = rolls;
        page = 0;
        resetMark = turnMark;
        ++popupReset;
    }
    slot = where;
    flags = how;
}

extern "C" void dz_seq_shown(unsigned host, unsigned how) {
    seqFlags = host == 0 ? how : 0;
    resetMark = turnMark;
    ++popupReset;
}

extern "C" void dz_run(unsigned host, unsigned how) {
    if (host) return;
    unsigned mask = op1f_mask();
    song.stop();
    playing = 0;
    pendingOff = false;
    song.enabled = how == OP1F_RUN_ON;
    // On RUN_STOP the base releases its ledger after this callback.
    if (!song.enabled)
        for (unsigned i=0; i<Melody::Voices; ++i) song.sent[i] = 0;
    op1f_unmask(mask);
}

extern "C" int dz_playing(unsigned host) {
    return !host && playing;
}

extern "C" void dz_hear(const Op1fNote* e) {
    if (e->bytes < 24 || e->host || e->note > 127 || e->what > OP1F_NOTE_BEGINS ||
        (e->what == OP1F_NOTE_BEGINS && (!e->velocity || e->velocity>127))) return;
    unsigned mask = op1f_mask();
    if (!outside && song.enabled && song.mode==Recording && !song.dispatching)
        song.hear(e->note, e->what == OP1F_NOTE_BEGINS ? e->velocity : 0);
    op1f_unmask(mask);
}

extern "C" void dz_tick(const Op1fTick* t) {
    if (t->bytes < 32 || t->host) return;
    unsigned mask = op1f_mask();
    // Returning to the synth can resume ticks without another RUN_ON.
    song.enabled = true;
    bool changed = pendingOff || song.mode == Playing;
    if (!outside && !(seqFlags & OP1F_SHOWN_OFF)) song.tick();
    op1f_unmask(mask);
    if (changed) dispatch();
}

extern "C" int dz_input(const Op1fInput* e) {
    if (e->bytes < 36) return 0;
    bool down = e->what == OP1F_DOWN || e->what == OP1F_DOWN_SHIFT;
    bool shifted = e->shift || e->what == OP1F_DOWN_SHIFT;
    // Unshifted Help is ours only when one of our own pages is visible.
    // The matching up goes back to this card even after navigation.
    // Encoder TURN uses indices 0..3, including blue at 0. Help uses key events only.
    if (e->key == 0 && e->what != OP1F_TURN) {
        if (e->what == OP1F_UP && helpHeld) { helpHeld = 0; return 1; }
        bool ownSynth = e->mine && !e->mode && flags == OP1F_SHOWN_UP && slot < 8;
        bool ownSeq = e->mine && e->mode == 7 && seqFlags == OP1F_SHOWN_UP;
        if (down && !shifted && (ownSynth || ownSeq)) {
            helpHeld = 1;
            return 1;
        }
        return 0;
    }
    bool transport = e->key == Lift || e->key == Drop || (e->key >= Rec && e->key <= Stop);
    bool slotKey = (e->key>=16 && e->key<=20) || (e->key>=45 && e->key<=47);
    bool patch = down && (slotKey || (shifted && e->key==6));
    bool leaves = down && ((e->key>=3 && e->key<=5) || e->key==43 || e->key==44);
    if ((transport && (down || e->what==OP1F_UP)) || leaves || patch) {
        unsigned mask = op1f_mask();
        bool took = false;
        if (song.enabled) {
            if (leaves || !synthMode(e->mode,e->mine) || (seqFlags & OP1F_SHOWN_OFF)) {
                outside = true;
                cancelTransport(false);
            } else {
                outside = false;
                if (patch) {
                    // Release before the firmware loads the sound. Preserve
                    // the melody and manual position across engine changes.
                    cancelTransport(true);
                } else if (!down || !shifted) {
                    took = song.button(e->key,down);
                }
            }
        }
        op1f_unmask(mask);
        dispatch();
        return took;
    }
    // Only the DZ synth's own page may edit the synth or take its knobs.
    if (!e->mine || e->mode || flags != OP1F_SHOWN_UP || slot >= 8) return 0;
    if (e->what == OP1F_TURN && e->key < 4) {
        unsigned i = 4*bank(e->shift)+e->key;
        int delta = e->turn / 1024;
        if (delta) {
            turns[i] += unsigned(delta);
            turnMark = ((turnMark + 16u) & ~15u) | i;
        }
        return 1;
    }
    if (e->what != OP1F_DOWN && e->what != OP1F_DOWN_SHIFT) return 0;
    if (e->key == 54 && shifted) { ++rolls; return 1; }
    if (e->key != 57) return 0;
    unsigned next = page + (shifted ? 2 : 1);
    page = next >= 3 ? next-3 : next;
    resetMark = turnMark;
    ++popupReset;
    return 1;
}

extern "C" void dz_frame(const Op1fFrame* now) {
    if (now->bytes < 40) return;
    if (!stood) stood = op1f_page_stand_in(card,0,0) != 0;
    if (!seqStood) seqStood = op1f_page_stand_in(card,1,0) != 0;
    // A mode change may arrive without any navigation key (e.g. MIDI).
    // Frame callbacks cannot send notes. Queue the cleanup for input/tick.
    // Base 59+ publishes the active slot even when no pack uses extra voices.
    int sound = op1f_extra_state()->live;
    unsigned mask = op1f_mask();
    outside = !synthMode(now->mode,now->page==card) || now->disk || (seqFlags & OP1F_SHOWN_OFF);
    if (outside) cancelTransport(false);
    else if (sound!=lastSound && lastSound>=0) cancelTransport(true);
    lastSound = sound;
    op1f_unmask(mask);
    unsigned reset = popupReset, mark = turnMark;
    if (drawnReset != reset) {
        drawnReset = reset;
        drawnTurn = resetMark;
        popupIndex = 12;
    }
    if (now->page != card) {
        drawnTurn = mark;
        popupIndex = 12;
    } else if (mark != drawnTurn) {
        drawnTurn = mark;
        popupIndex = mark & 15u;
        popupAt = now->ms;
    }
    if (now->page != card || !now->canvas) return;
    if (seqFlags & OP1F_SHOWN_UP) {
        drawSequencer(now->canvas);
        if (helpHeld) drawHelp(now->canvas, 0, true);
        return;
    }
    if (!(flags & OP1F_SHOWN_UP) || now->mode) return;
    int values[12];
    if (flags & OP1F_SHOWN_OFF)
        op1f_paint_text(now->canvas,20,90,"VL-1 FIELD OFF",colors[3],3);
    else if (edit(slot,now->ms,values)) {
        unsigned p = bank(now->shift);
        draw(now->canvas,p,values);
        if (helpHeld) drawHelp(now->canvas,p,false);
        else if (popupIndex < 12 && unsigned(now->ms-popupAt) < 1500u) {
            int value;
            int status = popupIndex < 8 ? op1f_param_get(card,0,slot,popupIndex,&value)
                                       : op1f_more_get(card,0,slot,popupIndex-8,&value);
            if (!status) drawValue(now->canvas,popupIndex,value);
        }
    }
}
