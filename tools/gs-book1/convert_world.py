#!/usr/bin/env python3
"""Book 1's World Map: The Broken Seal's, laid out as The Lost Age's engine
reads a world.

  convert_world.py

Both games keep the World Map as squares of 512 pixels ("tiles"), each 16 by
16 cells of four bytes, packed one by one, in two layers. The cell is the same
word in both, and so are the tables it draws from. What differs is the size:
The Broken Seal's world is 16 tiles square with 64 spare tiles after it, 320 a
layer, numbered 16 to a row; The Lost Age's is 32 square, 1,024 a layer,
numbered 32 to a row. Writes into games/book1 (which git ignores):

  src/world/blocks.tsv       the tiles, renumbered: tile (column, row) of The
                             Broken Seal's is tile (column, row) here, its
                             spare tiles in rows 16 to 19, the rest missing
  src/world/tiles_*.png      the two animation sheets, each cut in the two
                             halves The Lost Age loads apart
  src/world.s                the world's packed tables and pictures
  src/world_resources.inc    their rows of the resource directory
  include/b1_world.h         their resource numbers, for the engine

A cell's region, bits 24 to 30, picks its random battles, and in The Lost Age
its tile pictures and battle grounds as well, by rules The Broken Seal's
numbers would trip. Two are renumbered: the snowfield, 21, is 47 here (The
Lost Age's snowfield pictures and grounds, and region 7 of the battle rules),
and Fuchin, 31, is 8.
"""
import os
import re
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
TBS = ROOT / "games/tbs/src"
OUT = ROOT / "games/book1"

# The Broken Seal's tiles a layer and to a row; The Lost Age's.
THEIR_LAYER, THEIR_ACROSS = 320, 16
OUR_LAYER, OUR_ACROSS = 1024, 32
# The regions renumbered (see above).
REGIONS = {21: 47, 31: 8}

# The world's packed pieces: (label, file under games/, resource name).
# The pictures that differ by language, as The Broken Seal's lists choose them
# (its graphics/title/title.list.tsv and map/colosso/colosso.list.tsv).
LANG = os.environ.get("GS_LANG", "en")
EUROPEAN = LANG in ("de", "es", "fr", "it")
SCREEN = "_ja" if LANG == "ja" else "_de" if EUROPEAN else ""
LOGO = {"ja": "_ja", "fr": "_fr"}.get(LANG, "")
LETTERING = "" if LANG == "en" else "_" + LANG
TO_BE_CONTINUED = (f"tbs/src/graphics/title/to_be_continued_{LANG}.gbapal "
                   f"tbs/src/graphics/title/to_be_continued_{LANG}.8bpp.lz" if EUROPEAN
                   else "tbs/src/graphics/title/to_be_continued.parts.lz")

PIECES = [
    ("FieldB1WorldBlocks", "book1/src/world/blocks.blocks", "B1WorldBlocks"),
    ("FieldB1WorldMetatiles", "tbs/src/map/default/metatile_tiles.table.lz", "B1WorldMetatiles"),
    ("FieldB1WorldCollision", "tbs/src/map/default/collision.collision.lz", "B1WorldCollision"),
    # No entrances of the map's own: Book 1's scene keeps its entrances in its code.
    ("FieldB1WorldEntrances", "book1/src/map/b1_empty_map/scene.scene.lz", "B1WorldEntrances"),
    ("B1WorldMapPaletteA", "tbs/src/graphics/world_map/palette_a.gbapal.plz", "B1WorldMapPaletteA"),
    ("B1WorldMapTilesA1", "tbs/src/graphics/world_map/tiles_a.8bpp.lz", "B1WorldMapTilesA1"),
    ("B1WorldMapTilesA2", "tbs/src/graphics/world_map/tiles_b.8bpp.lz", "B1WorldMapTilesA2"),
    ("B1WorldMapTilesA3", "tbs/src/graphics/world_map/tiles_c.8bpp.lz", "B1WorldMapTilesA3"),
    ("B1WorldMapTilesA4", "tbs/src/graphics/world_map/tiles_d.8bpp.lz", "B1WorldMapTilesA4"),
    ("B1WorldMapTilesA5", "book1/src/world/tiles_e1.8bpp.lz", "B1WorldMapTilesA5"),
    ("B1WorldMapTilesA6", "book1/src/world/tiles_e2.8bpp.lz", "B1WorldMapTilesA6"),
    ("B1WorldMapPaletteB", "tbs/src/graphics/world_map/palette_b.gbapal.plz", "B1WorldMapPaletteB"),
    ("B1WorldMapTilesB1", "tbs/src/graphics/world_map/tiles_f.8bpp.lz", "B1WorldMapTilesB1"),
    ("B1WorldMapTilesB2", "tbs/src/graphics/world_map/tiles_g.8bpp.lz", "B1WorldMapTilesB2"),
    ("B1WorldMapTilesB3", "tbs/src/graphics/world_map/tiles_h.8bpp.lz", "B1WorldMapTilesB3"),
    ("B1WorldMapTilesB4", "tbs/src/graphics/world_map/tiles_i.8bpp.lz", "B1WorldMapTilesB4"),
    ("B1WorldMapTilesB5", "book1/src/world/tiles_j1.8bpp.lz", "B1WorldMapTilesB5"),
    ("B1WorldMapTilesB6", "book1/src/world/tiles_j2.8bpp.lz", "B1WorldMapTilesB6"),
    # Not the World Map's: Goma Cave's battle backdrop, the one of The Broken
    # Seal's that The Lost Age has no copy of, a palette and then its picture.
    ("BattleB1GomaCaveBackdrop",
     "tbs/src/graphics/battle_backgrounds/goma_cave.gbapal "
     "tbs/src/graphics/battle_backgrounds/goma_cave.bitmap.d7", "B1GomaCaveBackdrop"),
    # The Broken Seal's title intro, which its story shows as the childhood
    # ends: the sun and lens flare, the title picture, and the clouds and peak,
    # each a palette and then its packed pictures.
    ("TitleB1IntroSun",
     "tbs/src/graphics/title/intro_sun_glare.gbapal "
     "tbs/src/graphics/title/intro_sun.parts.plz", "B1IntroSun"),
    ("TitleB1TitleScreen",
     f"tbs/src/graphics/title/screen{SCREEN}.gbapal "
     f"tbs/src/graphics/title/screen{SCREEN}.8bpp.plz", "B1TitleScreen"),
    ("TitleB1IntroPeak",
     "tbs/src/graphics/title/intro_peak.gbapal "
     "tbs/src/graphics/title/intro_peak.parts.plz", "B1IntroPeak"),
    # The Title scene's "To Be Continued": the Golden Sun logo, a palette and
    # then its picture, and the lettering.
    ("TitleB1GoldenSunLogo",
     f"tbs/src/graphics/title/golden_sun{LOGO}.gbapal "
     f"tbs/src/graphics/title/golden_sun{LOGO}.8bpp.lz", "B1GoldenSunLogo"),
    ("TitleB1ToBeContinuedLettering", TO_BE_CONTINUED,
     "B1ToBeContinuedLettering"),
    # The map screen's picture of the world, a palette and then the picture.
    ("FieldB1WorldMapPicture",
     "tbs/src/graphics/world_map/picture.gbapal "
     "tbs/src/graphics/world_map/picture.8bpp.lz", "B1WorldMapPicture"),
    # Book 1's icon bank: the portraits The Lost Age lacks
    # (tools/gs-book1/merge_sprites.py lists them).
    ("UiB1Icons", "book1/src/graphics/ui/icons/icons.icons4", "B1Icons"),
    # Colosso: its three opponents' recorded paths and its lettering. The
    # paths are not packed (opponent_paths below): the race reads them where
    # they are. The Broken Seal unpacks each into 29 KB of the heap, which in
    # The Lost Age's memory runs over the map's shape grid, so that the
    # runner walked through the course's walls.
    ("ColossoB1AzartOpponentPath", "book1/src/world/azart_opponent_path.bin",
     "B1AzartOpponentPath"),
    ("ColossoB1SatrageOpponentPath", "book1/src/world/satrage_opponent_path.bin",
     "B1SatrageOpponentPath"),
    ("ColossoB1NavampaOpponentPath", "book1/src/world/navampa_opponent_path.bin",
     "B1NavampaOpponentPath"),
    ("ColossoB1Lettering", f"tbs/src/graphics/colosso/lettering{LETTERING}.parts.lz", "B1Lettering"),
]


def write(path, text):
    """Leaves an unchanged file alone, so nothing rebuilds for it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def blocks():
    lines = (TBS / "map/world/blocks.tsv").read_text().rstrip("\n").split("\n")
    header, rows = lines[0], [line.split("\t") for line in lines[1:]]
    across = len(header.split("\t")) // 16
    count = across * (len(rows) // 16)
    assert count == 2 * THEIR_LAYER, count

    out = [[""] * (OUR_ACROSS * 16) for _ in range(2 * OUR_LAYER // OUR_ACROSS * 16)]
    for tile in range(count):
        layer, number = divmod(tile, THEIR_LAYER)
        row, column = divmod(number, THEIR_ACROSS)
        from_x, from_y = tile % across * 16, tile // across * 16
        to_x, to_y = column * 16, (layer * (OUR_LAYER // OUR_ACROSS) + row) * 16
        for dy in range(16):
            for dx in range(16):
                cell = int(rows[from_y + dy][from_x + dx])
                region = cell >> 24 & 0x7f
                if region in REGIONS:
                    cell = cell & ~(0x7f << 24) | REGIONS[region] << 24
                out[to_y + dy][to_x + dx] = str(cell)
    text = "\t".join(str(i) for i in range(OUR_ACROSS * 16)) + "\n"
    text += "".join("\t".join(row).rstrip("\t") + "\n" for row in out)
    write(OUT / "src/world/blocks.tsv", text)


def animation_sheets():
    """Each 128 by 128 sheet of animation frames as its upper and lower half:
    The Lost Age loads a set's fifth and sixth pictures one after the other."""
    for sheet in ("e", "j"):
        image = Image.open(TBS / f"graphics/world_map/tiles_{sheet}.png")
        assert image.size == (128, 128) and image.mode == "P", (image.size, image.mode)
        for half in (0, 1):
            path = OUT / f"src/world/tiles_{sheet}{half + 1}.png"
            part = image.crop((0, half * 64, 128, half * 64 + 64))
            part.putpalette(image.getpalette())
            path.parent.mkdir(parents=True, exist_ok=True)
            if not path.exists() or Image.open(path).tobytes() != part.tobytes():
                part.save(path)


def opponent_paths():
    """Colosso's recorded paths as they are read: x and z, 16 bits each."""
    import struct
    for name in ("azart", "satrage", "navampa"):
        lines = (ROOT / f"games/tbs/src/map/colosso/{name}_opponent_path.tsv").read_text().split("\n")
        data = b"".join(struct.pack("<hh", *map(int, line.split("\t"))) for line in lines[1:] if line)
        path = OUT / f"src/world/{name}_opponent_path.bin"
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


def main():
    blocks()
    animation_sheets()
    opponent_paths()

    source = ["@ Book 1's World Map, written by tools/gs-book1/convert_world.py: do not",
              "@ edit.",
              "\t.section .rodata"]
    rows = ["@ Book 1's World Map in the resource directory, written by",
            "@ tools/gs-book1/convert_world.py: do not edit."]
    header = [
        "/* Book 1's World Map's resources, written by",
        " * tools/gs-book1/convert_world.py: do not edit. */",
        "#ifndef BOOK1_WORLD_H",
        "#define BOOK1_WORLD_H",
    ]
    for label, file, name in PIECES:
        source += ["\t.balign 4, 0", f"\t.global {label}", f"{label}:"]
        source += [f'\t.incbin "games/{part}"' for part in file.split()]
        rows.append(f"\tresource {name}, {label}")
        constant = "RESOURCE_B1_" + re.sub(r"(?<!^)(?=[A-Z])", "_", name[2:]).upper()
        header += [f"extern char ResourceId{name};",
                   f"#define {constant} ((Sint32)&ResourceId{name})"]
    source += ["\t.balign 4, 0", ""]
    header += ["#endif", ""]
    write(OUT / "src/world.s", "\n".join(source))
    write(OUT / "src/world_resources.inc", "\n".join(rows) + "\n")
    write(OUT / "include/b1_world.h", "\n".join(header))


if __name__ == "__main__":
    main()
