#!/usr/bin/env python3
"""Moves one map of a joined ground by whole cells and builds the joined map again.

  tools/gs-maps/bump_map.py NAME MAP up|down|left|right [CELLS]
  tools/gs-maps/bump_map.py b1_vale_west b1_vale_kradens_cottage up 1

NAME is a folder of tools/gs-maps/joined/, MAP one of the maps in its places.tsv. The map's
column or row there is changed by CELLS (1 unless given), the hand edits of seam.tsv that lie on
that map's cells are moved with it, and join_maps.py is run. Build a playtest after it
(tools/gs-book1/cut_playtest.py). charge.tsv, which says whose code runs where, is not changed:
look at it if a map is moved far.

To raise or lower a map's ground against its neighbour (when the pictures meet but one side
stands a step higher), change `raise` in places.tsv by hand, 2 for each row, and run join_maps.py.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def table(path):
    lines = path.read_text().rstrip("\n").split("\n")
    return lines[0], [line.split("\t") for line in lines[1:] if line]


def main():
    if len(sys.argv) < 4 or sys.argv[3] not in ("up", "down", "left", "right"):
        raise SystemExit(__doc__)
    name, which, way = sys.argv[1:4]
    cells = int(sys.argv[4]) if len(sys.argv) > 4 else 1
    dx = {"left": -cells, "right": cells}.get(way, 0)
    dy = {"up": -cells, "down": cells}.get(way, 0)
    folder = ROOT / "tools/gs-maps/joined" / name
    head, places = table(folder / "places.tsv")
    found = [row for row in places if row[0] == which]
    if not found:
        raise SystemExit("%s is not in %s/places.tsv (it has: %s)"
                         % (which, name, ", ".join(row[0] for row in places)))
    row = found[0]
    size = (ROOT / "games/book1/src/map" / which / "bounds.tsv")
    column, top, lift = int(row[2]), int(row[3]), int(row[4])
    # The map's cells on the joined ground, pictures and ground both (the ground lies raise / 2
    # rows south of the pictures): a hand edit inside them moves with the map. The map's own size
    # is taken generously (64 by 64, the most a layer holds), cut by the other maps' columns.
    others = [int(r[2]) for r in places if r[0] != which]
    left = column
    right = min([c for c in others if c > column] + [left + 64])
    head_s, seam = table(folder / "seam.tsv")
    moved = 0
    for edit in seam:
        c, r = int(edit[0]), int(edit[1])
        if left <= c < right and top <= r < top + lift // 2 + 64:
            edit[0], edit[1] = str(c + dx), str(r + dy)
            moved += 1
    row[2], row[3] = str(column + dx), str(top + dy)
    (folder / "places.tsv").write_text("\n".join([head] + ["\t".join(r) for r in places]) + "\n")
    (folder / "seam.tsv").write_text("\n".join([head_s] + ["\t".join(e) for e in seam]) + "\n")
    print("%s: %s moved %s by %d (now column %s, row %s); %d hand edits moved with it"
          % (name, which, way, cells, row[2], row[3], moved))
    subprocess.run([sys.executable, str(ROOT / "tools/gs-maps/join_maps.py"), name], check=True)


if __name__ == "__main__":
    main()
