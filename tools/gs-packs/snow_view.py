#!/usr/bin/env python3
"""The snowy north of The Broken Seal's World Map as it is seen from the green lands, for the pack
that plays Book 1 on The Lost Age's map.

  tools/gs-packs/snow_view.py

Six tiles of The Broken Seal's world (columns 10 to 12 of its top two rows, around Imil and Mercury
Lighthouse) come in two forms: one for the green graphics set, in which the snow is drawn white,
and one for the snowfield's set, which turns the ordinary ground white by its palette. The Lost
Age's map has only the second, so from the south the north shows green.

This writes the first form of the six tiles, both layers, in The Lost Age's metatile numbers, into

  games/tla/src/book1/world_snow_view.inc

A metatile is four tile numbers. A Broken Seal metatile is given the number of The Lost Age's
metatile of the same layer with the same four; a cell whose metatile The Lost Age has no match for
is left as The Lost Age's map has it, since the tiles of the metatiles it dropped are not the same
in its tile sets.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TILES = [(row, column) for row in (0, 1) for column in (10, 11, 12)]


def rows(path):
    return [line.split("\t") for line in (ROOT / path).read_text().rstrip("\n").split("\n")[1:]]


def same_tiles(lost_age_sets, broken_seal_sets):
    """For each of a layer's 256 tile numbers, whether the two games' pictures are the same."""
    from PIL import Image

    def pictures(game, names):
        tiles = []
        for name in names:
            image = Image.open(ROOT / "games" / game / "src/graphics/world_map" / (name + ".png"))
            pixels = image.convert("RGB").load()
            for tile in range(128):
                left, top = tile % 16 * 8, tile // 16 * 8
                tiles.append([pixels[left + x, top + y] for y in range(8) for x in range(8)])
        return tiles

    ours, theirs = pictures("tla", lost_age_sets), pictures("tbs", broken_seal_sets)
    # The sum of the three colour channels' differences, averaged over the tile: the same picture
    # in the two games' colours is under 25, a different one over 180; the few between are
    # counted different.
    return [sum(abs(a - b) for p, q in zip(x, y) for a, b in zip(p, q)) / 64 < 40
            for x, y in zip(ours, theirs)]


KEEP = 0xffff  # a cell left as The Lost Age's map has it
UPPER_FIRST = 0x2000  # The Lost Age's metatiles for the upper layer start here


def main():
    lost_age = []
    for row in rows("games/tla/src/map/default/metatiles.tsv"):
        for i in range(0, 16, 4):
            lost_age.append(tuple(int(v) for v in row[i:i + 4]))
    broken_seal = [tuple(int(v) for v in row[:4])
                   for row in rows("games/tbs/src/map/default/metatile_tiles.tsv")]
    # A layer's metatiles are looked for among that layer's own: the lower layer's below
    # UPPER_FIRST, the upper layer's from it (and the empty one, 0).
    number = [{}, {}]
    for i, quad in enumerate(lost_age):
        if i < UPPER_FIRST:
            number[0].setdefault(quad, i)
        if i >= UPPER_FIRST or i == 0:
            number[1].setdefault(quad, i)
    grid = [[int(c) if c else 0 for c in line]
            for line in rows("games/tbs/src/map/world/blocks.tsv")]
    # Snow drawn white is tiles 7 and 8, two grains of the same white, and The Broken Seal lays
    # them in patterns The Lost Age has no metatile for; left as The Lost Age's cells, those showed
    # green among the snow. A ground metatile with no match takes The Lost Age's that differs from
    # it only in which of the two grains a quarter has, the one with the most quarters the same.
    snow = (7, 8)
    near = {}
    for quad in set(broken_seal):
        if quad in number[0] or not any(t in snow for t in quad):
            continue
        best = None
        for other, index in number[0].items():
            if all(a == b or (a in snow and b in snow) for a, b in zip(quad, other)):
                same = sum(a == b for a, b in zip(quad, other))
                if best is None or same > best[0]:
                    best = (same, index)
        if best is None:
            # No such metatile: the one with snow in the same quarters and the most of the other
            # quarters the same (the edge of a mountain's foot or a shore may then be drawn as
            # the green lands have it).
            for other, index in number[0].items():
                if all((a in snow) == (b in snow) for a, b in zip(quad, other)):
                    same = sum(a == b for a, b in zip(quad, other))
                    if best is None or same > best[0]:
                        best = (same, index)
            if best is not None and best[0] < sum(t not in snow for t in quad) - 1:
                best = None  # more than one quarter would be wrong
        if best is not None:
            near[quad] = best[1]
    # A metatile The Lost Age lacks can be added after its last when its four tiles are the same
    # pictures in both games' tile sets (most are; the two games colour them a little differently,
    # so the pictures are compared by colour with some room). Playtest 87 added every one, and the
    # few whose tiles The Lost Age has redrawn showed as a sand-coloured patch.
    same_tile = [same_tiles(("tiles_a1", "tiles_a2"), ("tiles_a", "tiles_b")),
                 same_tiles(("tiles_a3", "tiles_a4"), ("tiles_c", "tiles_d"))]
    added = {}
    kept = [0, 0]
    out = ["// Generated by tools/gs-packs/snow_view.py: the six tiles around Imil in The Lost Age's",
           "// metatile numbers, as the green lands see them (Book1SnowViewTiles) and as the",
           "// snowfield's own set shows them (Book1SnowfieldTiles); BOOK1_SNOW_VIEW_KEEP leaves a",
           "// cell as it is.",
           "#define BOOK1_SNOW_VIEW_KEEP 0x%x" % KEEP]
    # The Broken Seal keeps the snowfield's form of the six tiles sixteen rows below their own.
    for form, (name, first_row) in enumerate((("Book1SnowViewTiles", 0),
                                              ("Book1SnowfieldTiles", 16))):
        out.append("static const Uint16 %s[%d][2][256] = {" % (name, len(TILES)))
        for row, column in TILES:
            out.append("    {")
            for layer in (0, 1):
                tile = (first_row + row) * 16 + column + layer * 320
                from_x, from_y = tile % 32 * 16, tile // 32 * 16
                values = []
                for dy in range(16):
                    cells = grid[from_y + dy]
                    for dx in range(16):
                        cell = cells[from_x + dx] if from_x + dx < len(cells) else 0
                        quad = broken_seal[cell & 0xffff]
                        # The two games' tile sets differ in the tiles of the metatiles The Lost
                        # Age dropped, so a metatile it has no match for cannot be added: the cell
                        # keeps The Lost Age's own.
                        found = number[layer].get(quad, KEEP)
                        if found == KEEP and form == 0 and all(same_tile[layer][t] for t in quad):
                            found = added.setdefault(quad, len(lost_age) + len(added))
                        if found == KEEP and layer == 0:
                            found = near.get(quad, KEEP)
                        if found == KEEP:
                            kept[form] += 1
                        values.append(found)
                out.append("        { %s }," % ", ".join(str(v) for v in values))
            out.append("    },")
        out.append("};")
    out.append("// The metatiles added for them after The Lost Age's last, four tiles each.")
    out.append("#define BOOK1_SNOW_VIEW_FIRST_ADDED %d" % len(lost_age))
    out.append("static const Uint8 Book1SnowViewAdded[%d][4] = {" % len(added))
    for quad in added:  # in the order their numbers were given
        out.append("    { %d, %d, %d, %d }," % quad)
    out.append("};")
    print(len(added), "metatiles added")
    (ROOT / "games/tla/src/book1/world_snow_view.inc").write_text("\n".join(out) + "\n")
    print(kept[0], "cells of the green view and", kept[1],
          "of the snowfield's kept as The Lost Age has them")


if __name__ == "__main__":
    main()
