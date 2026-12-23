// SPDX-License-Identifier: MIT
// Fixed-point adaptation of VL1, Copyright (C) 2006 PolyValens,
// Copyright (C) 2019 Jean Pierre Cimalando. See THIRD-PARTY-NOTICES.md.
#pragma once
namespace vl {
#include "tables.h"
enum Digit { WAVE, ATTACK, DECAY, LEVEL, TIME, RELEASE, VIBRATO, TREMOLO };
enum Extra { OCTAVE, CENTS, TEMPO, GAIN };
enum Stage { Idle, Rise, Fall, Hold, Tail };

struct Envelope {
    Stage stage;
    int level, samples, ticks, error;
    bool released;

    void start(Stage next) {
        stage = next;
        ticks = error = 0;
    }
    void down(const int* d) {
        start(Rise);
        samples = 1059;
        level = attackStart[d[ATTACK]];
        released = false;
        if (!d[ATTACK]) peak(d);
    }
    void up() {
        released = true;
        if (stage != Rise && stage != Idle) {
            samples = 1059;
            start(Tail);
        }
    }
    void peak(const int* d) {
        level = 15;
        if (released) start(Tail);
        else if (d[DECAY] && holdLevel[d[LEVEL]] < 15) start(Fall);
        else {
            level = holdLevel[d[LEVEL]];
            start(Hold);
        }
    }
    // CLineInTime quantises away from the starting level. The remainder
    // implements ceil(n * span / duration) without division or a tick table.
    void tick(const int* d) {
        const int a = d[ATTACK];
        const int duration = stage == Rise ? attackTicks[a] :
            stage == Fall ? decayTicks[d[DECAY]] :
            stage == Hold ? slopeTicks[d[TIME]] : releaseTicks[d[RELEASE]];
        if (duration < 0) return;
        if (!duration) {
            if (stage == Rise) peak(d);
            else if (stage == Fall) { level = holdLevel[d[LEVEL]]; start(Hold); }
            else { level = 0; start(Idle); }
            return;
        }
        error += stage == Rise ? 15 - attackStart[a] : stage == Tail ? 14 : 15;
        while (error > 0) {
            level += stage == Rise ? 1 : -1;
            error -= duration;
        }
        if (stage == Rise) {
            if (level > 15) level = 15;
            if (++ticks >= duration) peak(d);
        }
        else if (level <= 0) { level = 0; start(Idle); }
        else if (stage == Fall && level <= holdLevel[d[LEVEL]]) start(Hold);
    }
};

struct Voice {
    Envelope env;
    unsigned phase, vib, trem;
    int cap, low, dc, flipIn;
    bool half;

    void reset() {
        env.stage = Idle;
        phase = vib = trem = 0;
        cap = low = dc = flipIn = 0;
        half = false;
    }

    void begin(const int* d, int period) {
        if (env.stage == Idle) reset(); // preserve phase and RC on a retrigger
        vib = 0; trem = 1u << 30;
        half = false;
        flipIn = period >> 3; // CVoiceManager first trigger, then every eighth tick
        env.down(d);
    }

    // Compute relative changes without 64-bit multiplication.
    static unsigned scale(unsigned step, int q15) {
        return step + (int)(step >> 15) * q15;
    }

    // Ramp the RC state over this control interval. Use the exponential
    // solution averaged over the original Piano duty cycle, independent
    // of oscillator phase, to avoid putting aliases back through the diode.
    static int pianoSlope(int target, int c, int run) {
        if (target <= c) return -((c * 109 + 524288) >> 20);
        return (((target >> 5) * pianoDrive[run]) - ((c >> 5) * pianoLoss[run])) >> 15;
    }

    static int pianoPulse(const short* band, unsigned phase) {
        const short* edge = band + (phase >> 24);
        int frac = (phase >> 12) & 4095;
        return edge[0] + (((edge[1]-edge[0]) * frac) >> 12);
    }

    // PluginVL1: 800 Hz low pass, then subtract 65 Hz low pass.
    static int filter(int x, int& lp, int& hp, int gain) {
        lp += (x - (lp >> 12)) * 227;
        hp += ((lp - hp) >> 12) * 19;
        return ((lp - hp) >> 4) * gain;
    }

    void render(int* out, const int* d, const int* extra, unsigned step) {
        if (env.stage == Idle) {
            for (int i = 0; i < 128; ++i) out[i] = 0;
            return;
        }
        const int instrument = d[WAVE];
        const int wave = instrument < 7 ? instrument : instrument - 7;
        const unsigned char* pulse = pulses + (wave << 9);
        const int shift = pitchShift[wave] + extra[OCTAVE];
        unsigned base = shift < 0 ? step >> -shift : step << shift;
        base = scale(base, tuning[extra[CENTS]+50]);
        const int v = d[VIBRATO], t = d[TREMOLO];
        const int gain = extra[GAIN];
        const int period = electroTicks[extra[TEMPO]+9];
        int i = 0;
        // Sixteen-frame control rate for the slow modulators and the gate.
        // Keep phase, capacitor and both output filters at audio rate.
        while (i < 128 && env.stage != Idle) {
            if ((env.stage == Tail && !d[RELEASE]) || (env.stage == Hold && !d[TIME])) {
                env.level = 0;
                env.start(Idle);
                break;
            }
            int run = i > 112 ? 128-i : 16;
            if (instrument >= 7) {
                // Q8 frames. Split the control interval at each clock edge
                // so even the high, harmonically dense waves stay in phase.
                if (flipIn <= 0) { half = !half; flipIn += period; }
                int left = (flipIn + 255) >> 8;
                if (run > left) run = left;
                flipIn -= run << 8;
            }
            unsigned inc = base;
            if (v) {
                unsigned delta = vibRate[v];
                int offset = sine[(vib + (run>>1)*delta) >> 22] * vibDepth[v] >> 15;
                inc = scale(base, offset);
                vib += run*delta;
            }
            if (instrument >= 7 && half) inc >>= 1;
            int amp = env.level * 559240; // one fifteenth in Q23
            if (t) {
                unsigned delta = tremRate[t];
                int cos = sine[(trem + (run>>1)*delta) >> 22]; // phase starts at pi/2
                amp = (amp >> 8) * ((32768 + cos) >> 1) >> 7;
                trem += run*delta;
            }
            const int target = amp - 1006633; // diode drop 0.6 V / 5 V
            unsigned p = phase;
            int c = cap, lp = low, hp = dc;
            if (wave == 0 && inc >= (2u<<24)) {
                const short* band = pianoBands + pianoOffset[inc >> 24];
                // Effective sampling point of the original 16-tap average
                // after the oversampled biquad's low-frequency group delay.
                unsigned center = (inc >> 2) + (inc >> 4);
                int slope = pianoSlope(target,c,run);
                for (int j = 0; j < run; ++j) {
                    int pulseQ14 = pianoPulse(band, p + center);
                    p += inc;
                    c += slope;
                    int x = (curve[c >> 13] * pulseQ14) >> 13;
                    out[i+j] = filter(x, lp, hp, gain);
                }
            } else {
                for (int j = 0; j < run; ++j) {
                    // Two gate evaluations, one RC update. Coefficients from
                    // 3.3 uF, 600 / 33000 ohms and 88200 frames per second.
                    int gates = pulse[p >> 23] + pulse[(p + (inc >> 1)) >> 23];
                    p += inc;
                    int charge = gates && target > c ?
                        ((((target-c) >> 5) * 6005) >> (17-gates)) : -((c * 109 + 524288) >> 20);
                    c += charge;
                    int x = curve[c >> 13] * gates;
                    out[i+j] = filter(x, lp, hp, gain);
                }
            }
            phase = p;
            cap = c;
            low = lp;
            dc = hp;
            i += run;
            env.samples -= run;
            if (env.samples <= 0) { env.samples += 1059; env.tick(d); }
        }
        for (; i < 128; ++i) out[i] = 0;
    }
};
} // namespace vl
