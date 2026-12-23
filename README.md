# VL-1 Field

A native, VL-1-inspired synthesizer and universal OneKey melody sequencer for Teenage Engineering OP-1 Field running [open-field](https://github.com/LaP0573/open-field).

**Version 1.1.0 (Pack 8)** · [Download vl1field.pack](field/vl1field.pack?raw=true) · [47-preset collection](field/vl1field-presets.zip?raw=true) · [Installation](field/INSTALLATION.md) · [Manual](field/manual.md) · [Tests](field/TEST-REPORT.md)

- Ten synthesized waveforms, classic eight-digit ADSR programming, 32 embedded presets and a randomizer.
- Full-screen retro LCD, temporary encoder-value popups and contextual help.
- **VL-1 OneKey**: record up to 100 notes, loop playback, and advance notes with LIFT/DROP on compatible synths.
- Native Blackfin DSP, no samples or computer needed during use. Mono by default; six-voice operation remains experimental.

## Why the VL-1 belongs on the OP-1

**The original inspiration meets the instrument it helped inspire.**

The Casio VL-Tone (VL-1) brought synthesizer programming, a melody memory and its distinctive two-button One-Key Play feature into a small, portable instrument in the early 1980s. Decades later, the VL-1 became one of the design inspirations for Teenage Engineering's OP-1.

This connection is not just a visual comparison. Teenage Engineering co-founder Jesper Kouthoofd has described his fascination with early Japanese electronic instruments, including the Casio VL-Tone, and his desire to combine the workflow of affordable synthesizers, effects and a four-track recorder in a single portable machine.

- **[Dream Machine — Damian Kulash interviews Jesper Kouthoofd about the OP-1](https://vimeo.com/71089276)** — the original video interview about the instrument and its inspirations.
- **[PUSH TURN MOVE — Instant Fun with Limitations, p. 118 (2018 sample)](https://cdn.mtflabs.net/wp-content/uploads/2018/06/16210656/BJOOKS_SAMPLE-PAGES.pdf#page=14)** — Kouthoofd discusses the VL-Tone and the portable workflow that shaped the OP-1.
- **[Fast Company — How Teenage Engineering's OP-1 synth went from cult to classic (2022)](https://www.fastcompany.com/90712641/teenage-engineering-op-1-synthisizer)** — explicitly identifies the VL-1 as an influence on the OP-1's design.

VL-1 Field brings that heritage full circle. It adds the classic eight-digit sound programming, VL-1-style synthesis, a retro LCD and One-Key melody playback to the OP-1 Field. The universal VL-1 OneKey sequencer also brings this distinctive way of playing a melody to other compatible synthesizers.

**From the VL-1 to the OP-1, and back again.**

An independent open-source tribute made possible by the VL1-emulator and open-field communities, not an official Casio or Teenage Engineering product.

Pack 7 uses new engine and preset identifiers. Back up your patches and remove the previous `dzvl1.pack` before installing. Pack 6 was tested on the device by the maintainer; Pack 8 has passed build, pack validation and UI host tests, but has not yet been device-tested.

Thanks to PolyValens, Jean Pierre Cimalando, the linuxmao-org VL1-emulator contributors and the open-field developers. See [third-party notices](field/THIRD-PARTY-NOTICES.md). The original desktop source and its licensing remain intact below.

---

# VL1-emulator

[:point_right: Lire en français :fr:](README.fr.md)

An emulator of Casio VL-Tone VL1, based on source code by PolyValens

[![Build Status](https://travis-ci.com/linuxmao-org/VL1-emulator.svg?branch=master)](https://travis-ci.com/linuxmao-org/VL1-emulator)

Home page: http://www.polyvalens.com/blog/vl-1/

The information from the official page may not represent exactly the current state of this fork.

![Casio VL-1](resources/images/casio_vl1_big.png)

## Downloads

**Development**

- All: download from [Automatic builds](https://github.com/linuxmao-org/VL1-emulator/releases/tag/automatic).

## Build instructions

1. Obtain prerequisites

Install needed packages:

- `git`
- `build-essential`
- `pkg-config`
- `libx11-dev`
- `libcairo2-dev`
- `libjack-jackd2-dev` or `libjack-dev`
- `mesa-common-dev`

2. Check out the repository and submodules

```
git clone https://github.com/linuxmao-org/VL1-emulator.git
cd VL1-emulator
git submodule update --init
```

3. Compile

```
make
```

4. Install

```
sudo make install  # to install in system directories, or
make install-user  # to install in the home directory
```

## Changelog

**v1.1.0.0**

This version is a marker of a new release series, which is a cross-platform
modification of the original VSTi source code.
The functionality is mostly but not exactly identical to the original, and there
remain some minor items to be implemented.

- eliminated an audible click when retriggering a voice
- edited the picture to remove the brand name of the original instrument
- supported automation recording
- added tooltips to facilitate reading
- changed parameter domains to be human-readable
- fixed handling of calculator and ADSR memory, on a locale which uses "," as decimal separator
- immediate handling of MIDI messages, without a buffer
- resolved potential out-of-bound memory accesses
- supported multiple instances in the same host
- supported some new platforms and formats

**v1.0.?.?**

- imported upstream source code
- relicensed to `CC0-1.0 or MIT` by the author PolyValens
