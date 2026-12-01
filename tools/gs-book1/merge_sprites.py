#!/usr/bin/env python3
"""Book 1's sprites: one sprite bank for the expanded build.

  merge_sprites.py

The two games' sprites of one name differ: The Lost Age redrew frames and
retimed animations, and Book 1's scenes play The Broken Seal's animations by
number. So Book 1 keeps The Broken Seal's sprites as rows of their own, after
The Lost Age's, and its scenes name those. Writes into games/book1 (which git
ignores):

  src/graphics/sprite/sprites.tsv  The Lost Age's rows, then Book 1's (B1_...)
  src/graphics/sprite/             links to The Lost Age's sprite files, and
                                   The Broken Seal's as b1_NAME.*
  include/b1_sprite_rows.h         Book 1's rows' numbers, SPRITE_B1_NAME
  include/b1_sprites.h             SPRITE_NAME as Book 1's row, for its code
  src/portrait_pairs.inc           Book 1's speakers' portraits
  src/sprite_bank.s                the bank the expanded build links

A sprite The Lost Age's engine itself names (a party member, a battle figure,
a chest, an emote) stays The Lost Age's for both books: the engine draws it by
The Lost Age's number whatever the book.
"""
import os
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TBS = ROOT / "games/tbs/src/graphics/sprite"
TLA = ROOT / "games/tla/src/graphics/sprite"
OUT = ROOT / "games/book1/src/graphics/sprite"
HEADER = ROOT / "games/book1/include/b1_sprites.h"
ROWS_HEADER = ROOT / "games/book1/include/b1_sprite_rows.h"

# The Lost Age's sprite files the expanded build takes a changed copy of.
# Mia never leads in The Lost Age, and her animation 9 (the leader looking
# around, played after standing a while) holds a picture her sprite does not
# have; drawing it runs the decompressor over the engine's own code. Book 1
# gives her the lead at Colosso, so it plays what The Broken Seal's does:
# her standing animation.
PATCHED = {
    "mia.tsv": [("9\tpicture\t77\t17\n9\thold\n", "9\tplay\t1\n")],
}

# Tables that list sprites without drawing them: who has which portrait or
# voice, and the world map's own people.
KEYED_TABLES = {"scales.c", "unused_portrait_pairs.c", "world_map_places.s", "speaker_voices.c"}
# The Lost Age's code outside its scenes: what it names is the engine's.
ENGINE_SOURCES = [path for path in (ROOT / "games/tla/src").rglob("*")
                  if path.suffix in (".c", ".h", ".s")
                  and not {"scene", "book1", "debug"} & set(path.parts)
                  and path.name not in KEYED_TABLES]


# Sprites the engine names that Book 1 still needs as rows of its own. In The
# Lost Age Felix is a party member, and a scene that places SPRITE_FELIX places
# the party's Felix, not a bystander; The Broken Seal's Felix is a bystander
# (unmasked in Sol Sanctum, and after), so its scenes get its own sprite.
NOT_SHARED = {"FELIX"}


def table(path):
    lines = path.read_text().rstrip("\n").split("\n")
    return lines[0], [line.split("\t") for line in lines[1:]]


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.is_symlink() or path.read_text() != text:
        if path.is_symlink():
            path.unlink()
        path.write_text(text)


def same_pictures(name, theirs, ours):
    """Whether The Lost Age's sprite of this name holds the same pictures.

    The same sheet, cut to the same size, packed the same way, with the same
    lists of which pictures to pack: then Book 1's row draws The Lost Age's
    pictures and keeps only its own animations.
    """
    from PIL import Image
    stem = name.lower()
    if theirs[10] != name or ours is None or ours[10] != name:
        return False
    if theirs[1:3] + theirs[9:10] != ours[1:3] + ours[9:10]:
        return False
    for kind in (".pictures.tsv", ".empty.tsv"):
        a, b = TBS / (stem + kind), TLA / (stem + kind)
        if a.exists() != b.exists() or (a.exists() and a.read_text() != b.read_text()):
            return False
    a, b = TBS / (stem + ".png"), TLA / (stem + ".png")
    if not a.exists() or not b.exists():
        return False
    a, b = Image.open(a), Image.open(b)
    return (a.size, a.tobytes(), a.getpalette()) == (b.size, b.tobytes(), b.getpalette())


def main():
    heading, ours = table(TLA / "sprites.tsv")
    _, theirs = table(TBS / "sprites.tsv")
    engine = set()
    for path in ENGINE_SOURCES:
        engine |= set(re.findall(r"\bSPRITE_([A-Z0-9_]+)\b", path.read_text()))
    our_names = {row[0] for row in ours}
    by_name = {row[0]: row for row in theirs}

    # Book 1's sprites: every one The Broken Seal draws that the engine does
    # not name, and the ones those borrow pictures or animations from.
    wanted = []
    for row in theirs:
        name = row[0]
        if len(row) < 12 or (name in our_names and name in engine and name not in NOT_SHARED):
            continue
        wanted.append(name)
    for name in list(wanted):
        for owner in by_name[name][10:12]:
            if owner and owner not in wanted:
                wanted.append(owner)
    order = [row[0] for row in theirs if row[0] in wanted]

    OUT.mkdir(parents=True, exist_ok=True)
    rows = [heading] + ["\t".join(row) for row in ours]
    redirected = set()
    if (TLA / "pictures.tsv").exists():
        redirected = {line.split("\t")[0] for line in (TLA / "pictures.tsv").read_text().split("\n")[1:]}
    our_rows = {row[0]: row for row in ours}
    shared = {name for name in order
              if name not in redirected and same_pictures(name, by_name[name], our_rows.get(name))}
    for name in order:
        row = list(by_name[name])
        row[0] = "B1_" + name
        # Pictures The Lost Age holds too are drawn from its copy.
        row[10] = (row[10] if row[10] in shared else "B1_" + row[10]) if row[10] else ""
        row[11] = "B1_" + row[11] if row[11] else ""
        rows.append("\t".join(row))
    write(OUT / "sprites.tsv", "\n".join(rows) + "\n")

    # The Lost Age's files by link, The Broken Seal's by copy under b1_.
    built = (".sprites", ".d", ".s")
    for path in TLA.iterdir():
        if path.name == "sprites.tsv" or path.suffix in built:
            continue
        if path.name in PATCHED:
            text = path.read_text()
            for old, new in PATCHED[path.name]:
                assert old in text, (path.name, old)
                text = text.replace(old, new)
            write(OUT / path.name, text)
            continue
        link = OUT / path.name
        target = os.path.relpath(path, OUT)
        if not link.is_symlink() or os.readlink(link) != target:
            if link.exists() or link.is_symlink():
                link.unlink()
            link.symlink_to(target)
    for name in order:
        stem = name.lower()
        for path in TBS.glob(stem + ".*"):
            if path.suffix in (".png", ".tsv"):
                copy = OUT / ("b1_" + path.name)
                if name in shared and not path.name.endswith((stem + ".tsv", ".animations.tsv")):
                    if copy.exists():
                        copy.unlink()
                    continue
                if not copy.exists() or copy.read_bytes() != path.read_bytes():
                    shutil.copyfile(path, copy)

    write(ROOT / "games/book1/src/sprite_bank.s", """\
@ Both books' sprite bank, in place of The Lost Age's own
@ (games/tla/src/graphics/sprite/sprites.s), written by
@ tools/gs-book1/merge_sprites.py: do not edit.
\t.section .rodata
\t.global SpriteAnimationMetadata
SpriteAnimationMetadata:
\t.include "games/book1/src/graphics/sprite/sprites.sprites"
""" + battle_pictures(order, len(ours)))

    first = len(ours)
    lines = [
        "/* Book 1's rows of the sprite bank, written by",
        " * tools/gs-book1/merge_sprites.py: do not edit. Each is The Broken",
        " * Seal's sprite in a row of its own, after The Lost Age's. */",
        "#ifndef BOOK1_SPRITE_ROWS_H",
        "#define BOOK1_SPRITE_ROWS_H",
        "enum Book1SpriteId {",
    ]
    lines += [f"  SPRITE_B1_{name} = {first + i}," for i, name in enumerate(order)]
    lines += ["};",
              "/* The rows of the bank: The Lost Age's, then Book 1's. */",
              f"#define BOOK1_SPRITE_BANK_ROWS {first + len(order)}",
              "#endif", ""]
    write(ROWS_HEADER, "\n".join(lines))
    lines = [
        "/* The Broken Seal's sprite names as Book 1's rows, for Book 1's code,",
        " * written by tools/gs-book1/merge_sprites.py: do not edit. */",
        "#ifndef BOOK1_SPRITE_NAMES_H",
        "#define BOOK1_SPRITE_NAMES_H",
        '#include "b1_sprite_rows.h"',
    ]
    for name in order:
        if not name.startswith("SPR_"):
            lines.append(f"#define SPRITE_{name} SPRITE_B1_{name}")
    lines += ["#endif", ""]
    write(HEADER, "\n".join(lines))
    portraits(order, first)
    print(f"{len(order)} Book 1 sprites after The Lost Age's {first}")


def battle_pictures(order, first):
    """The packed pictures of the battle sprites only Book 1 has (Deadbeard's):
    a battle draws an enemy from a packed resource the sprite picture cache
    decodes, which the sprite's row does not name. Returns each one's data
    for the bank, and writes its row of the resource directory
    (src/sprite_resources.inc) and of SpritePictureCacheSources
    (src/sprite_sources.inc)."""
    tbs = ROOT / "games/tbs/src"
    sources = re.findall(r"sprite_source (\w+), SPRITE_(\w+)",
                         (tbs / "field/sprite_sources.s").read_text())
    places = dict(re.findall(r"resource (\w+), (\w+)",
                             (tbs / "system/resource_directory.s").read_text()))
    files = dict(re.findall(r"(\w+):\n\t\.incbin \"([^\"]+)\"",
                            (tbs / "graphics/monster/monster.list.s").read_text()))
    data, directory, rows = [], [], []
    for resource, sprite in sources:
        if sprite not in order or not sprite.startswith("BATTLE_"):
            continue
        data += ["\t.balign 4, 0", f"\t.global B1Monster{resource}", f"B1Monster{resource}:",
                 f'\t.incbin "{files[places[resource]]}"', "\t.balign 4, 0"]
        directory.append(f"\tresource B1{resource}, B1Monster{resource}")
        rows.append(f"\tsprite_source B1{resource}, {first + order.index(sprite)} @ {sprite}")
    note = "@ Written by tools/gs-book1/merge_sprites.py: do not edit.\n"
    write(ROOT / "games/book1/src/sprite_resources.inc", note + "\n".join(directory) + "\n")
    write(ROOT / "games/book1/src/sprite_sources.inc", note + "\n".join(rows) + "\n")
    return "\n".join(data) + "\n" if data else ""


def portraits(order, first):
    """Book 1's speakers' portraits: The Broken Seal's {sprite, portrait}
    pairs for Book 1's rows, by The Lost Age's portrait of the same name."""
    theirs = (ROOT / "games/tbs/src/window/scales.c").read_text()
    ours = (ROOT / "games/tla/include/window/window.h").read_text()
    have = set(re.findall(r"\bSPRITE_PORTRAIT_(\w+)", ours))
    rows = ["/* Book 1's speakers' portraits, written by",
            " * tools/gs-book1/merge_sprites.py: do not edit. */"]
    missing = []
    for sprite, portrait in re.findall(
            r"SPRITE_(\w+),\s*SPRITE_MAP_PORTRAIT\(\s*PORTRAIT_(\w+)\s*\)", theirs):
        if sprite not in order:
            continue
        # The Lost Age's name for Felix without his mask.
        portrait = {"FELIX_UNMASKED": "FELIX_ADULT"}.get(portrait, portrait)
        if portrait in have:
            rows.append(f"    {first + order.index(sprite)}, "
                        f"SPRITE_PORTRAIT_{portrait}, /* {sprite} */")
        else:
            # A portrait The Lost Age lacks: one of Book 1's own bank, numbered
            # from BOOK1_PORTRAIT_FIRST in the order it is first asked for.
            if portrait not in missing:
                missing.append(portrait)
            rows.append(f"    {first + order.index(sprite)}, "
                        f"BOOK1_PORTRAIT_FIRST + {missing.index(portrait)}, /* {sprite} */")
    write(ROOT / "games/book1/src/portrait_pairs.inc", "\n".join(rows) + "\n")
    # Book 1's icon bank: those portraits' pictures, The Broken Seal's, in a
    # bank of the same form as the game's (ui/icons/icons.tsv).
    icons = ROOT / "games/book1/src/graphics/ui/icons"
    icons.mkdir(parents=True, exist_ok=True)
    table = ["slot\ticon\talign"]
    for slot, portrait in enumerate(missing):
        table.append(f"{slot}\t{portrait}\t4")
        source = ROOT / "games/tbs/src/graphics/ui/icons" / (portrait.lower() + ".png")
        target = icons / (portrait.lower() + ".png")
        if not target.exists() or target.read_bytes() != source.read_bytes():
            target.write_bytes(source.read_bytes())
    write(icons / "icons.tsv", "\n".join(table) + "\n")
    write(ROOT / "games/book1/include/b1_portraits.h", "\n".join([
        "/* Book 1's own portraits, written by tools/gs-book1/merge_sprites.py: do not edit. */",
        "#ifndef BOOK1_PORTRAITS_H",
        "#define BOOK1_PORTRAITS_H",
        "/* The first of them as a sprite portrait's number (SPR_PORTRAIT), past The Lost",
        " * Age's; a number from here on is a row of Book 1's icon bank. */",
        "#define BOOK1_PORTRAIT_FIRST 96",
        f"#define BOOK1_PORTRAIT_COUNT {len(missing)}",
        "#endif", ""]))
    print(f"{len(missing)} portraits in Book 1's own bank")


if __name__ == "__main__":
    main()
