#!/usr/bin/env python3
"""The World Map's edits made in the game, read out of a save file into the project.

  tools/gs-maps/save_edits.py SAVE.sav          merge the edits into the Free Roam pack's map
  tools/gs-maps/save_edits.py --list SAVE.sav   only print them

In a Free Roam file the World Map has an editor (hold L and press SELECT on foot; docs/packs.md,
"The map editor"). What it changes is kept on the cartridge, not in a file of the game's: in flash
sector 15, the last 4,096 bytes of the 64 KB save file an emulator keeps (offset 0xF000), which
the game's saves never use. The sector's layout is in games/tla/include/book1/map_edits.h: the
magic "GSME", a version, a count and a checksum, then entries of 8 bytes in the order they were
made: an edit is a changed cell of a layer (its column and row on The Lost Age's map, the layer,
its four small tiles), and an entry whose column is 0xFFFF is a checkpoint set in the editor
(L+A), which the editor can go back to. Of two edits of one cell the later counts. Checkpoints
mean nothing here: every edit the save holds is merged, and the count of checkpoints is printed.

Each edit becomes a row of tools/gs-packs/free_roam_world.tsv, which goes by The Broken Seal's
cell coordinates (The Lost Age's less 128): the cell takes the edit's four small tiles, whatever
the list had for it. The list's other cells are kept, and a cell that ends as The Lost Age's own
map has it is dropped from the list. Then free_roam_world.py is run, which writes the cells the
game is built with; build as usual after it.

A save file of before the editor has that sector erased (all 0xFF): it holds no edits, and
nothing is changed. A sector that fails its checks is refused.

Once the edits are built into the game, the same edits still on the cartridge do no harm: they
draw what the map now has. They still take up the cartridge's room for 510 edits, so forget them
in the editor (hold L and R, press START, then A) before making more. A save file from another
cartridge has edits of its own: this merges whatever the given file holds.
"""
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import world_tiled  # noqa: E402  (its base() and listed(), and the list's place)

SECTOR = 15
SECTOR_SIZE = 4096
MAGIC = b"GSME"
VERSIONS = (1, 2)  # 1 has no checkpoints
CHECKPOINT = 0xffff
MAX = 510
SHIFT_CELLS = world_tiled.SHIFT * 16  # The Broken Seal's cell is The Lost Age's less this


def read(path):
    """The save's edits, {(layer, column, row): tiles} by The Lost Age's cells, the last word on
    a cell winning; and how many checkpoints lie among them."""
    data = Path(path).read_bytes()
    if len(data) < (SECTOR + 1) * SECTOR_SIZE:
        raise SystemExit("%s is %d bytes: not a 64 KB flash save" % (path, len(data)))
    sector = data[SECTOR * SECTOR_SIZE:(SECTOR + 1) * SECTOR_SIZE]
    if all(byte == 0xff for byte in sector):
        return {}, 0
    magic, version, count, checksum = struct.unpack_from("<4sHHI", sector, 0)
    if magic != MAGIC:
        raise SystemExit("sector 15 is neither erased nor the editor's (no GSME at 0xF000)")
    if version not in VERSIONS:
        raise SystemExit("the edits are of version %d; this reads versions 1 and 2" % version)
    if count > MAX:
        raise SystemExit("the sector claims %d edits; it holds %d at most" % (count, MAX))
    body = sector[16:16 + 8 * count]
    if (sum(body) + count) & 0xffffffff != checksum:
        raise SystemExit("the edits' checksum is wrong: the sector is damaged or half written")
    edits = {}
    checkpoints = 0
    for i in range(count):
        column, row, a, b, c, d = struct.unpack_from("<HH4B", body, 8 * i)
        if column == CHECKPOINT:
            checkpoints += 1
            continue
        edits[row >> 15, column & 511, row & 511] = (a, b, c, d)
    return edits, checkpoints


def main():
    arguments = sys.argv[1:]
    only_list = "--list" in arguments
    arguments = [a for a in arguments if a != "--list"]
    if len(arguments) != 1:
        raise SystemExit(__doc__)
    edits, checkpoints = read(arguments[0])
    if not edits:
        print("no edits in", arguments[0])
        return
    print("%d checkpoint%s in the save" % (checkpoints, "" if checkpoints == 1 else "s"))
    quad, cells = world_tiled.base(), world_tiled.listed()
    added = changed = same = dropped = 0
    for (layer, column, row), tiles in sorted(edits.items(), key=lambda item: (item[0][0], item[0][2], item[0][1])):
        # The list's column and row; the far west and north of The Lost Age's map wrap round.
        cell = (layer, (column - SHIFT_CELLS) % 512, (row - SHIFT_CELLS) % 512)
        was = quad(*cell)
        had = cells.get(cell)
        if tiles == (had if had is not None else was):
            what = "as the list has it" if had is not None else "as the map has it"
            same += 1
        elif tiles == was:
            what = "back to the map's own: dropped from the list"
            dropped += 1
            if not only_list:
                del cells[cell]
        else:
            what = "changes the list's %s" % " ".join(map(str, had)) if had is not None else "new"
            changed += had is not None
            added += had is None
            if not only_list:
                cells[cell] = tiles
        print("%s  column %3d row %3d (The Lost Age's %3d, %3d)  %-15s  %s"
              % (("ground", "upper ")[layer], cell[1], cell[2], column, row,
                 " ".join(map(str, tiles)), what))
    print("%d edited cells: %d new cells, %d changed, %d dropped, %d already so"
          % (len(edits), added, changed, dropped, same))
    if only_list:
        return
    if added + changed + dropped == 0:
        print("nothing to change in", world_tiled.LIST.relative_to(world_tiled.ROOT))
        return
    out = ["column\trow\tlayer\ttiles"]
    for (layer, c, r), tiles in sorted(cells.items(), key=lambda item: (item[0][0], item[0][2], item[0][1])):
        out.append("%d\t%d\t%d\t%s" % (c, r, layer, " ".join(str(t) for t in tiles)))
    world_tiled.LIST.write_text("\n".join(out) + "\n")
    print("wrote", world_tiled.LIST.relative_to(world_tiled.ROOT), "(%d cells)" % len(cells))
    subprocess.run([sys.executable, str(world_tiled.ROOT / "tools/gs-packs/free_roam_world.py")], check=True)


if __name__ == "__main__":
    main()
