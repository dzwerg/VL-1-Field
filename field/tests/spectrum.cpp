// SPDX-License-Identifier: MIT
// Mono Piano at the engine boundary, before firmware ADSR and mixing.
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
    for (int note=0; note<128; ++note) {
        double hz = 440.0 * std::exp2((note-69)/12.0);
        unsigned step = std::lround(4294967296.0 * hz/rate);
        CVoice original;
        original.Setup(&shared);
        original.Reset();
        original.SetParameter(kOctave,0.5f);
        original.SetParameter(kTune,0.5f);
        int d[8];
        const int params[] = {kSound,kAttack,kDecay,kSustainLevel,kSustainTime,kRelease,kVibrato,kTremolo};
        for (int i=0; i<8; ++i) {
            original.SetParameter(params[i],gVL1Preset[0][i]);
            d[i] = vl::factory[i];
        }
        original.NoteOn(hz,1);
        CIIR1 low, dc;
        low.SetCutoff(800,rate);
        dc.SetCutoff(65,rate);
        vl::Voice port = {};
        port.begin(d,vl::electroTicks[13]);
        for (int k=0; k<512; ++k) {
            int buffer[128];
            float pair[128][2];
            port.render(buffer,d,extra,step);
            assert(port.phase == step*128u*(k+1));
            for (int i=0; i<128; ++i) {
                double x = low.Clock(original.Clock());
                pair[i][0] = x - dc.Clock(x);
                pair[i][1] = buffer[i] / 335544320.0;
            }
            if (std::fwrite(pair,sizeof(pair),1,stdout)!=1) return 1;
        }
    }
}
