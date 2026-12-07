#!/usr/bin/env python3
"""The Free Roam pack: where Book 1's World Map has its random battles.

  tools/gs-packs/free_roam_regions.py

A Free Roam file walks The Lost Age's World Map, which has The Broken Seal's land 8 tiles (128
cells) further east and south. Book 1's battles are met where Book 1's own map gives a cell one of
its eight encounter regions (fdEncounterRollWorldMap, field_engine_encounter.c); this reads those
regions out of Book 1's ground (games/book1/src/world/blocks.tsv, the world's 256 by 256 cells of
the lower layer, the region in bits 24 to 30 of a cell) and writes them as runs along each row:

  games/tla/src/book1/free_roam_regions.inc

FREE_ROAM_REGION_ROWS is, for each of the 256 rows and one past them, where the row's runs start
in FREE_ROAM_REGION_RUNS; a run is the column it ends before (256 as 0) and its region, as
Book1WorldMapEncounterRules numbers it: 0 for none, 1 to 6 The Broken Seal's own, 7 the snowfield
(47 in the ground) and 8 Fuchin.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CELLS = 256
# The ground's region numbers that have rules, and the rules' numbers for them (the ground's
# modulo 20, as the engine reads them).
REGIONS = {1: 1, 2: 2, 3: 3, 4: 4, 5: 5, 6: 6, 47: 7, 8: 8}


def main():
    lines = (ROOT / "games/book1/src/world/blocks.tsv").read_text().rstrip("\n").split("\n")[1:]
    starts, runs, counts = [], [], {}
    for line in lines[:CELLS]:
        cells = [int(c) if c else 0 for c in line.split("\t")]
        cells = (cells + [0] * CELLS)[:CELLS]
        starts.append(len(runs))
        row = [REGIONS.get(c >> 24 & 0x7F, 0) for c in cells]
        for column, region in enumerate(row):
            counts[region] = counts.get(region, 0) + 1
            if column + 1 == CELLS or row[column + 1] != region:
                runs.append(((column + 1) & 0xFF, region))
    starts.append(len(runs))
    out = ["// Written by tools/gs-packs/free_roam_regions.py: Book 1's encounter regions, by the cell",
           "// of its own World Map. Cells with a region: "
           + ", ".join(f"{r}: {counts.get(r, 0)}" for r in range(1, 9)) + ".",
           "#define FREE_ROAM_REGION_ROWS \\"]
    for i in range(0, len(starts), 12):
        out.append("    " + " ".join(f"{v}," for v in starts[i:i + 12]) + " \\")
    out[-1] = out[-1][:-2]
    out.append("#define FREE_ROAM_REGION_RUNS \\")
    for i in range(0, len(runs), 8):
        out.append("    " + " ".join(f"{{{e}, {r}}}," for e, r in runs[i:i + 8]) + " \\")
    out[-1] = out[-1][:-2]
    (ROOT / "games/tla/src/book1/free_roam_regions.inc").write_text("\n".join(out) + "\n")
    print(len(runs), "runs", counts)


if __name__ == "__main__":
    main()
