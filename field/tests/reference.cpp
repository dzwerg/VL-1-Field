// SPDX-License-Identifier: MIT
// Compare at the synthesis boundary before OP-1 gain, FX and amplitude ADSR.
#include "Voice.h"
#include "SharedData.h"
#include "dsp.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    constexpr int rate = 88200;
    const int extra[] = {0,0,4,80};
    CWaveSet waves;
    CSharedData shared = {};
    shared.sampleRate = rate;
    shared.oversampling = kDefaultOversampling;
    shared.waves = &waves;
    waves.Setup(&shared);
    for (int test = 0; test < 18; ++test) {
        CVoice original;
        original.Setup(&shared);
        original.Reset();
        original.SetParameter(kOctave,0.5f);
        original.SetParameter(kTune,0.5f);
        int d[8] = {test < 16 ? test-6 : 3,1,2,8,9,2,0,0};
        if (test == 16) d[7] = 5;
        if (test == 17) { d[6]=2; d[7]=3; }
        const int params[] = {kSound,kAttack,kDecay,kSustainLevel,kSustainTime,kRelease,kVibrato,kTremolo};
        for (int i=0; i<8; ++i) {
            if (test < 6) d[i] = vl::factory[8*test+i];
            // Use an interior value for Electro 1 (strict > 0.7 in Voice.cpp).
            original.SetParameter(params[i], d[i]*0.1f + (!i && d[i]==7 ? .001f : 0));
        }
        original.NoteOn(440,1);
        CIIR1 low, dc;
        low.SetCutoff(800,rate);
        dc.SetCutoff(65,rate);
        vl::Voice port = {};
        port.begin(d,vl::electroTicks[13]);
        double rr=0, pp=0, rp=0, error=0;
        int buffer[128];
        double flip = .0104 * rate;
        for (int k=0; k<1024; ++k) {
            if (k==512) { original.NoteOff(); port.env.up(); }
            port.render(buffer,d,extra,21426141u);
            for (int i=0; i<128; ++i) {
                if (128*k+i >= flip) { original.Trigger(); flip += .0104*8*rate; }
                double x = low.Clock(original.Clock());
                x -= dc.Clock(x);
                double y = buffer[i] / 335544320.0;
                rr += x*x; pp += y*y; rp += x*y; error += (x-y)*(x-y);
            }
        }
        std::printf("%02d %s  rms %.6f %.6f  corr %.5f  nrmse %.5f\n",test,
                    test<6 ? gVL1PresetNames[test] : test<16 ? gVL1SoundNames[test-6] : "LFO",
                    std::sqrt(rr/131072),std::sqrt(pp/131072),
                    rr && pp ? rp/std::sqrt(rr*pp) : 0,rr ? std::sqrt(error/rr) : 0);
        assert(std::isfinite(error));
        if (test==5) assert(rr==0 && pp==0);
        else {
            assert(rr>0 && pp>0);
            assert(rp/std::sqrt(rr*pp) > .95);
            assert(std::abs(std::sqrt(pp/rr)-1)<.05);
            assert(std::sqrt(error/rr)<.32);
        }
    }
}
