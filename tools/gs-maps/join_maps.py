#!/usr/bin/env python3
"""Joins two or more of Book 1's local maps into one map resource (docs/ideas/seamless-maps.md).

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
  stashes.tsv  the rectangles of a map's own grid, outside its picture, that its scene copies
               from (door pictures, a bridge's): map, column, row, width, height, and the layer
               (0 the ground, 1 or 2 the upper ones) the cells are shown on.
  seam.tsv     the cells redrawn where the maps meet, by hand: the joined column and row, the
               layer, what to do (copy, picture, ground, behavior, attribute) and its source (a
               map's own column, row and layer; or a number).
  edits.tsv    (may be absent) rectangles of the joined ground copied to another place of it,
               made in the game's own editor and added here by save_edits.py: the source's
               column and row, the destination's, the width and height, all in joined cells, and
               the mode (all, pictures, ground, layer0, layer1, layer2). They are played in
               order after the seam's cells, each layer's cells counted from its quarter.

and the maps' own sources (games/book1/src/map/<map>/, games/book1/src/graphics/tileset/<map>/).

What it writes, all generated (do not edit; run the tool again):

  games/book1/src/map/NAME/                  the joined map's tables, as any map's
  games/book1/src/graphics/tileset/NAME/     its one tileset: palette.png, tiles_a..d.png
  games/tla/src/book1/seam_NAME.inc          what the engine needs: each scene's offset, its view
                                             of the grid, the camera's boxes (field_seam.c)
  tools/gs-maps/joined/NAME/joined.png       the joined ground, drawn from what was written
  tools/gs-maps/joined/NAME/seam_before_after.png   the seam before and after seam.tsv
  tools/gs-maps/joined/NAME/report.txt       the counts against the limits, and the seam's cells
  tools/gs-maps/joined/NAME/borders.tsv      every cell along a border between two maps, and
                                             whether the two sides continue there (the pictures'
                                             facing edges, and the ground's level and walls)

The joined grid. The engine's grid is 128 by 128 cells and holds a map's three layers side by
side, so a layer's window is 64 by 64: the joined ground is at most that. The layers lie in three
quarters of the grid (ground at 0,0; middle at 0,64; overhead at 64,0) and the fourth (64,64)
holds the stashes. A map's rows that do not fit are left out. Cells no map covers are blank walls,
and the camera is kept off them (the engine's camera boxes).

Heights. A map draws ground of height h (in steps of 8 pixels) h steps north of where it is
walked on: a cell's picture and a cell's ground (behavior, attribute, shape, the layer and
priority it gives an actor) are of two different spots. Each map counts heights from a level of
its own (Vale's west passes are at 20 and 16, the same passes in Kraden's map at 4 and 0), so
where two maps meet, one is raised: `raise` is added to every height of its shapes, and its
ground is laid raise / 2 rows south of its pictures. The pictures then meet and the levels too.
A scene's own pixels are counted from its ground's corner.

One tileset. The tiles both maps draw are gathered, the same picture kept once (flips counted the
same), and numbered again: the ground layer sees slots 0 to 1,023 and the upper layers 512 to
1,535, so a tile only the ground uses goes low, one only the upper layers use goes high, and one
both use goes in the middle. Animated tiles (the destinations of the first map's animation
script) keep their runs together and are never merged with a still tile. One palette of 14 rows:
the first map's rows are kept, and each row of a later map is matched to the row that already has
its colours, a missing colour taking a place no tile uses; its tiles' pixels are renumbered to
suit. One table of map pictures (4,095 at most) and one of shapes (256).
"""
import sys
from collections import OrderedDict
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
BOOK = ROOT / "games/book1/src"
SIZE = 128  # the grid
QUARTER = 64  # a layer's window
LAYER_AT = ((0, 0), (0, QUARTER), (QUARTER, 0))  # each layer's quarter, column and row
STASH_AT = (QUARTER, QUARTER)
ZONE = 512  # tiles in a char block
WALL = 255
EDIT_MODES = ("all", "pictures", "ground", "layer0", "layer1", "layer2")  # as the game numbers them


def table(path):
    lines = Path(path).read_text().rstrip("\n").split("\n")
    return [line.split("\t") for line in lines[1:] if line and not line.startswith("#")]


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
        self.first = self.places[0][0]
        self.grid = [[Cell() for _ in range(SIZE)] for _ in range(SIZE)]
        self.rects = {m.name: [] for m in self.maps.values()}  # own x, y, w, h -> joined x, y
        self.covered = [[False] * QUARTER for _ in range(QUARTER)]
        self.edited = set()  # the joined cells whose pictures edits.tsv changed

    def say(self, text=""):
        print(text)
        self.report.append(text)

    # Laying the maps and the stashes out.

    def lay_out(self):
        self.width = self.height = 0
        for m, scene, column, row, ground in self.places:
            # The map's rows whose pictures and whose ground both fit.
            top = max(0, -row)
            bottom = min(m.height, QUARTER - ground)
            if column < 0 or column + m.width > QUARTER or bottom <= top:
                sys.exit(f"{m.name} does not fit the joined ground")
            self.width = max(self.width, column + m.width)
            self.height = max(self.height, ground + bottom)
            for layer in range(3):
                ox, oy = m.layers[layer]
                jx, jy = LAYER_AT[layer]
                for y in range(top, bottom):
                    for x in range(m.width):
                        self.grid[jy + row + y][jx + column + x].draw(m, ox + x, oy + y, layer)
                        self.grid[jy + ground + y][jx + column + x].stand(m, ox + x, oy + y, self.raised[m.name])
                        self.covered[row + y][column + x] = True
                self.rects[m.name].append(
                    (ox, oy + top, m.width, bottom - top, jx + column, jy + row + top, jy + ground + top)
                )
            self.say(
                f"{m.name}: {m.width} by {m.height} cells at column {column}; its rows {top} to {bottom - 1} "
                f"are drawn from row {row + top} and walked on from row {ground + top}"
                + (f" (raised {self.raised[m.name]} steps)" if self.raised[m.name] else "")
                + ("" if bottom == m.height else f"; rows {bottom} to {m.height - 1} are left out")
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
                    self.grid[jy + dy][jx + dx] = Cell(m, x + dx, y + dy, layer)
            self.rects[map_name].append((x, y, w, h, jx, jy, jy))
            self.say(f"{map_name}: stash {w} by {h} at its ({x}, {y}), layer {layer}, kept at ({jx}, {jy})")
            shelf_x += w
            shelf_height = max(shelf_height, h)

    def joined_cell(self, column, row, layer):
        jx, jy = LAYER_AT[layer]
        return self.grid[jy + row][jx + column]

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
        for row in rows:
            sx, sy, dx, dy, w, h = [int(v) for v in row[:6]]
            mode = row[6]
            if mode not in EDIT_MODES:
                sys.exit(f"edits.tsv: unknown mode {mode}")
            for layer, (jx, jy) in enumerate(LAYER_AT):
                pictures = mode in ("all", "pictures", f"layer{layer}")
                ground = mode in ("all", "ground")
                if not (pictures or ground) or jx + max(sx, dx) + w > SIZE or jy + max(sy, dy) + h > SIZE:
                    continue
                taken = [
                    [(c.picture, c.behavior, c.attribute, c.shape, c.actor) for c in line[jx + sx:jx + sx + w]]
                    for line in self.grid[jy + sy:jy + sy + h]
                ]
                for y in range(h):
                    for x in range(w):
                        cell = self.grid[jy + dy + y][jx + dx + x]
                        if pictures:
                            cell.picture = taken[y][x][0]
                            self.edited.add((dx + x, dy + y))
                        if ground:
                            cell.behavior, cell.attribute, cell.shape, cell.actor = taken[y][x][1:]
            self.say(f"  {w} by {h} from ({sx}, {sy}) to ({dx}, {dy}): {mode}")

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
        for row in self.grid:
            for cell in row:
                if not cell.picture:
                    continue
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
        for y in range(SIZE):
            for x in range(SIZE):
                cell = self.grid[y][x]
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
        self.metatiles = OrderedDict()
        self.shapes = OrderedDict()
        self.out_picture = [[0] * SIZE for _ in range(SIZE)]
        self.out_first = [[False] * SIZE for _ in range(SIZE)]
        self.out_shape = [[0] * SIZE for _ in range(SIZE)]
        empty = tuple((0, 0, 0) for _ in range(4))
        flat = (0, 0, 0, 0)
        for y in range(SIZE):
            for x in range(SIZE):
                cell = self.grid[y][x]
                if cell.picture:
                    ground = cell.picture[3] == 0
                    entry = []
                    for m, slot, flip, pal in self.quarters(cell):
                        tile, extra = self.tile_for(m, slot, pal)
                        new = self.slot_of[tile]
                        if tile == self.blank:
                            entry.append((new if ground else new - ZONE, 0, 0))
                        else:
                            entry.append(
                                (new if ground else new - ZONE, flip ^ extra, self.recolour[(m.name, pal)][0])
                            )
                    entry = tuple(entry)
                else:
                    # A blank cell: the blank tile as whichever layer shows this quarter sees it.
                    ground = x < QUARTER and y < QUARTER
                    blank = self.slot_of[self.blank]
                    entry = tuple((blank if ground else blank - ZONE, 0, 0) for _ in range(4))
                if entry not in self.metatiles:
                    self.metatiles[entry] = len(self.metatiles)
                    self.out_first[y][x] = True
                self.out_picture[y][x] = self.metatiles[entry]
                shape = cell.shape or flat
                if shape not in self.shapes:
                    self.shapes[shape] = len(self.shapes)
                self.out_shape[y][x] = self.shapes[shape]
        if len(self.metatiles) > 4095:
            sys.exit(f"{len(self.metatiles)} map pictures: over 4,095")
        if len(self.shapes) > 256:
            sys.exit(f"{len(self.shapes)} shapes: over 256")
        self.say(f"Map pictures: {len(self.metatiles)} of 4,095. Shapes: {len(self.shapes)} of 256.")

    # Writing.

    def write(self):
        folder = BOOK / "map" / self.name
        art = BOOK / "graphics/tileset" / self.name
        folder.mkdir(parents=True, exist_ok=True)
        art.mkdir(parents=True, exist_ok=True)

        def put(path, head, rows):
            Path(path).write_text(head + "\n" + "".join("\t".join(str(v) for v in row) + "\n" for row in rows))

        columns = "\t".join(str(i) for i in range(SIZE))
        put(
            folder / "grid_picture.tsv",
            columns,
            [[4095 if self.out_first[y][x] else self.out_picture[y][x] for x in range(SIZE)] for y in range(SIZE)],
        )
        put(folder / "grid_behavior.tsv", columns, [[c.behavior for c in row] for row in self.grid])
        put(folder / "grid_shape.tsv", columns, [[c.attribute for c in row] for row in self.grid])
        put(folder / "shape_grid.tsv", columns, self.out_shape)
        put(
            folder / "grid_actors.tsv",
            "column\trow\tlayer\tpriority",
            [
                (x, y, *self.grid[y][x].actor)
                for y in range(SIZE)
                for x in range(SIZE)
                if self.grid[y][x].actor != (0, 0)
            ],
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
            [[0, 0, self.width * 2, self.height * 2, *first.priority, 1, 2, 2, 0, 0]],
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
        """The rectangles of the joined ground no map covers, in cells: rows of equal cover, merged."""
        boxes = []
        open_boxes = {}
        for y in range(self.height + 1):
            runs = set()
            if y < self.height:
                x = 0
                while x < self.width:
                    if not self.covered[y][x]:
                        start = x
                        while x < self.width and not self.covered[y][x]:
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

    def write_engine_table(self):
        boxes = self.camera_boxes()
        camel = "".join(part.capitalize() for part in self.name.split("_"))
        lines = [
            f"// Written by tools/gs-maps/join_maps.py from tools/gs-maps/joined/{self.name}: do not edit.",
            f"// The joined map {self.name}: each scene's place in it and its view of the grid (field/seam.h).",
            "",
        ]
        lines.append(f"extern char MapIndex{camel};")
        for m, scene, column, picture_row, row in self.places:
            lines.append(f"extern char SceneIdB1{scene};")
            lines.append("extern char MapIndex" + "".join(part.capitalize() for part in m.name.split("_")) + ";")
            lines.append(f"static const SEAM_RECT Seam{camel}{scene}Rects[] = {{")
            lines.append("    // the scene's own grid: column, row, width, height; then the joined grid's column, and its")
            lines.append("    // row for a cell's picture and for a cell's ground")
            for rect in self.rects[m.name]:
                lines.append("    {" + ", ".join(str(v) for v in rect) + "},")
            lines.append("    {0, 0, 0, 0, 0, 0, 0},")
            lines.append("};")
            lines.append(f"static const Sint16 Seam{camel}{scene}CameraBoxes[] = {{")
            lines.append("    // what the camera may not show, in the scene's own pixels: left, top, right, bottom")
            for left, top, right, bottom in boxes:
                lines.append(
                    f"    {(left - column) * 16}, {(top - row) * 16}, {(right - column) * 16}, {(bottom - row) * 16},"
                )
            lines.append("    -1,")
            lines.append("};")
        lines.append(f"static const SEAM_PLACE Seam{camel}Places[] = {{")
        lines.append("    // scene, its own map, its ground's corner (column, row) and size in the joined ground, rects, boxes")
        for m, scene, column, picture_row, row in self.places:
            own = "".join(part.capitalize() for part in m.name.split("_"))
            lines.append(
                f"    {{(Sint32)&SceneIdB1{scene}, (Sint32)&MapIndex{own}, {column}, {row}, "
                f"{m.width}, {min(m.height, QUARTER - row)}, "
                f"Seam{camel}{scene}Rects, Seam{camel}{scene}CameraBoxes}},"
            )
        lines.append("};")
        lines.append(f"static const SEAM_CHARGE Seam{camel}Charge[] = {{")
        lines.append("    // the place in charge of a rectangle of the joined ground: place, column, row, width, height")
        scenes = [place[1] for place in self.places]
        for scene, column, row, width, height in self.charge:
            lines.append(f"    {{{scenes.index(scene)}, {column}, {row}, {width}, {height}}},")
        lines.append("};")
        lines.append(
            f"#define SEAM_{self.name.upper()} "
            f"{{(Sint32)&MapIndex{camel}, {self.width}, {self.height}, {len(self.places)}, {len(self.charge)}, "
            f"Seam{camel}Places, Seam{camel}Charge}}"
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

    def draw(self, layers=(0, 1, 2)):
        image = Image.new("RGB", (self.width * 16, self.height * 16), self.palette[0][0])
        pixels = image.load()
        entries = list(self.metatiles)
        for layer in layers:
            jx, jy = LAYER_AT[layer]
            for y in range(self.height):
                for x in range(self.width):
                    entry = entries[self.out_picture[jy + y][jx + x]]
                    for q, (tile, flip, pal) in enumerate(entry):
                        picture = flipped(self.out_tiles[tile if layer == 0 else tile + ZONE], flip)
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
                for y in range(max(0, -row), min(m.height, QUARTER - ground)):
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
        self.check(before, after)
        after.save(self.inputs / "joined.png")
        # The seam: the columns round each border between two maps, both ways, with the cells marked.
        borders = sorted({place[2] for place in self.places if place[2]})
        self.list_borders(borders, after)
        touched = {(int(r[0]), int(r[1])) for r in table(self.inputs / "seam.tsv")}
        for border in borders:
            left, right = max(0, border - 8), min(self.width, border + 8)
            rows = [y for y in range(self.height) if all(self.covered[y][x] for x in (border - 1, border))]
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
                west, east = self.grid[y][border - 1], self.grid[y][border]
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
        (self.inputs / "report.txt").write_text("\n".join(self.report) + "\n")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    Joiner(sys.argv[1]).run()
