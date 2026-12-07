#!/usr/bin/env python3
"""Builds the next playtest ROM in one go, for doing by hand.

  tools/gs-book1/cut_playtest.py            the next number after tools/gs-book1/playtest.txt
  tools/gs-book1/cut_playtest.py 160        that number
  tools/gs-book1/cut_playtest.py --same     build again under the number it has

It sets the number shown in Extras, writes the packs' generated lists again (the Free Roam map
cells, both flag lists, the packs' text), builds the expanded ROM with the playtest aids, checks
that the untouched build of The Lost Age still matches, and cuts the ROM to its used length as
out/gs-en/gs-en-playtest-N-trimmed.gba (the file to put on the phone). It stops at the first
step that fails and says which. Nothing is committed: that is left to whoever runs it.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def run(what, command, **kwargs):
    print("==", what)
    done = subprocess.run(command, cwd=ROOT, **kwargs)
    if done.returncode != 0:
        raise SystemExit("FAILED: %s (see above%s)" % (what, ", and out/gs-en/build.log" if "log" in kwargs.get("note", "") else ""))
    return done


def main():
    last = int((ROOT / "tools/gs-book1/playtest.txt").read_text().strip())
    if len(sys.argv) > 1 and sys.argv[1] == "--same":
        number = last
    elif len(sys.argv) > 1:
        number = int(sys.argv[1])
    else:
        number = last + 1
    py = sys.executable
    run("playtest number %d" % number, [py, "tools/gs-book1/set_playtest.py", str(number)])
    run("Free Roam map cells", [py, "tools/gs-packs/free_roam_world.py"])
    run("Free Roam flag lists", [py, "tools/gs-packs/free_roam_flags.py"])
    run("packs' text", [py, "tools/gs-packs/reloaded_text.py"], stdout=subprocess.DEVNULL)
    (ROOT / "games/tla/include/book1/playtest.h").touch()
    log = ROOT / "out/gs-en/build.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    print("== building (several minutes; the log is out/gs-en/build.log)")
    with open(log, "w") as out:
        built = subprocess.run(["make", "gs-en", "GS_PLAYTEST=1", "-j4"], cwd=ROOT, stdout=out,
                               stderr=subprocess.STDOUT)
    if built.returncode != 0:
        lines = log.read_text(errors="replace").splitlines()
        errors = [line for line in lines if "error" in line.lower() or "***" in line][:15]
        raise SystemExit("FAILED: the build. First errors:\n" + "\n".join(errors or lines[-15:]))
    check = subprocess.run(["make", "compare-tla-en"], cwd=ROOT, capture_output=True, text=True)
    last_line = (check.stdout.strip().splitlines() or [""])[-1]
    print("== The Lost Age's own build:", last_line)
    if not last_line.endswith("OK"):
        raise SystemExit("FAILED: the untouched build of The Lost Age no longer matches")
    rom = (ROOT / "out/gs-en/gs-en.gba").read_bytes()
    used = len(rom.rstrip(bytes([rom[-1]])))
    used = (used + 0xffff) & ~0xffff
    target = ROOT / ("out/gs-en/gs-en-playtest-%d-trimmed.gba" % number)
    target.write_bytes(rom[:used])
    print("== done:", target, "(%.1f MB)" % (used / 1048576))


if __name__ == "__main__":
    main()
