#!/usr/bin/env python3
"""Stage and build a standalone engine against a configured open-field tree."""
# SPDX-License-Identifier: MIT
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / "build"
SOURCES = ROOT.parent / "sources"


def load(name):
    return json.loads((ROOT / name).read_text())


def preset(name, code):
    if len(code) != 8 or not code.isascii() or not code.isdigit():
        raise ValueError(f"{name}: expected eight decimal digits")
    return dict(op1f_engine="vl1field", name=name, synth_version=3, type="dsynth",
                knobs=[round(int(d)*32767/9) for d in code],
                adsr=[64, 8192, 32767, 4096, 6144, 4096, 6144, 18000],
                octave=0, fx_active=False, fx_type="delay",
                fx_params=[10000, 12000, 8000, 16000, 0, 0, 0, 0],
                lfo_active=False, lfo_type="value",
                lfo_params=[9280, 32606, 1296, 9200, 0, 0, 0, 0])


def prepare():
    BUILD.mkdir(exist_ok=True)
    exe = BUILD / "tables"
    subprocess.run(["g++", "-std=c++14", "-O2", "-I", SOURCES, ROOT / "tables.cpp",
                    SOURCES / "Wave.cpp", "-o", exe], check=True)
    with (BUILD / "tables.h").open("w") as out:
        subprocess.run([exe], stdout=out, check=True)
    recipe = load("recipe.json")
    for src in ("engine.cpp", "dsp.h", "melody.h", "lcd.h"):
        shutil.copyfile(ROOT / src, BUILD / src)
    recipe["sources"] = [(BUILD / f).as_posix() for f in recipe["sources"]]
    sounds = []
    for name, code in load("bank.json").items():
        file = name + ".json"
        data = preset(name, code)
        (BUILD / file).write_text(json.dumps(data, separators=(",", ":")))
        sounds.append(dict(name=name, file=file))
    recipe["card"]["asks"][0]["sounds"] = sounds
    (BUILD / "recipe.json").write_text(json.dumps(recipe, indent=2))


def pack(sdk):
    def tool(*args):
        subprocess.run([sys.executable, "-I", "tools/pack_build.py", *args],
                       cwd=sdk, check=True)
    recipe = BUILD / "recipe.json"
    card = BUILD / "vl1field_card.s"
    tool("card", "--recipe", recipe, "--out", card)
    with tempfile.TemporaryDirectory(dir=BUILD) as folder:
        result = Path(folder) / "vl1field.pack"
        tool("build3", "--recipe", recipe, "--build-dir", BUILD,
             "--profile", "profiles/op1f-1.7.3.json", "--out", result)
        tool("check", "--pack", result)
        print("SHA256", hashlib.sha256(result.read_bytes()).hexdigest())
        result.replace(BUILD / result.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sdk", type=Path, help="open-field checkout")
    parser.add_argument("--prepare-only", action="store_true")
    args = parser.parse_args()
    prepare()
    if not args.prepare_only:
        pack(args.sdk.resolve())
