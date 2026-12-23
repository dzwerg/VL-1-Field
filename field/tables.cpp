// SPDX-License-Identifier: MIT
// Build-time conversion only. Link the original oscillator builder on the host.
#include "SharedData.h"
#include "VL1Defs.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <cassert>

template<class Fn>
void table(const char* type, const char* name, int n, Fn value) {
    std::printf("static const %s %s[] = {", type, name);
    for (int i = 0; i < n; ++i) {
        if (!(i & 15)) std::printf("\n    ");
        std::printf("%d,", int(std::lround(value(i))));
    }
    std::puts("\n};");
}

int main() {
    const double rate = 88200, tau = 2 * std::acos(-1.0);
    CSharedData shared = {};
    shared.oversampling = kDefaultOversampling;
    static_assert(kWaveTableSize * kDefaultOversampling == 512, "phase index");
    CWave wave[7];
    for (int i = 0; i < 7; ++i) wave[i].Create(i, kWaveTableSize, &shared);
    table("unsigned char", "pulses", 7 * 512, [&](int i) {
        return wave[i / 512].Get()[i % 512];
    });
    // Piano: one contiguous high interval in the original binary period.
    // The interpolator in CVoice::Clock opens the audio gate one table
    // cell before phase zero. The charge path sees the narrower pulse.
    int width = 0;
    while (width < 512 && wave[0].Get()[width]) ++width;
    assert(width == 352);
    for (int i=width; i<512; ++i) assert(!wave[0].Get()[i]);
    const double duty = (width+1)/512.0, center = (width-1)/1024.0;
    // step >> 24 selects a frequency interval of rate/256. Use its upper
    // bound to limit harmonics to rate/4, also before a 2:1 decimation.
    int offsets[256] = {}, bands[32] = {}, count = 0;
    for (int i=2; i<256; ++i) {
        int harmonics = 64/(i+1);
        if (!count || bands[count-1] != harmonics) bands[count++] = harmonics;
        offsets[i] = (count-1)*257;
    }
    table("unsigned short", "pianoOffset", 256, [&](int i) { return offsets[i]; });
    table("short", "pianoBands", 257*count, [&](int i) {
        double phase = (i%257)/256.0 - center, sample = duty;
        for (int k=1; k<=bands[i/257]; ++k) {
            double a = tau*k;
            sample += (4/a)*std::sin(a*duty/2)*std::cos(a*phase);
        }
        assert(std::abs(sample)<1.5);
        return sample*16384;
    });
    // Average RC drive and leakage per frame over 1..16 frames, Q20.
    const double drive = (width/512.0)/(rate*600*3.3e-6);
    const double loss = drive + (1-width/512.0)/(rate*33000*3.3e-6);
    auto slope = [=](int n) {
        return n ? (1-std::exp(-n*loss))*1048576/n : 0;
    };
    table("short", "pianoDrive", 17, [=](int n) { return slope(n)*drive/loss; });
    table("short", "pianoLoss", 17, slope);
    table("int", "pitchShift", 7, [&](int i) { return std::log2(wave[i].GetPitchScale()); });
    table("unsigned char", "factory", kNumPrograms * 8, [](int i) {
        return 10 * gVL1Preset[i/8][i%8];
    });
    table("int", "attackStart", 10, [](int i) { return gAttack[i].lBegin; });
    table("int", "attackTicks", 10, [](int i) { return gAttack[i].tUnits; });
    table("int", "decayTicks", 10, [](int i) { return gDecay[i].tUnits; });
    table("int", "holdLevel", 10, [](int i) { return gSustainLevel[i].lEnd; });
    table("int", "slopeTicks", 10, [](int i) { return gSustainSlope[i].tUnits; });
    table("int", "releaseTicks", 10, [](int i) { return gRelease[i].tUnits; });
    // Voltage on the shaping capacitor, normalised to 5 V.
    table("short", "curve", 1024, [](int i) {
        double v = i * 5.0 / 1024;
        double y = (0.131033183 * v + 0.246632173) * v - 0.219399434;
        return y < 0 ? 0 : (y > 3.99 ? 3.99 : y) * 8192;
    });
    table("short", "sine", 1024, [&](int i) { return 32767 * std::sin(i*tau/1024); });
    for (int base : {15, 35})
        table("unsigned", base == 15 ? "vibRate" : "tremRate", 10, [&](int i) {
            return i ? 4294967296.0 * base / (rate*i) : 0;
        });
    table("int", "vibDepth", 10, [&](int i) {
        return 32768 * rate * kDefaultOversampling * 1e-6 * i / (tau * 15);
    });
    table("int", "tuning", 101, [](int i) {
        return 32768 * (std::exp2((i-50) / 1200.0) - 1);
    });
    table("int", "electroTicks", 19, [&](int i) {
        return 256 * rate * (.0055 + (18-i)*.00098) * 8;
    });
}
