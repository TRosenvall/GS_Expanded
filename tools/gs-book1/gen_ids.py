#!/usr/bin/env python3
"""The numbers Book 1's code names that The Lost Age does not have.

Book 1's scenes are The Broken Seal's sources, compiled against The Lost
Age's headers: a name both games have takes The Lost Age's number, which is
how Book 1 comes to use The Lost Age's tables. What only The Broken Seal names
is written here, into games/book1 (which git ignores):

  include/b1_features.h   The Broken Seal's English edition switches
  include/b1_flags.h      The Broken Seal's flags The Lost Age has no name for
  include/b1_scene_ids.h  The Broken Seal's scenes, as rows of their own
  include/b1_sprite_ids.h The Broken Seal's sprite animations and the like
  include/b1_area_ids.h   The Broken Seal's areas, numbered after The Lost Age's
  src/scenes.inc          those rows of the scene table
"""
import os
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TBS = ROOT / "games/tbs"
TLA = ROOT / "games/tla"
OUT = ROOT / "games/book1"

# Scenes Book 1 shares with the engine it runs on, by The Lost Age's name.
SHARED_SCENES = {"FileScreen": "Clear"}
# Maps Book 1 shares with the engine: the empty map, and the World Map's row,
# which is how the engine knows a world map (its ground is the book's own).
ENGINE_MAPS = {"EmptyMap", "World"}
# Scene numbers the engine keeps for itself: 507 to 510 are the Lucky games and
# the battle (MODE_SUPER_DICE to MODE_BATTLE), and 511 ends an exit table.
RESERVED_SCENES = range(507, 512)
# Overlays written by hand for this engine (games/tla/src/book1/scene/),
# which port_scenes.py lists too.
HAND_WRITTEN = {"Title"}
# Areas the engine itself tests for, which Book 1 shares.
SHARED_AREAS = {"AREA_TITLE_SCREEN", "AREA_CLEAR_DATA", "AREA_WORLD_MAP"}
# The Broken Seal's scene types, 1 and 2, as The Lost Age names them.
SCENE_TYPES = {"1": "SCENE_TYPE_OTHER", "2": "SCENE_TYPE_TOWN",
               "SCENE_TYPE_OTHER": "SCENE_TYPE_OTHER", "SCENE_TYPE_TOWN": "SCENE_TYPE_TOWN"}


def write(path, text):
    """Leaves an unchanged file alone, so nothing rebuilds for it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def defines(text):
    """Each #define as (name, its whole text), continuation lines included."""
    found = []
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        m = re.match(r"#define (\w+)", lines[i])
        if m:
            start = i
            while lines[i].endswith("\\"):
                i += 1
            found.append((m.group(1), "\n".join(lines[start:i + 1])))
        i += 1
    return found


def flags():
    ours = {name for name, _ in defines((TLA / "include/flags.h").read_text())}
    out = [
        "/* The Broken Seal's flags that The Lost Age has no name for, written by",
        " * tools/gs-book1/gen_ids.py: do not edit. A Book 1 file keeps them at The",
        " * Broken Seal's numbers. */",
        "#ifndef BOOK1_FLAGS_H",
        "#define BOOK1_FLAGS_H",
    ]
    for name, text in defines((TBS / "include/flags.h").read_text()):
        if name not in ours and name != "ALCHEMY_FLAGS_H":
            out.append(text)
    out += ["#endif", ""]
    write(OUT / "include/b1_flags.h", "\n".join(out))


def sprites():
    """The Broken Seal's sprite header without what The Lost Age's has: its
    sprites' own animations and sizes, and the sprites only it names."""
    ours_text = (TLA / "include/sprite_ids.h").read_text()
    ours = set(re.findall(r"\b[A-Z][A-Z0-9_]+\b", ours_text))
    # An enum The Lost Age declares in some other header is the same one.
    tags = set()
    for path in (TLA / "include").rglob("*.h"):
        tags |= set(re.findall(r"\benum\s+(\w+)\s*\{", path.read_text()))
    text = (TBS / "include/sprite_ids.h").read_text()
    out = [
        "/* What The Broken Seal's sprite header names that The Lost Age's does",
        " * not, written by tools/gs-book1/gen_ids.py: do not edit. */",
        "#ifndef BOOK1_SPRITE_IDS_H",
        "#define BOOK1_SPRITE_IDS_H",
    ]
    for name, define in defines(text):
        if name not in ours and name != "ALCHEMY_SPRITE_IDS_H":
            out.append(define)
    plain = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    plain = re.sub(r"//[^\n]*", "", plain)
    for m in re.finditer(r"typedef enum\s+(\w+)\s*\{(.*?)\}\s*\w+;", plain, re.S):
        if m.group(1) == "SPR_ID" or m.group(1) in tags:
            continue
        names = re.findall(r"\b([A-Z][A-Z0-9_]+)\b\s*(?:=|,|$)", m.group(2), re.M)
        if not any(name in ours for name in names):
            body = "\n".join(line for line in m.group(2).split("\n") if line.strip())
            out.append(f"typedef enum {m.group(1)}\n{{\n{body}\n}} {m.group(1)};")
    out += ["#endif", ""]
    write(OUT / "include/b1_sprite_ids.h", "\n".join(out))


def edition_macros(game, define):
    """What a game's edition.h defines for one edition, as {name: definition}."""
    out = subprocess.run(
        [str(ROOT / "tools/out/compilers/xgcc"), "-B" + str(ROOT / "tools/out/compilers") + "/",
         "-E", "-dM", "-nostdinc", f"-I{ROOT}/games/{game}/include", f"-I{ROOT}/games/common",
         f"-D{define}=1", f"{ROOT}/games/{game}/include/edition.h"],
        capture_output=True, text=True, check=True).stdout
    found = {}
    for line in out.split("\n"):
        m = re.match(r"#define (\w+)(.*)", line)
        if m:
            found[m.group(1)] = line
    return found


def features():
    """The Broken Seal's edition switches, as its English edition sets them, for
    the scenes that ask WHEN(FEATURE, on, off) or #if FEATURE."""
    edition = os.environ.get("GS_LANG", "en").upper()
    ours = edition_macros("tla", "TLA_EDITION_" + edition)
    theirs = edition_macros("tbs", "TBS_EDITION_" + edition)
    out = [
        "/* The Broken Seal's edition switches The Lost Age has no name for, as its",
        " * English edition sets them, written by tools/gs-book1/gen_ids.py: do not",
        " * edit. */",
        "#ifndef BOOK1_FEATURES_H",
        "#define BOOK1_FEATURES_H",
    ]
    for name in sorted(theirs):
        if name not in ours and not name.startswith(("__", "ALCHEMY_", "TBS_EDITION")):
            out.append(theirs[name])
    out += ["#endif", ""]
    write(OUT / "include/b1_features.h", "\n".join(out))


def sounds():
    """The music only The Broken Seal has, which is not in this ROM yet: each
    name plays nothing, so the scenes that start it compile."""
    ours = set(re.findall(r"^\s*([A-Z][A-Z0-9_]+)\b",
                          re.sub(r"//[^\n]*", "", (TLA / "include/sounds.h").read_text()), re.M))
    kept = sound_aliases()
    theirs = re.findall(r"^\s*(MUS_[A-Z0-9_]+)\b",
                        (TBS / "include/sounds.h").read_text(), re.M)
    out = [
        "/* The Broken Seal's music that the expanded build does not have yet,",
        " * written by tools/gs-book1/gen_ids.py: do not edit. Each plays",
        " * nothing (docs/book1/GAPS.md). */",
        "#ifndef BOOK1_SOUNDS_H",
        "#define BOOK1_SOUNDS_H",
    ]
    # A tune The Lost Age kept under another name is that one (its own tune of
    # The Broken Seal's name, where it has one, is another: MUS_TRIAL_ROAD);
    # a tune only The Broken Seal has takes the number tools/gs-book1/gen_music.py
    # gave it. Either way a Book 1 file plays The Broken Seal's own song for
    # the number (Book1SongMap).
    only = book1_music()
    # A sound effect only The Broken Seal has, likewise.
    out += [f"#define {name} {number}" for name, number in only.items() if name.startswith("SE_")]
    for name in theirs:
        if name in kept:
            out.append(f"#define {name} {kept[name]}")
        elif name not in ours:
            out.append(f"#define {name} {only.get(name, 'MUS_SILENCE')}")
    out += ["#endif", ""]
    write(OUT / "include/b1_sounds.h", "\n".join(out))


def scene_rows():
    """The Broken Seal's scene table as (name, overlay, area, kind, map)."""
    rows = []
    for line in (TBS / "src/field/scenes.s").read_text().split("\n"):
        m = re.match(r"\tscene (.*)", line)
        if m:
            rows.append([field.strip() for field in m.group(1).split(",")])
    return rows


def enumerators(path):
    """An enum header's names in order; none of these gives a value."""
    text = path.read_text()
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    body = re.search(r"enum\s+AREA_ID\s*\{(.*?)\}", text, re.S).group(1)
    names = [name.strip() for name in body.split(",") if name.strip()]
    assert all(re.fullmatch(r"\w+", name) for name in names), names
    return names


def areas():
    """Book 1's areas as {The Broken Seal's name: (its name here, number)}."""
    first = len(enumerators(TLA / "include/area_ids.h"))
    found = {}
    for name in enumerators(TBS / "include/area_ids.h"):
        if name not in SHARED_AREAS:
            found[name] = (name.replace("AREA_", "AREA_B1_"), first + len(found))
    out = [
        "/* The Broken Seal's areas as Book 1's code names them, written by",
        " * tools/gs-book1/gen_ids.py: do not edit. Each is an area of its own,",
        " * numbered after The Lost Age's. */",
        "#ifndef BOOK1_AREA_IDS_H",
        "#define BOOK1_AREA_IDS_H",
        "enum Book1AreaId {",
    ]
    out += [f"  {ours} = {number}," for ours, number in found.values()]
    out.append("};")
    out += [f"#define {theirs} {ours}" for theirs, (ours, _) in found.items()]
    out += ["#endif", ""]
    write(OUT / "include/b1_area_ids.h", "\n".join(out))
    return found


def scenes(ported, areas):
    rows = scene_rows()
    names = [row[0] for row in rows if row[0]]
    maps = sorted({row[4] for row in rows})

    header = [
        "/* The Broken Seal's scenes as Book 1's code names them, written by",
        " * tools/gs-book1/gen_ids.py: do not edit. Each is a row of its own in the",
        " * scene table, SceneIdB1<name>, after The Lost Age's. */",
        "#ifndef BOOK1_SCENE_IDS_H",
        "#define BOOK1_SCENE_IDS_H",
    ]
    for name in names:
        header.append(
            f"#define SceneId{name} SceneId{SHARED_SCENES.get(name, 'B1' + name)}")
    for name in maps:
        if name not in ENGINE_MAPS:
            header.append(f"#define MapIndex{name} MapIndexB1{name}")
    text = (TBS / "include/scene_ids.h").read_text()
    for name, _ in defines(text):
        if name != "ALCHEMY_SCENE_IDS_H":
            header.append(f"#undef {name}")
    body = text.split("#define ALCHEMY_SCENE_IDS_H\n", 1)[1]
    body = body.rsplit("#endif", 1)[0]
    header += [body.strip("\n"), "#endif", ""]
    write(OUT / "include/b1_scene_ids.h", "\n".join(header))

    table = ["@ Book 1's scenes, The Broken Seal's in its order, written by",
             "@ tools/gs-book1/gen_ids.py: do not edit. A scene not yet brought over",
             "@ loads the placeholder overlay, B1Stub."]
    for ours, number in areas.values():
        table.append(f"\t.equiv {ours}, {number}")
    placed = set()
    first_row = len(re.findall(r"^\tscene ", (TLA / "src/field/scenes.s").read_text(), re.M))
    rows_written = 0
    converted = set(re.findall(r"\tmap B1(\w+),",
                               (OUT / "src/map_rows.inc").read_text()))
    # The debug scenes' test maps are copies of the empty map, which is what
    # their rows take here. Their rows go last, after every scene of the
    # story, so that bringing them over moved no other scene's number (a saved
    # game names its scene by number).
    rows = ([row for row in rows if row[4] in converted or row[4] in ENGINE_MAPS
             or row[0] in SHARED_SCENES]
            + [list(row[:4]) + ["EmptyMap"] for row in rows
               if row[4] not in converted and row[4] not in ENGINE_MAPS
               and row[0] not in SHARED_SCENES and row[4].startswith("Test")])
    for name, overlay, area, kind, map_name in rows:
        if name in SHARED_SCENES:
            continue
        overlay = ("B1" + overlay if overlay in ported | HAND_WRITTEN
                   else "B1Stub")
        map_name = map_name if map_name in ENGINE_MAPS else "B1" + map_name
        row_name = "B1" + name if name else ""
        if name:
            placed.add(name)
        if first_row + rows_written == RESERVED_SCENES[0]:
            for _ in RESERVED_SCENES:
                table.append("\tscene , B1Stub, AREA_TITLE_SCREEN, SCENE_TYPE_OTHER, EmptyMap, 0")
            rows_written += len(RESERVED_SCENES)
        rows_written += 1
        table.append(f"\tscene {row_name}, {overlay}, {areas[area][0] if area in areas else area}, "
                     f"{SCENE_TYPES[kind]}, {map_name}, 0")
    write(OUT / "src/scenes.inc", "\n".join(table) + "\n")
    return placed


def book1_music():
    """The sound numbers of the tunes only The Broken Seal has, as
    tools/gs-book1/gen_music.py numbered them: {name: number}."""
    path = OUT / "include/b1_music.h"
    if not path.exists():
        return {}
    return {name: int(number) for name, number in
            re.findall(r"^#define ((?:MUS|SE)_\w+) (\d+)$", path.read_text(), re.M)}


def song_rows(path):
    """A song table's rows in order, as (header, player): a .rept block's rows
    are written out as many times as it repeats them."""
    rows = []
    repeat = None
    for line in path.read_text().split("\n"):
        m = re.match(r"\t\.rept (\d+)", line)
        if m:
            repeat = (int(m.group(1)), [])
            continue
        if line.startswith("\t.endr"):
            rows += repeat[1] * repeat[0]
            repeat = None
            continue
        m = re.match(r"\tsong (\w+), (\d+)", line)
        if m:
            (repeat[1] if repeat else rows).append((m.group(1), m.group(2)))
    return rows


def sound_aliases():
    """The Broken Seal's tunes that The Lost Age kept under another name:
    {The Broken Seal's name: The Lost Age's}, from the notes in its sounds.h
    ("The Broken Seal's MUS_X", before the tune's own name)."""
    found = {}
    lines = (TLA / "include/sounds.h").read_text().split("\n")
    for i, line in enumerate(lines):
        m = re.search(r"//.*The Broken Seal's (MUS_[A-Z0-9_]+)", line)
        if not m:
            continue
        for later in lines[i + 1:]:
            if later.strip().startswith("//"):
                continue
            name = re.match(r"\s*(MUS_[A-Z0-9_]+)", later)
            if name and name.group(1) != m.group(1):
                found[m.group(1)] = name.group(1)
            break
    return found


def enum_names(path, tag):
    """An enum's names as {name: value}; each value a number, the one before
    plus one, or another name's."""
    text = path.read_text()
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    body = re.search(r"typedef enum " + tag + r"\s*\{(.*?)\}", text, re.S).group(1)
    found = {}
    value = -1
    for item in body.split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            name, given = [part.strip() for part in item.split("=", 1)]
            value = found[given] if given in found else int(given, 0)
        else:
            name = item
            value += 1
        found[name] = value
    return found


def rules(areas, placed):
    """Book 1's field music and area names: The Broken Seal's two rule tables,
    with its scenes, areas, flags and music as this build numbers them. A tune
    only The Broken Seal has is silence until its music is brought over, and a
    rule for a scene that is not brought over is left out."""
    flag = {}
    for path in (TLA / "include/flags.h", TBS / "include/flags.h"):
        for m in re.finditer(r"^#define (FLAG_\w+)\s+(0x[0-9a-fA-F]+|\d+)\s*(?://.*)?$",
                             path.read_text(), re.M):
            flag[m.group(1)] = int(m.group(2), 0)
    music = enum_names(TLA / "include/sounds.h", "SND_ID")
    for theirs_name, ours_name in sound_aliases().items():
        music[theirs_name] = music[ours_name]
    for name, number in book1_music().items():
        music.setdefault(name, number)
    our_areas = {name: i for i, name in enumerate(enumerators(TLA / "include/area_ids.h"))}

    def scene(name):
        return SHARED_SCENES.get(name, "B1" + name)

    def area(name):
        return areas[name][1] if name in areas else our_areas[name]

    def number(text, table):
        text = text.strip()
        return str(table.get(text, 0)) if not re.fullmatch(r"-?\d+", text) else text

    out = ["@ Book 1's field music and area names, The Broken Seal's rules, written by",
           "@ tools/gs-book1/gen_ids.py: do not edit.",
           "\t.section .rodata"]
    names = 0
    for source, label, last in (("music_rules.s", "Book1SceneMusicRules", music),
                                ("area_name_rules.s", "Book1AreaNameRules", None)):
        out += ["\t.balign 4", f"\t.global {label}", f"{label}:"]
        text = (TBS / "src/field" / source).read_text()
        for kind, fields in re.findall(r"^\t(scene_\w+|area_\w+) (.*)$", text, re.M):
            fields = [field.strip() for field in fields.split(",")]
            if kind.startswith("scene_"):
                if fields[0] not in placed and fields[0] not in SHARED_SCENES:
                    continue
                first = f"SceneId{scene(fields[0])}"
                entrance = f"({fields[1]} & 0x7fff) | 0x8000"
            else:
                first = str(area(fields[0]))
                entrance = f"{fields[1]} & 0x7fff"
            if last is not None:
                out.append(f"\t.2byte {first}, {entrance}, {number(fields[2], flag)}, "
                           f"{number(fields[3], last)}")
            else:
                names = max(names, int(fields[2]) + 1)
                out += [f"\t.2byte {first}, {entrance}", f"\t.4byte {fields[2]}"]
        # The table's end, and the row of zeros The Broken Seal's name rules end with.
        out += ["\t.2byte -1, -1, -1, -1", "\t.4byte 0, 0"]

    # Battle music: The Broken Seal's zones and slots that have a tune of their
    # own. A tune this build lacks is 0, which leaves the engine's own choice
    # (with Isaac in front, The Broken Seal's battle theme).
    zone = dict(re.findall(r"\b(ENCOUNTER_ZONE_\w+)\s*=\s*(\d+)",
                           (TBS / "include/field/field_engine.h").read_text()))
    out += ["\t.balign 4", "\t.global Book1EncounterBattleMusic", "Book1EncounterBattleMusic:"]
    text = (TBS / "src/field/battle_music.c").read_text()
    text = re.sub(r"//[^\n]*", "", text)
    body = text[text.index("EncounterBattleMusic["):]
    for kind, a, b in re.findall(
            r"ENCOUNTER_(BATTLE_MUSIC|KEY)\((\w+)(?:,\s*(\w+))?\)", body):
        if kind == "BATTLE_MUSIC":
            out.append(f"\t.2byte 0x8000 | {music.get(a, 0) & 0xfff}\t@ {a}")
        else:
            out.append(f"\t.2byte ({zone[a]} << 4) + {b}")
    out.append("\t.2byte 0")

    # Battle backdrops: each backdrop, then the scenes that use it. The Lost
    # Age kept all but two of The Broken Seal's backdrops under their names.
    resource = dict(re.findall(r"#define (RESOURCE_\w+)\s+\(\(Sint32\)&(ResourceId\w+)\)",
                               re.sub(r"\\\n\s*", " ",
                                      (TLA / "include/resource_ids.h").read_text())))
    resource["RESOURCE_FUCHIN_FALLS_CAVE_BACKDROP"] = resource["RESOURCE_IMIL_FUCHIN_FALLS_BACKDROP"]
    resource["RESOURCE_GOMA_CAVE_BACKDROP"] = "ResourceIdB1GomaCaveBackdrop"
    scene_of = dict(re.findall(r"#define (SCENE_\w+)\s+\(\(Sint32\)&SceneId(\w+)\)",
                               re.sub(r"\\\n\s*", " ", (TBS / "include/scene_ids.h").read_text())))
    # The scenes' encounter zones: The Broken Seal's rules, each a scene, an
    # entrance (-1 for any), a flag that ends the rule once set (-1 for none),
    # whether the first zone is ground 0's too, and the first zone, by The
    # Broken Seal's number. The row is the size of The Lost Age's rule.
    out += ["\t.balign 4", "\t.global Book1SceneEncounterRules", "Book1SceneEncounterRules:"]
    text = (TBS / "src/field/encounter_rules.s").read_text()
    for name, entrance, flag_name, on_ground, first in re.findall(
            r"^\tencounter_rule (\w+), *(-?\d+), *(-?\w+), *(\d+), *(\d+)", text, re.M):
        if name not in placed:
            continue
        number = -1 if flag_name == "-1" else flag[flag_name]
        out.append(f"\t.2byte SceneId{scene(name)}, {entrance}, {number}")
        out.append(f"\t.byte {on_ground}, {first}")
    out += ["\t.2byte -1, -1, 0", "\t.byte 0, 0"]
    out += ["\t.balign 4", "\t.global Book1SceneBattleBackgroundRules",
            "Book1SceneBattleBackgroundRules:"]
    text = (TBS / "src/field/battle_background_rules.c").read_text()
    text = re.sub(r"//[^\n]*", "", text)
    body = text[text.index("SceneBattleBackgroundRules[]"):]
    for backdrop, name in re.findall(r"BATTLE_BACKGROUND\((\w+)\)|\b(SCENE_\w+)", body):
        if backdrop:
            out.append(f"\t.4byte 0x80000000 + {resource[backdrop]}")
        elif scene_of[name] in placed:
            out.append(f"\t.4byte SceneId{scene(scene_of[name])}")
    out.append("\t.4byte 0")
    write(OUT / "src/rules.s", "\n".join(out) + "\n")
    write(OUT / "include/b1_rules.h", "\n".join([
        "/* Book 1's rule tables, written by tools/gs-book1/gen_ids.py: do not edit. */",
        "#ifndef BOOK1_RULES_H",
        "#define BOOK1_RULES_H",
        "/* The Broken Seal's area names: the messages from its MsgDebugAreaName. */",
        f"#define BOOK1_AREA_NAME_COUNT {names}",
        "#endif", ""]))


def main():
    ported = set()
    for line in (ROOT / "tools/gs-book1/scenes.txt").read_text().split("\n"):
        line = line.split("#")[0].strip()
        if line:
            ported.add(line)
    flags()
    features()
    sounds()
    sprites()
    book1_areas = areas()
    placed = scenes(ported, book1_areas)
    rules(book1_areas, placed)


if __name__ == "__main__":
    main()
