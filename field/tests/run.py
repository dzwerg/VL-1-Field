#!/usr/bin/env python3
"""Run after field.py, with a matching SDK checkout and Linux GCC."""
# SPDX-License-Identifier: MIT
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
args = argparse.ArgumentParser(description=__doc__)
args.add_argument("sdk", type=Path)
args.add_argument("--transport", action="store_true",
                  help="link the generated card to the SDK sequencer and painter (Linux g++ multilib)")
config = args.parse_args()
sdk = config.sdk.resolve()
sys.path.insert(0, str(sdk / "tools"))
import pack_build


def run(*cmd):
    subprocess.run(cmd, check=True, cwd=ROOT)


bank = json.loads((ROOT / "bank.json").read_text())
assert len(bank) >= 16 and len(set(bank.values())) == len(bank)
info, body, _ = pack_build.parse3((BUILD / "vl1field.pack").read_bytes())
base, _, _ = pack_build.parse3((sdk / "builder/base.pack").read_bytes())
assert info["os_id"] == base["os_id"] and info["entries"] == 0
assert set(dict(info["lists"]["imports"])) <= set(dict(base["lists"]["exports"]))
assert info["name"] == "vl1field"
for name, code in bank.items():
    text = (BUILD / (name+".json")).read_bytes()
    assert text in body and len(text)<=2048
    sound = json.loads(text)
    assert sound["op1f_engine"] == "vl1field" and sound["name"] == name
    assert sound["type"] == "dsynth" and sound["adsr"][4]//4096 == 1
    # Base value_of for documented 0..32767 dsynth rows. The Q16
    # ratio is rounded up, then multiplied and truncated.
    factor = ((9<<16)+32766)//32767
    assert "".join(str(x*factor>>16) for x in sound["knobs"]) == code
# Relocate the actual pack behind the published base and compare every
# linked byte against the Blackfin linker, including actual import addresses.
pack_build.use_profile(json.loads((sdk / "profiles/op1f-1.7.3.json").read_text()))
files = [(sdk / "builder/base.pack").read_bytes(), (BUILD / "vl1field.pack").read_bytes()]
places = pack_build.places_of(files)
symbols = pack_build.offered_names([pack_build.parse(f) for f in files], places)
objects = pack_build.recipe_objects(pack_build.read_recipe(BUILD / "recipe.json"),
                                    str(BUILD), compile_them=False)
imports = [key for key, _ in info["lists"]["imports"]]
_, linked = pack_build.link3(objects, places[1], str(BUILD / "placed"), imports,
                             {k: symbols[k] for k in imports}, keep=False)
assert pack_build.image(info, body, places[1], symbols.get) == linked + bytes(-len(linked)%4)
print(f"{len(bank)} embedded presets, base {base['version']} imports and relocation OK", flush=True)

cc = ["g++","-std=c++14","-Wall","-Werror","-O2","-I.","-Ibuild"]
run(*cc, "-I../sources", "tests/reference.cpp",
    *["../sources/"+f+".cpp" for f in ("Wave","WaveSet","Voice","ADSR","LineInTime",
                                      "LFO","Filters","EnvelopeShaper","VL1Defs")],
    "-o","build/reference")
run("build/reference")
run(*cc, "tests/dsp.cpp","-o","build/dsp")
run("build/dsp",*bank.values())
run(*cc,"-fsanitize=address,undefined","-fno-sanitize-recover=all","-no-pie",
    "tests/dsp.cpp","-o","build/sanitized")
print("Sanitizer run (ignore timings)",flush=True)
run("build/sanitized",*bank.values())
run(*cc,"-fsanitize=address,undefined","-fno-sanitize-recover=all","-no-pie",
    "tests/melody.cpp","-o","build/melody")
run("build/melody")
run(*cc, "-I", sdk/"module", "tests/ui.cpp", "-o", "build/ui")
run("build/ui")
run("g++","-m32","-std=c++14","-O2","-DOP1F_HOST","-ffreestanding","-nostdlib",
    "-static","-fno-stack-protector","-I.","-Ibuild","-I",sdk/"module",
    "tests/card.cpp","engine.cpp","-o","build/card")
emu = shutil.which("qemu-i386")
run(*([emu] if emu else []),"build/card")
print("32-bit card, controls, render events and op1f_more round trip OK")
run(sys.executable, "tests/spectrum.py")

if config.transport:
    cc32 = [os.environ.get("CXX32","g++"), "-std=c++14", "-m32", "-O2"]
    run(*cc32, "-c", "-ffreestanding", sdk/"module/build_r6b_paint.cpp", "-o","build/paint.o")
    run(*cc32, "-c","build/vl1field_card.s","-o","build/card-host.o")
    fold = sdk/"examples/fold"
    run(*cc32, "-c", fold/"fold_card.s", "-o","build/fold-card.o")
    run(*cc32, "-DOP1F_HOST", "-static", "-I.", "-Ibuild", "-I", sdk/"module",
        "-I", sdk/"tools/tests/host", "tests/transport.cpp", "engine.cpp",
        "build/card-host.o", "build/paint.o", fold/"fold.cpp", "build/fold-card.o", "-Wl,-z,noexecstack", "-o","build/transport")
    run(*([emu] if emu else []),"build/transport")
