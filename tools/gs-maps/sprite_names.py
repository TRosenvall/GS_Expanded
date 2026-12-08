#!/usr/bin/env python3
"""Writes the sprite editor's table of the sprite bank's rows: games/tla/src/book1/scene/
sprite_editor_names.inc, which games/tla/src/book1/scene/sprite_editor.c includes (the editor
build's sprite editor; docs/editing-maps-by-hand.md, "The sprite editor").

  tools/gs-maps/sprite_names.py            write the file
  tools/gs-maps/sprite_names.py --check    say whether the file is as this would write it

For each row of games/book1/src/graphics/sprite/sprites.tsv (a row is a sprite's number): how many
pictures its list has (0 for a sprite the editor does not show: one with no pictures of its own
kind in the ROM, as a monster's), and its name as the editor shows it. Run it again whenever a
sprite is added, or a sheet gets more pictures; tools/gs-book1/cut_playtest.py runs it.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPRITES = ROOT / "games/book1/src/graphics/sprite"
TARGET = ROOT / "games/tla/src/book1/scene/sprite_editor_names.inc"
NAME_MAX = 16


def png_size(path):
    with open(path, "rb") as f:
        head = f.read(24)
    return int.from_bytes(head[16:20], "big"), int.from_bytes(head[20:24], "big")


def bank():
    """The rows: dicts with name, width, height, codec, pictures (the owner's name or '')."""
    lines = (SPRITES / "sprites.tsv").read_text().split("\n")
    columns = lines[0].split("\t")
    rows = []
    for line in lines[1:]:
        if not line.strip():
            continue
        fields = line.split("\t")
        fields += [""] * (len(columns) - len(fields))
        rows.append(dict(zip(columns, fields)))
    return rows


def sheet(owner):
    """The PNG a sprite's pictures are drawn from (pictures.tsv names another sprite's)."""
    swaps = {}
    path = SPRITES / "pictures.tsv"
    if path.exists():
        for line in path.read_text().split("\n")[1:]:
            fields = line.split("\t")
            if len(fields) == 2:
                swaps[fields[0]] = fields[1]
    return SPRITES / (swaps.get(owner, owner).lower() + ".png")


def picture_list(owner, height):
    """The sheet's frame of each picture of the list, None for a picture that is none ('-')."""
    path = SPRITES / (owner.lower() + ".pictures.tsv")
    count = png_size(sheet(owner))[1] // height
    if path.exists():
        values = [v.strip() for v in path.read_text().split("\n")[1:] if v.strip()]
        return [None if v == "-" else int(v) for v in values], count
    return list(range(count)), count


# The animations' names (the editor's second line). A person's sprite numbers its animations as
# ACTOR_ANIMATION does (games/tla/include/field/sprite.h); the names here are that enum's, short.
# What can be said of a sheet:
#   - Felix's, The Lost Age's leader: every number is the enum's.
#   - Isaac's: numbers 0 to 30 (from 31 on his sheet has poses of its own, with no names here).
#   - the other six of the party: 0 to 4, and of 5 to 30 those whose script has the leader's
#     commands and timings (two pictures or more); the rest of 5 to 30 are shown with a question
#     mark, the number's name on a leader's sheet: these sheets put other poses there (Sheba's 9
#     is her lying on the ground).
#   - a person (a sheet of three or five facings whose 0 is one held picture, whose 2 loops and
#     whose 3 and 4 end by playing 1): 0 to 4.
#   - the sprites that have an enum or a define of their own (sprite_ids.h, sprite.h): its names.
#   - anything else: no name.
PERSON_NAMES = {
    0: "Still", 1: "Stand", 2: "Walk", 3: "Nod", 4: "Shake Head", 5: "Run", 6: "Spring", 7: "Leap",
    8: "Push", 9: "Look Around", 10: "Climb", 11: "Climb Over", 12: "Cling", 13: "Climb Down",
    14: "Climb East", 15: "Climb West", 16: "Swing", 17: "Cast", 18: "Tumble", 19: "Collapse",
    20: "Cast Start", 21: "Cast End", 22: "Lean Back", 23: "Arrive Alt", 24: "Arrive",
    25: "Leave Alt", 26: "Leave", 27: "Walk Back", 28: "Arms Raised", 29: "Cross Rope",
    30: "Party Run", 32: "Hang", 36: "Fall on Face", 38: "Still Again", 39: "Toss", 40: "Flail",
    41: "Lie on Back", 42: "Sit Up", 45: "Swing R Arm", 46: "Swing L Arm", 47: "Kick R Leg",
    48: "Kick L Leg", 49: "Sit",
}
OWN_NAMES = [
    (("VENUS_DJINNI", "MERCURY_DJINNI", "MARS_DJINNI", "JUPITER_DJINNI"), {3: "Excited"}),
    (("PARTICLE",), {2: "Fade", 7: "Twinkle", 9: "Slow Swell", 10: "Quick Swell"}),
    (("STUMP",), {2: "Sink", 3: "Splash"}),
    (("FLOATING_LOG_WEST_EAST", "FLOATING_LOG_NORTH_SOUTH"),
     {1: "Float", 2: "Settle", 3: "Roll E or S", 4: "Roll W or N"}),
    (("MOVE_HAND",), {1: "Open", 2: "Palm", 3: "Grip", 4: "Flex", 5: "Fist", 6: "Clench"}),
    (("ENERGY_CHARGE",), {3: "Burst"}),
    (("ARROW_PANEL",), {2: "Up"}),
    (("PUDDLE",), {0: "Frozen", 1: "Puddle"}),
]
LEADERS = ("ISAAC", "FELIX")
PARTY = ("ISAAC", "GARET", "IVAN", "MIA", "FELIX", "JENNA", "SHEBA", "PIERS")
# SpriteAnimSet's values.
SET_NONE, SET_PERSON, SET_PARTY, SET_OWN = 0, 1, 2, 16


def scripts(owner):
    """A sprite's scripts by number: lists of (command, value, ticks) rows of its table."""
    path = SPRITES / (owner.lower() + ".tsv")
    out = {}
    if not path.exists():
        return out
    for line in path.read_text().split("\n")[1:]:
        fields = line.split("\t")
        if len(fields) >= 2 and fields[0].strip():
            out.setdefault(int(fields[0]), []).append(tuple(fields[1:]))
    return out


def animations(owner):
    """A sprite's animations in their order: each one's script (NAME.animations.tsv names the
    script of each, its own or NAME:n another sprite's; without the file, script n)."""
    own = scripts(owner)
    path = SPRITES / (owner.lower() + ".animations.tsv")
    if not path.exists():
        return [own.get(i, []) for i in range(max(own) + 1)] if own else []
    out = []
    for value in path.read_text().split("\n")[1:]:
        value = value.strip()
        if not value:
            continue
        if ":" in value:
            other, number = value.split(":")
            out.append(scripts(other).get(int(number), []))
        else:
            out.append(own.get(int(value), []))
    return out


def shape(script):
    """A script without its pictures' numbers: its commands and timings."""
    return tuple((c[0],) + tuple(c[2:]) if c[0] == "picture" else c for c in script)


def pictures_in(script):
    return [c for c in script if c[0] == "picture"]


def is_person(row, list_):
    return (row["draw"] in ("3", "5") and len(list_) >= 5 and len(pictures_in(list_[0])) == 1
            and list_[0][-1][0] == "hold" and len(pictures_in(list_[2])) >= 3 and list_[2][-1][0] == "loop"
            and bool(list_[3]) and list_[3][-1][0] == "play" and bool(list_[4]) and list_[4][-1][0] == "play")


def animation_sets(rows, counts):
    """(each row's SpriteAnimSet value, the party rows' masks of numbers that are surely the
    enum's)."""
    leaders = [animations(name) for name in LEADERS]
    sets, sure = [], [0] * len(PARTY)
    for row, count in zip(rows, counts):
        name = row["sprite"]
        owner = row["animations"] or name
        value = SET_NONE
        if count:
            for index, (names, _table) in enumerate(OWN_NAMES):
                if name in names:
                    value = SET_OWN + index
            if value == SET_NONE and owner in PARTY and name in PARTY:
                value = SET_PARTY
                list_ = animations(owner)
                mask = 0
                for number in range(min(len(list_), 31)):
                    if number <= 4 or name in LEADERS:
                        mask |= 1 << number
                    elif len(pictures_in(list_[number])) >= 2 and any(
                            number < len(leader) and shape(leader[number]) == shape(list_[number])
                            for leader in leaders):
                        mask |= 1 << number
                sure[PARTY.index(name)] = mask
            elif value == SET_NONE and is_person(row, animations(owner)):
                value = SET_PERSON
        sets.append(value)
    return sets, sure


def shown_name(name):
    text = name.lower().replace("_", " ")
    if text.startswith("b1 "):
        text = text[3:] + " (1)"
    text = text[:1].upper() + text[1:]
    return text[:NAME_MAX]


def build():
    rows = bank()
    by_name = {row["sprite"]: row for row in rows}
    counts, names = [], []
    for row in rows:
        owner = row["pictures"]
        count = 0
        if owner and row["codec"] in ("0", "1", "3") and owner in by_name and sheet(owner).exists():
            count = min(len(picture_list(owner, int(by_name[owner]["height"]))[0]), 255)
        counts.append(count)
        names.append(shown_name(row["sprite"]) if count else "")
    out = ["// Written by tools/gs-maps/sprite_names.py from the sprite bank's table: do not edit.",
           "// A row a sprite: how many pictures its list has (0: not shown by the editor), and where",
           "// its name starts in the text after.",
           "#define SPRITE_EDITOR_ROWS %d" % len(rows),
           "static const Uint8 SpritePictureCounts[SPRITE_EDITOR_ROWS] = {"]
    for i in range(0, len(counts), 20):
        out.append("    " + ", ".join(str(c) for c in counts[i:i + 20]) + ",")
    out.append("};")
    text, offsets = "", []
    for name in names:
        if name:
            offsets.append(len(text) + 1)
            text += name + "\0"
        else:
            offsets.append(0)
    out.append("static const Uint16 SpriteNameOffsets[SPRITE_EDITOR_ROWS] = {")
    for i in range(0, len(offsets), 16):
        out.append("    " + ", ".join(str(c) for c in offsets[i:i + 16]) + ",")
    out.append("};")
    out.append("// (Its first byte is the empty name's.)")
    out.append("static const char SpriteNameText[] =")
    out.append('    "\\0"')
    for name in names:
        if name:
            out.append('    "%s\\0"' % name)
    out.append("    ;")
    # The animations' names.
    sets, sure = animation_sets(rows, counts)
    assert [row["sprite"] for row in rows[:len(PARTY)]] == list(PARTY), "the party's rows are not the bank's first"
    out.append("// The animations' names (tools/gs-maps/sprite_names.py says what can be said of a sheet).")
    out.append("// A row's set: 0 none; 1 a person, numbers 0 to 4 of the first table; 2 one of the party")
    out.append("// (the bank's first %d rows: SpritePartySure has a bit for each number that is surely the" % len(PARTY))
    out.append("// table's; Felix's, row %d, are all); 16 and on, a table of its own, 16 the second." % PARTY.index("FELIX"))
    out.append("#define SPRITE_ANIM_PERSON 1")
    out.append("#define SPRITE_ANIM_PARTY  2")
    out.append("#define SPRITE_ANIM_OWN    16")
    out.append("#define SPRITE_ANIM_LEADER_ROW %d" % PARTY.index("FELIX"))
    out.append("#define SPRITE_ANIM_PARTY_MOST 30 // the last number named on a party sheet other than the leader's")
    out.append("static const Uint8 SpriteAnimSet[SPRITE_EDITOR_ROWS] = {")
    for i in range(0, len(sets), 24):
        out.append("    " + ", ".join(str(c) for c in sets[i:i + 24]) + ",")
    out.append("};")
    out.append("static const Uint32 SpritePartySure[%d] = { %s };" % (len(PARTY), ", ".join("0x%08x" % m for m in sure)))
    tables = [PERSON_NAMES] + [table for _names, table in OWN_NAMES]
    for index, table in enumerate(tables):
        out.append("static const char *const SpriteAnimNames%d[] = { %s };"
                   % (index, ", ".join('"%s"' % table.get(n, "") for n in range(max(table) + 1))))
    out.append("static const struct { const char *const *names; Uint32 count; } SpriteAnimTables[] = {")
    for index, table in enumerate(tables):
        out.append("    { SpriteAnimNames%d, %d }," % (index, max(table) + 1))
    out.append("};")
    return "\n".join(out) + "\n"


def main():
    text = build()
    if "--check" in sys.argv:
        same = TARGET.exists() and TARGET.read_text() == text
        print("up to date" if same else "NOT up to date: run tools/gs-maps/sprite_names.py")
        raise SystemExit(0 if same else 1)
    TARGET.write_text(text)
    print("wrote", TARGET.relative_to(ROOT), "(%d rows, %d bytes of names)" % (text.count("\\0") - 1, sum(len(l) for l in text.split("\n") if l.startswith('    "'))))


if __name__ == "__main__":
    main()
