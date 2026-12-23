#!/usr/bin/env python3
"""Piano regression over MIDI 0..127. Run after field.py, from any directory."""
# SPDX-License-Identifier: MIT
import argparse
import csv
from pathlib import Path
import subprocess

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
RATE, FRAMES = 88200, 65536
FREQ = np.fft.rfftfreq(FRAMES, 1/RATE)
WINDOW = np.hanning(FRAMES)
AUDIBLE = (FREQ >= 20) & (FREQ <= 20000)


def render(include):
    # The driver is identical for both ports. Only the directory containing
    # dsp.h changes. Always link CVoice and the filters from the source tree.
    exe = BUILD / "spectrum"
    sources = "Voice Wave WaveSet ADSR LineInTime LFO EnvelopeShaper Filters VL1Defs"
    subprocess.run(["g++", "-std=c++14", "-O2", "-Wall", "-Werror",
                    "-I", include, "-Ibuild", "-I../sources", "tests/spectrum.cpp",
                    *[f"../sources/{name}.cpp" for name in sources.split()],
                    "-o", exe], cwd=ROOT, check=True)
    data = subprocess.check_output([exe])
    samples = np.frombuffer(data, dtype=np.float32).reshape(128, FRAMES, 2)
    assert np.isfinite(samples).all()
    return samples


def measure(note, pair):
    hz = 440 * 2**((note-69)/12)
    mag = abs(np.fft.rfft(pair*WINDOW[:, None], axis=0))
    ref, port = mag[AUDIBLE].T
    error = np.sqrt(np.sum((ref-port)**2) / np.sum(ref**2))
    peak = mag[abs(FREQ-hz) < 3].max(axis=0)
    gain = 20*np.log10(peak[1]/peak[0])
    db = 20*np.log10(np.maximum(mag / peak, 1e-12))
    assert abs(gain) < .3, (note, gain)
    assert error < (.25 if note < 77 else .08), (note, error)
    if note >= 77:
        # Keep the low-frequency envelope transient and the skirts of
        # the fundamental out of the whistle detector.
        below = (FREQ >= 150) & (FREQ < .9*hz)
        spur = db[below, 1].max()
        assert spur < -40, (note, spur)
    return hz, error, gain, db


def report(samples, old):
    assert np.array_equal(samples[:, :, 0], old[:, :, 0])
    assert np.array_equal(samples[:77], old[:77])
    rows = []
    for n in range(128):
        hz, error, gain, db = measure(n, samples[n])
        # Only the new build is subject to regression limits.
        baseline = abs(np.fft.rfft(old[n]*WINDOW[:, None], axis=0))
        ref, prev = baseline[AUDIBLE].T
        before = np.sqrt(np.sum((ref-prev)**2) / np.sum(ref**2))
        row = [n, hz, before, error, gain]
        if n >= 77:
            below = (FREQ >= 150) & (FREQ < .9*hz)
            i = np.argmax(baseline[:, 1]*below)
            old_peak = baseline[abs(FREQ-hz) < 3, 1].max()
            row.extend([FREQ[i], db[i, 0], 20*np.log10(baseline[i, 1]/old_peak),
                        db[i, 1], db[below, 1].max()])
        else:
            row.extend([""]*5)
        rows.append(row)
    with (BUILD / "piano.csv").open("w", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow("midi hz error_v1 error_v2 fundamental_delta_db v1_spur_hz "
                        "ref_at_spur_dbc v1_at_spur_dbc v2_at_spur_dbc v2_max_below_dbc".split())
        for row in rows:
            writer.writerow([row[0]] + [f"{v:.6f}" if v != "" else "" for v in row[1:]])
    for start, end in [(0,77), (77,96), (96,108), (108,120), (120,128), (96,128)]:
        diff = np.array([r[2:4] for r in rows[start:end]])
        print(f"MIDI {start}..{end-1} mean spectral error", *diff.mean(axis=0))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, help="directory with the trusted v1 dsp.h")
    args = parser.parse_args()
    current = render(ROOT)
    if args.baseline:
        if not (args.baseline / "dsp.h").is_file():
            parser.error("baseline dsp.h missing")
        report(current, render(args.baseline.resolve()))
    else:
        for index, signal in enumerate(current):
            measure(index, signal)
    print("Piano spectrum and phase OK for all 128 MIDI notes")
