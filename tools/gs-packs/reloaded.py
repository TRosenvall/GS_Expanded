#!/usr/bin/env python3
"""The Reloaded pack's tables for Book 1: Golden Sun Reloaded's changes to The Broken Seal's game
tables, in the layouts this build reads.

  tools/gs-packs/reloaded.py CLEAN.gba RELOADED.gba [LOST_AGE_RELOADED.gba] [--check]
  tools/gs-packs/reloaded.py --pack star CLEAN.gba FALLEN_STAR.gba [RISEN_STAR.gba] [--check]

With `--pack star` the same is done for VanishMantle's Fallen Star (Golden Sun) and Risen Star
(The Lost Age), written under the name Star in place of Reloaded (star_tables.inc and so on).
Those two hacks change tables and text and next to no code (docs/star/), so the tables are most
of that pack.

Golden Sun Reloaded is Caledor's work, included with their permission. CLEAN is the English Golden
Sun the hack is made on (SHA-1 5c4695205413df7db52b9a184815a07783999971) and RELOADED the same ROM
with the hack applied. Neither is kept in the repository; what is written is

  games/tla/src/book1/reloaded_tables.inc

Each table is read from RELOADED where The Broken Seal keeps it and turned into the layout The
Lost Age's code reads, which is the layout Book 1's own tables have in this build
(games/tla/src/book1/tables.c). The same turning of CLEAN's table must give Book 1's own table
byte for byte: --check compares it with out/gs-en/gs-en.gba (after `make gs-en`), and a table that
fails is not to be trusted.

Book 1 reads The Lost Age's own tables for items, abilities and element presets, and those differ
from The Broken Seal's in places of their own. For those the pack's table is the build's, with
each field Reloaded changed set to Reloaded's value and every other field left as the build has
it. The enemies are Book 1's own rows, which stand at The Lost Age's numbers: each of The Broken
Seal's rows is found among them by its contents.

With the third ROM (The Lost Age with Reloaded applied; the clean one is the build's own
out/tla-en/tla-en.gba, after `make compare-tla-en`) it also writes

  games/tla/src/book1/reloaded2_tables.inc

for Book 2: the hack's tables as they stand in its ROM, since they are already in the layouts and
numbering this build reads.

So far: the classes, the characters, the shops, the items, the abilities, the Djinn, the enemies
and the element presets. Needs `make gs-en` first, for the build's own tables.
"""
import hashlib
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# The pack being written: "Reloaded" or "Star". Every name and file is written for Reloaded and
# renamed as it is saved.
PACK = "Star" if "--pack" in sys.argv and sys.argv[sys.argv.index("--pack") + 1] == "star" \
    else "Reloaded"


def save(name, text):
    """Writes a generated file, under the pack's own names."""
    if PACK == "Star":
        name = name.replace("reloaded", "star")
        text = text.replace("Reloaded is Caledor's work", "Fallen Star and Risen Star are VanishMantle's work")
        text = text.replace("Golden Sun Reloaded", "Golden Sun: Fallen Star")
        text = text.replace("Golden Sun: The Lost Age Reloaded", "Golden Sun: Risen Star")
        text = text.replace("Reloaded", "Star")
    (ROOT / "games/tla/src/book1" / name).write_text(text)


CLEAN_SHA1 = "5c4695205413df7db52b9a184815a07783999971"

# Where The Broken Seal keeps each table, and its records' size there (out/tbs-en/tbs-en.elf).
CLASSES = (0x084b1c, 203, 84)       # ClassDefinitionTable
CHARACTERS = (0x0844ec, 8, 180)     # CharacterDefinitionTable
SHOPS = (0x0b41ac, 35, 66)          # ShopStockTable


def records(rom, where):
    offset, count, size = where
    return [rom[offset + i * size:offset + (i + 1) * size] for i in range(count)]


def class_row(row):
    """A class: The Broken Seal's row holds each ability as a byte, its level and two spare
    bytes; The Lost Age's as a 16-bit number, the level and one spare byte. The rest is the same.
    The two games number the abilities alike."""
    out = bytearray(row[:16])
    for slot in range(16):
        ability, level = row[16 + slot * 4], row[17 + slot * 4]
        out += struct.pack("<HBB", ability, level, 0)
    out += row[80:84]
    return bytes(out)


def same_row(row):
    return row


# name in the build, where in The Broken Seal, how a row is turned, the build's own table
TABLES = [
    ("ReloadedBook1ClassWords", CLASSES, class_row, "Book1ClassDefinitionTable"),
    ("ReloadedBook1CharacterWords", CHARACTERS, same_row, "Book1CharacterDefinitionTable"),
    ("ReloadedBook1ShopWords", SHOPS, same_row, "Book1ShopStockTable"),
]

ITEMS = (0x07b6a8, 324, 44)         # ItemDefinitionTable
ABILITIES = (0x07ee58, 519, 16)     # AbilityDefinitions
ENEMIES = (0x080ec8, 165, 84)       # EnemyDefinitions
PRESETS = (0x088e38, 44, 24)        # EnemyElementPresetTable
# DjinnDefinitionTable: four elements of twenty, less the last row (an unused Djinni), over
# which one of the hacks' editors wrote text.
DJINN = (0x08926c, 79, 12)


def ability_row(row):
    """An ability: The Broken Seal's 16 bytes as The Lost Age's 12. The icon is a byte there and
    16 bits here, and the field Psynergy's number moves up beside it."""
    return (row[0:4] + struct.pack("<HBB", row[4], row[12], 0) + row[8:12])


def enemy_row(row):
    """An enemy: The Lost Age dropped the ten bytes after the regeneration rates (spare, and the
    first state of its action choice) and added two spare at the end."""
    return row[0:30] + row[40:84] + b"\0\0"


def build_symbols():
    out = subprocess.run(["arm-none-eabi-nm", str(ROOT / "out/gs-en/gs-en.elf")],
                         capture_output=True, text=True, check=True).stdout
    return {m.group(2): int(m.group(1), 16) - 0x08000000
            for m in re.finditer(r"^([0-9a-f]+) \w (\w+)$", out, re.M)}


# An icon's picture is 256 pixels packed with a code of its own (the build's tools/ags-graphics);
# this unpacks one, to tell two pictures apart and to know where a packed one ends.
ICON_CODES = ["0", "100", "1010", "1011", "1100", "1101", "1110", "111100", "111101", "111110",
              "11111100", "11111101", "11111110", "1111111100", "1111111101", "1111111110",
              "1111111111"]
ICON_CODE = {code: i for i, code in enumerate(ICON_CODES)}


def icon(rom, at):
    """The pixels of the icon packed at `at` and how many bytes it takes, or (None, 0)."""
    if not 0 <= at < len(rom) - 600:
        return None, 0
    recent = list(range(16))
    pixels = []
    bit = 0
    while True:
        code = ""
        while code not in ICON_CODE:
            code += str(rom[at + bit // 8] >> (bit % 8) & 1)
            bit += 1
            if len(code) > 10:
                return None, 0
        which = ICON_CODE[code]
        if which == 16:
            return (tuple(pixels), (bit + 7) // 8) if len(pixels) == 256 else (None, 0)
        value = recent.pop(which)
        recent.insert(0, value)
        pixels.append(value)
        if len(pixels) > 256:
            return None, 0


def icon_of(rom, table, number, count):
    """The pixels and packed bytes of icon `number` of the pointer table at `table`."""
    if number >= count:
        return None, b""
    at = struct.unpack_from("<I", rom, table + 4 * number)[0] - 0x08000000
    pixels, size = icon(rom, at)
    return pixels, rom[at:at + size]


class Icons:
    """The packed pictures the pack adds, each kept once."""

    def __init__(self):
        self.data = bytearray()
        self.place = {}

    def add(self, pixels, packed):
        if pixels not in self.place:
            self.place[pixels] = len(self.data)
            self.data += packed
        return self.place[pixels]


def overlaid(build, symbols, own, own_count, where, turn, clean, hack, skip=()):
    """The build's table `own` with every byte Reloaded changed, in the build's layout, set to
    Reloaded's. Returns the table and how many rows changed."""
    size = len(turn(bytes(where[2])))
    at = symbols[own]
    table = bytearray(build[at:at + own_count * size])
    changed = 0
    for i, (was, now) in enumerate(zip(records(clean, where), records(hack, where))):
        was, now = turn(was), turn(now)
        if was == now:
            continue
        changed += 1
        for k in range(size):
            if was[k] != now[k] and k not in skip:
                table[i * size + k] = now[k]
    return bytes(table), changed


# Rows of The Lost Age's enemy table that neither game fights, for an enemy a hack adds in a row
# of The Broken Seal's that was blank (Fallen Star adds four): it is named, drawn and given its
# stats by the pack, whatever row it stands in. Taken in this order, those Book 1 leaves blank.
SPARE_ENEMY_ROWS = [59, 108, 61, 62, 74, 75, 101]
FORMATIONS = (0x0c5c38, 380, 16)    # Formations
BATTLE_SPRITES = (0x0c7420, 173, 8)  # BattleSprites: a row for each unit, the enemies' from 8
BATTLE_EFFECTS = (0x0c2da0, 519, 4)  # AbilityBattleEffects
EXPERIENCE = (0x07a830, 792, 4)     # CharacterLevelExpTable
SUMMONS = (0x084a9c, 16, 8)         # SummonDefinitionTable
# The sprites The Broken Seal's enemies never wear, which Fallen Star gives some: the party's
# battle sprites, Isaac and Garet with the machete, and the shadow (sprite_ids.h of each game).
EXTRA_SPRITES = {300: 490, 301: 495, 302: 500, 303: 504, 304: 508, 305: 513,
                 480: 635, 482: 637, 510: 686}


def enemies(build, symbols, clean, hack):
    """Book 1's enemy rows with the hack's stats, and which of Book 1's rows each of The Broken
    Seal's rows is: found by its contents (the name apart, which Book 1 leaves blank), or for an
    enemy the hack adds, a spare row."""
    at = symbols["Book1EnemyDefinitions"]
    count = 382
    table = bytearray(build[at:at + count * 76])
    place = {}
    for j in range(count):
        place.setdefault(bytes(table[j * 76 + 15:(j + 1) * 76]), []).append(j)
    rows_of = {}
    for i, was in enumerate(records(clean, ENEMIES)):
        rows = place.get(enemy_row(was)[15:], [])
        if len(rows) == 1:
            rows_of[i] = rows[0]
    spare = [j for j in SPARE_ENEMY_ROWS if table[j * 76] == 0]
    changed = 0
    unplaced = []
    for i, (was, now) in enumerate(zip(records(clean, ENEMIES), records(hack, ENEMIES))):
        if was == now:
            continue
        if i not in rows_of:
            if not any(now[15:30]) or not spare:
                unplaced.append(i)   # a blank row, or no row left for it
                continue
            rows_of[i] = spare.pop(0)
            table[rows_of[i] * 76:rows_of[i] * 76 + 15] = b" " * 14 + b"\0"
        j = rows_of[i]
        table[j * 76 + 15:(j + 1) * 76] = enemy_row(now)[15:]
        changed += 1
    return bytes(table), changed, unplaced, rows_of


def formation_row(row, rows_of):
    """A formation: The Broken Seal's layout byte, five enemy rows, five least counts and five
    most, as The Lost Age's five 16-bit rows, the counts, the layout and three spare bytes; the
    enemies' rows are Book 1's."""
    ids = [rows_of.get(v, 0) if (row[6 + k] or row[11 + k]) else 0 for k, v in enumerate(row[1:6])]
    return struct.pack("<5H", *ids) + row[6:16] + row[0:1] + b"\0\0\0"


def book1_more(out, build, symbols, clean, hack, rows_of, base_rows):
    """The tables only the Star pack changes in Book 1: formations, battle sprites, battle
    animations, experience and summons."""
    # Formations: the clean table, turned, must be Book 1's own.
    at = symbols["Book1Formations"]
    own = build[at:at + 660 * 24]
    turned = b"".join(formation_row(row, base_rows) for row in records(clean, FORMATIONS))
    if turned != own[:len(turned)]:
        bad = [i for i in range(380) if turned[i * 24:(i + 1) * 24] != own[i * 24:(i + 1) * 24]]
        sys.exit("the formations, turned, are not Book 1's: rows %s" % bad[:10])
    table = bytearray(own)
    changed = 0
    for i, (was, now) in enumerate(zip(records(clean, FORMATIONS), records(hack, FORMATIONS))):
        if was != now:
            table[i * 24:(i + 1) * 24] = formation_row(now, rows_of)
            changed += 1
    emit(out, "ReloadedBook1FormationWords", bytes(table),
         "Book 1's 660 formation rows with the hack's changes to %d." % changed)

    # Battle sprites: The Lost Age's table, an enemy's row taking the hack's sprite (in The Lost
    # Age's numbers, learnt from the enemies both tables hold) and palette.
    at = symbols["BattleSprites"]
    table = bytearray(build[at:at + 400 * 8])
    sprite = dict(EXTRA_SPRITES)
    for i, j in base_rows.items():
        theirs = struct.unpack_from("<H", clean, BATTLE_SPRITES[0] + (i + 8) * 8)[0]
        ours = struct.unpack_from("<H", table, (j + 8) * 8)[0]
        if theirs and ours:
            sprite.setdefault(theirs, ours)
    changed = 0
    lost = []
    for i in range(165):
        was = clean[BATTLE_SPRITES[0] + (i + 8) * 8:BATTLE_SPRITES[0] + (i + 9) * 8]
        now = hack[BATTLE_SPRITES[0] + (i + 8) * 8:BATTLE_SPRITES[0] + (i + 9) * 8]
        if was == now or i not in rows_of:
            continue
        j = rows_of[i] + 8
        number = struct.unpack_from("<H", now, 0)[0]
        if i not in base_rows:            # an added enemy: the whole row is the hack's
            table[j * 8:(j + 1) * 8] = now
        if number != struct.unpack_from("<H", was, 0)[0] or i not in base_rows:
            if number in sprite:
                struct.pack_into("<H", table, j * 8, sprite[number])
            else:
                lost.append(number)
        table[j * 8 + 3] = table[j * 8 + 3] & ~0x1e | now[3] & 0x1e   # the palette
        changed += 1
    emit(out, "ReloadedBook1BattleSpriteWords", bytes(table),
         "The Lost Age's battle sprite rows with the hack's changes to %d enemies; its sprites %s have none here."
         % (changed, sorted(set(lost))))

    # Battle animations: The Lost Age's table, an ability taking the hack's word with the effect's
    # number turned to The Lost Age's (learnt from the abilities both tables animate).
    at = symbols["AbilityBattleEffects"]
    table = bytearray(build[at:at + 733 * 4])
    seen = {}
    for i in range(519):
        theirs = struct.unpack_from("<I", clean, BATTLE_EFFECTS[0] + 4 * i)[0]
        ours = struct.unpack_from("<I", table, 4 * i)[0]
        if theirs and ours:
            seen.setdefault(theirs & 0xfff, {}).setdefault(ours & 0xfff, 0)
            seen[theirs & 0xfff][ours & 0xfff] += 1
    effect = {a: max(b, key=b.get) for a, b in seen.items()}
    changed = 0
    lost = []
    for i in range(519):
        was = struct.unpack_from("<I", clean, BATTLE_EFFECTS[0] + 4 * i)[0]
        now = struct.unpack_from("<I", hack, BATTLE_EFFECTS[0] + 4 * i)[0]
        if was == now:
            continue
        if now & 0xfff not in effect and now:
            lost.append(i)
            continue
        struct.pack_into("<I", table, 4 * i, (now & ~0xfff | effect[now & 0xfff]) if now else 0)
        changed += 1
    emit(out, "ReloadedBook1BattleEffectWords", bytes(table),
         "The Lost Age's battle animations with the hack's for %d abilities; abilities %s keep the game's."
         % (changed, lost))

    table, changed = overlaid(build, symbols, "CharacterLevelExpTable", 792, EXPERIENCE, same_row,
                              clean, hack)
    emit(out, "ReloadedBook1ExperienceWords", table,
         "The Lost Age's experience table with the hack's changes to %d entries." % changed)
    table, changed = overlaid(build, symbols, "SummonDefinitionTable", 29, SUMMONS, same_row,
                              clean, hack)
    emit(out, "ReloadedBook1SummonWords", table,
         "The Lost Age's 29 summons with the hack's changes to %d of The Broken Seal's 16." % changed)
    # Which of Book 1's rows each of The Broken Seal's enemies is, for the text (the names go by
    # the row): docs/star/fallen-enemy-rows.tsv.
    (ROOT / "docs/star/fallen-enemy-rows.tsv").write_text(
        "The Broken Seal's row\tBook 1's row\n"
        + "".join("%d\t%d\n" % pair for pair in sorted(rows_of.items())))


# The Lost Age's tables Reloaded changes, copied whole: the name in out/tla-en/tla-en.elf, the
# size of a row and how many rows.
BOOK2_TABLES = [
    ("ItemDefinitionTable", 44, 516), ("AbilityDefinitions", 12, 734),
    ("EnemyDefinitions", 76, 380), ("ClassDefinitionTable", 84, 244),
    ("CharacterDefinitionTable", 180, 8), ("DjinnDefinitionTable", 12, 80),
    ("EnemyElementPresetTable", 24, 48), ("ShopStockTable", 66, 32), ("Formations", 24, 660),
    ("CharacterLevelExpTable", 4, 792), ("SummonDefinitionTable", 8, 29),
    ("ClassSeriesByElements", 4, 16),
]


BOOK2_ICONS = None   # set by book2()
BOOK2_WHOLE = ["SceneItems", "ForgeRecipes", "SceneEncounterRules", "WorldMapEncounterRules",
               "ItemRareItemCounters", "BattleUnitWeaponKinds", "AbilityBattleEffects",
               "BattleSprites"]


def book2(hack):
    """The Lost Age half: writes reloaded2_tables.inc from the hack's ROM."""
    clean = (ROOT / "out/tla-en/tla-en.gba").read_bytes()
    if len(hack) != len(clean) or hack[0xa0:0xb0] != clean[0xa0:0xb0]:
        sys.exit("The third ROM is not a Lost Age ROM.")
    listing = subprocess.run(["arm-none-eabi-nm", str(ROOT / "out/tla-en/tla-en.elf")],
                             capture_output=True, text=True, check=True).stdout
    symbols = {m.group(2): int(m.group(1), 16) - 0x08000000
               for m in re.finditer(r"^([0-9a-f]+) \w (\w+)$", listing, re.M)}
    out = ["// Generated by tools/gs-packs/reloaded.py from Golden Sun: The Lost Age Reloaded: do not",
           "// edit. Reloaded is Caledor's work, included with their permission.",
           "// The Reloaded pack's tables for Book 2, each the hack's own table whole, kept as 32-bit",
           "// words so that they are aligned as the records need."]
    for name, size, count in BOOK2_TABLES:
        at = symbols[name]
        data = bytearray(hack[at:at + size * count])
        was = clean[at:at + size * count]
        if name == "DjinnDefinitionTable":
            # The hack wrote a moved bank of text over the last eight bytes of the last row, an
            # unused Djinni's: they stay as they were.
            data[-8:] = was[-8:]
        changed = sum(data[i * size:(i + 1) * size] != was[i * size:(i + 1) * size]
                      for i in range(count))
        emit(out, "ReloadedBook2" + name, bytes(data),
             "%d of %d rows differ from The Lost Age's." % (changed, count))
    # Smaller tables, each copied whole from its name to the next name in the ROM (less any
    # padding at the end, which the hack sometimes used for other things).
    order = sorted(set(symbols.values()))
    for name in BOOK2_WHOLE:
        at = symbols[name]
        limit = end = order[order.index(at) + 1]
        while end > at and clean[end - 1] == 0 and hack[end - 1] == clean[end - 1]:
            end -= 1
        # A table may itself end in zeros (the rare-item counters do), so 128 of them are kept.
        end = min(limit, end + 128)
        end += -(end - at) % 4
        data = hack[at:end]
        emit(out, "ReloadedBook2" + name, data,
             "%d of %d bytes differ from The Lost Age's."
             % (sum(a != b for a, b in zip(data, clean[at:end])), end - at))
    if PACK == "Reloaded":
        # A summon's share of its target's max HP by the ability, a table the hack put in what was
        # empty ROM (0xfb0000) and reads with no test of the number: 734 entries cover every ability.
        if any(clean[0xfb0000:0xfb0000 + 734]):
            sys.exit("the max HP table is not where it is looked for")
        percents = hack[0xfb0000:0xfb0000 + 734]
        out.append("// The percentage of its target's max HP an ability adds to its power, by the ability.")
        out.append("const Uint8 ReloadedBook2MaxHpPercents[736] = {")
        for i in range(0, 734, 24):
            out.append("    " + ", ".join("%d" % b for b in percents[i:i + 24]) + ",")
        out.append("};")
        print("ReloadedBook2MaxHpPercents: %d abilities with a share" % sum(b != 0 for b in percents))
    if PACK == "Reloaded":
        # The World Map cells whose top byte (encounter region, with the landing and beach flags)
        # the hack changed, from the list made when the hack was read (the map's blocks are packed,
        # and were unpacked then): docs/reloaded/tla-world.txt.
        cells = re.findall(r"grid x (\d+), y (\d+);[^:]*: 0x([0-9a-f]{2})[0-9a-f]{6} -> 0x([0-9a-f]{2})",
                           (ROOT / "docs/reloaded/tla-world.txt").read_text())
        out.append("// The World Map cells Reloaded changed: the cell across and down (32 pixels each),")
        out.append("// then the top byte as the game has it and as Reloaded has it.")
        out.append("const Uint16 ReloadedBook2WorldCells[%d][3] = {" % (len(cells) + 1))
        for x, y, was, now in cells:
            out.append("    { %s, %s, 0x%s%s }," % (x, y, was, now))
        out.append("    { 0xffff, 0xffff, 0 },")
        out.append("};")
        print("ReloadedBook2WorldCells: %d cells" % len(cells))
    save("reloaded2_tables.inc", "\n".join(out) + "\n")
    # The icons whose pictures differ, by their numbers: the item icons' pointers are where they
    # were, the Psynergy icons' the hack moved to 0xfff800 and made 269 of the 260.
    global BOOK2_ICONS
    BOOK2_ICONS = {"item": [], "ability": []}
    for kind, was_at, was_count, now_at, now_count in (
            ("item", symbols["ItemIcons"], 371, symbols["ItemIcons"], 371),
            ("ability", symbols["PsynergyIcons"], 260) + ((0xfff800, 269) if PACK == "Reloaded"
                                                          else (symbols["PsynergyIcons"], 260)),):
        for number in range(now_count):
            before, _ = icon_of(clean, was_at, number, was_count)
            after, packed = icon_of(hack, now_at, number, now_count)
            if after is not None and after != before:
                BOOK2_ICONS[kind].append((number, after, packed))
        print("Book 2: %d %s icons differ" % (len(BOOK2_ICONS[kind]), kind))


def emit(out, name, data, note):
    data += b"\0" * (-len(data) % 4)
    words = struct.unpack("<%dI" % (len(data) // 4), data)
    out.append("// " + note)
    out.append("const Uint32 %s[%d] = {" % (name, len(words)))
    for i in range(0, len(words), 8):
        out.append("    " + ", ".join("0x%08x" % w for w in words[i:i + 8]) + ",")
    out.append("};")
    print("%s: %s" % (name, note))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--") and a != "star"]
    if len(args) not in (2, 3):
        sys.exit(__doc__)
    if len(args) == 3:
        book2(Path(args.pop()).read_bytes())
    clean, hack = (Path(a).read_bytes() for a in args)
    if hashlib.sha1(clean).hexdigest() != CLEAN_SHA1:
        sys.exit("The first ROM is not the clean English Golden Sun.")
    if len(hack) < len(clean) or hack[0xa0:0xb0] != clean[0xa0:0xb0]:
        sys.exit("The second ROM is not a Golden Sun ROM.")
    symbols = build_symbols()
    build = (ROOT / "out/gs-en/gs-en.gba").read_bytes()

    if "--check" in sys.argv:
        for name, where, turn, own in TABLES:
            ours = b"".join(turn(row) for row in records(clean, where))
            at = symbols[own]
            if build[at:at + len(ours)] != ours:
                sys.exit("%s: the clean table, turned, is not the build's %s" % (name, own))
            print("checked: %s reads the clean table as %s" % (name, own))
        # The enemies: every row of The Broken Seal's that is not blank must be found once.
        at = symbols["Book1EnemyDefinitions"]
        rows = [build[at + j * 76 + 15:at + (j + 1) * 76] for j in range(382)]
        found = sum(rows.count(enemy_row(row)[15:]) == 1 for row in records(clean, ENEMIES))
        print("checked: %d of The Broken Seal's 165 enemy rows found once in Book 1's" % found)
        if found < 160:
            sys.exit("the enemies' turning does not give Book 1's rows")
        # The abilities and items: where both games have a row, how many fields agree.
        at = symbols["AbilityDefinitions"]
        same = sum(build[at + i * 12:at + i * 12 + 12] == ability_row(row)
                   for i, row in enumerate(records(clean, ABILITIES)))
        print("checked: %d of 519 ability rows are the same in both games' own tables" % same)

    out = ["// Generated by tools/gs-packs/reloaded.py from Golden Sun Reloaded: do not edit.",
           "// Golden Sun Reloaded is Caledor's work, included with their permission.",
           "// The Reloaded pack's tables for Book 1, in the layouts of Book 1's own (tables.c), kept",
           "// as 32-bit words so that they are aligned as the records need."]
    for name, where, turn, own in TABLES:
        was = [turn(row) for row in records(clean, where)]
        now = [turn(row) for row in records(hack, where)]
        emit(out, name, b"".join(now), "%d of %d rows differ from The Broken Seal's."
             % (sum(a != b for a, b in zip(was, now)), len(now)))
    # The icons. The two games number their icons differently, so an item or ability whose
    # picture Reloaded changed is given a number past the build's own (0x200 and on), which the
    # menus read from the pack's pictures (mnReloadedIcon, window_icons.c); every other keeps the
    # icon the build has for it.
    icons = Icons()
    book1_icons = {}
    for kind, where, table_at, count, at in (("item", ITEMS, 0x029ee4, 255, 6),
                                             ("ability", ABILITIES, 0x02de88, 160, 4)):
        numbers = []   # the offsets of this kind's pictures, in the order of their numbers
        chosen = {}
        for i, (was, now) in enumerate(zip(records(clean, where), records(hack, where))):
            old = was[at] | (was[at + 1] << 8 if kind == "item" else 0)
            new = now[at] | (now[at + 1] << 8 if kind == "item" else 0)
            before, _ = icon_of(clean, table_at, old, count)
            after, packed = icon_of(hack, table_at, new, count)
            if after is None or after == before:
                continue
            place = icons.add(after, packed)
            if place not in numbers:
                numbers.append(place)
            chosen[i] = 0x200 + numbers.index(place)
        book1_icons[kind] = (numbers, chosen)
        print("Book 1: %d %ss shown with %d of Reloaded's pictures" % (len(chosen), kind, len(numbers)))
    table, changed = overlaid(build, symbols, "ItemDefinitionTable", 516, ITEMS, same_row,
                              clean, hack, skip=(6, 7))
    table = bytearray(table)
    for i, number in book1_icons["item"][1].items():
        struct.pack_into("<H", table, i * 44 + 6, number)
    table = bytes(table)
    emit(out, "ReloadedBook1ItemWords", table,
         "The Lost Age's 516 items with Reloaded's changes to %d of The Broken Seal's 324." % changed)
    table, changed = overlaid(build, symbols, "AbilityDefinitions", 734, ABILITIES, ability_row,
                              clean, hack, skip=(4, 5))
    table = bytearray(table)
    for i, number in book1_icons["ability"][1].items():
        struct.pack_into("<H", table, i * 12 + 4, number)
    table = bytes(table)
    emit(out, "ReloadedBook1AbilityWords", table,
         "The Lost Age's 734 abilities with Reloaded's changes to %d of The Broken Seal's 519."
         % changed)
    table, changed = overlaid(build, symbols, "EnemyElementPresetTable", 48, PRESETS, same_row,
                              clean, hack)
    emit(out, "ReloadedBook1PresetWords", table,
         "The Lost Age's 48 element presets with Reloaded's changes to %d of the 44 both games have."
         % changed)
    table, changed = overlaid(build, symbols, "DjinnDefinitionTable", 80, DJINN, same_row,
                              clean, hack)
    emit(out, "ReloadedBook1DjinnWords", table,
         "The Lost Age's 80 Djinn rows with Reloaded's changes to %d." % changed)
    table, changed, unplaced, rows_of = enemies(build, symbols, clean, hack)
    emit(out, "ReloadedBook1EnemyWords", table,
         "Book 1's 382 enemy rows with Reloaded's changes to %d; its changed rows %s have no row here."
         % (changed, unplaced))
    if PACK == "Star":
        base_rows = enemies(build, symbols, clean, clean)[3]
        book1_more(out, build, symbols, clean, hack, rows_of, base_rows)
    if PACK == "Reloaded":
        # The base chance of each ability effect: two tables of 96 bytes that the hack put in what was
        # empty ROM, read by its gmBattleGetEffectBaseSuccessRate.
        rates = hack[0x7fff30:0x7fff30 + 96] + hack[0x7fff90:0x7fff90 + 96]
        if clean[0x7fff30:0x7fff30 + 96].strip(clean[0x7fff30:0x7fff31]) or rates[0] != 0xfb:
            sys.exit("the effect rate tables are not where they are looked for")
        out.append("// The base chance of each ability effect, for a target of ordinary Luck and for one with")
        out.append("// 40 or more: under 151 a chance that is adjusted, from 151 a fixed one of that less 151.")
        out.append("const Uint8 ReloadedBook1EffectRates[192] = {")
        for i in range(0, 192, 16):
            out.append("    " + ", ".join("%3d" % b for b in rates[i:i + 16]) + ",")
        out.append("};")
    save("reloaded_tables.inc", "\n".join(out) + "\n")

    # The pictures, both books' together (reloaded_icons.inc).
    book2_icons = BOOK2_ICONS
    lines = ["// Generated by tools/gs-packs/reloaded.py: do not edit. Reloaded is Caledor's work,",
             "// included with their permission. The icons it drew or redrew, packed as the game",
             "// packs an icon, and where each is: Book 1's by a number from 0x200 that the pack's",
             "// item and ability tables name; Book 2's by the icon's own number."]
    if book2_icons is not None:
        offsets = {}
        for kind, changed in book2_icons.items():
            offsets[kind] = [(number, icons.add(pixels, packed)) for number, pixels, packed in changed]
    lines.append("const Uint8 ReloadedIconData[%d] = {" % len(icons.data))
    for i in range(0, len(icons.data), 20):
        lines.append("    " + ", ".join("%d" % b for b in icons.data[i:i + 20]) + ",")
    lines.append("};")
    for kind, name in (("item", "Item"), ("ability", "Psynergy")):
        numbers = book1_icons[kind][0]
        lines.append("// How many, then where each of Book 1's is in ReloadedIconData.")
        lines.append("const Uint16 ReloadedBook1%sIcons[%d] = { %s };"
                     % (name, len(numbers) + 1, ", ".join(str(v) for v in [len(numbers)] + numbers)))
    for kind, name in (("item", "Item"), ("ability", "Psynergy")):
        pairs = offsets[kind] if book2_icons is not None else []
        lines.append("// How many, then for each of Book 2's its icon number and where it is.")
        lines.append("const Uint16 ReloadedBook2%sIcons[%d] = { %s };"
                     % (name, 2 * len(pairs) + 1,
                        ", ".join(str(v) for v in [len(pairs)] + [x for pair in pairs for x in pair])))
    save("reloaded_icons.inc", "\n".join(lines) + "\n")
    print("icons: %d bytes of pictures" % len(icons.data))


if __name__ == "__main__":
    main()
