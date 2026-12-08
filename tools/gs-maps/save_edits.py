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

A paint. The same editor's paint mode puts one 8-pixel tile of the map's tileset on a quarter
of a cell of one picture layer: an entry of mode 6 with the cell's column and row, the layer, the
quarter (0 top left, 1 top right, 2 bottom left, 3 bottom right) and the tile as the map's table
of cell pictures holds one (its number as the layer counts it, its flips, its palette row). The
cell's new picture is its own with that quarter changed. Paints are played in their turn among
the copies:

  an ordinary map   the picture is looked for in the map's metatile_tiles.tsv and added as a new
                    row at its end if it is not there (4,095 rows at most); the cell of
                    grid_picture.tsv takes its number, in every language's edition. A tile that
                    is not of the map's own tileset (a number below the layer's first slot) is
                    refused;
  a joined place    the game's tile is a slot of the place's one tileset and its palette row a
                    row of the one palette, both numbered by join_maps.py. They are turned
                    through the place's origins.tsv into a map's own slot and palette row, and
                    the paint is added to edits.tsv in that form (join_maps.py, "Paints"), so
                    that it still names the same tile when the place is numbered again. Run this
                    against the place as it was joined for the build the save was made with.

A stamp. In paint mode a rectangle of quarter cells (8 pixels each; B held while the cursor
moves) can be laid elsewhere on the same layer: an entry of mode 7 with the source's column and
row and the destination's in quarter cells (a cell's column times 2, plus 1 for its right half),
the width and height in quarters (16 at most) and the layer. It says what was copied where, as a
copy does, and is played in its turn: every cell the destination touches takes the picture that
is its own with those quarters changed to what the source's quarters then show.
  an ordinary map   on metatile_tiles.tsv and grid_picture.tsv, as a paint is;
  a joined place    a row of edits.tsv with a copy's fields in quarter cells and the mode
                    stamp0, stamp1 or stamp2 (join_maps.py, "Stamps").
Unlike the World Map's cells, a copy played twice is not always the same as once (a copy from
cells an earlier one changed): bring a save's local edits in once, build, then forget them on the
cartridge before making more. Rows already at the end of a joined place's edits.tsv are not added
a second time.

The editor build (docs/bigsave-test.md) keeps the edits in the second bank of a 128 KB save
instead: a header at 0x10000 and its copy, the World Map's list in a sector of sector 15's form at
0x12000, the local maps' list from 0x13000 on (map_edits.h, "The editor build"). A store of
version 3, 4 or 5 (3 from 8 December; 4 adds the drawn tiles; 5 the redrawn sprite frames, which
tools/gs-maps/save_sprites.py brings in, and a header of 296 bytes) has entries of 12 bytes, 341 a sector and 4,433 at most, whose
columns and rows are halfwords: a joined place may be more than 256 cells across. A store of
version 1 or 2 has sector 15's entries of 8 bytes, 512 a sector; the game widens one as it
starts, and this reads either. (A version 3 store whose header says the widening was cut short
is not read: start the game once on the save, which finishes it.) A 128 KB file whose second bank has a header that passes its checks is read
from there, the World Map's entries first, and sector 15 is not looked at; any other file is read
from sector 15. A line says which was read.

A joined place that was grown north or west (grow_place.py) has its cells moved. The sector's
word at 0x0C is the layout a save's edits were made under, and edits of the place made before it
was grown are moved by as many chunks with a message, as the game itself moves them; with more
than one joined place, where the word cannot say which one moved, they are left out.

Drawn tiles. The editor build's pixel editor draws the 8-pixel tiles themselves (docs/packs.md,
"The pixel editor"), and a store of version 4 keeps them beside the entries, from its last
sector down (map_edits.h, "The drawn tiles"): the map the tile was drawn on, which of its three
sheets of 512, the slot and the 64 pixels. --list prints each with its pixels (a digit a pixel,
its colour number 1 to f; a dot is clear). Bringing them in writes

  an ordinary map   the pixels, as colour numbers, into tiles_a.png, tiles_b.png or tiles_c.png of
                    the tileset the map's row of map_rows.inc names
                    (games/book1/src/graphics/tileset/), so every map drawn with that sheet has
                    the tile, as in the game; the picture keeps its palette and its 4 bits;
  a joined place    its tiles.tsv (join_maps.py, "Drawn tiles"): a tile drawn over one of the
                    place's tiles by that tile's origin, one drawn in a slot that held none as a
                    custom tile with a number of its own, which the save's paints of that slot
                    then name. The place is joined again; its maps' own sheets are not changed.

The next build's ROM has the tiles, and the game drops a drawn tile's record by itself the first
time a map with its sheet is loaded on that ROM (the ROM's tile in the slot is no longer the one
the record was drawn over). Bringing the same save in twice writes the same tiles again.

Run-time chunks. In the editor build a joined place can be given rows and columns of empty chunks
from inside the game's editor (map_edits.h, "Run-time chunks"). The store's header (version 2 on)
keeps how many on each side of which place, and the layout number and the chunks of the ROM's
place they were added to; --list prints them. Bringing the edits in first grows the place's
sources by those counts, exactly as `grow_place.py NAME SIDE COUNT` would for each side (grow.tsv
and every table that counts in the place's cells), so that the sources are laid out as the
entries were made; then the entries are added as ever, and the place is joined again. The next
build's ROM has the chunks itself: its layout number is the one in the store's header, and its
place is no longer the one the counts were made on, so the game drops the counts as it starts
and leaves the entries where they are. Running this again on the same save, before or after that
build, finds the sources grown already and grows nothing. If the sources are laid out neither as
the save's ROM was nor as that ROM grown by the counts (the place was grown on the Mac in
between), nothing is written: bake a save's run-time chunks before growing the place by hand.

An outermost row or column of run-time chunks that no entry reads from or writes to is left out
(a line says so), row after row from the outside, as the game's editor gives such a one back when
it is left (local_map_editor.c, edGiveBack): a save taken while the editor was open, or from a
build before 9 December, may still count one. Left out on the north or the west, the entries are
moved by as many cells, and the same save on the next build is moved the same by the game. With
the last one on the south or the east, the cells between the ROM's ground's end and its chunks'
end count as that row's or column's (the record's two gap bytes; a record written before 9
December has none, and the place's own seam_<name>.inc is asked while it is still as the save's
ROM had it).
"""
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import world_tiled  # noqa: E402  (its base() and listed(), and the list's place)
from join_maps import BOOK, EDIT_MODES, ROOT, art_of, camel, layout_number, read_grow, table  # noqa: E402
from town_tiled import decode, editions, encode, read_grid, write_grid  # noqa: E402

SECTOR = 15
SECTOR_SIZE = 4096
MAGIC = b"GSME"
VERSIONS = (1, 2, 3)  # 1 has no checkpoints, 2 no local maps
LOCAL = 0x8000  # in an entry's first halfword: a local map's copy
SIZE = 128  # a local map's grid
CHECKPOINT = 0xffff
PAINT = 6  # a local edit's mode: a paint
STAMP = 7  # and a stamp: quarter cells copied on one layer
PICTURES = 4095  # a map's cell pictures at most
ZONE = 512  # tiles in a char block
FLIPS = ("", "h", "v", "hv")
QUARTERS = ("top left", "top right", "bottom left", "bottom right")
MAX = 510
SHIFT_CELLS = world_tiled.SHIFT * 16  # The Broken Seal's cell is The Lost Age's less this


BANK = 0x10000  # a 128 KB save's second bank starts here: the editor build's store
STORE_MAGIC = b"GSEB"
STORE_WORLD = 2  # its sectors: the header and its copy, the World Map's list, the local maps'
STORE_FIRST = 3
STORE_SECTORS = 13
STORE_PER_SECTOR = {1: 512, 2: 512, 3: 341, 4: 341, 5: 341}  # entries a data sector, by the store's version
STORE_ENTRY = {1: 8, 2: 8, 3: 12, 4: 12, 5: 12}  # and an entry's bytes
STORE_HEADER = {1: 228, 2: 276, 3: 288, 4: 288, 5: 296}  # a header's bytes by its version, the checksum its last word
STORE_PENDING = 0x110  # version 3: data sectors still to widen (the game was cut short doing it)
COORDINATE_MAX = 255  # the most an entry's column or row can say: 65,535 in a version 3 store
STORE_GROWN = 0xE0  # version 2: four records of run-time chunks, 12 bytes each
# The run-time chunks the store's header has (version 2): [map row, north, south, west, east, the
# ROM's layout number they were added to, that ROM's chunksX, chunksY, and how many cells its last
# chunks had past its ground's end across and down] for each record in use.
GROWN = []
# The tiles drawn in the game that the store has (version 4; map_edits.h, "The drawn tiles"):
# (map row, sheet 0 to 2, slot 0 to 511, the tile's 64 pixels a byte each, row after row).
TILES = []
STORE_SPRITES = 0x11C  # version 5: the sectors of redrawn sprite frames, a bit each (save_sprites.py)
STORE_TILE_SECTORS = 0x0E  # version 4: how many of the last data sectors hold drawn tiles
STORE_TILE_COUNTS = 0x44  # and each one's count of records, in the data sector's `maps` word
TILE_RECORD = 40


def tile_hash(pixels):
    """A tile's number as the game makes it (syMapTileHash), from its 8 words."""
    value = 0x47534554
    for word in pixels:
        value = ((value << 5 | value >> 27) ^ word) & 0xffffffff
    return (value ^ value >> 16) & 0xffff


def read_tiles(data, header):
    """The drawn tiles of a version 4 store into TILES; a record that fails its check is left
    out, as the game leaves it."""
    del TILES[:]
    bad = 0
    for index in range(struct.unpack_from("<H", header, STORE_TILE_SECTORS)[0]):
        sector = STORE_SECTORS - 1 - index
        used = struct.unpack_from("<I", header, STORE_TILE_COUNTS + 4 * sector)[0]
        for i in range(min(used, SECTOR_SIZE // TILE_RECORD)):
            sheet, slot, check, rom, *pixels = struct.unpack_from(
                "<4H8I", data, BANK + (STORE_FIRST + sector) * SECTOR_SIZE + i * TILE_RECORD)
            if (check != (tile_hash(pixels) + sheet * 3 + slot * 5 + rom * 7 + 1) & 0xffff or slot >= ZONE
                    or sheet >> 12 > 2):
                bad += 1
                continue
            TILES.append((sheet & 0xfff, sheet >> 12, slot,
                          bytes(pixels[p >> 3] >> (p & 7) * 4 & 15 for p in range(64))))
    if bad:
        print("%d drawn tile record(s) fail their check: left out, as the game leaves them" % bad)


def words(data):
    """The sum of the bytes' 32-bit words, as the store's sums are."""
    return sum(struct.unpack("<%dI" % (len(data) // 4), data)) & 0xffffffff


def read_sector(sector, name, where):
    """The entries' bytes and the layout word of a sector in sector 15's form."""
    magic, version, count, checksum = struct.unpack_from("<4sHHI", sector, 0)
    if magic != MAGIC:
        raise SystemExit("%s is neither erased nor the editor's (no GSME at %s)" % (name, where))
    if version not in VERSIONS:
        raise SystemExit("the edits are of version %d; this reads versions 1 to 3" % version)
    if count > MAX:
        raise SystemExit("%s claims %d edits; it holds %d at most" % (name, count, MAX))
    body = sector[16:16 + 8 * count]
    if (sum(body) + count) & 0xffffffff != checksum:
        raise SystemExit("the edits' checksum is wrong: %s is damaged or half written" % name)
    return body, struct.unpack_from("<I", sector, 12)[0]


def read_store(data):
    """The editor build's store in a 128 KB save's second bank (map_edits.h, "The editor build"):
    the bytes of its entries of 8 bytes (the World Map's list, and then the local maps' of a
    store before version 3), the layout word, and the bytes of a version 3 store's local entries
    of 12 bytes. None when the file has no second bank or the bank has no header that passes its checks."""
    if len(data) < 2 * BANK:
        return None
    for copy in (0, 1):
        magic, version, count, layout, marks = struct.unpack_from("<4sHHIH", data, BANK + copy * SECTOR_SIZE)
        header = data[BANK + copy * SECTOR_SIZE:][:STORE_HEADER.get(version, 0)]
        if (magic == STORE_MAGIC and header and count <= STORE_SECTORS * STORE_PER_SECTOR[version]
                and words(header[:-4]) == struct.unpack_from("<I", header, len(header) - 4)[0]):
            break
    else:
        return None
    del GROWN[:]
    if version >= 2:
        for i in range(4):
            record = struct.unpack_from("<H4BHBBBB", header, STORE_GROWN + 12 * i)
            if any(record[1:5]):
                GROWN.append(list(record))
    if version >= 4:
        read_tiles(data, header)
    if version >= 3 and struct.unpack_from("<H", header, STORE_PENDING)[0]:
        raise SystemExit("the store's entries are half widened (the game was cut short as it carried an older\n"
                         "store over): start the game once on this save, which finishes it, and send it again")
    sums = struct.unpack_from("<%dI" % STORE_SECTORS, header, 16)
    per, size = STORE_PER_SECTOR[version], STORE_ENTRY[version]
    wide = b""
    world = data[BANK + STORE_WORLD * SECTOR_SIZE:][:SECTOR_SIZE]
    body = b""
    if world[:4] == MAGIC:
        body = read_sector(world, "the store's World Map sector", "0x12000")[0]
    world_count = len(body) // 8
    left_out = 0
    for sector in range((count + per - 1) // per):
        used = min(per, count - sector * per)
        part = data[BANK + (STORE_FIRST + sector) * SECTOR_SIZE:][:size * used]
        if words(part) != sums[sector]:
            print("data sector %d (entries %d to %d) fails its sum: left out, as the game leaves it"
                  % (sector, sector * per, sector * per + used - 1))
            left_out += used
            continue
        if size == 8:
            body += part
        else:
            wide += part
    print("read the editor build's store (version %d) in the second bank%s: %d World Map entries, %d of the local maps'%s"
          % (version, " (its header's copy)" if copy else "", world_count, count - left_out,
             ", %d drawn tiles" % len(TILES) if version >= 4 else ""))
    if version >= 5 and struct.unpack_from("<I", header, STORE_SPRITES)[0]:
        # (Version 5: the header's word of the sectors that hold redrawn sprite frames.)
        print("the store also has redrawn sprite frames: tools/gs-maps/save_sprites.py brings those in")
    return body, layout, wide


def read(path):
    """The save's edits: the World Map's, {(layer, column, row): tiles} by The Lost Age's cells,
    the last word on a cell winning; how many checkpoints lie among them; and the local maps'
    edits in order: a copy is (map row, mode, source column, row, destination column, row, width,
    height), a paint (map row, "paint", column, row, layer, quarter, tile number, flip, palette
    row), the flip 1 for left to right plus 2 for upside down; a stamp (map row, "stamp", source
    column, row, destination column, row, width, height, layer), in quarter cells.
    """
    data = Path(path).read_bytes()
    if len(data) < (SECTOR + 1) * SECTOR_SIZE:
        raise SystemExit("%s is %d bytes: not a 64 KB flash save" % (path, len(data)))
    global LAYOUT, COORDINATE_MAX
    store = read_store(data)
    wide = b""
    if store is not None:
        body, LAYOUT, wide = store
        count = len(body) // 8
        if wide:
            COORDINATE_MAX = 65535
    else:
        if len(data) >= 2 * BANK:
            print("the second bank holds no store of the editor build: reading sector 15")
        sector = data[SECTOR * SECTOR_SIZE:(SECTOR + 1) * SECTOR_SIZE]
        if all(byte == 0xff for byte in sector):
            return {}, 0, []
        body, LAYOUT = read_sector(sector, "sector 15", "0xF000")
        count = len(body) // 8
    edits = {}
    checkpoints = 0
    copies = []
    for i in range(count):
        column, row, a, b, c, d = struct.unpack_from("<HH4B", body, 8 * i)
        if column == CHECKPOINT:
            checkpoints += 1
        elif column & LOCAL:
            mode = (column >> 12) & 7
            if mode == PAINT:
                tile = a | b << 8
                copies.append((column & 0xfff, "paint", row & 255, row >> 8, (c >> 2) & 3, c & 3,
                               tile & 1023, (tile >> 10) & 3, tile >> 12))
            elif mode == STAMP:
                copies.append((column & 0xfff, "stamp", row & 255, row >> 8, a, b, (c & 15) + 1, (c >> 4) + 1, d & 3))
            elif mode >= len(EDIT_MODES):
                raise SystemExit("entry %d has a layer mode this does not know (%d)" % (i, mode))
            else:
                copies.append((column & 0xfff, EDIT_MODES[mode], row & 255, row >> 8, a, b, c, d))
        else:
            edits[row >> 15, column & 511, row & 511] = (a, b, c, d)
    # A version 3 store's local entries: the same in 12 bytes, columns and rows halfwords, a
    # paint's tile where a copy has its destination's column.
    for i in range(len(wide) // 12):
        column, sx, sy, dx, dy, c, d = struct.unpack_from("<H4H2B", wide, 12 * i)
        mode = (column >> 12) & 7
        if column == CHECKPOINT:
            checkpoints += 1
        elif not column & LOCAL:
            raise SystemExit("local entry %d is no local map's edit (%04x)" % (i, column))
        elif mode == PAINT:
            copies.append((column & 0xfff, "paint", sx, sy, (c >> 2) & 3, c & 3, dx & 1023, (dx >> 10) & 3, dx >> 12))
        elif mode == STAMP:
            copies.append((column & 0xfff, "stamp", sx, sy, dx, dy, (c & 15) + 1, (c >> 4) + 1, d & 3))
        elif mode >= len(EDIT_MODES):
            raise SystemExit("local entry %d has a layer mode this does not know (%d)" % (i, mode))
        else:
            copies.append((column & 0xfff, EDIT_MODES[mode], sx, sy, dx, dy, c, d))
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


def check_paint(name, bases, paint):
    """Refuses an ordinary map's paint whose tile is not of the map's own tileset."""
    column, row, layer, quarter, tile = paint[2:7]
    if not 0 <= bases[layer] * ZONE + tile - ZONE < 3 * ZONE:
        raise SystemExit("%s: the paint at column %d row %d of layer %d (%s) uses tile %d, which is "
                         "not of the map's own tileset (layer %d's first is %d). Nothing was written"
                         % (name, column, row, layer, QUARTERS[quarter], tile, layer,
                            ZONE - bases[layer] * ZONE))


def map_bases(name):
    """Each layer's character base, from the map's header: its tile 0 is tileset slot
    base * 512 - 512."""
    return [int(v) for v in table(BOOK / "map" / name / "header.tsv")[0][7:10]]


def same_picture(a, b):
    """Whether two rows of the picture table are one picture (an empty palette is 0)."""
    return all((a[i], a[i + 1], a[i + 2] or "0") == (b[i], b[i + 1], b[i + 2] or "0") for i in range(0, 12, 3))
def stamp_picture(name, pictures, grid, layers, stamp):
    """Plays one stamp on a map's picture grid, as the game does (fdLocalEditStampCells): the
    source's quarters are read first, then each cell the destination touches takes the row of the
    picture table that is its own with those quarters changed, added if it is not there."""
    sx, sy, dx, dy, w, h, layer = stamp[2:]
    ox, oy = layers[layer]
    taken = {}
    for y in range(h):
        for x in range(w):
            cx, cy = (sx + x) >> 1, (sy + y) >> 1
            if ox + cx < SIZE and oy + cy < SIZE:
                quarter = ((sy + y) & 1) * 2 + ((sx + x) & 1)
                taken[x, y] = pictures[grid[oy + cy][ox + cx]][quarter * 3:quarter * 3 + 3]
    for cy in range(dy >> 1, ((dy + h - 1) >> 1) + 1):
        for cx in range(dx >> 1, ((dx + w - 1) >> 1) + 1):
            if ox + cx >= SIZE or oy + cy >= SIZE:
                continue
            picture = list(pictures[grid[oy + cy][ox + cx]])
            for quarter in range(4):
                key = (cx * 2 + (quarter & 1) - dx, cy * 2 + (quarter >> 1) - dy)
                if key in taken:
                    picture[quarter * 3:quarter * 3 + 3] = taken[key]
            for number, other in enumerate(pictures):
                if same_picture(picture, other):
                    break
            else:
                number = len(pictures)
                if number >= PICTURES:
                    raise SystemExit("%s: no room for a new cell picture (%d at most)" % (name, PICTURES))
                pictures.append(picture)
            grid[oy + cy][ox + cx] = number
def paint_picture(name, pictures, bases, grid, layers, paint):
    """Plays one paint on a map's picture grid, as the game does (fdLocalEditPaintCell): the
    cell takes the row of the picture table (pictures, each [tile, flip, palette] * 4 as the
    table's text has them) that is its own with the quarter changed, added if it is not there."""
    column, row, layer, quarter, tile, flip, pal = paint[2:]
    ox, oy = layers[layer]
    if ox + column >= SIZE or oy + row >= SIZE:
        return
    check_paint(name, bases, paint)
    picture = list(pictures[grid[oy + row][ox + column]])
    picture[quarter * 3:quarter * 3 + 3] = [str(tile), FLIPS[flip], str(pal)]
    same = lambda a, b: all(  # noqa: E731  (an empty palette is 0)
        (a[i], a[i + 1], a[i + 2] or "0") == (b[i], b[i + 1], b[i + 2] or "0") for i in range(0, 12, 3))
    for number, other in enumerate(pictures):
        if same(picture, other):
            break
    else:
        number = len(pictures)
        if number >= PICTURES:
            raise SystemExit("%s: no room for a new cell picture (%d at most)" % (name, PICTURES))
        pictures.append(picture)
    grid[oy + row][ox + column] = number


def play_on_tables(name, copies):
    """An ordinary map's copies and paints, played on every edition of its tables. Returns what
    was written: [(file name, cells changed)]."""
    folder = BOOK / "map" / name
    layers = [(int(r[0]) // 2, int(r[1]) // 2) for r in table(folder / "layers.tsv")]
    bases = map_bases(name)
    table_file = folder / "metatile_tiles.tsv"
    table_lines = table_file.read_text().rstrip("\n").split("\n")
    picture_rows = [(line.split("\t") + [""] * 12)[:12] for line in table_lines[1:]]
    had = len(picture_rows)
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
                if copy[1] == "stamp":
                    if pictures:
                        stamp_picture(name, picture_rows, grid, layers, copy)
                elif copy[1] != "paint":
                    copy_plane(lambda x, y: grid[y][x], put, layers, copy, pictures)
                elif pictures:
                    paint_picture(name, picture_rows, bases, grid, layers, copy)
            changed = sum(a != b for old, new in zip(was, grid) for a, b in zip(old, new))
            if changed:
                write_grid(file, head, encode(grid) if pictures else grid)
                written.append((file.name, changed))
    if len(picture_rows) > had:
        table_file.write_text("\n".join(table_lines + ["\t".join(row) for row in picture_rows[had:]]) + "\n")
        written.append((table_file.name, len(picture_rows) - had))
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
            if copy[1] not in ("paint", "stamp"):
                copy_plane(lambda x, y: cells.get((x, y)), put_actor, layers, copy, False)
        if cells != was:
            rows = ["\t".join([str(x), str(y), *rest]) for (x, y), rest in sorted(cells.items(), key=lambda c: (c[0][1], c[0][0]))]
            file.write_text("\n".join(lines[:1] + rows) + "\n")
            written.append((file.name, len(set(cells.items()) ^ set(was.items()))))
    return written


def joined_paint(name, origins, bases, paint):
    """A joined place's paint as a row of its edits.tsv: the game's tile and palette row turned
    through the place's origins.tsv into a map's own (join_maps.py, "Paints")."""
    column, row, layer, quarter, tile, flip, pal = paint[2:]
    slot = bases[layer] * ZONE + tile - ZONE
    where = "%s: the paint at column %d row %d of layer %d" % (name, column, row, layer)
    origin = next((r for r in origins if r[0] == "tile" and int(r[1]) == slot), None)
    if origin is None:
        raise SystemExit("%s uses tile %d (slot %d of the tileset), which holds no tile of the "
                         "place. Nothing was written" % (where, tile, slot))
    tile_map, own_slot, own_row, extra = origin[2], origin[3], origin[4], FLIPS.index(origin[5].strip("-"))
    rows = [(r[2], r[4]) for r in origins if r[0] == "palette" and int(r[1]) == pal]
    if not rows:
        raise SystemExit("%s uses palette row %d, which the place has not" % (where, pal))
    # The tile's own map and row if that row is this one, else its map's, else the first listed.
    rows.sort(key=lambda r: (r != (tile_map, own_row), r[0] != tile_map))
    return "\t".join([str(column), str(row), str(layer), str(quarter),
                      "%s:%s:%s:%s" % (tile_map, own_slot, own_row, FLIPS[flip ^ extra] or "-"),
                      "%s:%s" % rows[0], "paint"])


# A joined place's custom tiles that its origins.tsv does not list yet (drawn since it was joined):
# rows as origins.tsv's, by the place's name.
EXTRA_ORIGINS = {}


def place_origins(name):
    """A joined place's origins.tsv, and its custom tiles drawn since."""
    return [r + [""] * 6 for r in table(ROOT / "tools/gs-maps/joined" / name / "origins.tsv")
            + EXTRA_ORIGINS.get(name, [])]


def digits(pixels):
    return "".join("%x" % p for p in pixels)


def sheet_file(name, sheet):
    """The picture of an ordinary map's sheet (0 to 2: tiles_a, _b, _c.png of whichever tileset
    its row of map_rows.inc names), which must be one of Book 1's."""
    path = art_of(name)["abc"[sheet]]
    if path is None or BOOK not in path.parents:
        raise SystemExit("%s: its tiles %s are not a sheet of Book 1's (games/book1/src/graphics/tileset): "
                         "a tile drawn there cannot be written. Nothing was written" % (name, "ABC"[sheet]))
    return path


def drawn_tiles(folders, only_list):
    """Prints the store's drawn tiles and plans their writing: {a sheet's picture: {tile: pixels}}
    for the ordinary maps' and {a joined place: its tiles.tsv's rows} for the joined places'
    (join_maps.py, "Drawn tiles"). Nothing is written here."""
    joined_root = ROOT / "tools/gs-maps/joined"
    pictures, tables = {}, {}
    for row, sheet, slot, pixels in TILES:
        name = folders.get(row)
        if name is None:
            raise SystemExit("a drawn tile names map row %d, which is no map of Book 1's" % row)
        print("%s (map row %d)  drawn tile  sheet %s slot %d (tile %d of the three sheets)"
              % (name, row, "abc"[sheet], slot, sheet * ZONE + slot))
        for y in range(8):
            print("    " + "".join("%x" % p if p else "." for p in pixels[y * 8:y * 8 + 8]))
        if only_list:
            continue
        if not (joined_root / name).is_dir():
            pictures.setdefault(sheet_file(name, sheet), {})[slot] = pixels
            continue
        folder = joined_root / name
        if name not in tables:
            path = folder / "tiles.tsv"
            tables[name] = table(path) if path.exists() else []
            EXTRA_ORIGINS[name] = []
        rows = tables[name]
        at = sheet * ZONE + slot
        origin = next((r + [""] * 6 for r in place_origins(name) if r[0] == "tile" and int(r[1]) == at), None)
        if origin is None:
            # A slot that held no tile of the place: a custom tile, the one drawn in this slot
            # before if there is one, else a new number.
            old = next((r for r in rows if r[0].startswith("custom:") and r[1] == str(at)), None)
            number = int(old[0].split(":")[1]) if old else 1 + max(
                [int(r[0].split(":")[1]) for r in rows if r[0].startswith("custom:")], default=0)
            key, was, hint = "custom:%d" % number, "-", str(at)
            EXTRA_ORIGINS[name].append(["tile", str(at), "custom", str(number), "", "-"])
        elif origin[2] == "custom":
            key = "custom:%s" % origin[3]
            old = next((r for r in rows if r[0] == key), None)
            if old is None:
                raise SystemExit("%s: its origins.tsv lists custom tile %s, which its tiles.tsv has not. "
                                 "Nothing was written" % (name, origin[3]))
            was, hint = "-", old[1]
        else:
            if origin[2] != "-" and origin[4] == "":
                raise SystemExit("%s: slot %d is an animated tile, which is not drawn. Nothing was written"
                                 % (name, at))
            key, hint = "%s:%s:%s:%s" % (origin[2], origin[3], origin[4], origin[5] or "-"), "-"
            old = next((r for r in rows if r[0] == key), None)
            if old:
                was = old[2]
            else:
                # The place's tileset as the last join wrote it: nothing was drawn over this tile yet.
                from PIL import Image
                image = Image.open(BOOK / "graphics/tileset" / name / ("tiles_%s.png" % "abc"[sheet])).load()
                was = digits(image[slot % 32 * 8 + p % 8, slot // 32 * 8 + p // 8] for p in range(64))
        tables[name] = rows = [r for r in rows if r[0] != key] + [[key, hint, was, digits(pixels)]]
    return pictures, tables


def write_drawn_tiles(pictures, tables):
    """Writes what drawn_tiles planned. Returns the joined places to join again."""
    from PIL import Image
    join = []
    for path, tiles in pictures.items():
        image = Image.open(path)
        if image.mode != "P":
            raise SystemExit("%s is not a picture of colour numbers" % path)
        pixels = image.load()
        changed = 0
        for slot, tile in tiles.items():
            if slot >= image.width // 8 * (image.height // 8):
                raise SystemExit("%s has no tile %d" % (path, slot))
            for p, colour in enumerate(tile):
                at = (slot % (image.width // 8) * 8 + p % 8, slot // (image.width // 8) * 8 + p // 8)
                changed += pixels[at] != colour
                pixels[at] = colour
        if changed:
            image.save(path, bits=4)
        print("%s: %d drawn tile(s), %s" % (path.relative_to(ROOT), len(tiles),
                                           "%d pixels changed" % changed if changed else "as the picture has them"))
        # A joined place made of a map that is drawn with this sheet is joined again.
        for places in sorted((ROOT / "tools/gs-maps/joined").glob("*/places.tsv")):
            if changed and places.parent.name not in join and any(
                    path in art_of(row[0]).values() for row in table(places)):
                join.append(places.parent.name)
    for name, rows in tables.items():
        path = ROOT / "tools/gs-maps/joined" / name / "tiles.tsv"
        text = "tile\tslot\twas\tpixels\n" + "".join("\t".join(r) + "\n" for r in rows)
        if path.exists() and path.read_text() == text:
            print("%s: its tiles.tsv has these tiles already" % name)
            continue
        path.write_text(text)
        print("%s: %d drawn tile(s) in its tiles.tsv" % (name, len(rows)))
        join.append(name)
    return join


def add_to_joined(name, copies):
    """A joined place's copies and paints, added to its edits.tsv. Returns how many rows were
    added."""
    folder = ROOT / "tools/gs-maps/joined" / name
    path = folder / "edits.tsv"
    head = "source_column\tsource_row\tcolumn\trow\twidth\theight\tmode"
    lines = path.read_text().rstrip("\n").split("\n") if path.exists() else [head]
    rows = []
    for copy in copies:
        if copy[1] == "stamp":
            rows.append("\t".join([*map(str, copy[2:8]), "stamp%d" % copy[8]]))
            continue
        if copy[1] != "paint":
            rows.append("\t".join([*map(str, copy[2:]), copy[1]]))
            continue
        rows.append(joined_paint(name, place_origins(name), map_bases(name), copy))
    if lines[-len(rows):] == rows:
        return 0
    path.write_text("\n".join(lines + rows) + "\n")
    return len(rows)


# The layout of the joined places the save's list was made under (the sector's word at 0x0C).
LAYOUT = 0


def joined_layout():
    """The sum of the joined places' layout numbers as the sources stand (join_maps.py,
    "Growing"): what a build of them writes in the sector."""
    return sum(layout_number(read_grow(places.parent))
               for places in (ROOT / "tools/gs-maps/joined").glob("*/places.tsv"))


def seam_chunks(name, ground=False):
    """A joined place's chunks each way as it was last joined (the engine's table); or, with
    `ground`, its ground's width and height in cells."""
    inc = (ROOT / ("games/tla/src/book1/seam_%s.inc" % name)).read_text()
    found = re.search(r"#define SEAM_%s \{[^,]*, (\d+), (\d+), (\d+), (\d+)," % name.upper(), inc)
    if not found:
        raise SystemExit("seam_%s.inc has no SEAM_%s: join the place first" % (name, name.upper()))
    return tuple(int(found.group(i)) for i in ((1, 2) if ground else (3, 4)))


def leave_out_empty(copies):
    """Takes back the outermost rows and columns of the save's run-time chunks (GROWN) that no
    entry of their place reads from or writes to, as the game's editor does when it is left
    (syMapStoreGrow): the counts are lowered, the place's entries moved when the row was on the
    north or the column on the west, and LAYOUT with them. Returns the entries."""
    global LAYOUT
    folders = map_folders()
    copies = list(copies)
    for record in GROWN:
        map_row, layout, chunks_x, chunks_y, gap_x, gap_y = record[0], *record[5:10]
        name = folders.get(map_row)
        if not gap_x and not gap_y and name and (ROOT / ("games/tla/src/book1/seam_%s.inc" % name)).exists():
            # (A record of before the gaps were kept: the sources', while they are the save's ROM's.)
            if (layout_number(read_grow(ROOT / "tools/gs-maps/joined" / name)), seam_chunks(name)) == (
                    layout, (chunks_x, chunks_y)):
                width, height = seam_chunks(name, ground=True)
                gap_x, gap_y = chunks_x * 32 - width, chunks_y * 32 - height

        def spans(c, rows):
            """The spans of cells an entry reads from and writes to, along the rows or the columns."""
            at = 1 if rows else 0
            if c[1] == "paint":
                return [(c[2 + at], c[2 + at])]
            if c[1] == "stamp":
                return [(c[i + at] >> 1, (c[i + at] + c[6 + at] - 1) >> 1) for i in (2, 4)]
            return [(c[i + at], c[i + at] + max(c[6 + at], 1) - 1) for i in (2, 4)]

        for side, said in enumerate(("north", "south", "west", "east")):
            rows = side < 2
            taken = 0
            while record[1 + side]:
                total = (chunks_y + record[1] + record[2]) if rows else (chunks_x + record[3] + record[4])
                low, high = 0, 32
                if side & 1:
                    low, high = (total - 1) * 32, total * 32
                    if record[1 + side] == 1:
                        low -= gap_y if rows else gap_x
                if any(a < high and b >= low for c in copies if c[0] == map_row for a, b in spans(c, rows)):
                    break
                record[1 + side] -= 1
                taken += 1
                if not side & 1:
                    # The place's cells count from 32 further on: its entries, and the layout word.
                    twice = lambda c: 2 if c[1] == "stamp" else 1  # noqa: E731
                    pairs = lambda c: (2,) if c[1] == "paint" else (2, 4)  # noqa: E731
                    at = 1 if rows else 0
                    copies = [c if c[0] != map_row else tuple(
                        v - 32 * twice(c) if i - at in pairs(c) else v for i, v in enumerate(c)) for c in copies]
                    LAYOUT -= 256 if rows else 1
            if taken:
                print("%s (map row %d)  %d empty %s of run-time chunks on the %s left out: nothing is built on %s"
                      % (name, map_row, taken, ("row" if rows else "column") + ("s" if taken > 1 else ""), said,
                         "them" if taken > 1 else "it"))
    GROWN[:] = [record for record in GROWN if any(record[1:5])]
    return copies


def runtime_chunks(only_list):
    """The run-time chunks of the save's store (GROWN): prints them and, unless only listing,
    grows the sources of each place by them (grow_place.py), without joining. Returns what is
    still to be added to the sources' layout number to get the one the entries were made under
    (0 once the sources are grown) and the places grown."""
    import grow_place
    folders = map_folders()
    pending, grown = 0, []
    for map_row, north, south, west, east, layout, chunks_x, chunks_y in (record[:8] for record in GROWN):
        counts = dict(zip(grow_place.SIDES, (north, south, west, east)))
        name = folders.get(map_row)
        said = ", ".join("%d on the %s" % (counts[s], s) for s in grow_place.SIDES if counts[s])
        if name is None or not (ROOT / "tools/gs-maps/joined" / name / "places.tsv").exists():
            raise SystemExit("the save has run-time chunks for map row %d, which is no joined place" % map_row)
        print("%s (map row %d)  run-time chunks: %s, added in the game to a ROM whose place had layout "
              "number %d and %d by %d chunks" % (name, map_row, said, layout, chunks_x, chunks_y))
        now = layout_number(read_grow(ROOT / "tools/gs-maps/joined" / name))
        have = seam_chunks(name)
        if (now, have) == (layout + north * 256 + west, (chunks_x + west + east, chunks_y + north + south)):
            print("%s: the sources have those chunks already: nothing to grow" % name)
            continue
        if (now, have) != (layout, (chunks_x, chunks_y)):
            raise SystemExit(
                "%s: the sources are laid out as %d with %d by %d chunks: neither as the save's ROM had the "
                "place nor as that grown by the save's counts. Nothing was written. (Bake a save's "
                "run-time chunks before growing the place with grow_place.py.)" % (name, now, *have))
        if only_list:
            print("%s: bringing the edits in will grow the sources by them first" % name)
            pending += north * 256 + west
            continue
        for side in grow_place.SIDES:
            if counts[side]:
                grow_place.grow(name, side, counts[side], join=False)
        grown.append(name)
    return pending, grown


def local_maps(copies, only_list):
    """Prints the local maps' copies and, unless only listing, plays them on the sources."""
    folders = map_folders()
    copies = leave_out_empty(copies)
    pending, grown = runtime_chunks(only_list)
    joined = [c for c in copies if (ROOT / "tools/gs-maps/joined" / str(folders.get(c[0]))).is_dir()]
    if joined and LAYOUT != joined_layout() + pending:
        # Made under another layout of the joined places: with one joined place the layout says by
        # how many chunks its cells have moved since, and the edits are moved, as the game moves
        # them (syMapEditsRead); otherwise they are left out, as the game leaves them out.
        now = joined_layout() + pending
        dx, dy = ((now & 255) - (LAYOUT & 255)) * 32, ((now >> 8) - (LAYOUT >> 8)) * 32
        places = list((ROOT / "tools/gs-maps/joined").glob("*/places.tsv"))

        def moved(c):
            cells = [(2, 3)] if c[1] == "paint" else [(2, 3), (4, 5)]
            twice = 2 if c[1] == "stamp" else 1  # (a stamp counts in quarter cells)
            c = list(c)
            for x, y in cells:
                c[x], c[y] = c[x] + dx * twice, c[y] + dy * twice
                if not (0 <= c[x] <= COORDINATE_MAX and 0 <= c[y] <= COORDINATE_MAX):
                    return None
            return tuple(c)

        fixed = [moved(c) if c in joined and len(places) == 1 else None if c in joined else c for c in copies]
        print("%d edit(s) of a joined place were made under layout %d and the place is now laid out as %d\n"
              "(grown north or west since, tools/gs-maps/grow_place.py): %d moved by %d column(s) and %d\n"
              "row(s), as the game moves them, and %d left out."
              % (len(joined), LAYOUT, now, len([c for c in fixed if c]) - (len(copies) - len(joined)), dx, dy,
                 len([c for c in fixed if c is None])))
        copies = [c for c in fixed if c]
    by_map = {}
    for copy in copies:
        name = folders.get(copy[0])
        if name is None:
            raise SystemExit("an edit names map row %d, which is no map of Book 1's" % copy[0])
        by_map.setdefault(name, []).append(copy)
        if copy[1] == "paint":
            print("%s (map row %d)  paint  column %d row %d  layer %d  %s  tile %d%s  palette row %d"
                  % (name, copy[0], copy[2], copy[3], copy[4], QUARTERS[copy[5]], copy[6],
                     " flipped " + FLIPS[copy[7]] if copy[7] else "", copy[8]))
            continue
        if copy[1] == "stamp":
            print("%s (map row %d)  stamp  %d by %d quarters from quarter column %d row %d to column %d row %d  layer %d"
                  % (name, copy[0], copy[6], copy[7], copy[2], copy[3], copy[4], copy[5], copy[8]))
            continue
        print("%s (map row %d)  %d by %d cells from column %d row %d to column %d row %d  %s"
              % (name, copy[0], copy[6], copy[7], copy[2], copy[3], copy[4], copy[5], copy[1]))
    print("%d local map edit%s on %d map%s" % (len(copies), "" if len(copies) == 1 else "s",
                                               len(by_map), "" if len(by_map) == 1 else "s"))
    pictures, tables = drawn_tiles(folders, only_list)
    if only_list:
        return
    joined_root = ROOT / "tools/gs-maps/joined"
    join = list(grown)  # (a place just grown is joined again whether or not it takes edits)
    # Every paint is looked over before anything is written.
    for name, own in by_map.items():
        paints = [copy for copy in own if copy[1] == "paint"]
        if not paints:
            continue
        if not (joined_root / name).is_dir():
            for paint in paints:
                check_paint(name, map_bases(name), paint)
            continue
        if not (joined_root / name / "origins.tsv").exists():
            raise SystemExit("%s has no origins.tsv: join it first (tools/gs-maps/join_maps.py %s)" % (name, name))
        origins = place_origins(name)
        for paint in paints:
            joined_paint(name, origins, map_bases(name), paint)
    for name in write_drawn_tiles(pictures, tables):
        if name not in join:
            join.append(name)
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
    if not edits and not copies and not GROWN and not TILES:
        print("no edits in", arguments[0])
        return
    print("%d checkpoint%s in the save" % (checkpoints, "" if checkpoints == 1 else "s"))
    if copies or GROWN or TILES:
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
