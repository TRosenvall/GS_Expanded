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

Added animations. The sprite editor can give a party member's sheet an animation it lacks
("Give This Its Own Frames"): the store then has a record for the animation's script and one for
each new picture, numbered after the sheet's last. They are built in whole: the pictures are
added to the end of the sheet's PNG, the script becomes a new one at the end of NAME.tsv, the
animation's row of NAME.animations.tsv names it, and for the poses the Quality of Life pack shows
the leader as himself for, games/tla/src/field/qol_baked_poses.inc gets the pose, so that the
front member plays it as himself or herself. The three files of a sheet are links to The Lost
Age's until then and become this build's own copies. The editor's table
(sprite_editor_names.inc) is written again, the sheet having more pictures. --list only prints
them; an animation made over another count of pictures than the sheet has now is not written
(it is built in already, or the sheet changed).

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
KIND_SCRIPT = 255
# The added animations the store read has (map_edits.h, "Added animations"): the new pictures, as
# read()'s frames with the animation's number after, and the scripts (sprite, animation number,
# the first new picture's number, the number made of the ROM's script, the script's bytes).
added = []
scripts = []
PARTY = sprite_names.PARTY
QOL_INCLUDE = ROOT / "games/tla/src/field/qol_baked_poses.inc"
# The poses the Quality of Life pack shows the leader as himself for when the front member's
# sheet lacks them (field_engine_run.c, fdQolLeaderAnimation, and fdQolLeaderIdle's 9).
QOL_POSES = set(range(10, 17)) | {8, 9, 18, 29}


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
    del added[:], scripts[:]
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
            if _zero == KIND_SCRIPT:
                # An added animation's script: `picture` its number, `width` the first new picture.
                scripts.append((sprite, picture, width, rom, bytes(body)))
            else:
                (frames if _zero == 0 else added).append(
                    (sprite, picture, width, height, rom, unpack(body, width * height), length, bit)
                    + ((_zero - 1,) if _zero else ()))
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


def script_rows(label, script):
    """An added script as rows of a sprite's table (tools/ags-graphics/sprite.c)."""
    names = {239: "end", 240: "kind", 241: "hold", 245: "wait", 254: "play", 255: "blank"}
    rows = []
    for i in range(0, len(script) - 1, 2):
        command, argument = script[i], script[i + 1]
        if command < 239:
            rows.append("%d\tpicture\t%d\t%d" % (label, command, argument))
        elif command == 253:
            rows.append("%d\tloop" % label if argument == 0 else "%d\tjump\t%d" % (label, argument // 2))
        elif command in (239, 241):
            rows.append("%d\t%s" % (label, names[command]))
        elif command in names:
            rows.append("%d\t%s\t%d" % (label, names[command], argument))
        else:
            rows.append("%d\tcommand\t%d\t%d" % (label, command, argument))
        if command in (239, 241, 253, 254):
            break
    return rows


def script_pictures(script, kind, base):
    """The new pictures a script shows: each step's from `base` on, for each of its facings."""
    facings = {5: 5, 3: 3, 8: 8, 2: 2, 20: 2, 22: 2}
    out = []
    for i in range(0, len(script) - 1, 2):
        command, argument = script[i], script[i + 1]
        if command == 240:
            kind = argument
        if command < 239 and command >= base:
            out += [command + f for f in range(facings.get(kind, 1)) if command + f not in out]
        if command in (239, 241, 253, 254):
            break
    return out


def own_file(path):
    """Makes a file that is a link (to The Lost Age's) this build's own copy, to be written."""
    if path.is_symlink():
        data = path.read_bytes()
        fresh = path.with_name(path.name + ".new")
        fresh.write_bytes(data)
        os.replace(fresh, path)
        return True
    return False


def bake_added(rows, only_list):
    """Builds the store's added animations into their sheets: the new pictures after the sheet's
    last, the script as a new one of NAME.tsv, the animation's row of NAME.animations.tsv, and
    for a party member the pose in the Quality of Life pack's list. Returns how many were
    written."""
    from PIL import Image

    written = 0
    by_sprite = {}
    for sprite, number, base, rom, script in scripts:
        by_sprite.setdefault(sprite, []).append((number, base, script))
    for sprite, list_ in sorted(by_sprite.items()):
        name = rows[sprite]["sprite"] if sprite < len(rows) else "row %d" % sprite
        low = name.lower()
        sheet, table, numbers = (sprite_names.SPRITES / (low + ext) for ext in (".png", ".tsv", ".animations.tsv"))
        kind = int(rows[sprite]["draw"]) if sprite < len(rows) else 0
        height = int(rows[sprite]["height"]) if sprite < len(rows) else 0
        pictures = {f[1]: f for f in added if f[0] == sprite}
        for number, base, script in sorted(list_):
            needed = script_pictures(script, kind, base)
            print("  %s (row %d) animation %d: a script of %d commands, %d new pictures (%d to %d)%s"
                  % (name, sprite, number, len(script) // 2, len(needed), min(needed, default=0),
                     max(needed, default=0),
                     "" if all(p in pictures for p in needed) else "; %d of them have no record and will be clear"
                     % sum(1 for p in needed if p not in pictures)))
        if sprite >= len(rows) or not (sheet.exists() and table.exists() and numbers.exists()):
            print("    NOT WRITTEN: %s has no sheet, table and list of animations of its own" % name)
            continue
        image = Image.open(sheet)
        count = image.height // height
        if any(base != count for _n, base, _s in list_):
            print("    NOT WRITTEN: %s has %d pictures now and the animations were made over %s (built in"
                  " already, or the sheet changed)" % (sheet.name, count, sorted({b for _n, b, _s in list_})))
            continue
        if only_list:
            continue
        # The pictures, at their numbers.
        last = max(max(script_pictures(script, kind, base), default=count - 1) for _n, base, script in list_)
        taller = Image.new("P", (image.width, (last + 1) * height))
        taller.putpalette(image.getpalette())
        taller.paste(image, (0, 0))
        for picture, frame in pictures.items():
            if count <= picture <= last:
                patch = Image.new("P", (frame[2], frame[3]))
                patch.putdata(frame[5])
                taller.paste(patch, (0, picture * height))
        linked = [own_file(path) for path in (sheet, table, numbers)]
        fresh = sheet.with_name(sheet.name + ".new")
        taller.save(fresh, format="PNG", optimize=False)
        os.replace(fresh, sheet)
        # The scripts, each a new one after the table's last, and the animations' rows.
        text = table.read_text()
        labels = [int(line.split("\t")[0]) for line in text.split("\n")[1:] if line.strip()]
        script_count = len([i for i, label in enumerate(labels) if i == 0 or labels[i - 1] != label])
        label = max(labels) + 1
        list_lines = numbers.read_text().split("\n")
        if not text.endswith("\n"):
            text += "\n"
        for number, _base, script in sorted(list_):
            text += "\n".join(script_rows(label, script)) + "\n"
            # (Row 0 of the list is its heading; animation n is row n + 1.)
            list_lines[number + 1] = str(script_count)
            script_count += 1
            label += 1
            written += 1
        table.write_text(text)
        numbers.write_text("\n".join(list_lines))
        print("    wrote %s (%d pictures now), %s, %s%s" % (sheet.name, last + 1, table.name, numbers.name,
              " (links to The Lost Age's files before: now this build's own copies)" if any(linked) else ""))
        # The Quality of Life pack's list.
        if name in PARTY and name not in sprite_names.LEADERS:
            poses = [number for number, _b, _s in list_ if number in QOL_POSES]
            if poses:
                lines = QOL_INCLUDE.read_text().split("\n")
                for i, line in enumerate(lines):
                    if line.startswith("#define QOL_BAKED_POSES_%s " % name):
                        mask = int(line.split()[2].rstrip("u"), 16)
                        for pose in poses:
                            mask |= 1 << pose
                        lines[i] = "#define QOL_BAKED_POSES_%s %s0x%08xu" % (name, " " * (5 - len(name)), mask)
                QOL_INCLUDE.write_text("\n".join(lines))
                print("    wrote %s: the Quality of Life pack shows %s as %sself in animation %s"
                      % (QOL_INCLUDE.relative_to(ROOT), name.capitalize(),
                         "her" if name in ("MIA", "JENNA", "SHEBA") else "him", ", ".join(str(p) for p in poses)))
    return written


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
    if png is not None:
        png.mkdir(parents=True, exist_ok=True)
    print("store version %d, saves %s; %d redrawn frame(s) and %d of added animations in %d sector(s)%s"
          % (facts["version"], "consolidated (one file)" if facts["consolidated"] else "not consolidated",
             len(frames), len(added), len(facts["sectors"]),
             " (%s)" % ", ".join("bank 0 sector %d" % (b - 16) if b >= 16 else "data sector %d" % b for b in facts["sectors"])
             if facts["sectors"] else ""))
    if scripts or added:
        print("%d added animation(s), %d new picture(s):" % (len(scripts), len(added)))
        orphans = [f for f in added if not any(s[0] == f[0] and s[1] == f[8] for s in scripts)]
        if orphans:
            print("  %d new picture(s) have no script in the store: left out" % len(orphans))
        new = bake_added(rows, only_list or png is not None)
        if new:
            # (The editor's table of the bank's rows: the sheets have more pictures now.)
            sprite_names.TARGET.write_text(sprite_names.build())
            print("  %d animation(s) written; games/tla/src/book1/scene/sprite_editor_names.inc written again."
                  " Build as usual." % new)
        if png is not None:
            for frame in added:
                image = Image.new("P", (frame[2], frame[3]))
                path = sprite_names.sheet(rows[frame[0]]["pictures"]) if frame[0] < len(rows) else None
                if path is not None and path.exists():
                    image.putpalette(Image.open(path).getpalette())
                image.putdata(frame[5])
                image.save(png / ("%s_%d_added.png" % (rows[frame[0]]["sprite"].lower(), frame[1])))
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
