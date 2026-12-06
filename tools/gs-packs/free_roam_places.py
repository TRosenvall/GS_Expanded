#!/usr/bin/env python3
"""Book 1's places as The Lost Age's World Map answers them in a Free Roam file.

  tools/gs-packs/free_roam_places.py

A Free Roam file's World Map is The Lost Age's own scene (docs/packs.md, "The
Free Roam pack"). Book 1's World Map scene is not loaded there, so what that
scene knows about Book 1's places is read out of its source
(games/book1/src/scene/world_map.c, with the numbers of
games/book1/tbs/include/scene_exits.h) and written as three lists into

  games/tla/src/book1/free_roam_places.inc

  FREE_ROAM_AREAS      the pictures of Book 1's towns and caves on the map
                       (WorldMapActorPlacements) and where touching each leads
                       (WorldMapCues, WorldMapExits)
  FREE_ROAM_CELL_DOORS the place codes of Book 1's cells that are ways in
                       (WorldMapCues' exits by a cell's code)
  FREE_ROAM_ENTRANCES  where each entrance of Book 1's World Map puts the
                       party (WorldMapEntrances), by the entrance's number

Positions are Book 1's own, in pixels; the engine adds the 4,096 by which The
Lost Age's map has the same land further east and south.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCENE = ROOT / "games/book1/src/scene/world_map.c"
EXITS = ROOT / "games/book1/tbs/include/scene_exits.h"
PLACES = ROOT / "games/tla/src/field/world_map_places.s"
OUT = ROOT / "games/tla/src/book1/free_roam_places.inc"

# The areas the scene enters by a script, not by a plain exit: the way in by default, the other
# way in, the side the party must come from for the other one, and whether the other one is the
# Quality of Life pack's (scWorldMapEnterVault, scWorldMapEnterKolima and the rest).
TWO_WAYS = {
    "ACTOR_TO_VAULT": ("WORLD_MAP_TO_VAULT_SOUTH", "WORLD_MAP_TO_VAULT_NORTH", "NORTH", True),
    "ACTOR_TO_BILIBIN_BARRICADE": ("WORLD_MAP_TO_BILIBIN_BARRICADE_WEST",
                                   "WORLD_MAP_TO_BILIBIN_BARRICADE_EAST", "EAST", False),
    "ACTOR_TO_KOLIMA": ("WORLD_MAP_TO_KOLIMA_WEST", "WORLD_MAP_TO_KOLIMA_EAST_SIDE", "EAST", True),
    "ACTOR_TO_KOLIMA_BRIDGE": ("WORLD_MAP_TO_KOLIMA_BRIDGE_SOUTH",
                               "WORLD_MAP_TO_KOLIMA_BRIDGE_NORTH", "NORTH", False),
    "ACTOR_TO_KALAY_DOCKS": ("WORLD_MAP_TO_KALAY_DOCKS_SOUTH", "WORLD_MAP_TO_KALAY_DOCKS_NORTH",
                             "NORTH", False),
    "ACTOR_TO_GONDOWAN_PASSAGE": ("WORLD_MAP_TO_GONDOWAN_PASSAGE_SOUTH",
                                  "WORLD_MAP_TO_GONDOWAN_PASSAGE_NORTH", "NORTH", False),
    "ACTOR_TO_LALIVERO": ("WORLD_MAP_TO_LALIVERO_EAST", "WORLD_MAP_TO_LALIVERO_WEST", "NORTH",
                          False),
}
# Pictures that are not places of the map in a Free Roam file: the Djinn, the spare signposts, the
# Tolbi-bound Ship off Crossbone Isle, the storm, Iodem.
NOT_PLACED = ("DJINNI", "SIGNPOST", "SANDSTORM", "IODEM")
# The story's own arrivals on Book 1's World Map, each sent to an ordinary one near it: a finished
# file does not ask for them, and if one is asked for the party stands on land.
STORY_ENTRANCES = {
    "WORLD_MAP_FROM_TITLE": "WORLD_MAP_FROM_VALE_PLAZA",
    "WORLD_MAP_HAMMETS_CARAVAN_LEAVES": "WORLD_MAP_FROM_VAULT_SOUTH",
    "WORLD_MAP_FROM_SHIP_ROOMS_SAIL_TO_FIRST_ATTACK": "WORLD_MAP_FROM_KALAY_DOCKS_SOUTH",
    "WORLD_MAP_FROM_SHIP_ROOMS_SAIL_TO_SECOND_ATTACK": "WORLD_MAP_FROM_KALAY_DOCKS_SOUTH",
    "WORLD_MAP_FROM_SHIP_ROOMS_SAIL_TO_THIRD_ATTACK": "WORLD_MAP_FROM_KALAY_DOCKS_SOUTH",
    "WORLD_MAP_FROM_SHIP_ROOMS_SAIL_TO_KRAKEN": "WORLD_MAP_FROM_KALAY_DOCKS_SOUTH",
    "WORLD_MAP_FROM_SHIP_ROOMS_SAIL_TO_LAND": "WORLD_MAP_FROM_TOLBI_DOCKS",
    "WORLD_MAP_FROM_TOLBI_SHIP_DECK_REACH_TOLBI": "WORLD_MAP_FROM_TOLBI_DOCKS",
    "WORLD_MAP_FROM_KALAY_TUNNEL_ENTRANCE_SOUTH": "WORLD_MAP_FROM_KALAY_TUNNEL_ENTRANCE_NORTH",
    "WORLD_MAP_FROM_FILE_SCREEN": "WORLD_MAP_FROM_VALE_PLAZA",
    "WORLD_MAP_BEFORE_SHEBAS_FALL": "WORLD_MAP_FROM_VENUS_LIGHTHOUSE_ENTRY_EAST",
    "WORLD_MAP_AFTER_BLACK_ORB_DEFEAT": "WORLD_MAP_FROM_GATEWAY_CAVE",
    "WORLD_MAP_JENNA_AND_KRADEN_ADRIFT": "WORLD_MAP_FROM_VALE_PLAZA",
    "WORLD_MAP_AFTER_MERCURY_LIGHTHOUSE_LIT": "WORLD_MAP_FROM_MERCURY_LIGHTHOUSE_EXTERIOR_EAST",
    "WORLD_MAP_AFTER_VENUS_LIGHTHOUSE_LIT": "WORLD_MAP_FROM_VENUS_LIGHTHOUSE_ENTRY_EAST",
}
# The entrances of the visit to Crossbone Isle, which keep Book 1's own World Map (book1/world.h,
# BOOK1_AT_CROSSBONE): no row here.
CROSSBONE_ENTRANCES = (74, 75, 76, 77)


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def split_args(text):
    """The arguments of a call or the fields of a row, split at the commas outside brackets."""
    args, depth, start = [], 0, 0
    for i, ch in enumerate(text):
        if ch in "({":
            depth += 1
        elif ch in ")}":
            depth -= 1
        elif ch == "," and depth == 0:
            args.append(text[start:i].strip())
            start = i + 1
    last = text[start:].strip()
    if last:
        args.append(last)
    return args


def block(text, start, end):
    """The text between a table's opening line and its end."""
    a = text.index(start) + len(start)
    return text[a:text.index(end, a)]


def groups(text, opener, closer="}"):
    """The bodies of every `opener ... closer` of a table, brackets matched."""
    out, i = [], 0
    pairs = {"{": "}", "(": ")"}
    while True:
        i = text.find(opener, i)
        if i < 0:
            return out
        j = i + len(opener)
        depth = 1
        open_ch = opener[-1]
        while depth:
            if j >= len(text):  # the table's end row, cut short by block()
                return out
            if text[j] == open_ch:
                depth += 1
            elif text[j] == pairs[open_ch]:
                depth -= 1
            j += 1
        out.append(text[i + len(opener):j - 1])
        i = j


def main():
    source = strip_comments(SCENE.read_text())
    numbers = {m.group(1): int(m.group(2))
               for m in re.finditer(r"(\w+)\s*=\s*(\d+)\s*,", strip_comments(EXITS.read_text()))}
    # The scene's own numbers for the Quality of Life pack's way into Kolima.
    for m in re.finditer(r"#define\s+(WORLD_MAP_TO_KOLIMA_EAST_SIDE|KOLIMA_FROM_WORLD_MAP_EAST)\s+(\d+)",
                         source):
        numbers[m.group(1)] = int(m.group(2))

    # An exit's scene and entrance.
    exits = {}
    for body in groups(block(source, "Uint32 WorldMapExits[] = {", "SCENE_EXITS_END"), "SCENE_EXIT("):
        exit_name, scene, entrance = split_args(body)
        exits[exit_name] = ("SceneIdB1" + scene, numbers[entrance])

    # The actors' numbers, from the first placed one.
    actors, value = {}, 0
    for item in split_args(block(source, "typedef enum WORLD_MAP_ACTOR_ID\n{", "} WORLD_MAP_ACTOR_ID;")):
        if "=" in item:
            name, expr = [part.strip() for part in item.split("=")]
            if expr == "ACTOR_FIRST_PLACED":
                value = 0
            else:
                base, add = [part.strip() for part in expr.split("+")]
                value = actors[base] + int(add)
        else:
            name = item
        actors[name] = value
        value += 1
    actor_names = {}
    for name, number in actors.items():
        actor_names.setdefault(number, name)

    # The cues: an area's exit, and the exits a cell's code takes.
    area_exits, cell_exits = {}, []
    for body in groups(block(source, "CUE WorldMapCues[] = {", "CUE_TABLE_END"), "{"):
        fields = split_args(body)
        if len(fields) != 4 or not fields[0].startswith("CUE_EXIT"):
            continue
        subject = fields[1]
        if subject.startswith("STEP_CUE_AREA("):
            area_exits[subject[len("STEP_CUE_AREA("):-1]] = fields[3]
        elif fields[0] == "CUE_EXIT" and subject in numbers and fields[3] in exits:
            cell_exits.append((numbers[subject], fields[3]))

    # The pictures, in the order of the scene's ordinary placements.
    placements = block(source, "ACTOR_PLACE WorldMapActorPlacements[] = {", "SCENE_TABLE_END")
    areas = []
    for index, body in enumerate(groups(placements, "ACTOR_PLACEMENT(")):
        sprite, _, _, x, _, z, facing = split_args(body)[:7]
        if int(x) == 0 or sprite == "SPRITE_SHIP" or any(word in sprite for word in NOT_PLACED):
            continue
        actor = actor_names.get(index, "")
        if actor in TWO_WAYS:
            first, other, side, quality_of_life = TWO_WAYS[actor]
            scene, entrance = exits[first]
            other_scene, other_entrance = exits[other]
            assert scene == other_scene
            kind = "FREE_ROAM_AREA_OTHER_FROM_" + side
            if quality_of_life:
                kind += " | FREE_ROAM_AREA_OTHER_IS_QUALITY_OF_LIFE"
        elif actor in area_exits:
            scene, entrance = exits[area_exits[actor]]
            other_entrance, kind = entrance, "FREE_ROAM_AREA_ONE_WAY"
        else:
            scene, entrance, other_entrance, kind = "FreeRoamNoScene", 0, 0, "FREE_ROAM_AREA_PICTURE"
        areas.append((sprite.replace("SPRITE_", "SPRITE_B1_"), int(x), int(z), facing, kind, scene,
                      entrance, other_entrance, actor or "a picture only"))

    # The entrances, by number.
    entrances = {}
    for body in groups(block(source, "SCENE_ENTRANCE WorldMapEntrances[] = {", "SCENE_TABLE_END"), "{"):
        fields = split_args(body)
        number = numbers[fields[0]] if fields[0] in numbers else int(fields[0], 0) \
            if fields[0] != "ENTRANCE_DEFAULT" else 0
        entrances.setdefault(number, (int(fields[2]), int(fields[4]), fields[5]))
    for story, ordinary in STORY_ENTRANCES.items():
        entrances[numbers[story]] = entrances[numbers[ordinary]]
    for number in CROSSBONE_ENTRANCES:
        entrances.pop(number, None)

    # The Lost Age's own pictures of Book 1's lands (rows of its places with no way in), which a
    # Free Roam file's pictures stand in for.
    own = 0
    for m in re.finditer(r"^\s*place\s+(.*)$", PLACES.read_text(), flags=re.M):
        fields = [field.strip() for field in m.group(1).split(",")]
        if fields[0] == "120" and any(a[1] + 4096 == int(fields[4]) and a[2] + 4096 == int(fields[5])
                                      for a in areas):
            own += 1

    scenes = sorted({a[5] for a in areas if a[5] != "FreeRoamNoScene"} | {exits[e][0] for _, e in cell_exits})
    out = ["// Generated by tools/gs-packs/free_roam_places.py from Book 1's World Map scene: do not edit.",
           "// Every scene the lists below lead to.",
           "#define FREE_ROAM_SCENES(X) \\"]
    out += ["    X(%s) \\" % scene for scene in scenes]
    out += ["",
            "// The pictures: X(sprite, x, z, facing, kind, scene, entrance, other entrance).",
            "#define FREE_ROAM_AREAS(X) \\"]
    out += ["    X(%s, %d, %d, %s, %s, %s, %d, %d) /* %s */ \\" % area for area in areas]
    out += ["",
            "// The cells that are ways in: X(Book 1's place code, scene, entrance).",
            "#define FREE_ROAM_CELL_DOORS(X) \\"]
    out += ["    X(%d, %s, %d) /* %s */ \\" % (code, exits[e][0], exits[e][1], e)
            for code, e in cell_exits]
    out += ["",
            "// The entrances of Book 1's World Map, a row for each number from 0: X(x, z, facing),",
            "// x 0 where the scene has none.",
            "#define FREE_ROAM_ENTRANCES(X) \\"]
    for number in range(max(entrances) + 1):
        x, z, facing = entrances.get(number, (0, 0, "FACING_SOUTH"))
        out.append("    X(%d, %d, %s) /* %d */ \\" % (x, z, facing, number))
    out.append("")
    OUT.write_text("\n".join(out) + "\n")
    print(len(areas), "pictures (%d of them where The Lost Age has its own)," % own,
          len(cell_exits), "cell codes,", len(entrances), "entrances")


if __name__ == "__main__":
    main()
