#!/usr/bin/env python3
"""Convert The Broken Seal's maps into The Lost Age's map format.

    tools/gs-book1/convert_maps.py MAP...     (folder names in games/tbs/src/map)
    tools/gs-book1/convert_maps.py --all

Writes, under games/book1 (which git ignores):

    src/map/maps.tsv                  the converted maps, for ags-maps
    src/map/b1_NAME/                  each map's tables, as The Lost Age reads them
    src/graphics/tileset/b1_NAME/     the tilesets those maps place
    src/map_resources.inc             a resource directory row for each place
    src/map_rows.inc                  a gMaps row for each map the set can draw

A map that borrows another's tables or tiles brings that map with it.

What changes in a map:

    The Broken Seal         The Lost Age
    grid_shape (a shape)    shape_grid, a plane of its own
    behavior 240 / 241      the second battle zone's bit      (MAP_CELL_SECOND_ZONE)
    behavior 249            behavior 254: a landing that jumps again
    behavior 250            the hazard bit                    (MAP_CELL_HAZARD)
    behavior 251            behavior 231                      (CELL_BEHAVIOR_CLOAK)
    behavior 252            the ledge bit                     (MAP_CELL_LEDGE)
    behavior 253            the climb bit                     (MAP_CELL_CLIMBABLE)
    behavior 254            the jump bit                      (MAP_CELL_JUMP)
    spots                   left out: The Lost Age keeps treasure in a table by scene

Everything else is the same format in both games and is copied.
"""
import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "games/tbs/src")
OUT = os.path.join(ROOT, "games/book1/src")
EDITION = os.environ.get("GS_LANG", "en")
PREFIX = "b1_"

SECOND_ZONE, HAZARD, LEDGE, CLIMB, JUMP = 0x04, 0x08, 0x20, 0x40, 0x80
# behavior -> (behavior, attribute bits)
BEHAVIORS = {
    240: (0, SECOND_ZONE),
    241: (0, SECOND_ZONE),
    249: (254, 0),
    250: (0, HAZARD),
    251: (231, 0),
    252: (0, LEDGE),
    253: (0, CLIMB),
    254: (0, JUMP),
}
# The Lost Age's own behaviors that a Broken Seal scene may have used as its own.
TAKEN = range(231, 240)

warnings = []


def camel(name):
    return "".join(part[:1].upper() + part[1:] for part in name.split("_"))


def read(path):
    with open(path) as f:
        return [line.rstrip("\n").split("\t") for line in f if line.strip("\n")]


def write(path, rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = "".join("\t".join(row) + "\n" for row in rows)
    if os.path.exists(path) and open(path).read() == text:
        return  # leave its time alone, so nothing rebuilds
    with open(path, "w") as f:
        f.write(text)


def ours(rows, column):
    """The rows of this edition, with the edition column emptied."""
    kept = []
    for row in rows:
        edition = row[column] if len(row) > column else ""
        if edition in ("", EDITION):
            kept.append(row[:column])
    return kept


def copy(source, target):
    os.makedirs(os.path.dirname(target), exist_ok=True)
    if os.path.exists(target) and open(target, "rb").read() == open(source, "rb").read():
        return
    shutil.copyfile(source, target)


def other(path):
    """FOLDER/FILE names another map's file: ours of that name."""
    folder, name = path.split("/")
    return folder, PREFIX + folder + "/" + name


def convert_grid(folder, target, suffix):
    behavior = read(os.path.join(folder, "grid_behavior" + suffix + ".tsv"))
    shape = read(os.path.join(folder, "grid_shape" + suffix + ".tsv"))
    flags = [shape[0]]
    codes = [behavior[0]]
    for y, row in enumerate(behavior[1:]):
        code_row, flag_row = [], []
        for x, cell in enumerate(row):
            value = int(cell)
            if value in TAKEN:
                warnings.append("%s: behavior %d at %d,%d is the scene's own, and The Lost Age's too"
                                % (os.path.basename(folder), value, x, y))
            code, bits = BEHAVIORS.get(value, (value, 0))
            code_row.append(str(code))
            flag_row.append(str(bits))
        codes.append(code_row)
        flags.append(flag_row)
    write(os.path.join(target, "grid_behavior" + suffix + ".tsv"), codes)
    write(os.path.join(target, "grid_shape" + suffix + ".tsv"), flags)
    write(os.path.join(target, "shape_grid" + suffix + ".tsv"), shape)
    for name in ("grid_picture", "grid_actors", "grid_picture_patch"):
        # A patch is named grid_picture_es_patch.tsv.
        base = name.replace("_patch", "") + suffix + ("_patch" if name.endswith("_patch") else "")
        source = os.path.join(folder, base + ".tsv")
        if os.path.exists(source):
            copy(source, os.path.join(target, base + ".tsv"))


def convert_map(name, needed):
    folder = os.path.join(SRC, "map", name)
    target = os.path.join(OUT, "map", PREFIX + name)
    blocks = ours(read(os.path.join(folder, "contents.tsv"))[1:], 3)
    blocks = [row + [""] * (3 - len(row)) for row in blocks]
    kinds = [row[0] for row in blocks]
    if (len(blocks) != 6 or kinds[:3] != ["metatile_tiles", "shapes", "grid"]
            or kinds[3] not in ("animation", "none") or kinds[4] not in ("blend", "none")
            or kinds[5] != "markers"):
        raise SystemExit("%s: contents.tsv is not the six blocks expected: %s" % (name, kinds))

    contents = [["block", "file", "pad", "edition"]]
    for kind, file, pad in blocks[:5]:
        if kind == "none":
            if len(contents) == 4:  # the shape grid goes in before the animation
                pass
            contents.append(["none"])
            continue
        if "/" in file:
            folder_of, file = other(file)
            needed.add(folder_of)
        elif kind == "grid":
            suffix = file[len("map"):-len(".grid.lz")]
            convert_grid(folder, target, suffix)
        else:
            table = file.split(".")[0] + ".tsv"
            copy(os.path.join(folder, table), os.path.join(target, table))
            paused = os.path.join(folder, file.split(".")[0] + ".paused.tsv")
            if os.path.exists(paused):
                copy(paused, os.path.join(target, os.path.basename(paused)))
        contents.append([kind, file, pad])
        if kind == "grid":
            contents.append(["shape_grid", file.replace("map", "shape_grid", 1).replace(".grid.lz", ".plane.lz"), pad])
    contents.append(["scene", "scene.scene.lz", "4"])  # the next map starts on a word
    write(os.path.join(target, "contents.tsv"), contents)

    header = read(os.path.join(folder, "header.tsv"))
    write(os.path.join(target, "header.tsv"), [header[0]] + ours(header[1:], 12))
    layers = read(os.path.join(folder, "layers.tsv"))
    write(os.path.join(target, "layers.tsv"), [layers[0]] + ours(layers[1:], 8))
    # The scene's part of the map: a Book 1 scene keeps its entrances in its
    # own code, as The Broken Seal's do, so these are empty.
    # Its treasure spots are the exception: The Lost Age stands a chest on the
    # point its row names, so each spot is a point numbered by its id (100 to
    # 239), at the centre of its cell.
    points = [["id", "x", "z"]]
    spots = os.path.join(folder, "spots.tsv")
    if os.path.exists(spots):
        seen = set()
        for column, row, subject in ours(read(spots)[1:], 3):
            if subject not in seen:
                seen.add(subject)
                points.append([subject, str(int(column) * 16 + 8), str(int(row) * 16 + 8)])
    write(os.path.join(target, "points.tsv"), points)
    write(os.path.join(target, "entrances.tsv"), [["id", "x", "z", "flags"]])
    write(os.path.join(target, "bounds.tsv"), [["left", "top", "right", "bottom"]])

    shapes = os.path.join(folder, "shapes.tsv")
    if os.path.exists(shapes):
        for row in read(shapes)[1:]:
            if row[0] in ("10", "11"):
                warnings.append("%s: shape kind %s reads differently in The Lost Age" % (name, row[0]))

    placed = []
    tilesets = os.path.join(folder, "tilesets.tsv")
    if os.path.exists(tilesets):
        rows = read(tilesets)
        out_rows = [rows[0]]
        for row in rows[1:]:
            row = row + [""] * (2 - len(row))
            convert_tileset(row[0])
            out_rows.append([PREFIX + row[0], row[1]])
            placed.append((row[0], row[1]))
        write(os.path.join(target, "tilesets.tsv"), out_rows)
    return placed


done_tilesets = {}
TLA = os.path.join(ROOT, "games/tla/src")
tla_parts = None  # what a picture holds -> the name The Lost Age places it under
shared = {}  # (tileset, file) -> The Lost Age's name for the same picture
shared_names = {}  # The Broken Seal's name for a part -> The Lost Age's


def picture_key(path):
    """What a tile sheet or palette holds, to tell when two are the same."""
    from PIL import Image
    image = Image.open(path)
    if "palette" in os.path.relpath(path, ROOT).split("tileset/")[1]:
        return ("palette", image.size, image.convert("RGB").tobytes())
    return ("tiles", image.size, image.tobytes())


def tla_same(path):
    """The Lost Age's name for a part that holds the same picture, if any.

    Only parts the game places itself, in every edition, count.
    """
    global tla_parts
    if tla_parts is None:
        tla_parts = {}
        placed = set(re.findall(r"map_resource (Tileset\w+)",
                                open(os.path.join(TLA, "system/resource_directory.s")).read()))
        sets = os.path.join(TLA, "graphics/tileset")
        for folder in sorted(os.listdir(sets)):
            packed = os.path.join(sets, folder, "packed.tsv")
            if not os.path.exists(packed):
                continue
            for row in read(packed)[1:]:
                row = row + [""] * (6 - len(row))
                name = "Tileset" + camel(folder) + camel(row[0])
                picture = os.path.join(sets, folder, row[1].split(".")[0] + ".png")
                if row[1].startswith("../") or row[5] or name not in placed or not os.path.exists(picture):
                    continue
                tla_parts.setdefault(picture_key(picture), name)
    return tla_parts.get(picture_key(path))


def convert_tileset(name):
    if name in done_tilesets:
        return done_tilesets[name]
    folder = os.path.join(SRC, "graphics/tileset", name)
    target = os.path.join(OUT, "graphics/tileset", PREFIX + name)
    rows = read(os.path.join(folder, "packed.tsv"))
    parts = []
    out_rows = [rows[0][:5] + ["edition"]]
    for row in ours([r + [""] * (6 - len(r)) for r in rows[1:]], 5):
        part, file = row[0], row[1]
        same = None
        if file.startswith("../"):
            _, from_set, from_file = file.split("/")
            convert_tileset(from_set)
            row[1] = "../" + PREFIX + from_set + "/" + from_file
            same = shared.get((from_set, from_file))
        else:
            picture = file.split(".")[0] + ".png"
            same = tla_same(os.path.join(folder, picture))
            if same:
                shared[(name, file)] = same
                for stale in (picture, file):
                    if os.path.exists(os.path.join(target, stale)):
                        os.remove(os.path.join(target, stale))
            else:
                copy(os.path.join(folder, picture), os.path.join(target, picture))
        if same:
            # The Lost Age already holds this picture: the map table names
            # its copy, and ours is left out. What it aligned stays aligned.
            shared_names["Tileset" + camel(name) + camel(part)] = same
            if row[3] and len(out_rows) > 1 and not out_rows[-1][3]:
                out_rows[-1][3:5] = row[3:5]
            continue
        parts.append(part)
        out_rows.append(row)
    for extra in os.listdir(folder):
        if extra.endswith(".tsv") and extra != "packed.tsv":
            copy(os.path.join(folder, extra), os.path.join(target, extra))
    write(os.path.join(target, "packed.tsv"), out_rows)
    done_tilesets[name] = parts
    return parts


def main():
    names = sys.argv[1:]
    order = [row for row in read(os.path.join(SRC, "map/maps.tsv"))[1:]]
    fields = {}
    for row in order:
        fields[row[0]] = row[1] if len(row) > 1 and row[1] else "Field" + camel(row[0])
    convertible = [row[0] for row in order
                   if os.path.exists(os.path.join(SRC, "map", row[0], "grid_picture.tsv"))
                   or os.path.exists(os.path.join(SRC, "map", row[0], "contents.tsv"))
                   and not os.path.exists(os.path.join(SRC, "map", row[0], "placed.tsv"))]
    if names == ["--all"]:
        names = [n for n in convertible if n != "empty_map"]
    if not names:
        raise SystemExit(__doc__)

    # What each of The Broken Seal's maps places, by the name the map table
    # calls it: its own layout and the parts of the tilesets that follow it.
    owner = {}
    for name in fields:
        owner[fields[name]] = name
        tilesets = os.path.join(SRC, "map", name, "tilesets.tsv")
        if not os.path.exists(tilesets):
            continue
        for row in read(tilesets)[1:]:
            row = row + [""] * (2 - len(row))
            packed = read(os.path.join(SRC, "graphics/tileset", row[0], "packed.tsv"))[1:]
            for part in packed:
                if row[1] and part[0] != row[1]:
                    continue
                owner["Tileset" + camel(row[0]) + camel(part[0])] = name

    # The map table's rows: name, layout, palette and four tile sheets.
    table = []
    for line in open(os.path.join(SRC, "map/resources.s")):
        match = re.match(r"\tmap (\w+), (\w+), (\w+), (\w+), (\w+), (\w+), (\w+)", line)
        if match:
            table.append(match.groups())

    # A map brings the maps whose tables it borrows and the maps that place
    # the tiles its rows of the map table draw it with.
    needed = set(names)
    converted = {}
    while needed - set(converted):
        name = sorted(needed - set(converted))[0]
        if name not in fields:
            raise SystemExit("%s is not one of The Broken Seal's maps" % name)
        converted[name] = convert_map(name, needed)
        for row in table:
            if row[1] == fields[name]:
                for place in row[2:]:
                    if place.startswith("TilesetBlank"):
                        continue
                    if place not in owner:
                        raise SystemExit("%s: no map places %s" % (name, place))
                    needed.add(owner[place])

    def ours_name(place):
        if place in shared_names:
            return shared_names[place]
        kind = "Tileset" if place.startswith("Tileset") else "Field"
        return kind + camel(PREFIX) + place[len(kind):]

    in_order = [row[0] for row in order if row[0] in converted]
    write(os.path.join(OUT, "map/maps.tsv"),
          [["map", "field"]] + [[PREFIX + name, ours_name(fields[name])] for name in in_order])

    places = []
    for name in in_order:
        places.append(ours_name(fields[name]))
        for tileset, only in converted[name]:
            for part in done_tilesets[tileset]:
                if not only or part == only:
                    places.append("Tileset" + camel(PREFIX + tileset) + camel(part))
    write(os.path.join(OUT, "map_resources.inc"),
          [["@ Written by tools/gs-book1/convert_maps.py: do not edit."]]
          + [["\tmap_resource " + place] for place in places])

    rows = [["@ Written by tools/gs-book1/convert_maps.py: do not edit."]]
    have = set(places) | set(shared_names.values())
    for row in table:
        if owner.get(row[1]) not in converted:
            continue
        cells = [place if place.startswith("TilesetBlank") else ours_name(place) for place in row[1:]]
        if all(cell in have or cell.startswith("TilesetBlank") for cell in cells):
            rows.append(["\tmap " + camel(PREFIX) + row[0] + ", " + ", ".join(cells)])
    write(os.path.join(OUT, "map_rows.inc"), rows)

    for warning in sorted(set(warnings)):
        print("warning:", warning, file=sys.stderr)
    print("%d maps, %d tilesets, %d places, %d rows of the map table, %d parts shared with The Lost Age"
          % (len(in_order), len(done_tilesets), len(places), len(rows) - 1, len(shared_names)))


if __name__ == "__main__":
    main()
