#!/usr/bin/env python3
"""The World Map round-trip with Tiled (mapeditor.org), for editing the Free Roam pack's map by hand.

  tools/gs-maps/world_tiled.py export [COLUMN ROW [ACROSS DOWN]]
  tools/gs-maps/world_tiled.py import

`export` writes out/tiled/free_roam_world.tmx with its two tile sheets beside it: the World Map
as a Free Roam file has it now, for the tiles named (in The Broken Seal's tile coordinates, a tile
being 512 pixels; the default is the three by three round Vale, from column 9, row 1). Open the
.tmx in Tiled, paint, save. `import` reads it back and rewrites tools/gs-packs/free_roam_world.tsv
with every cell that differs from The Lost Age's own map, then runs free_roam_world.py; build as
usual after it.

What is painted. The map has two layers, "ground" and "upper", of small tiles 8 pixels a side in
Tiled (16 pixels of the world); the game's cell is two by two of them, and any four may go
together (free_roam_world.py adds the metatiles the game lacks). A layer has its own sheet of 256
tiles and no more: the ground layer takes only the ground sheet's, the upper only the upper's.
An empty upper cell shows the ground. Where the party walks and the ship flies follows from the
tiles (grass, road and water are open to the ship; forest and mountain are not).

Only cells inside the exported tiles are touched by an import; the list's cells elsewhere are
kept. The .tmx and the sheets are outputs (out/ is not kept in the repository).
"""
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "out/tiled"
LIST = ROOT / "tools/gs-packs/free_roam_world.tsv"
SHIFT = 8  # The Broken Seal's tile (column, row) is The Lost Age's (column + 8, row + 8)
SHEETS = (("ground", ("tiles_a1", "tiles_a2")), ("upper", ("tiles_a3", "tiles_a4")))


def rows(path):
    return [line.split("\t") for line in (ROOT / path).read_text().rstrip("\n").split("\n")[1:]]


def base():
    """The Lost Age's map: quad(layer, column, row) gives a cell's four small tiles."""
    metatiles = []
    for row in rows("games/tla/src/map/default/metatiles.tsv"):
        for i in range(0, 16, 4):
            metatiles.append(tuple(int(v) for v in row[i:i + 4]))
    grid = rows("games/tla/src/map/world/blocks.tsv")

    def quad(layer, column, row):
        cell = grid[layer * 512 + (row + SHIFT * 16) % 512][(column + SHIFT * 16) % 512]
        return metatiles[(int(cell) if cell else 0) & 0xffff]
    return quad


def listed():
    cells = {}
    for column, row, layer, tiles in rows(LIST.relative_to(ROOT)):
        cells[int(layer), int(column), int(row)] = tuple(int(v) for v in tiles.split())
    return cells


def sheets():
    from PIL import Image
    OUT.mkdir(parents=True, exist_ok=True)
    for name, parts in SHEETS:
        images = [Image.open(ROOT / "games/tla/src/graphics/world_map" / (p + ".png")) for p in parts]
        sheet = Image.new("P", (128, 128))
        sheet.putpalette(images[0].getpalette())
        for i, image in enumerate(images):
            sheet.paste(image, (0, 64 * i))
        # Colour 0 is see-through on the upper layer.
        sheet.save(OUT / ("world_%s.png" % name), transparency=0 if name == "upper" else None)


def export(column, row, across, down):
    quad, cells = base(), listed()
    sheets()
    width, height = across * 32, down * 32
    layers = []
    for layer, (name, _parts) in enumerate(SHEETS):
        first = 1 + 256 * layer
        lines = []
        for y in range(height):
            line = []
            for x in range(width):
                c, r = column * 16 + x // 2, row * 16 + y // 2
                tiles = cells.get((layer, c, r), quad(layer, c, r))
                tile = tiles[(y & 1) * 2 + (x & 1)]
                line.append(0 if layer == 1 and tile == 0 else first + tile)
            lines.append(",".join(str(v) for v in line))
        layers.append('<layer id="%d" name="%s" width="%d" height="%d"><data encoding="csv">\n%s\n</data></layer>'
                      % (layer + 1, name, width, height, ",\n".join(lines)))
    tilesets = "".join(
        '<tileset firstgid="%d" name="%s" tilewidth="8" tileheight="8" tilecount="256" columns="16">'
        '<image source="world_%s.png" width="128" height="128"/></tileset>' % (1 + 256 * i, name, name)
        for i, (name, _p) in enumerate(SHEETS))
    tmx = ('<?xml version="1.0" encoding="UTF-8"?>\n'
           '<map version="1.10" orientation="orthogonal" renderorder="right-down" width="%d" height="%d" '
           'tilewidth="8" tileheight="8" infinite="0">'
           '<properties><property name="column" type="int" value="%d"/>'
           '<property name="row" type="int" value="%d"/></properties>%s%s</map>\n'
           % (width, height, column, row, tilesets, "".join(layers)))
    (OUT / "free_roam_world.tmx").write_text(tmx)
    print("wrote", OUT / "free_roam_world.tmx", "(%d by %d small tiles)" % (width, height))


def import_():
    root = ET.parse(OUT / "free_roam_world.tmx").getroot()
    props = {p.get("name"): int(p.get("value")) for p in root.iter("property")}
    column, row = props["column"], props["row"]
    width, height = int(root.get("width")), int(root.get("height"))
    first = {t.get("name"): int(t.get("firstgid")) for t in root.iter("tileset")}
    quad, cells = base(), listed()
    # The list's cells inside the area are dropped and found afresh.
    inside = lambda c, r: column * 16 <= c < column * 16 + width // 2 and row * 16 <= r < row * 16 + height // 2
    cells = {key: tiles for key, tiles in cells.items() if not inside(key[1], key[2])}
    wrong = 0
    for layer_element in root.iter("layer"):
        name = layer_element.get("name")
        layer = [n for n, _p in SHEETS].index(name)
        data = layer_element.find("data")
        if data.get("encoding") != "csv":
            raise SystemExit("save the map with CSV tile layer data (Map > Map Properties > Tile Layer Format)")
        values = [int(v) & 0x1fffffff for v in re.findall(r"\d+", data.text)]
        for r in range(height // 2):
            for c in range(width // 2):
                tiles = []
                for dy in (0, 1):
                    for dx in (0, 1):
                        gid = values[(r * 2 + dy) * width + c * 2 + dx]
                        if gid == 0:
                            tiles.append(0)
                        elif first[name] <= gid < first[name] + 256:
                            tiles.append(gid - first[name])
                        else:
                            wrong += 1   # a tile of the other layer's sheet: left as the map has it
                            tiles.append(None)
                cell = (layer, column * 16 + c, row * 16 + r)
                was = quad(*cell)
                tiles = tuple(was[i] if t is None else t for i, t in enumerate(tiles))
                if tiles != was:
                    cells[cell] = tiles
    out = ["column\trow\tlayer\ttiles"]
    for (layer, c, r), tiles in sorted(cells.items(), key=lambda item: (item[0][0], item[0][2], item[0][1])):
        out.append("%d\t%d\t%d\t%s" % (c, r, layer, " ".join(str(t) for t in tiles)))
    LIST.write_text("\n".join(out) + "\n")
    print(len(cells), "cells differ from The Lost Age's map")
    if wrong:
        print(wrong, "small tiles were painted with the other layer's sheet and were left as they were")
    subprocess.run([sys.executable, str(ROOT / "tools/gs-packs/free_roam_world.py")], check=True)


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "export":
        numbers = [int(v) for v in sys.argv[2:]]
        column, row = (numbers + [9, 1])[:2] if len(numbers) >= 2 else (9, 1)
        across, down = numbers[2:4] if len(numbers) >= 4 else (3, 3)
        export(column, row, across, down)
    elif len(sys.argv) == 2 and sys.argv[1] == "import":
        import_()
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
