#!/usr/bin/env python3
"""The rebalance packs' text: the names, descriptions and lines each hack reworded.

  tools/gs-packs/reloaded_text.py

Golden Sun Reloaded and The Lost Age Reloaded are Caledor's work; Fallen Star and Risen Star are
VanishMantle's; all four are included with their permission. Each hack's changed messages were
read out of it beside the clean ROM and are listed in docs/reloaded/ and docs/star/ (a message's
number in its own game, a name, the group, the place in the group, the old text and the new).
This writes, for both packs at once,

  games/book1/text/*.po                  the new texts, as four blocks at the end of each language
                                         (in English in all six, as the hacks have them)
  games/tla/src/book1/reloaded_text.inc  which message each of Reloaded's stands in for
  games/tla/src/book1/star_text.inc      and each of the Star pack's

read by mnMessageFind (window_messages.c). The blocks in the text files are replaced each time,
and must stay last in them.

A hack of The Broken Seal names a message by the table it belongs to, since the two games number
the tables' rows alike and this build has its own numbers for the messages; an enemy's name goes
by the row Book 1 has the enemy at. A hack of The Lost Age names a message by its own number,
which is the number this build has it at.

Nothing of the hacks' text is left out (the user, 4 December: "Let's include the exact language
of the mod. Let's use the version banners while saving for FS and RS."): Golden Sun Reloaded's
eight reworded lines of dialogue are in, and the banners Fallen Star and Risen Star show in place
of the saving messages.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# The group of a row of a Broken Seal list and the build's message for that table's first row.
GROUPS = {
    "item names": "MsgItemName",
    "item descriptions": "MsgItemDescription",
    "ability names": "MsgAbilityName",
    "ability descriptions": "MsgAbilityDescription",
    "class names": "MsgB1ClassName",    # a Book 1 file's class names (mnMessageFind)
}
# Golden Sun Reloaded: The Broken Seal's enemy rows whose names changed and the rows Book 1 has
# them at (found by their contents, as tools/gs-packs/reloaded.py finds every enemy), and the
# others by The Broken Seal's message number: three area names (its area names start at message
# 2459) and four of the item screen's lines for equipment effects (at 2875).
RELOADED_ENEMY_ROWS = {17: 233, 51: 267, 52: 268, 53: 269, 73: 286, 96: 309, 97: 310}
RELOADED_OTHERS = {
    2502: "MsgB1DebugAreaName + 43", 2535: "MsgB1DebugAreaName + 76",
    2544: "MsgB1DebugAreaName + 85",
    2898: "MsgEquipEffectName + 23", 2899: "MsgEquipEffectName + 24",
    2900: "MsgEquipEffectName + 25", 2902: "MsgEquipEffectName + 27",
}
# Book 1's own messages (its dialogue) are numbered here after The Lost Age's 12463: a line of The
# Broken Seal's is that many on from its number there.
BOOK1_MESSAGES_FROM = 12463
# Fallen Star's banners in place of The Broken Seal's "Your game was saved." (23) and "Saving..."
# (26): the save screen is the engine's, which shows The Lost Age's messages 25 and 29 for them.
FALLEN_OTHERS = {23: "(const Uint8 *)25", 26: "(const Uint8 *)29"}


def listed(path):
    return [line.split("\t") for line in (ROOT / path).read_text().rstrip("\n").split("\n")[1:]]


def book1(path, enemy_rows, others):
    """A Broken Seal hack's list as (the message it stands in for, the new text) pairs, and how
    many rows were left out."""
    entries = []
    skipped = 0
    for number, _name, group, place, _old, new in listed(path):
        if group in GROUPS:
            entries.append(("%s + %d" % (GROUPS[group], int(place.split()[-1])), new))
        elif group == "enemy names" and int(place.split()[-1]) in enemy_rows:
            entries.append(("MsgEnemyName + %d" % enemy_rows[int(place.split()[-1])], new))
        elif int(number) in others:
            entries.append((others[int(number)], new))
        elif group == "dialogue":
            entries.append(("(const Uint8 *)%d" % (int(number) + BOOK1_MESSAGES_FROM), new))
        else:
            skipped += 1
    return entries, skipped


def main():
    star_rows = {int(a): int(b) for a, b in listed("docs/star/fallen-enemy-rows.tsv")}
    packs = []   # (name, Book 1's pairs, Book 2's (number, text) pairs)
    entries, skipped = book1("docs/reloaded/tbs-text-changes.tsv", RELOADED_ENEMY_ROWS,
                             RELOADED_OTHERS)
    print("Reloaded, Book 1: %d messages, %d of the list left out" % (len(entries), skipped))
    packs.append(("Reloaded", entries,
                  sorted((int(row[0]), row[5]) for row in listed("docs/reloaded/tla-text-changes.tsv"))))
    entries, skipped = book1("docs/star/fallen-text-changes.tsv", star_rows, FALLEN_OTHERS)
    print("Star, Book 1: %d messages, %d of the list left out" % (len(entries), skipped))
    packs.append(("Star", entries,
                  sorted((int(row[0]), row[5]) for row in listed("docs/star/risen-text-changes.tsv"))))
    for name, _one, two in packs:
        print("%s, Book 2: %d messages" % (name, len(two)))

    for path in sorted((ROOT / "games/book1/text").glob("*.po")):
        text = path.read_text()
        at = min(i for i in (text.find('msgctxt "Msg%sBook1Text"' % name) for name, _a, _b in packs)
                 if i != -1) if "Book1Text" in text else -1
        if at != -1:
            text = text[:at]
        text = text.rstrip("\n") + "\n"
        number = int(re.findall(r'msgid "(\d+)"', text)[-1])
        block = []
        for name, one, two in packs:
            for label, texts in (("Msg%sBook1Text" % name, [new for _key, new in one]),
                                 ("Msg%sBook2Text" % name, [new for _number, new in two])):
                for i, new in enumerate(texts):
                    number += 1
                    block.append('\nmsgctxt "%s"\nmsgid "%d"\nmsgstr "%s"\n'
                                 % (label if i == 0 else "message", number,
                                    new.replace('"', '\\"')))
        path.write_text(text + "".join(block))

    for name, one, two in packs:
        whose = ("Golden Sun Reloaded is Caledor's work" if name == "Reloaded"
                 else "Fallen Star and Risen Star are VanishMantle's work")
        out = ["// Generated by tools/gs-packs/reloaded_text.py from the lists in docs/: do not edit.",
               "// %s, included with their permission." % whose,
               "// The messages a Book 1 file reads in the pack's words with the pack on: each of the",
               "// build's messages named here is read as the message so many after Msg%sBook1Text." % name,
               "static const struct",
               "{",
               "    const Uint8 *message;",
               "    Uint16       text;",
               "} %sBook1Messages[%d] = {" % (name, len(one))]
        for i, (key, new) in enumerate(one):
            out.append("    { %s, %d }, // %s" % (key, i, new.replace("\\n", " ")[:60]))
        out.append("};")
        out += ["// Book 2's: The Lost Age's message of each number is read as the message so many after",
                "// Msg%sBook2Text. In the order of the numbers, for a search by halves." % name,
                "static const Uint16 %sBook2Messages[%d][2] = {" % (name, len(two))]
        for i, (number, new) in enumerate(two):
            out.append("    { %d, %d }, // %s" % (number, i, new.replace("\\n", " ")[:60]))
        out.append("};")
        (ROOT / "games/tla/src/book1" / ("%s_text.inc" % name.lower())).write_text("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
