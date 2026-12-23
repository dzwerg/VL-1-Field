// SPDX-License-Identifier: MIT
#include "melody.h"
#include <cassert>
#include <cstdio>

using namespace vl;

static void drain(Melody& m, bool* active) {
    for (unsigned i=0; i<=2*Melody::Voices; ++i) {
        bool on;
        unsigned gate = m.next(on);
        if (!gate) return;
        unsigned pitch = gate&255;
        assert(pitch<128 && ((gate>>8)&255)>0 && ((gate>>8)&255)<128);
        assert(active[pitch]!=on);
        active[pitch]=on;
    }
    assert(false);
}

int main() {
    Melody m = {};
    bool active[128] = {};
    m.button(Rec,true);
    for (unsigned i=0; i<6; ++i) m.hear(i,127);
    m.tick();
    m.hear(6,127); // oldest gate ends
    m.tick();
    m.button(Play,true);
    m.tick(); drain(m,active);
    for (unsigned i=0; i<6; ++i) assert(active[i]);
    m.tick(); drain(m,active);
    assert(!active[0] && active[6]);
    m.stop(); drain(m,active);

    // One-tick loop. Repeated notes must retrigger even at serial rollover.
    m.button(Rec,true);
    m.hear(0,1); m.hear(0,0);
    m.button(Play,true);
    assert(m.length==1);
    for (int i=0; i<70000; ++i) {
        m.tick();
        bool attack;
        if (i) { assert(m.next(attack) && !attack); }
        assert(m.next(attack) && attack);
        assert(!m.next(attack));
    }
    m.stop();
    bool attack;
    assert(m.next(attack) && !attack);

    unsigned seed=7;
    for (int i=0; i<200000; ++i) {
        seed = 1664525u*seed + 1013904223u;
        switch (seed>>27) {
        case 0: m.button(Rec,true); break;
        case 1: m.button(Stop,true); break;
        case 2: m.button(Play,true); break;
        case 3: case 4: m.button(seed&8 ? Lift : Drop, seed&32); break;
        default:
            if (seed&16) m.hear((seed>>9)&127,(seed&256) ? 0 : 1+(seed>>20)%127);
            else m.tick();
        }
        drain(m,active);
        assert(m.count<=100 && m.step<=m.count && m.cursor<=m.count);
        if (m.mode==Playing) assert(m.time<=m.length && m.length);
    }
    m.stop(); drain(m,active);
    for (bool on : active) assert(!on);
    puts("Melody, rapid retriggers, overlapping gates and transport stress OK");
}
