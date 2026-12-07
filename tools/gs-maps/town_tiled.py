#!/usr/bin/env python3
"""A round trip with Tiled (mapeditor.org) for one of Book 1's local maps: a town, a cave, a room.

  tools/gs-maps/town_tiled.py list [WORD]        # the maps' names, those holding WORD
  tools/gs-maps/town_tiled.py export MAP         # MAP is a folder of games/book1/src/map
  tools/gs-maps/town_tiled.py import MAP

`export` writes out/tiled/MAP/MAP.tmx with its sheets beside it. Open the .tmx in Tiled, paint,
save. `import` reads it back and rewrites the map's own tables in games/book1/src/map/MAP/ with
what differs; build as usual after it (tools/gs-book1/cut_playtest.py). If the map is part of a
joined place (tools/gs-maps/joined/), that place is joined again too.

What is in the .tmx. A cell is 16 pixels. Three picture layers, as the game has them:

  ground, middle, overhead    the map's pictures. A cell holds one of the map's own cell pictures
                              (the sheet lists every one the map has; a new one cannot be drawn
                              here). The ground layer takes the "ground" sheet and the two upper
                              layers the "upper" sheet: the same picture number shows different
                              tiles on the two, so use each layer's own sheet. Erasing a cell of
                              an upper layer makes it empty.

and three more, hidden until you turn them on, that say how the ground is walked. They are painted
with the "numbers" sheet, a tile for each number from 0 to 255 (shown in hexadecimal):

  behavior     what the cell does: 255 (FF) is a wall, 0 open ground; a map's other numbers are
               its doors, ledges, water and so on. Copy from a cell that does what you want.
  attribute    the cell's second number (its effects: sand, ice, a slide...).
  shape        which of the map's ground shapes (shapes.tsv) the cell has: its height and slope.

Painting a picture does not change how the cell is walked: a tree painted on grass is walked
through until its behavior is painted too. The quickest way is to select all six layers in Tiled
and copy a whole cell, picture and ground together.

What is not in it: the people and objects (the scene's code), the squares that give an actor a
layer (grid_actors.tsv), the door and bridge pictures a scene keeps outside the picture and
copies in, and animated tiles' motion (they show their first picture). The Spanish, French and
Italian grids get the same cells changed as the English one.

The .tmx and the sheets are outputs (out/ is not kept in the repository).
"""
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from join_maps import BOOK, ROOT, ZONE, Map, flipped  # noqa: E402

OUT = ROOT / "out/tiled"
ACROSS = 64  # cell pictures in a row of a sheet
NEW = 4095  # in grid_picture.tsv: the next cell picture not yet met
PICTURE_LAYERS = ("ground", "middle", "overhead")
GROUND_LAYERS = (("behavior", "grid_behavior"), ("attribute", "grid_shape"), ("shape", "shape_grid"))
FLIP_BITS = 0xE0000000


def read_grid(path):
    lines = path.read_text().rstrip("\n").split("\n")
    return lines[0], [[int(v) for v in line.split("\t")] for line in lines[1:]]


def write_grid(path, head, grid):
    path.write_text(head + "\n" + "".join("\t".join(str(v) for v in row) + "\n" for row in grid))


def decode(grid):
    """The picture grid with every NEW given its number, as the game counts them."""
    count = 0
    out = []
    for row in grid:
        out.append([])
        for v in row:
            if v == NEW:
                v, count = count, count + 1
            out[-1].append(v)
    return out


def encode(grid):
    """The other way: NEW wherever the next number in turn stands, so the table keeps its order."""
    count = 0
    out = []
    for row in grid:
        out.append([])
        for v in row:
            if v == count:
                v, count = NEW, count + 1
            out[-1].append(v)
    return out


def editions(folder, stem):
    """A table's files, the English one first: grid_picture.tsv, grid_picture_es.tsv..."""
    return [folder / f"{stem}.tsv"] + sorted(folder.glob(f"{stem}_??.tsv"))


def sheet(m, layer):
    """Every cell picture of the map as a layer sees it, and which of them are wholly empty."""
    image = Image.new("RGBA", (ACROSS * 16, -(-len(m.metatiles) // ACROSS) * 16), (0, 0, 0, 0))
    pixels = image.load()
    empty = []
    for i, entry in enumerate(m.metatiles):
        blank = True
        for q, (tile, flip, pal) in enumerate(entry):
            slot = m.slot(layer, tile)
            if not 0 <= slot < len(m.tiles):
                continue
            for p, colour in enumerate(flipped(m.tiles[slot], flip)):
                if colour:
                    blank = False
                    x = (i % ACROSS) * 16 + (q % 2) * 8 + p % 8
                    y = (i // ACROSS) * 16 + (q // 2) * 8 + p // 8
                    row = pal if colour < 16 else colour >> 4  # a sheet of 256 colours names the row itself
                    pixels[x, y] = m.palette[row][colour & 15] + (255,)
        if blank:
            empty.append(i)
    return image, empty


def numbers_sheet():
    image = Image.new("RGBA", (16 * 16, 16 * 16), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    for v in range(1, 256):
        x, y = (v % 16) * 16, (v // 16) * 16
        colour = (255, 40, 40) if v == 255 else ((v * 67) % 200 + 40, (v * 131) % 200 + 40, (v * 29) % 200 + 40)
        draw.rectangle([x, y, x + 15, y + 15], fill=colour + (150,), outline=colour + (255,))
        draw.text((x + 2, y + 2), f"{v:02X}", fill=(255, 255, 255, 255))
    return image


def folder_of(name):
    folder = BOOK / "map" / name
    if not (folder / "grid_picture.tsv").exists():
        sys.exit(f"no map {name} in games/book1/src/map (try: town_tiled.py list)")
    if (ROOT / "tools/gs-maps/joined" / name).is_dir():
        sys.exit(f"{name} is a joined place, written by join_maps.py: edit the maps it is made of")
    return folder


def sheets_of(m):
    """The sheets a map needs: (name, layer it is drawn for), one for each tile base in use."""
    out = [("ground", 0)]
    if m.base[1] != m.base[0] or m.base[2] != m.base[0]:
        out.append(("upper", 1))
    if m.base[2] != m.base[1] and m.base[2] != m.base[0]:
        out.append(("overhead", 2))
    return out


def sheet_for(m, layer):
    names = sheets_of(m)
    for i, (_, drawn_for) in enumerate(names):
        if m.base[drawn_for] == m.base[layer]:
            return i
    return 0


def export(name):
    folder_of(name)
    m = Map(name)
    out = OUT / name
    out.mkdir(parents=True, exist_ok=True)
    count = len(m.metatiles)
    root = ET.Element(
        "map", version="1.10", orientation="orthogonal", renderorder="right-down",
        width=str(m.width), height=str(m.height), tilewidth="16", tileheight="16", infinite="0",
    )
    first = []
    gid = 1
    for sheet_name, layer in sheets_of(m):
        image, _ = sheet(m, layer)
        image.save(out / f"{sheet_name}.png")
        tileset = ET.SubElement(
            root, "tileset", firstgid=str(gid), name=sheet_name, tilewidth="16", tileheight="16",
            tilecount=str(image.width // 16 * (image.height // 16)), columns=str(ACROSS),
        )
        ET.SubElement(tileset, "image", source=f"{sheet_name}.png", width=str(image.width), height=str(image.height))
        first.append(gid)
        gid += image.width // 16 * (image.height // 16)
    numbers_sheet().save(out / "numbers.png")
    tileset = ET.SubElement(
        root, "tileset", firstgid=str(gid), name="numbers", tilewidth="16", tileheight="16", tilecount="256", columns="16"
    )
    ET.SubElement(tileset, "image", source="numbers.png", width="256", height="256")
    numbers = gid

    def layer_of(layer_name, rows, visible=True):
        element = ET.SubElement(root, "layer", name=layer_name, width=str(m.width), height=str(m.height))
        if not visible:
            element.set("visible", "0")
        data = ET.SubElement(element, "data", encoding="csv")
        data.text = "\n" + ",\n".join(",".join(str(v) for v in row) for row in rows) + "\n"

    for layer, layer_name in enumerate(PICTURE_LAYERS):
        lx, ly = m.layers[layer]
        base = first[sheet_for(m, layer)]
        layer_of(layer_name, [[base + m.picture[ly + y][lx + x] for x in range(m.width)] for y in range(m.height)])
    for layer_name, stem in GROUND_LAYERS:
        grid = read_grid(BOOK / "map" / name / f"{stem}.tsv")[1]
        layer_of(layer_name, [[numbers + grid[y][x] for x in range(m.width)] for y in range(m.height)], False)
    ET.indent(root)
    path = out / f"{name}.tmx"
    ET.ElementTree(root).write(path, encoding="UTF-8", xml_declaration=True)
    print(f"{path.relative_to(ROOT)}: {m.width} by {m.height} cells, {count} cell pictures")
    print(f"open it with:  open -a Tiled {path.relative_to(ROOT)}")


def bring_in(name):
    folder = folder_of(name)
    m = Map(name)
    path = OUT / name / f"{name}.tmx"
    if not path.exists():
        sys.exit(f"no {path.relative_to(ROOT)}: export the map first")
    root = ET.parse(path).getroot()
    if int(root.get("width")) != m.width or int(root.get("height")) != m.height:
        sys.exit(f"the .tmx is {root.get('width')} by {root.get('height')} cells and the map {m.width} by {m.height}: "
                 "a map's size cannot be changed here")
    sets = sorted((int(t.get("firstgid")), t.get("name")) for t in root.findall("tileset"))
    drawn_for = dict(sheets_of(m))
    empties = {}

    def tile_of(gid):
        """The sheet's name and the tile's number in it."""
        if gid & FLIP_BITS:
            sys.exit("a cell is flipped or turned in Tiled; the game's cell pictures cannot be (undo it and save)")
        for start, set_name in reversed(sets):
            if gid >= start:
                return set_name, gid - start
        return None, 0

    layers = {}
    for element in root.findall("layer"):
        data = element.find("data")
        if data.get("encoding") != "csv":
            sys.exit("the .tmx's layers must be saved as CSV (Map, Map Properties, Tile Layer Format)")
        values = [int(v) for v in data.text.replace("\n", "").split(",") if v]
        layers[element.get("name")] = [values[y * m.width:(y + 1) * m.width] for y in range(m.height)]
    for layer_name in PICTURE_LAYERS + tuple(n for n, _ in GROUND_LAYERS):
        if layer_name not in layers:
            sys.exit(f"the .tmx has no layer named {layer_name}")

    # The pictures: the cells that differ from the English grid, laid on every edition's.
    changes = {}
    warned = set()
    for layer, layer_name in enumerate(PICTURE_LAYERS):
        lx, ly = m.layers[layer]
        own = sheets_of(m)[sheet_for(m, layer)][0]
        for y in range(m.height):
            for x in range(m.width):
                gid = layers[layer_name][y][x]
                if gid == 0:
                    if own not in empties:
                        empties[own] = sheet(m, drawn_for[own])[1]
                    if not empties[own]:
                        sys.exit(f"layer {layer_name}, column {x}, row {y} is erased, and this map has no "
                                 "empty cell picture for that layer: paint a picture there")
                    value = empties[own][0]
                else:
                    set_name, value = tile_of(gid)
                    if set_name == "numbers" or set_name is None:
                        sys.exit(f"layer {layer_name}, column {x}, row {y} holds a tile of the numbers sheet")
                    if value >= len(m.metatiles):
                        sys.exit(f"layer {layer_name}, column {x}, row {y} holds a blank tile from the sheet's end")
                    if set_name != own and (layer_name, set_name) not in warned:
                        warned.add((layer_name, set_name))
                        print(f"note: layer {layer_name} holds tiles of the {set_name} sheet; in the game they "
                              f"show as the {own} sheet's tiles of the same place")
                if value != m.picture[ly + y][lx + x]:
                    changes[lx + x, ly + y] = value
    written = []
    if changes:
        for file in editions(folder, "grid_picture"):
            head, grid = read_grid(file)
            grid = decode(grid)
            for (x, y), value in changes.items():
                grid[y][x] = value
            write_grid(file, head, encode(grid))
            written.append(file.name)

    # The ground's three tables.
    counts = {"pictures": len(changes)}
    shapes = len(m.shapes) or 256
    for layer_name, stem in GROUND_LAYERS:
        head, english = read_grid(folder / f"{stem}.tsv")
        differ = {}
        for y in range(m.height):
            for x in range(m.width):
                gid = layers[layer_name][y][x]
                value = 0
                if gid:
                    set_name, value = tile_of(gid)
                    if set_name != "numbers":
                        sys.exit(f"layer {layer_name}, column {x}, row {y} holds a picture, not a number")
                if layer_name == "shape" and value >= shapes:
                    sys.exit(f"layer shape, column {x}, row {y}: shape {value}, and the map has {shapes}")
                if value != english[y][x]:
                    differ[x, y] = value
        counts[layer_name] = len(differ)
        if differ:
            for file in editions(folder, stem):
                head, grid = read_grid(file)
                for (x, y), value in differ.items():
                    grid[y][x] = value
                write_grid(file, head, grid)
                written.append(file.name)
    print(", ".join(f"{v} {k}" for k, v in counts.items()) + " cells changed")
    if not written:
        print("nothing differs from the map as it is")
        return
    print("rewrote " + ", ".join(written))
    for places in sorted((ROOT / "tools/gs-maps/joined").glob("*/places.tsv")):
        if any(line.split("\t")[0] == name for line in places.read_text().split("\n")[1:]):
            print(f"joining {places.parent.name} again")
            subprocess.run([sys.executable, str(ROOT / "tools/gs-maps/join_maps.py"), places.parent.name], check=True)
    print("now build:  python3 tools/gs-book1/cut_playtest.py")


def main():
    args = sys.argv[1:]
    if len(args) >= 1 and args[0] == "list":
        word = args[1] if len(args) > 1 else ""
        joined = {p.name for p in (ROOT / "tools/gs-maps/joined").iterdir() if p.is_dir()}
        for folder in sorted((BOOK / "map").iterdir()):
            if word in folder.name and folder.name not in joined and (folder / "grid_picture.tsv").exists():
                print(folder.name)
    elif len(args) == 2 and args[0] == "export":
        export(args[1])
    elif len(args) == 2 and args[0] == "import":
        bring_in(args[1])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
