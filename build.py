"""Build the Field pack and check the loader's result against a second link."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
BASE = 'b5009fb4853da0d7cf83ae5c5e2fc329ff90972325d5679093014bf56f15377c'


def check(ok, message):
    if not ok:
        raise ValueError(message)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--open-field", required=True, type=Path)
    parser.add_argument("--legacy-adi", action="store_true", help="ADI 2014R1 GCC 4.3.5 on Linux")
    parser.add_argument("--out", type=Path, default=ROOT / "matrixy.pack")
    args = parser.parse_args()
    of, out = args.open_field.resolve(), args.out.resolve()
    check(out.suffix == ".pack", "Expected a .pack output path")
    check(sys.version_info[:2] == (3, 12), "Use Python 3.12")
    os.chdir(ROOT)
    sys.path.insert(0, str(of / "tools"))
    import pack_build as pb
    base = (of / "builder/base.pack").read_bytes()
    check(hashlib.sha256(base).hexdigest() == BASE, "Use Open-Field 0.50, base 76")
    profile = json.loads((of / "profiles/op1f-1.7.3-n2.json").read_bytes())
    pb.use_profile(profile)
    recipe = pb.read_recipe(str(ROOT / "recipe.json"))
    cli = [sys.executable, "-IB", "tools/pack_build.py"]
    with tempfile.TemporaryDirectory() as work:
        card = Path(work) / "card.s"
        subprocess.run(cli + ["card", "--recipe", str(ROOT / "recipe.json"), "--out", str(card)],
                       cwd=of, check=True)
        recipe['sources'] = [str(card) if s == 'card.s' else str(ROOT / s) for s in recipe['sources']]
        objects = []
        if args.legacy_adi:
            # GCC 4.3 predates typed enums. Adapt the one spelling in a private
            # copy only. Its value, unsigned width and all ABI assertions stay intact.
            header = "build_r6e_card.h"
            text = (of / "module" / header).read_text()
            old = "enum : unsigned { OP1F_PLACE_NONE = 0xffffffffu };"
            check(text.count(old) == 1, "Unexpected level 10 header")
            (Path(work) / header).write_text(text.replace(old, "const unsigned OP1F_PLACE_NONE = 0xffffffffu;"))
            cc = pb.toolchain("bfin-elf-g++")
            version = subprocess.check_output([cc, "--version"], text=True).splitlines()[0]
            check("4.3.5" in version, "Expected ADI GCC 4.3.5")
            print(version)
            for s in recipe['sources']:
                obj = str(Path(work) / (Path(s).name + ".o"))
                cmd = [pb.toolchain("bfin-elf-as")]
                if s.endswith(".cpp"):
                    cmd = [cc, "-O2", "-std=gnu++0x", "-ffreestanding", "-fno-exceptions",
                           "-fno-rtti", "-fno-jump-tables", "-fno-threadsafe-statics",
                           "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
                           "-fno-common", "-fomit-frame-pointer", "-nostdinc++", "-Wall",
                           "-Werror", "-I"+work, "-I"+str(of / "module"), "-c"]
                subprocess.run(cmd + [s, "-o", obj], check=True)
                objects.append(obj)
        else:
            objects = pb.recipe_objects(recipe, work)
        data, summary = pb.build3(recipe, pb.os_id(profile["stock_sha256"]), work, objects=objects)
        room = pb.profile_window(profile, "pack_room")
        places = pb.places_of([base, data], room)
        names = pb.offered_names([pb.parse(base)], [places[0]])
        f, body = pb.parse(data)
        missing = [k for k, required in f['lists']['imports'] if required and k not in names]
        check(not missing, f"Unresolved base imports {missing}")
        relocated = pb.image(f, body, places[1], names.get)
        strong, _ = pb.wanted_names(objects)
        _, raw = pb.link3(objects, places[1], str(Path(work) / "second"), strong,
                          addresses={s:names[s] for s in strong}, keep=False, room=room)
        check(relocated == raw + bytes(-len(raw) % 4), "Independent N2 link mismatch")
        ready = Path(work) / "matrixy.pack"
        ready.write_bytes(data)
        subprocess.run(cli + ["check", "--pack", str(ready)], cwd=of, check=True)
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(data)
        print("Base imports and N2 relocation match", len(data), hashlib.sha256(data).hexdigest())


if __name__ == "__main__":
    main()
