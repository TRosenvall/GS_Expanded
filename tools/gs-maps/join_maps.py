#!/usr/bin/env python3
"""Joins two or more of Book 1's local maps into one place (docs/ideas/seamless-maps.md).

  tools/gs-maps/join_maps.py NAME            # NAME is a folder of tools/gs-maps/joined/
  tools/gs-maps/join_maps.py b1_vale_west

What it reads, all plain tables (tools/gs-maps/joined/NAME/):

  places.tsv   which map sits where: the map's folder in games/book1/src/map, its scene (the
               name in SceneIdB1<Scene>), the column and row of the joined ground at which the
               map's own column 0, row 0 is drawn, in cells of 16 pixels, and how far its ground
               is raised, in steps of 8 pixels (see "Heights" below). Nothing in it depends on
               the GBA. The first map is the one whose colours and animated tiles are kept as
               they are; a later map's are fitted round them.
  charge.tsv   which scene is in charge of which rectangle of the joined ground (column, row,
               width, height in cells): where the leader stands decides whose code runs.
  chunks.tsv   what each chunk of 32 by 32 cells has of its own: the chunk's column and row (in
               chunks), then the scene in charge of the whole chunk, its area's name, its music
               and its encounter table. An empty field is the default: the scene by charge.tsv's
               rectangles, and the scene's own name, music and encounters. The last three are
               written into the engine's table as they stand (a number or a name the engine's
               code knows) and are not read by it yet. Written with every chunk and nothing set
               when it is not there.
  stashes.tsv  the rectangles of a map's own grid, outside its picture, that its scene copies
               from (door pictures, a bridge's): map, column, row, width, height, and the layer
               (0 the ground, 1 or 2 the upper ones) the cells are shown on.
  seam.tsv     the cells redrawn where the maps meet, by hand: the joined column and row, the
               layer, what to do (copy, picture, ground, behavior, attribute, shape) and its
               source (a map's own column, row and layer; or a number; for `shape` the ground's
               shape itself, as a row of a map's shapes.tsv: the kind and three heights, in the
               place's heights. Kind 0 is flat at the first height, kind 1 a slope from the
               first height on the cell's west edge to the second on its east).
  grow.tsv     (may be absent) how many empty chunks the place has beyond its maps on each side:
               a row `north 1` (south, west, east alike). Written by grow_place.py, which also
               moves everything above when the place grows north or west; see "Growing" below.
  edits.tsv    (may be absent) rectangles of the joined ground copied to another place of it,
               made in the game's own editor and added here by save_edits.py: the source's
               column and row, the destination's, the width and height, all in joined cells, and
               the mode (all, pictures, ground, layer0, layer1, layer2). They are played in
               order after the seam's cells, on each layer. A row whose mode is `paint` is one
               8-pixel tile painted on a quarter of a cell (see "Paints" below), and one whose
               mode is `stamp0`, `stamp1` or `stamp2` a rectangle of quarter cells of that layer
               copied to another place of it (see "Stamps" below).

and the maps' own sources (games/book1/src/map/<map>/, games/book1/src/graphics/tileset/<map>/).

What it writes, all generated (do not edit; run the tool again):

  games/book1/src/map/NAME/                  the place's map resource, as any map's (its grid
                                             holds only the stashes; see "The place"), and the
                                             place's cells: place_picture.tsv, place_behavior.tsv,
                                             place_attribute.tsv, place_actor.tsv, place_shape.tsv
  games/book1/src/graphics/tileset/NAME/     its one tileset: palette.png, tiles_a..d.png
  games/tla/src/book1/seam_NAME.inc          what the engine needs: each scene's offset and
                                             rectangles, the camera's boxes, the chunks
                                             (field/seam.h, field_seam.c)
  tools/gs-maps/joined/NAME/joined.png       the joined ground, drawn from what was written
  tools/gs-maps/joined/NAME/seam_before_after.png   the seam before and after seam.tsv
  tools/gs-maps/joined/NAME/report.txt       the counts against the limits, and the seam's cells
  tools/gs-maps/joined/NAME/borders.tsv      every cell along a border between two maps, and
                                             whether the two sides continue there (the pictures'
                                             facing edges, and the ground's level and walls)
  tools/gs-maps/joined/NAME/origins.tsv      where each slot of the one tileset and each row of
                                             the one palette came from (see "Paints" below)

The place. The joined ground is as large as its maps make it, kept in whole chunks of 32 by 32
cells (two by two at least). Its cells are five plain tables, a number a cell, a row of the table
a row of the place and the three layers one under another (the ground's rows, the middle's, the
overhead's): the picture (a number into the one table of map pictures), the behavior (255 a
wall), the attribute, the shape (a number into the one table of shapes) and what the cell gives
an actor (the layer plus four times the priority). Nothing in them depends on the GBA: no
window, no packing, no chunk order. For the Game Pak the build packs the first four into a word
a cell as the engine's grid holds one (place.cells, ags-graphics' form "cells") and the shapes
into a byte a cell (place_shape.plane), neither compressed: a chunk is copied straight into the
grid, 32 cells of a row at a time.

The window. The engine's grid is 128 by 128 cells and holds a map's three layers side by side,
so a layer has a quarter of it, 64 by 64 cells: two by two chunks. The three quarters (ground at
0,0; middle at 0,64; overhead at 64,0) are a window onto the place that the engine moves a chunk
at a time (field_seam.c); the fourth (64,64) holds the stashes, which are not of the place and
stay where they are. The map resource's own grid is therefore the stashes alone, with the three
quarters blank. Cells no map covers are blank walls, and the camera is kept off them (the
engine's camera boxes).

Heights. A map draws ground of height h (in steps of 8 pixels) h steps north of where it is
walked on: a cell's picture and a cell's ground (behavior, attribute, shape, the layer and
priority it gives an actor) are of two different spots. Each map counts heights from a level of
its own (Vale's west passes are at 20 and 16, the same passes in Kraden's map at 4 and 0), so
where two maps meet, one is raised: `raise` is added to every height of its shapes, and its
ground is laid raise / 2 rows south of its pictures. The pictures then meet and the levels too.
A scene's own pixels are counted from its ground's corner. The window has to hold the view and
the ground under the leader at once, which it does for ground up to 40 steps high; the report
says how high the place's ground goes.

Growing. grow.tsv gives the place empty chunks to build on in the game's editor. A chunk on the
north or west is there because places.tsv has the maps start that many chunks in (grow_place.py
moves them, and every other table that counts in the place's cells); one on the south or east is
added after the maps' own chunks, and the place's bounds then reach that edge. The grown cells
are blank walls like any cell no map covers, with two differences: the camera may show them (they
are left out of the camera's boxes), and a chunk that is grown whole is given to the scene of the
nearest map unless chunks.tsv names one, so that scene's people and code keep running while the
party is on it. The scene's own pixels are still counted from its own ground's corner, so they are
negative north or west of it. A place is 8 chunks (256 cells) high at most and 63 chunks (2,016
cells) across (docs/ideas/seamless-maps.md, "What still limits a place": the engine's layer start
in 16 bits, and a scene's pixels). The ordinary build's editor keeps a column or a row in a byte
and writes no edit past cell 255 of a wider place; the editor build's entries are halfwords. Each
chunk in ROM is 15,360 bytes. The engine's table carries a layout number
(256 for each chunk on the north plus 1 for each on the west, 0 for a place not grown that way):
edits kept on a cartridge count in the place's cells, so they belong to one layout, and the game
moves those made under another by as many chunks (system_bup.c, syMapEditsRead), as save_edits.py
does; with more than one joined place they are left out instead.

One tileset. The tiles the maps draw are gathered, the same picture kept once (flips counted the
same), and numbered again: the ground layer sees slots 0 to 1,023 and the upper layers 512 to
1,535, so a tile only the ground uses goes low, one only the upper layers use goes high, and one
both use goes in the middle. Animated tiles (the destinations of the first map's animation
script) keep their runs together and are never merged with a still tile. One palette of 14 rows:
the first map's rows are kept, and each row of a later map is matched to the row that already has
its colours, a missing colour taking a place no tile uses; its tiles' pixels are renumbered to
suit (a row that finds no room stops the tool: Vale's plaza's does). One table of map pictures
(4,095 at most) and one of shapes (256) for the whole place; the report gives each count, and
the bytes the place's cells take in ROM.

Paints. The game's editor can also put one tile of the place's tileset on a quarter of a cell.
The game names that tile by its slot in the one tileset and its row of the one palette, which
are numbered here and change whenever the maps do. So origins.tsv says where each came from:

  tile     the joined slot; the map, that map's own slot, the palette row of that map the tile's
           pixels are numbered for (empty for an animated tile), and the flip (h, v, hv or -)
           that turns the joined tile into the map's. A tile several maps share lists one of
           them; the blank tile's map is `-`.
  palette  the joined row; a map and its own row that was given that row (a row may list more
           than one; a row no map's tiles use lists the first map's).

and save_edits.py writes a paint into edits.tsv by those origins, as a row

  column  row  layer  quarter  tile  palette  paint

the cell in joined cells, the layer (0 the ground's, 1, 2), the quarter (0 top left, 1 top
right, 2 bottom left, 3 bottom right), the tile as map:slot:row:flip (the map's own slot, the
palette row its pixels are numbered for, and how the map's tile is flipped: h, v, hv or -) and
the palette as map:row. A paint is played in its turn among the copies (a copy of pictures takes
a cell's paints with it), but it is turned back into a slot and a row only after the tiles and
the palette are numbered, and it adds no tile: the numbering is the same with or without it. A
paint whose tile is no longer in the tileset, or is in a slot its layer cannot show, stops the
tool with a message that names its row of edits.tsv.

Drawn tiles. The editor build's pixel editor draws the tiles themselves (docs/packs.md, "The
pixel editor"). The tileset is written afresh by every join, so save_edits.py keeps a place's
drawn tiles in a hand input, tools/gs-maps/joined/NAME/tiles.tsv, which is laid over the tileset
after it is numbered:

  tile  slot  was  pixels

`pixels` is the tile, 64 digits, a row of 8 pixels after another, each digit a colour 0 to f of
whatever palette row shows the tile (0 clear). A tile drawn over one of the place's tiles has
for `tile` that tile's origin as origins.tsv gave it, map:slot:row:flip, `-` for `slot`, and in
`was` the tileset's tile as it was before any drawing, the same way round as `pixels`: the row
follows the tile wherever a later join numbers it, and the join stops if the tile found there is
no longer `was` (the map's own tile was changed, or the place's colours were fitted another
way). It replaces the tile in the place's tileset only; the map's own sheets are not touched.
A tile drawn in a slot that held no tile of the place is a custom tile: `tile` is custom:N, a
number that stays its own, `slot` the slot of the tileset it was drawn in and `was` is `-`. The
join puts it in that slot if no tile has it, else in a free slot of the same sheet of 512 (a:
only the ground layer shows it; b: every layer; c: only the upper layers), and stops if the
sheet is full. origins.tsv lists it as a tile of the map `custom` with its number for the slot,
and a paint names it as custom:N::flip. A custom tile's colours are the numbers of the place's
own palette rows, which a join may fit differently when the maps' colours change. With no
tiles.tsv, or an empty one, everything written is as it was.

Stamps. The editor's paint mode can also copy a rectangle of quarter cells (8 pixels each) of
one layer to another place of that layer. Such a row has a copy's fields,

  source_column  source_row  column  row  width  height  stamp<layer>

but counted in quarter cells of the joined ground (a cell's column times 2, plus 1 for its right
half), the width and the height 16 at most. It is played in its turn among the copies and the
paints: every quarter of the destination takes what the source's quarter then shows (a paint on
it, or the quarter of its cell's picture), all the source read before any is written. Like a
paint it is turned into a tile and a palette row only after the numbering, and adds no tile: a
stamp whose source's tile has since left the tileset stops the tool with a message that names
its row. grow_place.py moves its two corners by twice as many columns and rows as a copy's.
"""
import sys
from collections import OrderedDict
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
BOOK = ROOT / "games/book1/src"
SIZE = 128  # the grid
QUARTER = 64  # a layer's window
CHUNK = 32  # a chunk of the place, in cells: the window is two by two of them
# Ground is walked on half its height in rows south of where it is drawn, and the window (64 rows,
# moved by 32) has to hold both the view and the leader's ground: up to this height it does
# (field_seam.c, fdSeamWindowWanted).
WINDOW_HIGHEST = 40
LAYER_AT = ((0, 0), (0, QUARTER), (QUARTER, 0))  # each layer's quarter, column and row
STASH_AT = (QUARTER, QUARTER)
ZONE = 512  # tiles in a char block
WALL = 255
STAMPED = "<stamp>"  # a cell's paint that is a quarter another cell showed: (STAMPED, picture, quarter, row)
EDIT_MODES = ("all", "pictures", "ground", "layer0", "layer1", "layer2")  # as the game numbers them


def table(path):
    lines = Path(path).read_text().rstrip("\n").split("\n")
    return [line.split("\t") for line in lines[1:] if line and not line.startswith("#")]


SIDES = ("north", "south", "west", "east")


def read_grow(folder):
    """grow.tsv of a joined place's folder: the empty chunks on each side, 0 when it is absent."""
    grow = dict.fromkeys(SIDES, 0)
    path = Path(folder) / "grow.tsv"
    if path.exists():
        for side, chunks in table(path):
            if side not in grow or int(chunks) < 0:
                sys.exit(f"grow.tsv: a row is one of {', '.join(SIDES)} and a count of chunks, 0 or more")
            grow[side] = int(chunks)
    return grow


def layout_number(grow):
    """What the engine's table and a cartridge's edits carry (field/seam.h, SEAM_MAP.layout)."""
    return grow["north"] * 256 + grow["west"]


def numbers(path):
    return [[int(v) for v in row] for row in table(path)]


def flipped(tile, flip):
    rows = [tile[i * 8 : i * 8 + 8] for i in range(8)]
    if flip & 1:
        rows = [r[::-1] for r in rows]
    if flip & 2:
        rows = rows[::-1]
    return b"".join(rows)


def camel(name):
    return "".join(word[:1].upper() + word[1:] for word in name.split("_"))


def art_of(name):
    """The pictures a map is drawn with, as its row of map_rows.inc names them: the files of its
    palette and its four tile sheets (a, b, c, d), None for one that has no file. A map may take
    another map's sheets, a palette of its own (b1_palette), or The Lost Age's."""
    field = "Field" + camel(name)
    row = None
    for line in (BOOK / "map_rows.inc").read_text().split("\n"):
        parts = [p.strip() for p in line.replace("\tmap ", "").split(",")]
        if line.startswith("\tmap ") and len(parts) >= 7 and parts[1] == field:
            row = parts[2:7]
            break
    files = {}
    for tree in (ROOT / "games/tla/src/graphics/tileset", BOOK / "graphics/tileset"):
        for folder in tree.iterdir():
            if not folder.is_dir():
                continue
            resource = "Tileset" + camel(folder.name)
            files[resource + "Palette"] = folder / "palette.png"
            for part in "abcd":
                files[resource + "Tiles" + part.upper()] = folder / f"tiles_{part}.png"
            if folder.name == "b1_palette":
                for picture in folder.glob("*.png"):
                    files[resource + camel(picture.stem)] = picture
    if row is None:  # a map with no row yet: its own folder's
        own = "Tileset" + camel(table(BOOK / "map" / name / "tilesets.tsv")[0][0])
        row = [own + "Palette"] + [own + "Tiles" + part for part in "ABCD"]
    out = {}
    for key, resource in zip(("palette", "a", "b", "c", "d"), row):
        path = files.get(resource)
        out[key] = path if path and path.exists() else None
    return out


class Map:
    """One of Book 1's maps, read from its tables."""

    def __init__(self, name):
        self.name = name
        folder = BOOK / "map" / name
        header = table(folder / "header.tsv")[0]
        self.width = (int(header[2]) - int(header[0])) // 2
        self.height = (int(header[3]) - int(header[1])) // 2
        self.priority = [int(v) for v in header[4:7]]
        self.base = [int(v) for v in header[7:10]]
        self.layers = [(int(r[0]) // 2, int(r[1]) // 2) for r in table(folder / "layers.tsv")]
        self.picture = numbers(folder / "grid_picture.tsv")
        new = 0
        for row in self.picture:
            for i, v in enumerate(row):
                if v == 4095:
                    row[i] = new
                    new += 1
        self.behavior = numbers(folder / "grid_behavior.tsv")
        self.attribute = numbers(folder / "grid_shape.tsv")
        self.shape = numbers(folder / "shape_grid.tsv")
        self.shapes = [tuple(r) for r in numbers(folder / "shapes.tsv")] if (folder / "shapes.tsv").exists() else []
        self.actor = {}
        if (folder / "grid_actors.tsv").exists():
            for x, y, layer, priority in numbers(folder / "grid_actors.tsv"):
                self.actor[(x, y)] = (layer, priority)
        self.metatiles = []
        for row in table(folder / "metatile_tiles.tsv"):
            row = row + [""] * (12 - len(row))
            self.metatiles.append(
                tuple(
                    (int(row[q * 3]), sum({"h": 1, "v": 2}[c] for c in row[q * 3 + 1]), int(row[q * 3 + 2] or 0))
                    for q in range(4)
                )
            )
        art = art_of(name)
        self.tiles = []
        for part in "abc":
            self.tiles += self.sheet(art[part])
        self.animation_tiles = self.sheet(art["d"])
        first = next((art[part] for part in "abcd" if art[part]), None)
        self.sheet_palette = Image.open(first).getpalette()[:48] if first else [0] * 48
        self.palette = [[(96, 96, 96)] * 16 for _ in range(16)]
        if art["palette"]:
            image = Image.open(art["palette"]).convert("RGB")
            for y in range(min(image.height, 16)):
                self.palette[y] = [image.getpixel((x, y)) for x in range(16)]
        script = folder / "tileset_anims.tsv"
        self.animation = table(script) if script.exists() else []
        # The slots the animation script writes: never the same tile as a still one.
        self.animated = set()
        for row in self.animation:
            if row[1] == "picture":
                self.animated.update(range(int(row[4]), int(row[4]) + int(row[3])))

    @staticmethod
    def sheet(path):
        """A sheet's 512 tiles; blank ones for a sheet the map has none of."""
        if not path:
            return [bytes(64)] * ZONE
        image = Image.open(path)
        pixels = image.load()
        tiles = [
            bytes(pixels[tx * 8 + x, ty * 8 + y] for y in range(8) for x in range(8))
            for ty in range(image.height // 8)
            for tx in range(image.width // 8)
        ]
        return (tiles + [bytes(64)] * ZONE)[:max(ZONE, len(tiles))]

    def slot(self, layer, tile):
        """The tileset slot (0 the first tile of char block 1) a layer's tile number shows."""
        return self.base[layer] * ZONE + tile - ZONE


class Cell:
    """One cell of the joined grid: where its parts come from."""

    def __init__(self, source=None, x=0, y=0, layer=0):
        self.picture = None
        self.paints = None  # {quarter: a paint of edits.tsv}, over the picture
        self.behavior, self.attribute, self.shape, self.actor = WALL, 0, None, (0, 0)
        if source:
            self.draw(source, x, y, layer)
            self.stand(source, x, y)

    def draw(self, source, x, y, layer):
        self.picture = (source, x, y, layer)

    def stand(self, source, x, y, raised=0):
        self.behavior = source.behavior[y][x]
        self.attribute = source.attribute[y][x]
        kind, *heights = source.shapes[source.shape[y][x]]
        self.shape = (kind, *[h + raised for h in heights])
        self.actor = source.actor.get((x, y), (0, 0))


class Joiner:
    def __init__(self, name):
        self.name = name
        self.inputs = ROOT / "tools/gs-maps/joined" / name
        self.report = []
        self.maps = OrderedDict()
        self.places = []
        self.raised = {}
        for map_name, scene, column, row, raised in table(self.inputs / "places.tsv"):
            self.maps[map_name] = Map(map_name)
            if int(raised) % 2:
                sys.exit("places.tsv: a map is raised by whole cells, an even number of steps")
            self.raised[map_name] = int(raised)
            # A place: the map, its scene, its column, and the rows of its pictures and its ground.
            self.places.append((self.maps[map_name], scene, int(column), int(row), int(row) + int(raised) // 2))
        self.charge = [(r[0], *[int(v) for v in r[1:5]]) for r in table(self.inputs / "charge.tsv")]
        self.grow = read_grow(self.inputs)
        self.first = self.places[0][0]
        # The place's three layers, each as wide and high as the place (whole chunks), and a
        # fourth sheet of the grid's quarter for the stashes: made by lay_out.
        self.sheets = []
        self.rects = {m.name: [] for m in self.maps.values()}  # own x, y, w, h -> layer, joined x, y
        self.covered = []
        self.edited = set()  # the joined cells whose pictures edits.tsv changed

    def say(self, text=""):
        print(text)
        self.report.append(text)

    # Laying the maps and the stashes out.

    def all_cells(self):
        """Every cell there is: the sheet (0 to 2 a layer of the place, 3 the stashes), row, column."""
        for sheet, rows in enumerate(self.sheets):
            for y, row in enumerate(rows):
                for x, cell in enumerate(row):
                    yield sheet, y, x, cell

    def lay_out(self):
        self.width = self.height = 0
        for m, scene, column, row, ground in self.places:
            if column < 0 or row < 0:
                sys.exit(f"{m.name}: a map's column and row in the joined ground are 0 or more")
            self.width = max(self.width, column + m.width)
            self.height = max(self.height, ground + m.height)
        # The place in whole chunks, two by two at least (the window), and the empty chunks of
        # grow.tsv: the north's and the west's are before the maps already (places.tsv), the
        # south's and the east's are added, and the place then reaches that edge.
        grow = self.grow
        for m, scene, column, row, ground in self.places:
            if column < grow["west"] * CHUNK or row < grow["north"] * CHUNK:
                sys.exit(
                    f"{m.name} is at column {column}, row {row}: inside the {grow['west']} chunk(s) grow.tsv "
                    f"keeps empty on the west and the {grow['north']} on the north (grow_place.py moves the maps)"
                )
        maps_width, maps_height = self.width, self.height
        self.chunks_x = max(2, -(-self.width // CHUNK)) + grow["east"]
        self.chunks_y = max(2, -(-self.height // CHUNK)) + grow["south"]
        self.wide, self.high = self.chunks_x * CHUNK, self.chunks_y * CHUNK
        # (docs/ideas/seamless-maps.md, "What still limits a place".)
        if self.high > 8 * CHUNK:
            sys.exit(f"the place is {self.high} cells (rows) high: over 256, 8 chunks. The engine keeps a layer's "
                     f"start in the grid as rows times 128 in 16 bits (MAP_LAYER.originY)")
        if self.wide > 63 * CHUNK:
            sys.exit(f"the place is {self.wide} cells across: over 2,016, 63 chunks. A scene's pixels reach "
                     f"2,047 cells from its corner")
        if self.wide > 256:
            self.say(f"The place is {self.wide} cells across: the ordinary build's editor writes no entry past "
                     f"cell 255 (its entries' columns are bytes; the editor build's are halfwords).")
        if grow["east"]:
            self.width = self.wide
        if grow["south"]:
            self.height = self.high
        # The grown cells: the camera may show them.
        self.grown = [
            [
                y < grow["north"] * CHUNK
                or x < grow["west"] * CHUNK
                or (grow["south"] > 0 and y >= maps_height)
                or (grow["east"] > 0 and x >= maps_width)
                for x in range(self.wide)
            ]
            for y in range(self.high)
        ]
        self.sheets = [[[Cell() for _ in range(self.wide)] for _ in range(self.high)] for _ in range(3)]
        self.sheets.append([[Cell() for _ in range(QUARTER)] for _ in range(QUARTER)])
        self.covered = [[False] * self.wide for _ in range(self.high)]
        for m, scene, column, row, ground in self.places:
            for layer in range(3):
                ox, oy = m.layers[layer]
                for y in range(m.height):
                    for x in range(m.width):
                        self.sheets[layer][row + y][column + x].draw(m, ox + x, oy + y, layer)
                        self.sheets[layer][ground + y][column + x].stand(m, ox + x, oy + y, self.raised[m.name])
                        self.covered[row + y][column + x] = True
                self.rects[m.name].append((ox, oy, m.width, m.height, layer, column, row, ground))
            self.say(
                f"{m.name}: {m.width} by {m.height} cells at column {column}, drawn from row {row} and "
                f"walked on from row {ground}"
                + (f" (raised {self.raised[m.name]} steps)" if self.raised[m.name] else "")
            )
        self.say(
            f"The place: {self.width} by {self.height} cells, kept as {self.chunks_x} by {self.chunks_y} "
            f"chunks of {CHUNK} ({self.wide} by {self.high})."
        )
        if any(grow.values()):
            self.say(
                "Grown (grow.tsv): "
                + ", ".join(f"{grow[side]} on the {side}" for side in SIDES if grow[side])
                + f" chunk(s) of empty ground the camera may show; layout number {layout_number(grow)}."
            )
        # The stashes, on shelves in the fourth quarter.
        shelf_x = shelf_y = shelf_height = 0
        for map_name, x, y, w, h, layer in table(self.inputs / "stashes.tsv"):
            m = self.maps[map_name]
            x, y, w, h, layer = int(x), int(y), int(w), int(h), int(layer)
            if shelf_x + w > QUARTER:
                shelf_x, shelf_y, shelf_height = 0, shelf_y + shelf_height, 0
            if shelf_y + h > QUARTER:
                sys.exit("the stashes do not fit the fourth quarter")
            jx, jy = STASH_AT[0] + shelf_x, STASH_AT[1] + shelf_y
            for dy in range(h):
                for dx in range(w):
                    self.sheets[3][shelf_y + dy][shelf_x + dx] = Cell(m, x + dx, y + dy, layer)
            self.rects[map_name].append((x, y, w, h, 3, jx, jy, jy))
            self.say(f"{map_name}: stash {w} by {h} at its ({x}, {y}), layer {layer}, kept at ({jx}, {jy})")
            shelf_x += w
            shelf_height = max(shelf_height, h)

    def joined_cell(self, column, row, layer):
        return self.sheets[layer][row][column]

    def redraw_seam(self):
        self.say()
        self.say("The seam's cells (seam.tsv), by joined column, row and layer:")
        for column, row, layer, what, *source in table(self.inputs / "seam.tsv"):
            column, row, layer = int(column), int(row), int(layer)
            cell = self.joined_cell(column, row, layer)
            if what in ("behavior", "attribute"):
                was = getattr(cell, what)
                setattr(cell, what, int(source[0]))
                self.say(f"  ({column}, {row}) layer {layer}: {what} {was} -> {source[0]}")
                continue
            if what == "shape":
                # The ground's shape given outright: its kind and three heights (shapes.tsv's
                # columns), in the place's own heights, no `raise` added.
                was = cell.shape
                cell.shape = tuple(int(v) for v in source[:4])
                if len(cell.shape) != 4:
                    sys.exit(f"seam.tsv: ({column}, {row}): a shape is a kind and three heights")
                self.say(f"  ({column}, {row}) layer {layer}: shape {was} -> {cell.shape}")
                continue
            m = self.maps[source[0]]
            sx, sy, sl = int(source[1]), int(source[2]), int(source[3])
            ox, oy = m.layers[sl]
            if what in ("copy", "picture"):
                cell.draw(m, ox + sx, oy + sy, sl)
            if what in ("copy", "ground"):
                cell.stand(m, ox + sx, oy + sy, self.raised[m.name])
            if what not in ("copy", "picture", "ground"):
                sys.exit(f"seam.tsv: unknown change {what}")
            self.say(f"  ({column}, {row}) layer {layer}: {what} of {source[0]} ({sx}, {sy}) layer {sl}")

    def replay_edits(self):
        """The copies made in the game (edits.tsv), as the engine makes them (fdLocalEditCopy)."""
        path = self.inputs / "edits.tsv"
        rows = table(path) if path.exists() else []
        if not rows:
            return
        self.say()
        self.say("The edits made in the game (edits.tsv):")
        for number, row in enumerate(rows, 1):
            mode = row[6]
            if mode == "paint":
                self.replay_paint(number, row)
                continue
            if mode.startswith("stamp"):
                self.replay_stamp(number, row)
                continue
            sx, sy, dx, dy, w, h = [int(v) for v in row[:6]]
            if mode not in EDIT_MODES:
                sys.exit(f"edits.tsv: unknown mode {mode}")
            for layer in range(3):
                pictures = mode in ("all", "pictures", f"layer{layer}")
                ground = mode in ("all", "ground")
                if not (pictures or ground) or max(sx, dx) + w > self.wide or max(sy, dy) + h > self.high:
                    continue
                taken = [
                    [(c.picture, c.behavior, c.attribute, c.shape, c.actor, c.paints) for c in line[sx:sx + w]]
                    for line in self.sheets[layer][sy:sy + h]
                ]
                for y in range(h):
                    for x in range(w):
                        cell = self.sheets[layer][dy + y][dx + x]
                        if pictures:
                            cell.picture = taken[y][x][0]
                            cell.paints = taken[y][x][5]
                            self.edited.add((dx + x, dy + y))
                        if ground:
                            cell.behavior, cell.attribute, cell.shape, cell.actor = taken[y][x][1:5]
            self.say(f"  {w} by {h} from ({sx}, {sy}) to ({dx}, {dy}): {mode}")

    def replay_paint(self, number, row):
        """A paint of edits.tsv (its row `number`): kept on its cell until the tiles are numbered."""
        try:
            column, line, layer, quarter = [int(v) for v in row[:4]]
            name, slot, pal, flip = row[4].split(":")
            pal_map, pal_row = row[5].split(":")
            paint = (
                name, int(slot), int(pal) if pal else None, sum({"h": 1, "v": 2, "-": 0}[c] for c in flip),
                pal_map, int(pal_row), number,
            )
        except (ValueError, KeyError, IndexError):
            sys.exit(f"edits.tsv row {number}: not a paint as save_edits.py writes one")
        if not (0 <= layer < 3 and 0 <= quarter < 4 and 0 <= column < self.wide and 0 <= line < self.high):
            sys.exit(f"edits.tsv row {number}: no such cell, layer or quarter")
        cell = self.sheets[layer][line][column]
        cell.paints = {**(cell.paints or {}), quarter: paint}
        self.edited.add((column, line))
        self.say(f"  ({column}, {line}) layer {layer} quarter {quarter}: tile {row[4]}, palette {row[5]}")

    def replay_stamp(self, number, row):
        """A stamp of edits.tsv (its row `number`), in quarter cells: each quarter of the
        destination takes what the source's shows now, a paint or a quarter of a picture, kept on
        its cell as a paint is until the tiles are numbered."""
        try:
            sx, sy, dx, dy, w, h = [int(v) for v in row[:6]]
            layer = int(row[6][5:])
        except ValueError:
            sys.exit(f"edits.tsv row {number}: not a stamp as save_edits.py writes one")
        if not (0 <= layer < 3 and 1 <= w <= 16 and 1 <= h <= 16 and min(sx, sy, dx, dy) >= 0):
            sys.exit(f"edits.tsv row {number}: no such layer, quarter or size")
        sheet = self.sheets[layer]
        taken = {}
        for y in range(h):
            for x in range(w):
                cx, cy = (sx + x) >> 1, (sy + y) >> 1
                if cx < self.wide and cy < self.high:
                    quarter = ((sy + y) & 1) * 2 + ((sx + x) & 1)
                    cell = sheet[cy][cx]
                    taken[x, y] = (cell.paints or {}).get(quarter) or (STAMPED, cell.picture, quarter, number)
        for cy in range(dy >> 1, ((dy + h - 1) >> 1) + 1):
            for cx in range(dx >> 1, ((dx + w - 1) >> 1) + 1):
                if cx >= self.wide or cy >= self.high:
                    continue
                got = {}
                for quarter in range(4):
                    key = (cx * 2 + (quarter & 1) - dx, cy * 2 + (quarter >> 1) - dy)
                    if key in taken:
                        got[quarter] = taken[key]
                if got:
                    cell = sheet[cy][cx]
                    cell.paints = {**(cell.paints or {}), **got}
                    self.edited.add((cx, cy))
        self.say(f"  {w} by {h} quarters from ({sx}, {sy}) to ({dx}, {dy}): stamp on layer {layer}")

    def stamp_known(self, paint):
        """Stops unless the quarter a stamp took is still a tile of the numbered tileset."""
        _, picture, quarter, number = paint
        if not picture:
            return
        bare = Cell()
        bare.picture = picture
        m, slot, _, pal = self.quarters(bare)[quarter]
        if slot is None:
            return
        if slot in m.animated:
            key = (m.name, slot, "animated")
        elif (m.name, pal) in self.recolour:
            mapping = self.recolour[(m.name, pal)][1]
            key = (m.name, slot, tuple(sorted(mapping.items())) if mapping else None)
        else:
            key = None
        if key not in self.tile_of or self.tile_of[key][0] not in self.slot_of:
            sys.exit(f"edits.tsv row {number}: the stamp's source ({m.name} slot {slot}) is no longer a tile of the tileset")

    def tile_slot(self, name, slot, pal, where):
        """The slot of the numbered tileset that holds a map's tile (the map, its own slot, the
        palette row of the map its pixels are numbered for, None for an animated tile), and the
        flip that turns the tileset's tile into the map's. The map `-` is the blank tile; the map
        `custom` a tile drawn in the game in a slot no map's tile had (tiles.tsv), by its number."""
        extra = 0
        if name == "custom":
            if slot not in self.custom_slot:
                sys.exit(f"{where}: tiles.tsv has no custom tile {slot}")
            return self.custom_slot[slot], 0
        if name == "-":
            tile = self.blank
        else:
            m = self.maps.get(name)
            if m is None or not 0 <= slot < len(m.tiles):
                sys.exit(f"{where}: {name} slot {slot} is no tile of this place's maps")
            if pal is None:
                if (name, slot, "animated") not in self.tile_of:
                    sys.exit(f"{where}: {name} slot {slot} is not an animated tile of the tileset")
                tile, extra = self.tile_of[(name, slot, "animated")]
            else:
                if (name, pal) not in self.recolour:
                    sys.exit(f"{where}: no tile of {name} is drawn with its palette row {pal} any more")
                mapping = self.recolour[(name, pal)][1]
                picture = m.tiles[slot]
                if mapping:
                    if any(c not in mapping for c in picture):
                        sys.exit(f"{where}: {name} slot {slot} is not in the tileset with row {pal}'s colours")
                    picture = bytes(mapping[c] for c in picture)
                tile = self._ids.get(min(flipped(picture, f) for f in range(4)))
                if tile is None:
                    sys.exit(f"{where}: {name} slot {slot} is no longer a tile of the tileset")
                extra = next(f for f in range(4) if flipped(self.tile_uses[tile][0], f) == picture)
        if tile not in self.slot_of:
            sys.exit(f"{where}: {name} slot {slot} is no longer a tile of the tileset")
        return self.slot_of[tile], extra

    def paint_entry(self, paint, ground):
        """A paint as a quarter of a map picture: the tile's number as the layer counts it, its
        flip and its palette row, by the numbering just made."""
        name, slot, pal, flip, pal_map, pal_row, number = paint
        where = f"edits.tsv row {number}"
        new, extra = self.tile_slot(name, slot, pal, where)
        if (new >= 2 * ZONE) if ground else (new < ZONE):
            sys.exit(
                f"{where}: the tile ({name} slot {slot}) is in slot {new} of the tileset, which "
                + ("the ground layer" if ground else "an upper layer") + " cannot show"
            )
        if (pal_map, pal_row) in self.recolour:
            line = self.recolour[(pal_map, pal_row)][0]
        elif pal_map in ("-", self.first.name) and 0 <= pal_row < 14:
            line = pal_row
        else:
            sys.exit(f"{where}: no tile of {pal_map} is drawn with its palette row {pal_row} any more")
        return (new if ground else new - ZONE, flip ^ extra, line)

    def drawn_tiles(self):
        """The rows of tiles.tsv (see "Drawn tiles" in this file's head), each with its row's number."""
        path = self.inputs / "tiles.tsv"
        rows = []
        for number, row in enumerate(table(path) if path.exists() else [], 2):
            if len(row) != 4 or len(row[3]) != 64 or (row[2] != "-" and len(row[2]) != 64):
                sys.exit(f"tiles.tsv row {number}: not a drawn tile as save_edits.py writes one")
            rows.append((number, row))
        return rows

    def custom_tiles(self):
        """tiles.tsv's custom tiles: (number, the slot it was drawn in, its pixels)."""
        out = []
        for number, row in self.drawn_tiles():
            if row[0].startswith("custom:"):
                try:
                    custom, hint = int(row[0].split(":")[1]), int(row[1])
                    if not 0 <= hint < 3 * ZONE:
                        raise ValueError
                except ValueError:
                    sys.exit(f"tiles.tsv row {number}: a custom tile needs a number and the slot it was drawn in")
                out.append((custom, hint, bytes(int(c, 16) for c in row[3])))
        return out

    def lay_drawn_tiles(self):
        """Lays tiles.tsv's tiles over the numbered tileset's (self.out_tiles)."""
        for custom, _, pixels in self.custom_tiles():
            self.out_tiles[self.custom_slot[custom]] = pixels
        for number, row in self.drawn_tiles():
            if row[0].startswith("custom:"):
                continue
            where = f"tiles.tsv row {number}"
            try:
                name, slot, pal, flip = row[0].split(":")
                slot, pal = int(slot), int(pal) if pal else None
                flip = sum({"h": 1, "v": 2, "-": 0}[c] for c in flip)
                was, pixels = (bytes(int(c, 16) for c in v) for v in row[2:4])
            except (ValueError, KeyError):
                sys.exit(f"{where}: not a drawn tile as save_edits.py writes one")
            new, extra = self.tile_slot(name, slot, pal, where)
            # The tileset's tile was drawn over when it was `was`, turned from the map's by `flip`.
            if flipped(self.out_tiles[new], extra ^ flip) != was:
                sys.exit(
                    f"{where}: the tile it was drawn over ({name} slot {slot}) is no longer what it was (the "
                    "map's tile or the place's colours have changed): draw it again, or take the row out"
                )
            self.out_tiles[new] = flipped(pixels, extra ^ flip)
        if self.drawn_tiles():
            self.say(f"Drawn tiles: {len(self.drawn_tiles())} of tiles.tsv laid over the tileset's, "
                     f"{len(self.custom_slot)} of them custom")

    def origins(self):
        """The rows of origins.tsv: where each slot of the tileset and each palette row came from."""
        letters = ("-", "h", "v", "hv")
        tiles = {self.slot_of[self.blank]: ("-", 0, "", "-")}
        for (name, slot, mapping), (tile, extra) in self.tile_of.items():
            if tile not in self.slot_of or self.slot_of[tile] in tiles:
                continue
            if mapping == "animated":
                pal = ""
            else:
                # A row of the map whose colours are numbered the way this tile's pixels are.
                pal = next(
                    (
                        p
                        for (n, p), (_, own) in sorted(self.recolour.items())
                        if n == name and (tuple(sorted(own.items())) if own else None) == mapping
                    ),
                    None,
                )
                if pal is None:
                    continue
            tiles[self.slot_of[tile]] = (name, slot, pal, letters[extra])
        for number, new in self.custom_slot.items():
            tiles[new] = ("custom", number, "", "-")
        rows = [("tile", new, *origin) for new, origin in sorted(tiles.items())]
        for line in range(14):
            from_maps = sorted(key for key, (new, _) in self.recolour.items() if new == line)
            for name, pal in from_maps or [(self.first.name, line)]:
                rows.append(("palette", line, name, "", pal, ""))
        return rows

    # The palette.

    def quarters(self, cell):
        """A cell's four tiles: (map, slot or None for blank, flip, palette row)."""
        m, x, y, layer = cell.picture
        out = []
        for tile, flip, row in m.metatiles[m.picture[y][x]]:
            slot = m.slot(layer, tile)
            if not 0 <= slot < 3 * ZONE or (slot not in m.animated and not any(m.tiles[slot])):
                slot = None
            out.append((m, slot, flip, row))
        return out

    def fit_palette(self):
        used = {}  # (map, row) -> the colour numbers its tiles show
        for _, _, _, cell in self.all_cells():
            if cell.picture:
                for m, slot, flip, pal in self.quarters(cell):
                    if slot is None:
                        continue
                    colours = used.setdefault((m.name, pal), set())
                    colours.update(m.tiles[slot])
                    if slot in m.animated:
                        for command in m.animation:
                            if command[1] == "picture" and int(command[4]) <= slot < int(command[4]) + int(command[3]):
                                source = int(command[2]) + slot - int(command[4])
                                colours.update(
                                    m.animation_tiles[source - 1536] if source >= 1536 else m.tiles[source]
                                )
        self.palette = [list(row) for row in self.first.palette[:14]]
        taken = [set() for _ in range(14)]
        self.recolour = {}  # (map, row) -> (joined row, {colour number: joined colour number})
        self.say()
        self.say("The palette (14 rows of 16):")
        for (map_name, pal), colours in sorted(used.items(), key=lambda item: (item[0][0] != self.first.name, item[0])):
            colours.discard(0)
            m = self.maps[map_name]
            if m is self.first:
                taken[pal].update(colours)
                self.recolour[(map_name, pal)] = (pal, None)
                continue
            best = None
            for row in [pal] + [r for r in range(14) if r != pal]:
                mapping, free, added = {0: 0}, [i for i in range(1, 16) if i not in taken[row]], []
                for colour in sorted(colours):
                    rgb = m.palette[pal][colour]
                    same = [i for i in range(1, 16) if self.palette[row][i] == rgb and (i in taken[row] or i in free)]
                    if colour in same:
                        mapping[colour] = colour
                    elif same:
                        mapping[colour] = same[0]
                    elif free:
                        mapping[colour] = None
                        added.append(colour)
                    else:
                        mapping = None
                        break
                    if mapping[colour] in free:
                        free.remove(mapping[colour])
                if mapping is None or len(added) > len(free):
                    continue
                if best is None or len(added) < len(best[2]):
                    best = (row, mapping, added, free)
                if not added:
                    break
            if best is None:
                sys.exit(f"no room in the palette for {map_name}'s row {pal}")
            row, mapping, added, free = best
            for colour in added:
                # Its own number if that is free, to leave the pixels as they are.
                mapping[colour] = colour if colour in free else free[0]
                free.remove(mapping[colour])
                self.palette[row][mapping[colour]] = m.palette[pal][colour]
            taken[row].update(mapping[c] for c in colours)
            identity = all(a == b for a, b in mapping.items())
            self.recolour[(map_name, pal)] = (row, None if identity else mapping)
            if row != pal or not identity or added:
                moved = ", ".join(f"{a}->{b}" for a, b in sorted(mapping.items()) if a != b)
                self.say(
                    f"  {map_name} row {pal} -> row {row}"
                    + (f"; colours renumbered {moved}" if moved else "")
                    + (f"; added at {sorted(mapping[c] for c in added)}" if added else "")
                )
        self.colours_used = sum(len(t) for t in taken)
        self.say(f"  colours shown: {self.colours_used} of {14 * 15}")

    # The tiles.

    def number_tiles(self):
        self._ids = {}  # canonical picture -> tile id
        self.tile_uses = OrderedDict()  # tile id -> [picture or None, classes, animated (map, slot)]
        self.tile_of = {}  # (map, slot, row mapping id) -> (tile id, flip that turns the stored picture into it)
        blank = self.tile_id_for(bytes(64))
        self.blank = blank
        for _, _, _, cell in self.all_cells():
            if not cell.picture:
                continue
            kind = 0 if cell.picture[3] == 0 else 1
            for m, slot, flip, pal in self.quarters(cell):
                tile, _ = self.tile_for(m, slot, pal)
                self.tile_uses[tile][1].add(kind)
        self.tile_uses[blank][1].update((0, 1))
        # Every animated slot of a run keeps its place in the run, shown or not.
        runs = []
        for m in self.maps.values():
            slots = sorted(m.animated)
            if slots and m is not self.first:
                sys.exit(f"{m.name}: only the first map's animated tiles are kept")
            run = []
            for slot in slots:
                if run and slot != run[-1] + 1:
                    runs.append((m, run))
                    run = []
                run.append(slot)
            if run:
                runs.append((m, run))
        self.slot_of = {}
        free = {0: list(range(0, ZONE)), 1: list(range(ZONE, 2 * ZONE)), 2: list(range(2 * ZONE, 3 * ZONE))}

        def take(zones, count):
            for zone in zones:
                spare = free[zone]
                for i in range(len(spare) - count + 1):
                    if spare[i + count - 1] == spare[i] + count - 1:
                        taken = spare[i : i + count]
                        del spare[i : i + count]
                        return taken
            sys.exit("the tiles do not fit: over 1,536, or over 1,024 for a layer")

        def zones(kinds):
            return (1,) if kinds == {0, 1} else (0, 1) if kinds == {0} else (2, 1)

        animated = 0
        for m, run in runs:
            kinds = set()
            for slot in run:
                tile = self.tile_for(m, slot, None)[0]
                kinds |= self.tile_uses[tile][1]
            if not kinds:
                kinds = {0} if run[0] < 2 * ZONE and m.base[0] == 1 else {1}
            for slot, new in zip(run, take(zones(kinds), len(run))):
                self.slot_of[self.tile_for(m, slot, None)[0]] = new
                animated += 1
        self.slot_of[blank] = take((1,), 1)[0]
        for kinds in ({0, 1}, {0}, {1}):
            for tile, (picture, uses, _) in self.tile_uses.items():
                if tile not in self.slot_of and uses == kinds:
                    self.slot_of[tile] = take(zones(kinds), 1)[0]
        # The custom tiles (tiles.tsv, "Drawn tiles" above): each in the slot it was drawn in if
        # that is still free, else in a free slot of the same sheet.
        self.custom_slot = {}
        for number, hint, _ in self.custom_tiles():
            zone = hint // ZONE
            if hint in free[zone]:
                free[zone].remove(hint)
                self.custom_slot[number] = hint
            elif free[zone]:
                self.custom_slot[number] = free[zone].pop(0)
            else:
                sys.exit(f"tiles.tsv: no free slot in sheet {'abc'[zone]} for custom tile {number}")
        count = len(self.slot_of)
        both = sum(1 for t in self.tile_uses.values() if t[1] == {0, 1})
        ground = sum(1 for t in self.tile_uses.values() if t[1] == {0})
        upper = sum(1 for t in self.tile_uses.values() if t[1] == {1})
        self.tile_count = count
        self.say()
        self.say(
            f"Tiles: {count} of {3 * ZONE} slots ({ground} only the ground shows, {upper} only the upper "
            f"layers, {both} both, {animated} animated); the ground layer sees "
            f"{sum(1 for s in self.slot_of.values() if s < 2 * ZONE)} of its 1,024 slots, the upper layers "
            f"{sum(1 for s in self.slot_of.values() if s >= ZONE)} of theirs"
        )

    def tile_id_for(self, picture):
        canonical = min(flipped(picture, f) for f in range(4))
        if canonical not in self._ids:
            self._ids[canonical] = len(self.tile_uses)
            self.tile_uses[self._ids[canonical]] = [canonical, set(), None]
        return self._ids[canonical]

    def tile_for(self, m, slot, pal):
        """The joined tile for a map's slot drawn with a palette row, and the flip to add."""
        if slot is None:
            return self.blank, 0
        if slot in m.animated:
            key = (m.name, slot, "animated")
            if key not in self.tile_of:
                tile = len(self.tile_uses)
                self.tile_uses[tile] = [m.tiles[slot], set(), (m, slot)]
                self.tile_of[key] = (tile, 0)
            if pal is not None and self.recolour[(m.name, pal)] != (pal, None):
                sys.exit(f"{m.name}: an animated tile's palette row {pal} would have to change")
            return self.tile_of[key]
        mapping = self.recolour[(m.name, pal)][1]
        key = (m.name, slot, tuple(sorted(mapping.items())) if mapping else None)
        if key not in self.tile_of:
            picture = m.tiles[slot]
            if mapping:
                picture = bytes(mapping[c] for c in picture)
            tile = self.tile_id_for(picture)
            stored = self.tile_uses[tile][0]
            flip = next(f for f in range(4) if flipped(stored, f) == picture)
            self.tile_of[key] = (tile, flip)
        return self.tile_of[key]

    # The map pictures, the shapes and the grid.

    def number_cells(self):
        """Numbers the map pictures and the shapes. The grid the map resource holds (the window
        blank, the stashes in its fourth quarter) is numbered first, in its own order, since its
        packing gives a picture its number where it first stands; the place's cells follow."""
        self.metatiles = OrderedDict()
        self.shapes = OrderedDict()
        flat = (0, 0, 0, 0)
        blank = self.slot_of[self.blank]

        def entry_of(cell, ground):
            if cell.paints:
                # The cell without its paints, then each painted quarter (the layer is the one
                # the cell is on).
                bare = Cell()
                bare.picture = cell.picture
                entry = list(entry_of(bare, ground))
                for quarter, paint in cell.paints.items():
                    if paint[0] == STAMPED:
                        # A stamp's quarter: that quarter of the picture it was taken from.
                        self.stamp_known(paint)
                        bare = Cell()
                        bare.picture = paint[1]
                        entry[quarter] = entry_of(bare, ground)[paint[2]]
                        continue
                    entry[quarter] = self.paint_entry(paint, ground)
                return tuple(entry)
            if not cell.picture:
                # A blank cell: the blank tile as the layer that shows it sees it.
                return tuple((blank if ground else blank - ZONE, 0, 0) for _ in range(4))
            ground = cell.picture[3] == 0
            entry = []
            for m, slot, flip, pal in self.quarters(cell):
                tile, extra = self.tile_for(m, slot, pal)
                new = self.slot_of[tile]
                if tile == self.blank:
                    entry.append((new if ground else new - ZONE, 0, 0))
                else:
                    entry.append((new if ground else new - ZONE, flip ^ extra, self.recolour[(m.name, pal)][0]))
            return tuple(entry)

        def number(cell, ground):
            entry = entry_of(cell, ground)
            first = entry not in self.metatiles
            if first:
                self.metatiles[entry] = len(self.metatiles)
            shape = cell.shape or flat
            if shape not in self.shapes:
                self.shapes[shape] = len(self.shapes)
            return self.metatiles[entry], first, self.shapes[shape]

        # The resident grid: three blank quarters and the stashes.
        nothing = Cell()
        self.resident = [[nothing] * SIZE for _ in range(SIZE)]
        for y in range(QUARTER):
            for x in range(QUARTER):
                self.resident[STASH_AT[1] + y][STASH_AT[0] + x] = self.sheets[3][y][x]
        self.resident_out = [
            [number(self.resident[y][x], x < QUARTER and y < QUARTER) for x in range(SIZE)] for y in range(SIZE)
        ]
        # A blank cell's picture and shape, on the ground layer and on an upper one: what the
        # editor build makes a run-time chunk of (field/seam.h, SeamBlanks).
        self.blank_cells = [number(nothing, True), number(nothing, False)]
        # The place.
        self.out_picture = [[[0] * self.wide for _ in range(self.high)] for _ in range(3)]
        self.out_shape = [[[0] * self.wide for _ in range(self.high)] for _ in range(3)]
        self.highest = 0
        for layer in range(3):
            for y in range(self.high):
                for x in range(self.wide):
                    cell = self.sheets[layer][y][x]
                    self.out_picture[layer][y][x], _, self.out_shape[layer][y][x] = number(cell, layer == 0)
                    if cell.shape and cell.behavior != WALL:
                        # (A height over 127 is below the level, counted down from 256.)
                        self.highest = max(self.highest, *[h for h in cell.shape[1:] if h < 128])
        if len(self.metatiles) > 4095:
            sys.exit(f"{len(self.metatiles)} map pictures: over 4,095")
        if len(self.shapes) > 256:
            sys.exit(f"{len(self.shapes)} shapes: over 256")
        self.say(f"Map pictures: {len(self.metatiles)} of 4,095. Shapes: {len(self.shapes)} of 256.")
        self.say(
            f"The highest ground that is not a wall: {self.highest} steps of 8 pixels; the window keeps the "
            f"view and the leader's ground in it up to {WINDOW_HIGHEST} steps"
            + ("." if self.highest <= WINDOW_HIGHEST else ": HIGHER GROUND MAY BE WALKED ON OUTSIDE THE WINDOW.")
        )

    # Writing.

    def write(self):
        folder = BOOK / "map" / self.name
        art = BOOK / "graphics/tileset" / self.name
        folder.mkdir(parents=True, exist_ok=True)
        art.mkdir(parents=True, exist_ok=True)

        def put(path, head, rows):
            Path(path).write_text(head + "\n" + "".join("\t".join(str(v) for v in row) + "\n" for row in rows))

        # The map resource's own grid: the window's three quarters blank (the engine fills them
        # from the place's cells), the stashes in the fourth.
        columns = "\t".join(str(i) for i in range(SIZE))
        put(
            folder / "grid_picture.tsv",
            columns,
            [[4095 if first else picture for picture, first, _ in row] for row in self.resident_out],
        )
        put(folder / "grid_behavior.tsv", columns, [[c.behavior for c in row] for row in self.resident])
        put(folder / "grid_shape.tsv", columns, [[c.attribute for c in row] for row in self.resident])
        put(folder / "shape_grid.tsv", columns, [[shape for _, _, shape in row] for row in self.resident_out])
        actors = [
            (x, y, *self.resident[y][x].actor)
            for y in range(SIZE)
            for x in range(SIZE)
            if self.resident[y][x].actor != (0, 0)
        ]
        if actors:
            put(folder / "grid_actors.tsv", "column\trow\tlayer\tpriority", actors)
        elif (folder / "grid_actors.tsv").exists():
            # A grid with none has no table (the packer takes an empty one for a mistake).
            (ROOT / "to_delete").mkdir(exist_ok=True)
            (folder / "grid_actors.tsv").rename(ROOT / "to_delete" / f"{self.name}_grid_actors.tsv")
        # The place's cells: a row of the table a row of the place, the three layers one under
        # another (the ground's rows, then the middle's, then the overhead's).
        columns = "\t".join(str(i) for i in range(self.wide))
        stacked = [row for layer in self.sheets[:3] for row in layer]
        put(folder / "place_picture.tsv", columns, [row for layer in self.out_picture for row in layer])
        put(folder / "place_behavior.tsv", columns, [[c.behavior for c in row] for row in stacked])
        put(folder / "place_attribute.tsv", columns, [[c.attribute for c in row] for row in stacked])
        put(folder / "place_actor.tsv", columns, [[c.actor[0] + 4 * c.actor[1] for c in row] for row in stacked])
        put(folder / "place_shape.tsv", columns, [row for layer in self.out_shape for row in layer])
        self.store_bytes = 3 * self.wide * self.high * 5
        self.say(
            f"The place's cells for ROM: {self.chunks_x * self.chunks_y} chunks, {self.store_bytes:,} bytes "
            f"not packed ({3 * CHUNK * CHUNK * 5:,} a chunk: a word a cell and a byte for its shape, three layers)."
        )
        put(folder / "shapes.tsv", "shape\theight0\theight1\theight2", list(self.shapes))
        names = ("top_left", "top_right", "bottom_left", "bottom_right")
        put(
            folder / "metatile_tiles.tsv",
            "\t".join(f"{n}\t{n}_flip\t{n}_palette" for n in names),
            [
                [v for tile, flip, pal in entry for v in (tile, ("h" if flip & 1 else "") + ("v" if flip & 2 else ""), pal)]
                for entry in self.metatiles
            ],
        )
        first = self.first
        put(
            folder / "header.tsv",
            "left\ttop\tright\tbottom\tpriority0\tpriority1\tpriority2\tchars0\tchars1\tchars2\tpad0\tpad1\tedition",
            # (The camera's bounds here are bytes; the engine takes the place's from its own table.)
            [[0, 0, min(self.width * 2, 255), min(self.height * 2, 255), *first.priority, 1, 2, 2, 0, 0]],
        )
        put(
            folder / "layers.tsv",
            "x\ty\trate_x\trate_y\tdrift_x\tdrift_y\ta\tb\tedition",
            [[x * 2, y * 2, 16, 16, 0, 0, 255, 255] for x, y in LAYER_AT],
        )
        # The joined map's own scene block is empty: the engine reads each scene's from its own
        # map (field_seam.c), since the two scenes number their points alike.
        put(folder / "points.tsv", "id\tx\tz", [])
        put(folder / "entrances.tsv", "id\tx\tz\tflags", [])
        put(folder / "bounds.tsv", "left\ttop\tright\tbottom", [])
        put(folder / "tilesets.tsv", "tileset\tpart", [[self.name, ""]])
        animation = []
        for row in first.animation:
            row = list(row)
            if row[1] == "picture":
                row[4] = self.slot_of[self.tile_for(first, int(row[4]), None)[0]]
                if int(row[2]) < 1536:
                    sys.exit("an animation that copies from the tileset itself is not handled")
            animation.append(row)
        contents = [
            ["metatile_tiles", "metatile_tiles.delta1.lz", 4],
            ["shapes", "shapes.table.lz", 4],
            ["grid", "map.grid.lz", 4],
            ["shape_grid", "shape_grid.plane.lz", 4],
        ]
        if animation:
            put(folder / "tileset_anims.tsv", "animation\tcommand\tvalue\tcount\tdestination\tticks", animation)
            contents.append(["animation", "tileset_anims.script.lz", 4])
        else:
            contents.append(["none"])
        contents += [["none"], ["scene", "scene.scene.lz", 4]]
        put(folder / "contents.tsv", "block\tfile\tpad\tedition", contents)

        # The tileset.
        self.out_tiles = [bytes(64)] * (3 * ZONE)
        for tile, new in self.slot_of.items():
            self.out_tiles[new] = self.tile_uses[tile][0]
        # (The check against the maps' own drawing is made with the tiles as the maps have them.)
        self.plain_tiles = list(self.out_tiles)
        self.lay_drawn_tiles()
        for part, start in zip("abc", range(0, 3 * ZONE, ZONE)):
            self.save_sheet(art / f"tiles_{part}.png", self.out_tiles[start : start + ZONE])
        self.save_sheet(art / "tiles_d.png", first.animation_tiles)
        # The palette's picture: colour n of the 224 is the picture's own colour n, and pixel n shows it.
        image = Image.new("P", (16, 14))
        image.putpalette([v for row in self.palette for c in row for v in c])
        for y in range(14):
            for x in range(16):
                image.putpixel((x, y), y * 16 + x)
        image.save(art / "palette.png")
        put(
            art / "packed.tsv",
            "part\tfile\tleft\tpad\tfill\tedition",
            [
                ["palette", "palette.gbapal.lz", "", "", ""],
                ["tiles_a", "tiles_a.4bpp.mtf", "", "", ""],
                ["tiles_b", "tiles_b.4bpp.mtf", "", "", ""],
                ["tiles_c", "tiles_c.4bpp.mtf", "", "", ""],
                ["tiles_d", "tiles_d.4bpp.mtf", "", "4", ""],
                # The place's cells and their shapes, read a chunk at a time (field_seam.c).
                ["place_cells", f"../../../map/{self.name}/place.cells", "", "4", ""],
                ["place_shape", f"../../../map/{self.name}/place_shape.plane", "", "4", ""],
            ],
        )
        self.write_engine_table()

    def save_sheet(self, path, tiles):
        image = Image.new("P", (256, 8 * (len(tiles) // 32)))
        image.putpalette(self.first.sheet_palette + [0] * (768 - 48))
        pixels = image.load()
        for i, tile in enumerate(tiles):
            for p, colour in enumerate(tile):
                pixels[(i % 32) * 8 + p % 8, (i // 32) * 8 + p // 8] = colour
        image.save(path, bits=4)

    def camera_boxes(self):
        """The rectangles of the joined ground no map covers, in cells: rows of equal cover, merged.
        The grown cells (grow.tsv) are left out: they are empty to be built on, and seen."""
        boxes = []
        open_boxes = {}
        for y in range(self.height + 1):
            runs = set()
            if y < self.height:
                x = 0
                while x < self.width:
                    if not (self.covered[y][x] or self.grown[y][x]):
                        start = x
                        while x < self.width and not (self.covered[y][x] or self.grown[y][x]):
                            x += 1
                        runs.add((start, x))
                    else:
                        x += 1
            for run in list(open_boxes):
                if run not in runs:
                    boxes.append((run[0], open_boxes.pop(run), run[1], y))
            for run in runs:
                open_boxes.setdefault(run, y)
        return sorted(boxes)

    def read_chunks(self):
        """chunks.tsv: what each chunk of the place has of its own; written with every chunk's row
        and nothing set when it is not there."""
        path = self.inputs / "chunks.tsv"
        head = "column\trow\tscene\tarea\tmusic\tencounters"
        rows = {}
        if path.exists():
            for row in table(path):
                row = row + [""] * (6 - len(row))
                rows[(int(row[0]), int(row[1]))] = [v.strip() for v in row[2:6]]
        out = []
        for cy in range(self.chunks_y):
            for cx in range(self.chunks_x):
                out.append((cx, cy, *rows.pop((cx, cy), ["", "", "", ""])))
        if rows:
            sys.exit(f"chunks.tsv: no chunk {sorted(rows)[0]} in a place of {self.chunks_x} by {self.chunks_y}")
        if not path.exists() or len(out) != len([r for r in table(path)]):
            path.write_text(
                head + "\n"
                "# What a chunk of 32 by 32 cells has of its own (join_maps.py); an empty field is the\n"
                "# default: the scene by charge.tsv, the scene's own area name, music and encounters.\n"
                + "".join("\t".join(str(v) for v in row).rstrip("\t") + "\n" for row in out)
            )
        return out

    def nearest_scene(self, cx, cy):
        """The scene of the map whose ground is nearest the middle of chunk (cx, cy)."""
        x, y = cx * CHUNK + CHUNK / 2, cy * CHUNK + CHUNK / 2

        def distance(place):
            m, scene, column, row, ground = place
            dx = max(column - x, 0, x - (column + m.width))
            dy = max(ground - y, 0, y - (ground + m.height))
            return dx * dx + dy * dy

        return min(self.places, key=distance)[1]

    def write_engine_table(self):
        boxes = self.camera_boxes()
        camel = "".join(part.capitalize() for part in self.name.split("_"))
        lines = [
            f"// Written by tools/gs-maps/join_maps.py from tools/gs-maps/joined/{self.name}: do not edit.",
            f"// The joined place {self.name}: each scene's place in it, its cells in ROM and its chunks",
            "// (field/seam.h).",
            "",
        ]
        lines.append(f"extern char MapIndex{camel};")
        lines.append(f"extern const Uint32 Tileset{camel}PlaceCells[];")
        lines.append(f"extern const Uint8 Tileset{camel}PlaceShape[];")
        for m, scene, column, picture_row, row in self.places:
            lines.append(f"extern char SceneIdB1{scene};")
            lines.append("extern char MapIndex" + "".join(part.capitalize() for part in m.name.split("_")) + ";")
            lines.append(f"static const SEAM_RECT Seam{camel}{scene}Rects[] = {{")
            lines.append("    // the scene's own grid: column, row, width, height; the layer (3: a stash, kept in the")
            lines.append("    // grid as it is); then the place's column, and its row for a cell's picture and its ground")
            for rect in self.rects[m.name]:
                lines.append("    {" + ", ".join(str(v) for v in rect) + "},")
            lines.append("    {0, 0, 0, 0, 0, 0, 0, 0},")
            lines.append("};")
            lines.append(f"static const Sint16 Seam{camel}{scene}CameraBoxes[] = {{")
            lines.append("    // what the camera may not show, in the scene's own pixels: left, top, right, bottom")
            for left, top, right, bottom in boxes:
                lines.append(
                    f"    {(left - column) * 16}, {(top - row) * 16}, {(right - column) * 16}, {(bottom - row) * 16},"
                )
            lines.append("    -1,")
            lines.append("};")
        lines.append("extern char SceneIdLocalMapEditor;")
        lines.append(f"static const SEAM_RECT Seam{camel}EditorRects[] = {{{{0, 0, 0, 0, 0, 0, 0, 0}}}};")
        lines.append(f"static const Sint16 Seam{camel}EditorCameraBoxes[] = {{-1}};")
        lines.append(f"static const SEAM_PLACE Seam{camel}Places[] = {{")
        lines.append("    // scene, its own map, its ground's corner (column, row) and size in the joined ground, rects, boxes")
        for m, scene, column, picture_row, row in self.places:
            own = "".join(part.capitalize() for part in m.name.split("_"))
            lines.append(
                f"    {{(Sint32)&SceneIdB1{scene}, (Sint32)&MapIndex{own}, {column}, {row}, "
                f"{m.width}, {m.height}, "
                f"Seam{camel}{scene}Rects, Seam{camel}{scene}CameraBoxes}},"
            )
        lines.append("    // the local maps' editor: the whole place")
        lines.append(
            f"    {{(Sint32)&SceneIdLocalMapEditor, (Sint32)&MapIndex{camel}, 0, 0, {self.width}, {self.height}, "
            f"Seam{camel}EditorRects, Seam{camel}EditorCameraBoxes}},"
        )
        lines.append("};")
        lines.append(f"static const SEAM_CHARGE Seam{camel}Charge[] = {{")
        lines.append("    // the place in charge of a rectangle of the joined ground: place, column, row, width, height")
        scenes = [place[1] for place in self.places]
        for scene, column, row, width, height in self.charge:
            lines.append(f"    {{{scenes.index(scene)}, {column}, {row}, {width}, {height}}},")
        lines.append("};")
        lines.append(f"static const SEAM_CHUNK_ROW Seam{camel}Chunks[] = {{")
        lines.append("    // a chunk's own, by row and then column: the place in charge (-1: by the rectangles), the")
        lines.append("    // area's name, the music and the encounter table (-1: the scene's own)")
        for cx, cy, scene, area, music, encounters in self.read_chunks():
            if scene and scene not in scenes:
                sys.exit(f"chunks.tsv: {scene} is not one of the place's scenes")
            note = ""
            if not scene and all(
                self.grown[cy * CHUNK + y][cx * CHUNK + x] for y in range(CHUNK) for x in range(CHUNK)
            ):
                # A chunk grown whole: the nearest map's scene stays in charge on it.
                scene = self.nearest_scene(cx, cy)
                note = " (grown: the nearest map's scene)"
                self.say(f"Chunk ({cx}, {cy}) is grown: {scene} is in charge of it.")
            lines.append(
                f"    {{{scenes.index(scene) if scene else -1}, {area or -1}, {music or -1}, {encounters or -1}}},"
                f" // {cx}, {cy}{note}"
            )
        lines.append("};")
        lines.append(
            f"#define SEAM_{self.name.upper()} "
            f"{{(Sint32)&MapIndex{camel}, {self.width}, {self.height}, {self.chunks_x}, {self.chunks_y}, "
            f"{len(self.places) + 1}, {len(self.charge)}, {layout_number(self.grow)}, "
            f"Seam{camel}Places, Seam{camel}Charge, "
            f"Tileset{camel}PlaceCells, Tileset{camel}PlaceShape, Seam{camel}Chunks}}"
        )
        # A blank cell of each layer as the grid holds one (the picture, a wall, no attribute,
        # nothing for an actor) and the blank shape: a run-time chunk's cells (the editor build).
        ground, upper = self.blank_cells
        if ground[2] != upper[2]:
            sys.exit("the blank cell's shape differs by layer")
        lines.append(
            f"#define SEAM_{self.name.upper()}_BLANK "
            f"{{0x{WALL << 16 | ground[0]:08x}, 0x{WALL << 16 | upper[0]:08x}, 0x{WALL << 16 | upper[0]:08x}, {ground[2]}}}"
        )
        (ROOT / f"games/tla/src/book1/seam_{self.name}.inc").write_text("\n".join(lines) + "\n")

    @staticmethod
    def upper(scene):
        out = ""
        for i, c in enumerate(scene):
            if c.isupper() and i:
                out += "_"
            out += c.upper()
        return out

    # Drawing, from what was written, and checking it against the sources.

    def draw(self, layers=(0, 1, 2), tiles=None):
        tiles = tiles or self.out_tiles
        image = Image.new("RGB", (self.width * 16, self.height * 16), self.palette[0][0])
        pixels = image.load()
        entries = list(self.metatiles)
        for layer in layers:
            for y in range(self.height):
                for x in range(self.width):
                    entry = entries[self.out_picture[layer][y][x]]
                    for q, (tile, flip, pal) in enumerate(entry):
                        picture = flipped(tiles[tile if layer == 0 else tile + ZONE], flip)
                        for p, colour in enumerate(picture):
                            if colour:
                                pixels[x * 16 + (q % 2) * 8 + p % 8, y * 16 + (q // 2) * 8 + p // 8] = self.palette[pal][colour]
        return image

    def draw_sources(self):
        """The joined ground drawn straight from the maps' own tables, before seam.tsv."""
        image = Image.new("RGB", (self.width * 16, self.height * 16), self.palette[0][0])
        pixels = image.load()
        for m, scene, column, row, ground in self.places:
            for layer in range(3):
                ox, oy = m.layers[layer]
                for y in range(m.height):
                    for x in range(m.width):
                        for q, (tile, flip, pal) in enumerate(m.metatiles[m.picture[oy + y][ox + x]]):
                            slot = m.slot(layer, tile)
                            if not 0 <= slot < 3 * ZONE:
                                continue
                            for p, colour in enumerate(flipped(m.tiles[slot], flip)):
                                if colour:
                                    pixels[
                                        (column + x) * 16 + (q % 2) * 8 + p % 8, (row + y) * 16 + (q // 2) * 8 + p // 8
                                    ] = m.palette[pal][colour]
        return image

    def check(self, before, after):
        """Every cell the seam list did not touch is drawn as its own map draws it."""
        touched = {(int(r[0]), int(r[1])) for r in table(self.inputs / "seam.tsv") if r[3] in ("copy", "picture")}
        touched |= self.edited
        wrong = 0
        a, b = before.load(), after.load()
        for y in range(self.height):
            for x in range(self.width):
                if (x, y) in touched:
                    continue
                if any(a[x * 16 + i, y * 16 + j] != b[x * 16 + i, y * 16 + j] for i in range(16) for j in range(16)):
                    wrong += 1
        if wrong:
            sys.exit(f"{wrong} cells are not drawn as their own maps draw them")
        self.say(
            "Checked: every cell outside seam.tsv"
            + (" and edits.tsv" if self.edited else "")
            + " is drawn exactly as its own map draws it."
        )

    def pictures(self):
        before = self.draw_sources()
        after = self.draw()
        # (With drawn tiles, tiles.tsv, the check is of the place as the maps' own tiles draw it.)
        self.check(before, self.draw(tiles=self.plain_tiles) if self.plain_tiles != self.out_tiles else after)
        after.save(self.inputs / "joined.png")
        # The seam: the columns round each border between two maps, both ways, with the cells marked.
        borders = sorted({place[2] for place in self.places if place[2]})
        self.list_borders(borders, after)
        touched = {(int(r[0]), int(r[1])) for r in table(self.inputs / "seam.tsv")}
        for border in borders:
            left, right = max(0, border - 8), min(self.width, border + 8)
            rows = [y for y in range(self.height) if all(self.covered[y][x] for x in (border - 1, border))]
            if not rows:  # a map's edge with no map west of it
                continue
            top, bottom = rows[0], rows[-1] + 1
            box = (left * 16, top * 16, right * 16, bottom * 16)
            scale = 2
            sheet = Image.new("RGB", ((right - left) * 16 * scale * 2 + 16, (bottom - top) * 16 * scale), (255, 255, 255))
            for i, image in enumerate((before, after)):
                part = image.crop(box).resize(((right - left) * 16 * scale, (bottom - top) * 16 * scale), Image.NEAREST)
                if i:
                    pixels = part.load()
                    for x, y in touched:
                        if left <= x < right and top <= y < bottom:
                            for k in range(16 * scale):
                                for px, py in ((k, 0), (k, 16 * scale - 1), (0, k), (16 * scale - 1, k)):
                                    pixels[(x - left) * 16 * scale + px, (y - top) * 16 * scale + py] = (255, 0, 0)
                sheet.paste(part, (i * ((right - left) * 16 * scale + 16), 0))
            sheet.save(self.inputs / "seam_before_after.png")

    def list_borders(self, borders, image):
        """Every cell along a border between two maps: do the pictures and the ground continue?"""
        pixels = image.load()
        rows = ["column\trow\tpicture\tground\twest\teast"]
        broken_pictures = broken_ground = 0

        def level(cell):
            if cell.behavior == WALL or cell.shape is None:
                return "wall"
            return "level %d" % cell.shape[1] if cell.shape[0] == 0 else "shape %d of %s" % (cell.shape[0], cell.shape[1:])

        for border in borders:
            for y in range(self.height):
                if not (self.covered[y][border - 1] or self.covered[y][border]):
                    continue
                        # (the mean colour of the strip four pixels wide either side of the border)
                a = [sum(pixels[border * 16 - 1 - i, y * 16 + j][k] for i in range(4) for j in range(16)) / 64 for k in range(3)]
                b = [sum(pixels[border * 16 + i, y * 16 + j][k] for i in range(4) for j in range(16)) / 64 for k in range(3)]
                apart = int(sum(abs(p - q) for p, q in zip(a, b)))
                picture = "continues" if apart <= 60 else "breaks (colours %d apart)" % apart
                west, east = self.sheets[0][y][border - 1], self.sheets[0][y][border]
                same = level(west) == level(east) or (
                    "level" in level(west) and "level" in level(east) and abs(west.shape[1] - east.shape[1]) <= 1
                )
                ground = "continues" if same else "breaks"
                broken_pictures += picture != "continues"
                broken_ground += ground != "continues"
                rows.append(f"{border}\t{y}\t{picture}\t{ground}\t{level(west)}\t{level(east)}")
        (self.inputs / "borders.tsv").write_text("\n".join(rows) + "\n")
        self.say(
            f"Borders: {len(rows) - 1} rows along the borders; the pictures break at {broken_pictures}, "
            f"the ground at {broken_ground} (borders.tsv lists each)."
        )

    def run(self):
        self.lay_out()
        self.redraw_seam()
        self.replay_edits()
        self.fit_palette()
        self.number_tiles()
        self.number_cells()
        self.write()
        self.pictures()
        (self.inputs / "origins.tsv").write_text(
            "what\tjoined\tmap\tslot\trow\tflip\n"
            + "".join("\t".join(str(v) for v in row) + "\n" for row in self.origins())
        )
        (self.inputs / "report.txt").write_text("\n".join(self.report) + "\n")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    Joiner(sys.argv[1]).run()
