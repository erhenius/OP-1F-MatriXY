"""Run DSP regression, adapter and display checks. No device or firmware input."""
from pathlib import Path
import argparse
import json
import os
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument("--open-field",type=Path,required=True)
parser.add_argument("--preview",type=Path)
parser.add_argument("--reference",type=Path,help="original matrixy source for the bit comparison")
args=parser.parse_args()
module=args.open_field.resolve()/"module"
cxx=os.environ.get("CXX","g++")
flags=["-std=c++17","-O2","-Wall","-Wextra","-Werror","-fsanitize=undefined","-fno-sanitize-recover=all"]

def cmd(*argv):
    subprocess.run(argv,cwd=temp,check=True)

with tempfile.TemporaryDirectory() as work:
    temp=Path(work)
    if os.uname().sysname=="Linux":
        cmd(cxx,"-m32","-ffreestanding","-std=gnu++11","-I"+str(module),"-fsyntax-only",root/"src/matrixy.cpp")
    cmd(cxx,*flags,root/"tests/sound.cpp","-o","sound")
    cmd("./sound")
    ask=json.loads((root/"recipe.json").read_bytes())["card"]["asks"][0]
    presets=[]
    for s in ask["sounds"]:
        obj=json.loads((root/s["file"]).read_bytes())
        assert obj["name"]==s["name"] and obj["op1f_engine"]=="matrixy"
        assert len(obj["knobs"])==8 and all(0<=v<=32767 for v in obj["knobs"])
        presets.append(obj["knobs"])
    assert len(presets)==12
    (temp/"presets.h").write_text("static const int bank[][8]="+json.dumps(presets).replace("[","{").replace("]","}")+";\n")
    # Use the SDK's real paint implementation with host canvas callbacks.
    paint=(module/"build_r6b_paint.cpp").read_text()
    assert paint.count('#include "build_r1_card.h"')==1
    (temp/"paint.cpp").write_text(paint.replace('#include "build_r1_card.h"','#include "host.h"'))
    # The SDK's line primitive shifts signed Bresenham errors, defined in C++20.
    cmd(cxx,*flags,"-std=c++20","-I"+str(root/"tests"),"-c","paint.cpp","-o","paint.o")
    cmd(cxx,*flags,"-I.",root/"tests/field.cpp","paint.o","-o","field")
    cmd("./field")
    if args.preview:
        args.preview.mkdir(parents=True,exist_ok=True)
        for f in temp.glob("*.ppm"):
            (args.preview/f.name).write_bytes(f.read_bytes())
    if args.reference:
        src=args.reference.resolve()/"presets"
        for item,knobs in zip(ask["sounds"],presets):
            if item["name"]!="init":
                original=json.loads((src/Path(item["file"]).name).read_bytes())
                assert original["engine"]["params"]==knobs, item["name"]
        print("PASS original knob values for all 11 named presets",flush=True)
        cmd(cxx,*flags,"-I"+str(args.reference.resolve()),"-I"+str(module.parent/"open-xy/sdk/include"),
            root/"tests/compare.cpp","-o","compare")
        cmd("./compare")
