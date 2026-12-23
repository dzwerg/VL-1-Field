// SPDX-License-Identifier: MIT
// Build-time conversion only. Link the original oscillator builder on the host.
#include "SharedData.h"
#include "VL1Defs.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>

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
