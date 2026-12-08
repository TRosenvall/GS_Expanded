#!/usr/bin/env python3
"""Gives a joined place empty chunks to build on, and builds the joined map again.

  tools/gs-maps/grow_place.py NAME north|south|west|east [CHUNKS]
  tools/gs-maps/grow_place.py b1_vale_west north

NAME is a folder of tools/gs-maps/joined/. CHUNKS (1 unless given) chunks of 32 by 32 cells are
added on that side, all along it: the count is kept in the folder's grow.tsv, which join_maps.py
reads (its "Growing"). The new cells are blank walls the camera may show, in the charge of the
nearest map's scene; fill them in the game's editor (docs/editing-maps-by-hand.md). Build a
playtest after it (tools/gs-book1/cut_playtest.py).

Growing south or east changes nothing that is there. Growing north or west moves the whole place
that many chunks down or right, so everything that counts in the place's cells is moved with it:
the maps' columns and rows in places.tsv, the rectangles of charge.tsv, the cells of seam.tsv,
both ends of every copy and of every stamp (which count in quarter cells, so by twice as much) and
every paint's cell in edits.tsv, and the chunks of chunks.tsv.

BAKE THE CARTRIDGE'S EDITS FIRST when growing north or west. Edits made in the game and still on
the cartridge (in the save file) count in the place's cells as they were. Run

  tools/gs-maps/save_edits.py SAVE.sav

before growing, so they are in edits.tsv and are moved with the rest. Edits left on the cartridge
are not lost: a build with the grown place moves the old layout's edits of the place as it reads
them (the layout number, join_maps.py) and save_edits.py does the same, so none lands 32 cells
off. That holds while there is one joined place; with more, the old layout's edits are left out.

A negative CHUNKS takes chunks away again, with whatever was built on them. Nothing is taken if a
map, a seam cell or an edit would fall off the place.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CHUNK = 32
SIDES = ("north", "south", "west", "east")


def read(path):
    """A table's lines, each a list of fields; a comment or the header is kept as one string."""
    out = []
    for number, line in enumerate(path.read_text().rstrip("\n").split("\n")):
        out.append(line if number == 0 or line.startswith("#") or not line else line.split("\t"))
    return out


def write(path, lines):
    path.write_text("\n".join(l if isinstance(l, str) else "\t".join(l) for l in lines) + "\n")


def move(path, columns, dx, dy, scale=1):
    """Adds dx and dy to the pairs of fields `columns` (a column's and a row's index) of every row
    of the table; a row whose last field is `paint` has one pair, its first two, and one whose last
    is `stamp0` to `stamp2` counts in quarter cells and is moved by twice as much. Returns the rows
    moved, or stops if a cell would be before the place's first."""
    if not path.exists():
        return 0
    lines = read(path)
    moved = 0
    for line in lines:
        if isinstance(line, str):
            continue
        pairs = [(0, 1)] if line[-1] == "paint" else columns
        twice = 2 if line[-1].startswith("stamp") else 1
        for cx, cy in pairs:
            x, y = int(line[cx]) + dx * twice // scale, int(line[cy]) + dy * twice // scale
            if (x < 0 or y < 0) and scale != 1 and not any(line[2:]):
                pass  # a chunk with nothing set, taken away (main drops its row)
            elif x < 0 or y < 0:
                raise SystemExit("%s: the row `%s` would fall off the place; nothing was changed"
                                 % (path.name, " ".join(line)))
            line[cx], line[cy] = str(x), str(y)
        moved += 1
    return lines, moved


def main():
    if len(sys.argv) < 3 or sys.argv[2] not in SIDES:
        raise SystemExit(__doc__)
    grow(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 1)


def grow(name, side, chunks, join=True):
    """Adds `chunks` chunks on a side of the joined place `name` (takes them, if negative), moves
    its tables to suit and, unless told not to, joins it again. save_edits.py calls this for the
    chunks a save's place was given in the game's editor (the editor build's run-time chunks)."""
    folder = ROOT / "tools/gs-maps/joined" / name
    if not (folder / "places.tsv").exists():
        raise SystemExit("%s is not a joined place (no tools/gs-maps/joined/%s/places.tsv)" % (name, name))
    grow = dict.fromkeys(SIDES, 0)
    if (folder / "grow.tsv").exists():
        for line in read(folder / "grow.tsv")[1:]:
            if not isinstance(line, str):
                grow[line[0]] = int(line[1])
    if chunks == 0 or grow[side] + chunks < 0:
        raise SystemExit("%s has %d chunk(s) on the %s: %d cannot be taken" % (name, grow[side], side, -chunks))
    grow[side] += chunks
    dx = chunks * CHUNK if side == "west" else 0
    dy = chunks * CHUNK if side == "north" else 0
    changed = {}
    if dx or dy:
        print("Growing %s moves the place's cells. Edits still on a cartridge must have been baked first\n"
              "(tools/gs-maps/save_edits.py SAVE.sav): a build of the new layout moves any left there, while there is one joined place." % side)
        # Every table is moved in memory first, so that nothing is written if one of them stops.
        for file, columns, scale in (
            ("places.tsv", [(2, 3)], 1),
            ("charge.tsv", [(1, 2)], 1),
            ("seam.tsv", [(0, 1)], 1),
            ("edits.tsv", [(0, 1), (2, 3)], 1),
            ("chunks.tsv", [(0, 1)], CHUNK),
        ):
            result = move(folder / file, columns, dx, dy, scale)
            if result:
                changed[file] = result
        # A map may not be moved into the chunks that stay empty.
        for line in changed["places.tsv"][0][1:]:
            if not isinstance(line, str) and (int(line[2]) < grow["west"] * CHUNK or int(line[3]) < grow["north"] * CHUNK):
                raise SystemExit("%s would lie in the chunks kept empty; nothing was changed" % line[0])
    if chunks < 0 and (folder / "chunks.tsv").exists():
        # Chunks are taken: the rows of chunks.tsv with nothing set are left to join_maps.py, which
        # writes one for every chunk there is; a row with something set stays (moved if need be).
        lines, moved = changed.get("chunks.tsv") or (read(folder / "chunks.tsv"), 0)
        changed["chunks.tsv"] = ([l for l in lines if isinstance(l, str) or any(l[2:])], moved)
    for file, (lines, moved) in changed.items():
        write(folder / file, lines)
        print("%s: %d row(s) moved by %d column(s), %d row(s)" % (
            file, moved, dx // (CHUNK if file == "chunks.tsv" else 1), dy // (CHUNK if file == "chunks.tsv" else 1)))
    write(folder / "grow.tsv", ["side\tchunks",
                               "# The empty chunks of 32 by 32 cells the place has beyond its maps on each side",
                               "# (grow_place.py changes this and moves the place's other tables to suit)."]
          + [[s, str(grow[s])] for s in SIDES])
    print("%s: now %s" % (name, ", ".join("%d on the %s" % (grow[s], s) for s in SIDES)))
    if not join:
        return
    subprocess.run([sys.executable, str(ROOT / "tools/gs-maps/join_maps.py"), name], check=True)
    print("Joined again. Build a playtest: tools/gs-book1/cut_playtest.py")


if __name__ == "__main__":
    main()
