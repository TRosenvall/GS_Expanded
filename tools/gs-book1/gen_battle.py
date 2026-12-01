#!/usr/bin/env python3
"""Book 1's battles: The Broken Seal's enemies as rows The Lost Age's code can
read.

  gen_battle.py

The two games number their enemies differently and The Lost Age changed many
of the rows both have. A Book 1 file must fight The Broken Seal's enemies as
that game made them, so it keeps The Broken Seal's enemy rows, numbered as The
Lost Age numbers the enemies of the same name; the engine draws, names and
animates an enemy by that number whatever the book. Writes into games/book1
(which git ignores):

  include/b1_ability_ids.h  the abilities only The Broken Seal names
  include/b1_encounter_zones.h  The Broken Seal's zone numbers, for its scenes
  include/b1_enemy_ids.h  the enemies only The Broken Seal names, numbered
                          after The Lost Age's
  include/b1_enemies.inc     The Broken Seal's enemy rows, each placed by the
                          name of its enemy (games/tla/src/book1/tables.c)

The formations and the encounter zones need no rewriting: they name their
enemies, so tables.c compiles The Broken Seal's own sources.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TBS = ROOT / "games/tbs"
TLA = ROOT / "games/tla"
OUT = ROOT / "games/book1"


# The Lost Age's Mimics, which stand for The Broken Seal's in turn: every Mimic
# looks and is named alike, and Book 1's row gives each its own stats.
OUR_MIMICS = ["KANDOREAN_TEMPLE", "AIRS_ROCK", "GABOMBA_STATUE", "AQUA_ROCK", "GAIA_ROCK",
              "TREASURE_ISLE", "MAGMA_ROCK", "JUPITER_LIGHTHOUSE", "MARS_LIGHTHOUSE"]


def stand_ins(only, ours):
    """The enemies only The Broken Seal names that The Lost Age has a spare
    enemy of the same name and look for, as {their name: its name}. The
    engine names and draws an enemy by its number, so each takes that number;
    its stats still come from Book 1's own row."""
    found = {}
    mimics = iter(OUR_MIMICS)
    for name in only:
        if name == "ENEMY_CEREBUS":
            other = "ENEMY_CERBERUS"
        elif name == "ENEMY_AMAZE_WORLD_MAP":
            other = "ENEMY_AMAZE_KANDOREAN_TEMPLE"
        elif name.startswith("ENEMY_MIMIC_"):
            other = "ENEMY_MIMIC_" + next(mimics)
        elif "_DJINNI_" in name:
            # The Lost Age kept The Broken Seal's Djinni battles as rows it no longer uses.
            other = name.replace("_DJINNI_", "_DJINNI_UNUSED_")
        else:
            continue
        if other not in ours:
            raise SystemExit(f"{name}: The Lost Age has no {other}")
        found[name] = other
    return found


def write(path, text):
    """Leaves an unchanged file alone, so nothing rebuilds for it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def enemy_ids(path):
    """An enemy_ids.h's names as {name: row}, the row being the id less
    ENEMY_ID_FIRST."""
    text = path.read_text()
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    body = re.search(r"typedef enum ENEMY_ID\s*\{(.*?)\}", text, re.S).group(1)
    rows = {}
    row = -1
    for item in body.split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            name, value = [part.strip() for part in item.split("=", 1)]
            m = re.fullmatch(r"ENEMY_ID_FIRST(?:\s*\+\s*(\d+))?", value)
            if m:
                row = int(m.group(1) or 0)
            elif value in rows:
                row = rows[value]
            else:
                raise SystemExit(f"{path}: cannot read {item}")
        else:
            name = item
            row += 1
        rows[name] = row
    return rows


def enemy_rows(path):
    """An enemy_table.c's rows, each its text between the braces."""
    text = path.read_text()
    text = text[text.index("EnemyDefinitions[] = {"):]
    return re.findall(r"\n    \{\n(.*?)\n    \},", text, re.S)


def enum_values(path, tag, known=None):
    """An enum's names as {name: value}, working out each value as C would."""
    text = path.read_text()
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    body = re.search(r"typedef enum " + tag + r"\s*\{(.*?)\}", text, re.S).group(1)
    found = dict(known or {})
    value = -1
    names = []
    for item in body.split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            name, expression = [part.strip() for part in item.split("=", 1)]
            value = eval(expression, {}, found)
        else:
            name = item
            value += 1
        found[name] = value
        names.append(name)
    return {name: found[name] for name in names}


def element_presets():
    """The Broken Seal's names for the element presets, as {name: number}. The
    two games' preset tables are the same row for row through The Broken
    Seal's 44, so a row keeps its number."""
    return enum_values(TBS / "include/game/character.h", "ENEMY_ELEMENT_PRESET_ID")


def abilities():
    """The abilities only The Broken Seal names, as {name: number}. The two
    games' ability tables are the same row for row through The Broken Seal's
    519, so each is the same ability under The Lost Age's other name."""
    known = {"DJINN_PER_ELEMENT": 20}
    theirs = enum_values(TBS / "include/ability_ids.h", "ABILITY", known)
    ours = enum_values(TLA / "include/ability_ids.h", "ABILITY", known)
    return {name: value for name, value in theirs.items()
            if name not in ours and name != "ABILITY_COUNT"}


def shop_stock():
    """Book 1's shops: The Broken Seal's stock table, its items by number (the
    two games number the items they share alike)."""
    items = enum_values(TBS / "include/item_ids.h", "ITEM_ID")
    text = (TBS / "src/shop/shop_tables.c").read_text()
    body = text[text.index("StockTable[SHOP_STOCK_ROWS][SHOP_STOCK_COLUMNS] = {"):]
    body = body[body.index("{") + 1:body.index("\n};")]
    body = re.sub(r"\bITEM_\w+", lambda m: str(items[m.group(0)]), body)
    rows = int(re.search(r"SHOP_STOCK_ROWS\s*=\s*(\d+)",
                         (TBS / "src/shop/shop_internal.h").read_text()).group(1))
    write(OUT / "include/b1_shop_stock.inc",
          "/* Book 1's shop stock, written by tools/gs-book1/gen_battle.py: do not edit. */\n"
          + body + "\n")
    write(OUT / "include/b1_shop_stock.h",
          "/* Written by tools/gs-book1/gen_battle.py: do not edit. */\n"
          f"#define BOOK1_SHOP_STOCK_ROWS {rows}\n")


def main():
    shop_stock()
    theirs = enemy_ids(TBS / "include/enemy_ids.h")
    ours = enemy_ids(TLA / "include/enemy_ids.h")
    rows = enemy_rows(TBS / "src/game/enemy_table.c")
    ours_count = int(re.search(r"#define ENEMY_COUNT\s+(\d+)",
                               (TLA / "include/enemy_ids.h").read_text()).group(1))

    # Each of The Broken Seal's rows under one name: the first its list gives.
    name_of = {}
    for name, row in theirs.items():
        name_of.setdefault(row, name)

    only = [name for name in theirs if name not in ours]
    same = stand_ins(only, ours)
    taken = {ours[name] for name in theirs if name in ours}
    for name, other in same.items():
        if ours[other] in taken:
            raise SystemExit(f"{name}: {other} is already one of Book 1's enemies")
        taken.add(ours[other])
    only = [name for name in only if name not in same]
    header = [
        "/* The enemies only The Broken Seal names, written by",
        " * tools/gs-book1/gen_battle.py: do not edit. Each is numbered after The",
        " * Lost Age's enemies, and its row is in Book 1's enemy table alone. */",
        "#ifndef BOOK1_ENEMY_IDS_H",
        "#define BOOK1_ENEMY_IDS_H",
        "enum Book1EnemyId",
        "{",
    ]
    header += [f"    {name} = ENEMY_ID_FIRST + {ours_count + i}," for i, name in enumerate(only)]
    header += ["};"]
    header += [f"#define {name} {other}" for name, other in same.items()]
    header += [
               "/* The rows of Book 1's enemy table: The Lost Age's, then these. */",
               f"#define BOOK1_ENEMY_COUNT {ours_count + len(only)}",
               "#endif", ""]
    write(OUT / "include/b1_enemy_ids.h", "\n".join(header))

    presets = element_presets()
    lines = [
        "/* The abilities only The Broken Seal names, written by",
        " * tools/gs-book1/gen_battle.py: do not edit. Each is the ability The Lost",
        " * Age has at the same number under another name. */",
        "#ifndef BOOK1_ABILITY_IDS_H",
        "#define BOOK1_ABILITY_IDS_H",
    ]
    lines += [f"#define {name} {value}" for name, value in abilities().items()]
    lines += ["#endif", ""]
    write(OUT / "include/b1_ability_ids.h", "\n".join(lines))
    zones = re.findall(r"\b(ENCOUNTER_ZONE_\w+)\s*=\s*(\d+)",
                       (TBS / "include/field/field_engine.h").read_text())
    lines = [
        "/* The Broken Seal's encounter zones by its own numbers, the rows of Book",
        " * 1's zone table, written by tools/gs-book1/gen_battle.py: do not edit. */",
        "#ifndef BOOK1_ENCOUNTER_ZONES_H",
        "#define BOOK1_ENCOUNTER_ZONES_H",
    ]
    for name, value in zones:
        lines += [f"#undef {name}", f"#define {name} {value}"]
    lines += ["#endif", ""]
    write(OUT / "include/b1_encounter_zones.h", "\n".join(lines))

    table = ["/* The Broken Seal's enemy rows by the name of each enemy, written by",
             " * tools/gs-book1/gen_battle.py: do not edit. */"]
    for row, body in enumerate(rows):
        name = name_of.get(row)
        if name is None or name == "ENEMY_NONE":
            continue
        body = re.sub(r"\bELEMENT_PRESET_\w+", lambda m: str(presets[m.group(0)]), body)
        table += [f"    [ENEMY_ROW({name})] = {{", body, "    },"]
    write(OUT / "include/b1_enemies.inc", "\n".join(table) + "\n")
    print(f"{len(rows)} enemy rows, {len(only)} of them only The Broken Seal's")


if __name__ == "__main__":
    main()
