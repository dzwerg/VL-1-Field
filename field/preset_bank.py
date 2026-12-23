#!/usr/bin/env python3
"""Build a downloadable OP-1 Field native synth-preset bank."""
# SPDX-License-Identifier: MIT
import json
import struct
import zipfile
from pathlib import Path
from field import preset

ROOT = Path(__file__).resolve().parent

def chunk(tag, payload):
    return tag + struct.pack(">I", len(payload)) + payload + (b"\0" if len(payload) % 2 else b"")

def aif(doc):
    payload = json.dumps(doc, separators=(",", ":"), ensure_ascii=True).encode("ascii") + b"\n"
    if len(payload) > 1024:
        raise ValueError("OP-1 synth metadata exceeds 1024 bytes")
    rate = struct.pack(">HQ", 16383 + 14, 22050 << (63 - 14))
    compression = b"Signed integer (little-endian) linear PCM"
    frames = 28896
    comm = struct.pack(">HIH", 1, frames, 16) + rate + b"sowt" + bytes([len(compression)]) + compression
    body = b"AIFC" + chunk(b"FVER", struct.pack(">I", 0xa2805140))
    body += chunk(b"COMM", comm)
    body += chunk(b"APPL", b"op-1" + payload.ljust(1024, b" "))
    body += chunk(b"SSND", bytes(8 + frames * 2))
    return chunk(b"FORM", body)

def main():
    bank = json.loads((ROOT / "all-presets.json").read_text())
    output = ROOT / "build" / "vl1field-presets.zip"
    output.parent.mkdir(exist_ok=True)
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as z:
        for name, code in bank.items():
            doc = preset(name, code)
            doc["mtime"] = 1798056000
            data = aif(doc)
            assert len(data) == 58940
            assert data[:4] == b"FORM" and struct.unpack(">I",data[4:8])[0] == len(data)-8
            offset = data.index(b"APPL")
            assert struct.unpack(">I",data[offset+4:offset+8])[0] == 1028
            assert json.loads(data[offset+12:offset+1036]) == doc
            factor = ((9<<16)+32766)//32767
            assert "".join(str(x*factor>>16) for x in doc["knobs"]) == code
            z.writestr("VL-1 Field collection/" + name + ".aif", data)
        z.writestr("codes.json", json.dumps(bank, indent=2))
    with zipfile.ZipFile(output) as z:
        assert z.testzip() is None
        assert len(z.namelist()) == len(bank) + 1
    print(f"{len(bank)} AIFF-C files: metadata and eight knob digits roundtrip OK")

if __name__ == "__main__":
    main()
