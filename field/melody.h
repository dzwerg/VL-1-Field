// SPDX-License-Identifier: MIT
// Called under op1f_mask. Decisions only, no calls into the base here.
#pragma once
namespace vl {
enum Button : unsigned { Lift=10, Drop=11, Rec=33, Play=34, Stop=35 };
enum Mode : unsigned { Stopped, Recording, Playing };
struct Melody {
    enum { Capacity=100, Voices=6 };
    struct Note {
        unsigned start, end;
        unsigned char pitch, velocity, lane;
    } notes[Capacity];
    // Index plus one. During recording a lane identifies an open note.
    // During playback it identifies the note whose gate we own.
    unsigned lane[Voices], wanted[Voices], sent[Voices];
    unsigned count, length, time, cursor, step, held, serial;
    Mode mode;
    bool enabled, dispatching;

    void close(unsigned i) {
        if (!lane[i]) return;
        Note& n = notes[lane[i]-1];
        n.end = time > n.start ? time : n.start+1;
        if (length < n.end) length = n.end;
        lane[i] = 0;
    }
    void stop() {
        if (mode == Recording) {
            for (unsigned i=0; i<Voices; ++i) close(i);
            if (length < time) length = time;
        }
        for (unsigned i=0; i<Voices; ++i) lane[i] = wanted[i] = 0;
        mode = Stopped;
        time = cursor = held = step = 0;
    }
    void hear(unsigned pitch, unsigned velocity) {
        if (mode != Recording) return;
        unsigned free = Voices, oldest = 0;
        for (unsigned i=0; i<Voices; ++i) {
            if (lane[i] && notes[lane[i]-1].pitch == pitch) close(i);
            if (!lane[i] && free == Voices) free = i;
            if (lane[i] < lane[oldest]) oldest = i;
        }
        if (!velocity) return;
        if (count == Capacity) { stop(); return; }
        if (free == Voices) { free = oldest; close(free); }
        Note& n = notes[count];
        n.start = time;
        n.pitch = pitch;
        n.velocity = velocity;
        n.lane = free;
        lane[free] = ++count;
    }
    // A new identity on every attack, even for consecutive equal notes.
    unsigned gate(const Note& n) {
        return (++serial << 16) | (unsigned(n.velocity)<<8) | n.pitch;
    }
    bool button(unsigned key, bool down) {
        if (!down) {
            if (held != key || !held) return false;
            held = wanted[0] = 0;
            return true;
        }
        if (key == Lift || key == Drop) {
            if (mode != Stopped || !count) return false;
            if (held != key) {
                held = key;
                if (step == count) step = 0;
                wanted[0] = gate(notes[step++]);
            }
            return true;
        }
        if (key != Stop && key != Play && key != Rec) return false;
        stop();
        if (key == Rec) { count = length = 0; mode = Recording; }
        if (key == Play && count) mode = Playing;
        return true;
    }
    void tick() {
        if (mode == Recording) {
            if (++time == 0x7fffffffu) stop();
            return;
        }
        if (mode != Playing) return;
        for (unsigned i=0; i<Voices; ++i)
            if (lane[i] && notes[lane[i]-1].end <= time) lane[i] = wanted[i] = 0;
        if (time == length) time = cursor = 0;
        // Bound latency even on simultaneous input bursts.
        for (unsigned i=0; i<Voices && cursor<count && notes[cursor].start<=time; ++i) {
            const Note& n = notes[cursor++];
            lane[n.lane] = cursor;
            wanted[n.lane] = gate(n);
        }
        ++time;
    }
    // Release before retrigger. One output operation per masked decision.
    unsigned next(bool& attack) {
        for (unsigned i=0; i<Voices; ++i) {
            if (sent[i] && sent[i]!=wanted[i]) {
                unsigned old = sent[i];
                sent[i] = 0;
                attack = false;
                return old;
            }
        }
        for (unsigned i=0; i<Voices; ++i) {
            if (wanted[i] && !sent[i]) {
                attack = true;
                return sent[i] = wanted[i];
            }
        }
        return 0;
    }
};
}
