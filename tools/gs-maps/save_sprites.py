#!/usr/bin/env python3
"""The sprite frames redrawn in the game (the editor build's sprite editor), read out of a save
file into the sprites' sheets.

  tools/gs-maps/save_sprites.py SAVE.sav              write the frames into the sheets
  tools/gs-maps/save_sprites.py --list SAVE.sav       only print them
  tools/gs-maps/save_sprites.py --png DIR SAVE.sav    only write each frame as DIR/<sprite>_<picture>.png
  tools/gs-maps/save_sprites.py --force SAVE.sav      write also a frame drawn over another picture
                                                      than the sheet has now

The editor build (docs/bigsave-test.md) keeps each redrawn frame as a record of its store (version
5; games/tla/include/book1/map_edits.h, "The redrawn sprite frames"): the sprite's row of the bank
(games/book1/src/graphics/sprite/sprites.tsv; the row that owns the pictures), the picture's
number in that sprite's list, the size, a number made of the ROM's own picture when the frame was
drawn, and the frame packed as the game packs a picture (a byte a pixel, a byte over 223 that many
clear pixels less 223, a zero the end). The store's header names the sectors that hold records:
some of the second bank's thirteen data sectors and, once the saves are consolidated, the first
bank's sectors 6 to 14.

A frame is written into its sprite's sheet, games/book1/src/graphics/sprite/<sprite>.png (a strip
of pictures one under another, each a colour number of the sprites' 224 a pixel), at the picture
its list names (<sprite>.pictures.tsv where a sprite has one, else the picture's own number). The
next build packs the sheet again, and the ordinary ROM has the frame. Most sheets there are links
to The Lost Age's (games/tla/src/graphics/sprite/), which the untouched build of The Lost Age is
made from: such a link is replaced by a file of its own with the frame in it, and The Lost Age's
sheet is left as it is. The game then finds that
the ROM's picture is no longer the one the record was drawn over and stops showing the record;
the sprite editor takes it off the cartridge the next time it opens.

Not written: a frame whose record fails its check (as the game leaves it); one drawn over another
picture than the sheet has now, unless --force (the sheet was changed since, or the frame is
already in it); one of a sprite the table no longer has or whose size is another now. A Japanese
sheet (<sprite>_ja.png) is not written: the editor build is the English one.
"""
import os
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sprite_names  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
SECTOR = 4096
BANK = 0x10000
STORE_MAGIC = b"GSEB"
STORE_VERSION = 5
HEADER = 296  # a version 5 header's bytes, the checksum its last word
SPRITES_AT = 0x11C
FLAGS_AT = 0x120
CONSOLIDATED = 1
FIRST_DATA = 3
HEAD = 12


def words(data):
    return sum(struct.unpack("<%dI" % (len(data) // 4), data)) & 0xffffffff


def frame_hash(pixels):
    """syMapSpriteHash: of the pixels' 32-bit words."""
    value = 0x47535046
    for (word,) in struct.iter_unpack("<I", bytes(pixels)):
        value = ((value << 5 | value >> 27) ^ word) & 0xffffffff
    return (value ^ value >> 16) & 0xffff


def record_check(sprite, picture, width, height, length, rom, data):
    value = sprite * 3 + picture * 5 + width * 7 + height * 11 + length * 13 + rom * 17 + 1
    for byte in data:
        value = (value * 31 + byte) & 0xffffffff
    return (value ^ value >> 16) & 0xffff


def unpack(data, size):
    pixels = bytearray(size)
    at = 0
    for byte in data:
        if byte == 0:
            break
        if byte >= 224:
            at += byte - 223
        else:
            if at < size:
                pixels[at] = byte
            at += 1
    return bytes(pixels)


def pack(pixels):
    """A frame as the editor packs one (sprite_editor.c, edPack)."""
    pixels = bytes(pixels).rstrip(b"\0")
    out = bytearray()
    i = 0
    while i < len(pixels):
        if pixels[i] == 0:
            run = 0
            while i < len(pixels) and pixels[i] == 0 and run < 32:
                run += 1
                i += 1
            out.append(223 + run)
        else:
            out.append(pixels[i])
            i += 1
    out.append(0)
    return bytes(out)


def place_offset(bit):
    """Where the sector of a bit of the header's `sprites` lies in the file."""
    return BANK + (FIRST_DATA + bit) * SECTOR if bit < 16 else (bit - 16) * SECTOR


def read(path):
    """The store's frames: (the header's facts, [(sprite, picture, width, height, rom, pixels,
    packed length, bit)])."""
    data = Path(path).read_bytes()
    if len(data) < 2 * BANK:
        raise SystemExit("%s has no second bank (%d bytes): it is not the editor build's save" % (path, len(data)))
    for copy in (0, 1):
        header = data[BANK + copy * SECTOR:][:HEADER]
        magic, version = struct.unpack_from("<4sH", header, 0)
        if magic == STORE_MAGIC and version == STORE_VERSION and words(header[:-4]) == struct.unpack_from("<I", header, HEADER - 4)[0]:
            break
        if magic == STORE_MAGIC and version < STORE_VERSION and copy == 0:
            print("the store is of version %d, which has no sprite frames (5 has)" % version)
            return {"version": version, "consolidated": False, "sectors": []}, []
    else:
        raise SystemExit("%s has no editor store of version %d in its second bank" % (path, STORE_VERSION))
    mask, flags = struct.unpack_from("<IH", header, SPRITES_AT)
    frames, bad = [], 0
    sectors = [bit for bit in range(31) if mask >> bit & 1]
    for bit in sectors:
        sector = data[place_offset(bit):][:SECTOR]
        offset = 0
        while offset + HEAD < SECTOR:
            sprite, picture, width, height, _zero, length, check, rom = struct.unpack_from("<HBBBBHHH", sector, offset)
            if length == 0 or length > SECTOR - HEAD - offset:
                break
            body = sector[offset + HEAD:offset + HEAD + length]
            if check != record_check(sprite, picture, width, height, length, rom, body):
                bad += 1
                break
            frames.append((sprite, picture, width, height, rom, unpack(body, width * height), length, bit))
            offset += HEAD + (length + 3 & ~3)
    if bad:
        print("%d sector(s) end in a record that fails its check: left out from there, as the game does" % bad)
    return {"version": version, "consolidated": bool(flags & CONSOLIDATED), "sectors": sectors}, frames


def sheet_frame(rows, sprite, picture):
    """(the sheet's path, the frame's number in it, why not) for a picture of a row's list."""
    if sprite >= len(rows):
        return None, None, "the bank has no row %d" % sprite
    row = rows[sprite]
    owner = row["pictures"]
    by_name = {r["sprite"]: r for r in rows}
    if not owner or owner not in by_name:
        return None, None, "%s has no pictures of its own in the table" % row["sprite"]
    path = sprite_names.sheet(owner)
    if not path.exists():
        return None, None, "no sheet %s" % path.name
    listed, count = sprite_names.picture_list(owner, int(by_name[owner]["height"]))
    if picture >= len(listed) or listed[picture] is None:
        return None, None, "%s's list has no picture %d" % (owner, picture)
    empty = sprite_names.SPRITES / (owner.lower() + ".empty.tsv")
    if empty.exists() and str(listed[picture]) in [v.strip() for v in empty.read_text().split("\n")[1:]]:
        return None, None, "%s's picture %d is one the table says is empty (%s)" % (owner, picture, empty.name)
    return path, listed[picture], None


def main():
    from PIL import Image

    arguments = sys.argv[1:]
    only_list = "--list" in arguments
    force = "--force" in arguments
    png = None
    if "--png" in arguments:
        png = Path(arguments[arguments.index("--png") + 1])
        arguments.remove(str(png))
    arguments = [a for a in arguments if not a.startswith("--")]
    if len(arguments) != 1:
        raise SystemExit(__doc__)
    facts, frames = read(arguments[0])
    rows = sprite_names.bank()
    print("store version %d, saves %s; %d redrawn frame(s) in %d sector(s)%s"
          % (facts["version"], "consolidated (one file)" if facts["consolidated"] else "not consolidated",
             len(frames), len(facts["sectors"]),
             " (%s)" % ", ".join("bank 0 sector %d" % (b - 16) if b >= 16 else "data sector %d" % b for b in facts["sectors"])
             if facts["sectors"] else ""))
    sheets = {}
    written = 0
    for sprite, picture, width, height, rom, pixels, length, bit in frames:
        name = rows[sprite]["sprite"] if sprite < len(rows) else "row %d" % sprite
        path, frame, why = sheet_frame(rows, sprite, picture)
        line = "  %s (row %d) picture %d, %dx%d, %d bytes packed" % (name, sprite, picture, width, height, length)
        if png is not None:
            png.mkdir(parents=True, exist_ok=True)
            image = Image.new("P", (width, height))
            if path is not None:
                image.putpalette(Image.open(path).getpalette())
            image.putdata(pixels)
            image.save(png / ("%s_%d.png" % (name.lower(), picture)))
        if why:
            print(line + ": NOT WRITTEN, " + why)
            continue
        if path not in sheets:
            sheets[path] = [Image.open(path), False]
        image = sheets[path][0]
        if image.mode != "P" or image.width != width or (frame + 1) * height > image.height:
            print(line + ": NOT WRITTEN, the sheet %s is %dx%d now" % (path.name, image.width, image.height))
            continue
        box = (0, frame * height, width, (frame + 1) * height)
        now = bytes(image.crop(box).getdata())
        if now == pixels:
            print(line + ": already in %s (frame %d)" % (path.name, frame))
            continue
        if frame_hash(now) != rom and not force:
            print(line + ": NOT WRITTEN, %s's frame %d is not the picture this was drawn over (--force writes it)"
                  % (path.name, frame))
            continue
        print(line + (": %s frame %d" % (path.name, frame)) + ("" if only_list or png else ", written"))
        if not only_list and png is None:
            patch = Image.new("P", (width, height))
            patch.putdata(pixels)
            image.paste(patch, box)
            sheets[path][1] = True
            written += 1
    if not only_list and png is None:
        for path, (image, changed) in sheets.items():
            if changed:
                # A sheet that is a link to The Lost Age's own (games/tla/src/graphics/sprite) becomes
                # a file of the expanded build's here: The Lost Age's sheet, which its untouched
                # build is made from, is never written.
                linked = path.is_symlink()
                fresh = path.with_name(path.name + ".new")
                image.save(fresh, format="PNG", optimize=False)
                os.replace(fresh, path)
                print("wrote", path.relative_to(ROOT),
                      "(it was a link to The Lost Age's sheet: now this build's own copy)" if linked else "")
        if written:
            print("%d frame(s) written. Build as usual; the game then stops showing the records, and the\n"
                  "sprite editor takes them off the cartridge when it next opens." % written)


if __name__ == "__main__":
    main()
