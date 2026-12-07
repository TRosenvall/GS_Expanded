#!/usr/bin/env python3
"""The maps' edits made in the game, read out of a save file into the project: the World Map's,
and those of Book 1's local maps (below, "The local maps").

  tools/gs-maps/save_edits.py SAVE.sav          write the edits into the maps' sources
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

The local maps. In a Free Roam file any of Book 1's towns, caves and rooms opens an editor too
(the same keys), in which a rectangle of the map's cells is copied to another place of the same
map. Such an edit is one entry of the same list: the map (its row of the engine's table of maps,
games/tla/src/map/resources.s), the layer mode, the source's column and row, the destination's,
the width and the height, in cells of 16 pixels counted in each layer from the layer's own start
in the map's grid. The modes are all (the three layers' pictures and the ground), pictures,
ground (a cell's behavior, attribute, shape, and the layer and priority it gives an actor), and
layer0, layer1, layer2 (one layer's pictures).

They are played here in the order they were made, as the game plays them when it loads the map:

  an ordinary map   on its tables in games/book1/src/map/<map>/ (grid_picture, grid_behavior,
                    grid_shape, shape_grid, grid_actors), every language's edition of them;
  a joined place    (tools/gs-maps/joined/<name>/) by adding the rectangles to its edits.tsv,
                    which join_maps.py plays on the joined ground. The place is then joined again.

Unlike the World Map's cells, a copy played twice is not always the same as once (a copy from
cells an earlier one changed): bring a save's local edits in once, build, then forget them on the
cartridge before making more. Rows already at the end of a joined place's edits.tsv are not added
a second time.
"""
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import world_tiled  # noqa: E402  (its base() and listed(), and the list's place)
from join_maps import BOOK, EDIT_MODES, ROOT, camel, table  # noqa: E402
from town_tiled import decode, editions, encode, read_grid, write_grid  # noqa: E402

SECTOR = 15
SECTOR_SIZE = 4096
MAGIC = b"GSME"
VERSIONS = (1, 2, 3)  # 1 has no checkpoints, 2 no local maps
LOCAL = 0x8000  # in an entry's first halfword: a local map's copy
SIZE = 128  # a local map's grid
CHECKPOINT = 0xffff
MAX = 510
SHIFT_CELLS = world_tiled.SHIFT * 16  # The Broken Seal's cell is The Lost Age's less this


def read(path):
    """The save's edits: the World Map's, {(layer, column, row): tiles} by The Lost Age's cells,
    the last word on a cell winning; how many checkpoints lie among them; and the local maps'
    copies in order, (map row, mode, source column, row, destination column, row, width, height).
    """
    data = Path(path).read_bytes()
    if len(data) < (SECTOR + 1) * SECTOR_SIZE:
        raise SystemExit("%s is %d bytes: not a 64 KB flash save" % (path, len(data)))
    sector = data[SECTOR * SECTOR_SIZE:(SECTOR + 1) * SECTOR_SIZE]
    if all(byte == 0xff for byte in sector):
        return {}, 0, []
    magic, version, count, checksum = struct.unpack_from("<4sHHI", sector, 0)
    if magic != MAGIC:
        raise SystemExit("sector 15 is neither erased nor the editor's (no GSME at 0xF000)")
    if version not in VERSIONS:
        raise SystemExit("the edits are of version %d; this reads versions 1 to 3" % version)
    if count > MAX:
        raise SystemExit("the sector claims %d edits; it holds %d at most" % (count, MAX))
    body = sector[16:16 + 8 * count]
    if (sum(body) + count) & 0xffffffff != checksum:
        raise SystemExit("the edits' checksum is wrong: the sector is damaged or half written")
    edits = {}
    checkpoints = 0
    copies = []
    for i in range(count):
        column, row, a, b, c, d = struct.unpack_from("<HH4B", body, 8 * i)
        if column == CHECKPOINT:
            checkpoints += 1
        elif column & LOCAL:
            mode = (column >> 12) & 7
            if mode >= len(EDIT_MODES):
                raise SystemExit("entry %d has a layer mode this does not know (%d)" % (i, mode))
            copies.append((column & 0xfff, EDIT_MODES[mode], row & 255, row >> 8, a, b, c, d))
        else:
            edits[row >> 15, column & 511, row & 511] = (a, b, c, d)
    return edits, checkpoints, copies


def map_folders():
    """The folder of games/book1/src/map behind each row of the engine's table of maps (MapsWork,
    which a local edit names its map by): the rows of games/tla/src/map/resources.s in order,
    Book 1's (map_rows.inc) where that file includes them. A row's second name is its layout,
    Field<the folder's name in capitals>; two rows may share one."""
    layouts = []
    for line in (ROOT / "games/tla/src/map/resources.s").read_text().split("\n"):
        words = line.replace(",", " ").split()
        if words[:1] == [".include"] and "map_rows.inc" in line:
            for row in (BOOK / "map_rows.inc").read_text().split("\n"):
                row = row.replace(",", " ").split()
                if row[:1] == ["map"]:
                    layouts.append(row[2])
        elif words[:1] == ["map"] and line[:1] in "\t ":
            layouts.append(words[2])
    by_layout = {"Field" + camel(f.name): f.name for f in (BOOK / "map").iterdir() if f.is_dir()}
    return {i: by_layout[layout] for i, layout in enumerate(layouts) if layout in by_layout}


def copy_plane(get, put, layers, copy, pictures):
    """Plays one copy on one of a map's tables, as the game does (fdLocalEditCopy): in each layer
    the mode names, the cells counted from the layer's start; from a spare copy of the source, so
    a rectangle may lie over its own copy; a layer that starts where an earlier one does once."""
    sx, sy, dx, dy, w, h = copy[2:]
    mode = copy[1]
    for layer, (ox, oy) in enumerate(layers[:3]):
        if mode.startswith("layer"):
            if not pictures or mode != "layer%d" % layer:
                continue
        elif mode == ("ground" if pictures else "pictures") or (ox, oy) in layers[:layer]:
            continue
        if ox + max(sx, dx) + w > SIZE or oy + max(sy, dy) + h > SIZE:
            continue
        taken = [[get(ox + sx + x, oy + sy + y) for x in range(w)] for y in range(h)]
        for y in range(h):
            for x in range(w):
                put(ox + dx + x, oy + dy + y, taken[y][x])


def play_on_tables(name, copies):
    """An ordinary map's copies, played on every edition of its tables. Returns what was written:
    [(file name, cells changed)]."""
    folder = BOOK / "map" / name
    layers = [(int(r[0]) // 2, int(r[1]) // 2) for r in table(folder / "layers.tsv")]
    written = []
    for stem in ("grid_picture", "grid_behavior", "grid_shape", "shape_grid"):
        pictures = stem == "grid_picture"
        for file in editions(folder, stem):
            head, grid = read_grid(file)
            if pictures:
                grid = decode(grid)
            was = [row[:] for row in grid]

            def put(x, y, value):
                grid[y][x] = value

            for copy in copies:
                copy_plane(lambda x, y: grid[y][x], put, layers, copy, pictures)
            changed = sum(a != b for old, new in zip(was, grid) for a, b in zip(old, new))
            if changed:
                write_grid(file, head, encode(grid) if pictures else grid)
                written.append((file.name, changed))
    # The few cells that give an actor a layer and a priority: part of the ground.
    for file in editions(folder, "grid_actors"):
        lines = file.read_text().rstrip("\n").split("\n")
        cells = {}
        for line in lines[1:]:
            x, y, *rest = line.split("\t")
            cells[int(x), int(y)] = tuple(rest)
        was = dict(cells)

        def put_actor(x, y, value):
            if value is None:
                cells.pop((x, y), None)
            else:
                cells[x, y] = value

        for copy in copies:
            copy_plane(lambda x, y: cells.get((x, y)), put_actor, layers, copy, False)
        if cells != was:
            rows = ["\t".join([str(x), str(y), *rest]) for (x, y), rest in sorted(cells.items(), key=lambda c: (c[0][1], c[0][0]))]
            file.write_text("\n".join(lines[:1] + rows) + "\n")
            written.append((file.name, len(set(cells.items()) ^ set(was.items()))))
    return written


def add_to_joined(name, copies):
    """A joined place's copies, added to its edits.tsv. Returns how many rows were added."""
    path = ROOT / "tools/gs-maps/joined" / name / "edits.tsv"
    head = "source_column\tsource_row\tcolumn\trow\twidth\theight\tmode"
    lines = path.read_text().rstrip("\n").split("\n") if path.exists() else [head]
    rows = ["\t".join([*map(str, copy[2:]), copy[1]]) for copy in copies]
    if lines[-len(rows):] == rows:
        return 0
    path.write_text("\n".join(lines + rows) + "\n")
    return len(rows)


def local_maps(copies, only_list):
    """Prints the local maps' copies and, unless only listing, plays them on the sources."""
    folders = map_folders()
    by_map = {}
    for copy in copies:
        name = folders.get(copy[0])
        if name is None:
            raise SystemExit("an edit names map row %d, which is no map of Book 1's" % copy[0])
        by_map.setdefault(name, []).append(copy)
        print("%s (map row %d)  %d by %d cells from column %d row %d to column %d row %d  %s"
              % (name, copy[0], copy[6], copy[7], copy[2], copy[3], copy[4], copy[5], copy[1]))
    print("%d local map edit%s on %d map%s" % (len(copies), "" if len(copies) == 1 else "s",
                                               len(by_map), "" if len(by_map) == 1 else "s"))
    if only_list:
        return
    joined_root = ROOT / "tools/gs-maps/joined"
    join = []
    for name, own in by_map.items():
        if (joined_root / name).is_dir():
            added = add_to_joined(name, own)
            print("%s: %s" % (name, "%d rows added to its edits.tsv" % added if added
                              else "its edits.tsv ends with these rows already: nothing added"))
            if added and name not in join:
                join.append(name)
            continue
        written = play_on_tables(name, own)
        if not written:
            print("%s: nothing differs from the map as it is" % name)
            continue
        print("%s: rewrote %s" % (name, ", ".join("%s (%d cells)" % w for w in written)))
        for places in sorted(joined_root.glob("*/places.tsv")):
            if any(row[0] == name for row in table(places)) and places.parent.name not in join:
                join.append(places.parent.name)
    for name in join:
        print("joining %s again" % name)
        subprocess.run([sys.executable, str(ROOT / "tools/gs-maps/join_maps.py"), name], check=True,
                       stdout=subprocess.DEVNULL)
    print("now build:  python3 tools/gs-book1/cut_playtest.py")


def main():
    arguments = sys.argv[1:]
    only_list = "--list" in arguments
    arguments = [a for a in arguments if a != "--list"]
    if len(arguments) != 1:
        raise SystemExit(__doc__)
    edits, checkpoints, copies = read(arguments[0])
    if not edits and not copies:
        print("no edits in", arguments[0])
        return
    print("%d checkpoint%s in the save" % (checkpoints, "" if checkpoints == 1 else "s"))
    if copies:
        local_maps(copies, only_list)
    if not edits:
        return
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
