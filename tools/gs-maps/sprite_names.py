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
