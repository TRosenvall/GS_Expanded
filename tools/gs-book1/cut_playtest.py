#!/usr/bin/env python3
"""Builds the next playtest ROM in one go, for doing by hand.

  tools/gs-book1/cut_playtest.py            the next number after tools/gs-book1/playtest.txt
  tools/gs-book1/cut_playtest.py 160        that number
  tools/gs-book1/cut_playtest.py --same     build again under the number it has
  tools/gs-book1/cut_playtest.py --same --bigsave
                                            also the editor build, for the 128 KB save chip
                                            (docs/bigsave-test.md): built first, in the same place,
                                            and kept as out/gs-en/gs-en-playtest-N-bigsave-trimmed.gba
                                            (its symbols as out/gs-en/gs-en-bigsave.elf); the
                                            ordinary ROM is then built again and is the one left

It sets the number shown in Extras, writes the packs' generated lists again (the Free Roam map
cells, both flag lists, the packs' text), builds the expanded ROM with the playtest aids, checks
that the untouched build of The Lost Age still matches, and cuts the ROM to its used length as
out/gs-en/gs-en-playtest-N-trimmed.gba (the file to put on the phone). It stops at the first
step that fails and says which. Nothing is committed: that is left to whoever runs it.
"""
import shutil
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
    bigsave = "--bigsave" in sys.argv
    arguments = [a for a in sys.argv[1:] if a != "--bigsave"]
    if arguments and arguments[0] == "--same":
        number = last
    elif arguments:
        number = int(arguments[0])
    else:
        number = last + 1
    py = sys.executable
    run("playtest number %d" % number, [py, "tools/gs-book1/set_playtest.py", str(number)])
    run("Free Roam map cells", [py, "tools/gs-packs/free_roam_world.py"])
    run("Free Roam flag lists", [py, "tools/gs-packs/free_roam_flags.py"])
    run("packs' text", [py, "tools/gs-packs/reloaded_text.py"], stdout=subprocess.DEVNULL)
    # (The editor build's sprite editor: the bank's rows, their names and picture counts.)
    run("sprite editor's table", [py, "tools/gs-maps/sprite_names.py"], stdout=subprocess.DEVNULL)
    if bigsave:
        # The editor build (the 128 KB save chip) is built first, in the same place, and kept under its
        # own name with its symbols; the ordinary build that follows is the one left in out/gs-en.
        build(["GS_BIGSAVE=1"])
        trimmed("out/gs-en/gs-en-playtest-%d-bigsave-trimmed.gba" % number)
        shutil.copyfile(ROOT / "out/gs-en/gs-en.elf", ROOT / "out/gs-en/gs-en-bigsave.elf")
    build([])
    check = subprocess.run(["make", "compare-tla-en"], cwd=ROOT, capture_output=True, text=True)
    last_line = (check.stdout.strip().splitlines() or [""])[-1]
    print("== The Lost Age's own build:", last_line)
    if not last_line.endswith("OK"):
        raise SystemExit("FAILED: the untouched build of The Lost Age no longer matches")
    trimmed("out/gs-en/gs-en-playtest-%d-trimmed.gba" % number)


def build(switches):
    """Builds out/gs-en/gs-en.gba with the playtest aids and the make switches given. The headers
    that hold the switches' defaults are touched so that what depends on them is built again."""
    (ROOT / "games/tla/include/book1/playtest.h").touch()
    (ROOT / "games/common/sdk/bigsave.h").touch()
    log = ROOT / "out/gs-en/build.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    print("== building%s (several minutes; the log is out/gs-en/build.log)"
          % (" with " + " ".join(switches) if switches else ""))
    with open(log, "w") as out:
        built = subprocess.run(["make", "gs-en", "GS_PLAYTEST=1", *switches, "-j4"], cwd=ROOT, stdout=out,
                               stderr=subprocess.STDOUT)
    if built.returncode != 0:
        lines = log.read_text(errors="replace").splitlines()
        errors = [line for line in lines if "error" in line.lower() or "***" in line][:15]
        raise SystemExit("FAILED: the build. First errors:\n" + "\n".join(errors or lines[-15:]))


def trimmed(name):
    """Writes the ROM just built, without its empty end, under the name given."""
    rom = (ROOT / "out/gs-en/gs-en.gba").read_bytes()
    used = len(rom.rstrip(bytes([rom[-1]])))
    used = (used + 0xffff) & ~0xffff
    target = ROOT / name
    target.write_bytes(rom[:used])
    print("== done:", target, "(%.1f MB)" % (used / 1048576))


if __name__ == "__main__":
    main()
