#!/usr/bin/env python3
"""Book 1's text for the expanded build.

Writes one catalogue, The Lost Age's messages followed by The Broken Seal's,
and the header Book 1's code names its messages by.

  merge_text.py LANG

  games/book1/text/LANG.po           the catalogue the expanded build encodes
  games/book1/include/b1_msg_ids.h   The Broken Seal's message names

The Broken Seal's messages keep their order, so a line still follows the one
before it (MsgValeWake + 1). Each is renamed MsgB1..., since the two games
share names (MsgValeWake is MsgB1ValeWake). Book 1's code writes the names as The Broken Seal does, as
values:

  * a name only The Broken Seal has is its own message, MsgB1...;
  * a name both games have is The Lost Age's message, since those are the
    bases of the tables Book 1 shares (MsgItemName + an item).
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENTRY = re.compile(r'msgctxt "(\w+)"\nmsgid "(\d+)"\n')


# Messages neither game has.
# The playtest build's number, shown on the File Screen under Credits, Golden
# Sun: Expanded, so that the build on a phone can be told from the last one.
# Raised by one in tools/gs-book1/playtest.txt before each playtest is cut.
PLAYTEST = (Path(__file__).resolve().parent / "playtest.txt").read_text().strip()

EXTRA = [
    # After "Save your adventure?" at the end of Book 1, in place of "You
    # cannot resume your adventure with this data.": the file goes on.
    ("MsgGsBook1SaveLeadsToBook2",
     'msgstr ""\n"Continue from this data\\n"\n"to begin The Lost Age.{page_break}"'),
    # Extras' last row, the expanded build's own page (MsgGsExpandedCredits,
    # below): the playtest's number, then the names of those who made it.
    # Battle, when the file chosen is the other book's.
    ("MsgGsArenaNeedsBook1File",
     'msgstr ""\n"Only a Book 1 file can enter\\n"\n"Book 1\'s arena for now.{page_break}"'),
    ("MsgGsArenaNeedsBook2File",
     'msgstr ""\n"This file has not reached\\n"\n"The Lost Age.{page_break}"'),
    # Battle, when the file chosen has no Djinni: both games keep such a file
    # out of Battle.
    ("MsgGsArenaNeedsDjinni",
     'msgstr ""\n"Battle is not open to this\\n"\n"file yet. It has no Djinn.{page_break}"'),
    # Code, the File Screen's option in Update's place.
    ("MsgGsCodeFinishBook1",
     'msgstr ""\n"Finish Book 1 to get\\n"\n"this file\'s code.{page_break}"'),
    ("MsgGsCodeNone",
     'msgstr ""\n"This file began on default\\n"\n"data. It has no code.{page_break}"'),
    ("MsgGsCodeBook1Enters",
     'msgstr ""\n"A code is entered in\\n"\n"The Lost Age.{page_break}"'),
    ("MsgGsCodeAfterReunion",
     'msgstr ""\n"A code can no longer be\\n"\n"entered for this file.{page_break}"'),
    ("MsgGsExpandedCredits",
     'msgstr ""\n"Golden Sun: Expanded\\n"\n"Playtest %s{page_break}"\n'
     '"Decompilation\\n"\n"Pascal Pixel{page_break}"\n'
     '"Design and direction\\n"\n"Playtesting\\n"\n"Tarosie{page_break}"\n'
     '"Programming\\n"\n"Claude{page_break}"' % PLAYTEST),
]


def entries(path):
    """A catalogue's header and its messages as (name, id, text) in order."""
    text = path.read_text()
    first = ENTRY.search(text).start()
    found = list(ENTRY.finditer(text))
    rows = []
    for i, m in enumerate(found):
        end = found[i + 1].start() if i + 1 < len(found) else len(text)
        rows.append((m.group(1), int(m.group(2)), text[m.end():end].rstrip("\n")))
    return text[:first], rows


def main():
    lang = sys.argv[1]
    header, tla = entries(ROOT / f"games/tla/text/{lang}.po")
    _, tbs = entries(ROOT / f"games/tbs/text/{lang}.po")
    assert [row[1] for row in tla] == list(range(len(tla)))
    assert [row[1] for row in tbs] == list(range(len(tbs)))
    shared = {row[0] for row in tla}

    # The File Screen's Credits icon is The Lost Age's unused Send icon, so
    # its label is the Send command's name (MsgCommandName + 30).
    credits = next(row[1] for row in tla if row[0] == "MsgCommandName") + 30
    out = [header.rstrip("\n"), ""]
    for name, number, text in tla:
        if number == credits:
            text = 'msgstr "Extras"'
        # Update, the icon after it, is the expanded build's Code.
        if number == credits + 1:
            text = 'msgstr "Code"'
        out += [f'msgctxt "{name}"', f'msgid "{number:05d}"', text, ""]
    for name, number, text in tbs:
        if name != "message":
            name = "MsgB1" + name[3:]
        # The Broken Seal's dash is a message code The Lost Age's engine no
        # longer draws (its code 24). Written out as The Broken Seal draws it:
        # in English the font's code 143, a line that runs into a hyphen, which
        # The Lost Age's font kept; in German, Spanish, French and Italian a
        # hyphen between spaces. The Japanese decoders keep the code, in both
        # games.
        if lang == "en":
            text = text.replace("{em_dash}", "\u008f-")
        elif lang != "ja":
            text = text.replace("{em_dash}", " - ")
        out += [f'msgctxt "{name}"', f'msgid "{number + len(tla):05d}"', text, ""]
    # The expanded build's own messages, after both games': numbered on from
    # The Broken Seal's last, in English in every language for now.
    for offset, (name, text) in enumerate(EXTRA):
        out += [f'msgctxt "{name}"', f'msgid "{len(tla) + len(tbs) + offset:05d}"', text, ""]
    write(ROOT / f"games/book1/text/{lang}.po", "\n".join(out))

    lines = [
        "/* The Broken Seal's message names for Book 1's code, written by",
        " * tools/gs-book1/merge_text.py: do not edit. */",
        "#ifndef BOOK1_MSG_IDS_H",
        "#define BOOK1_MSG_IDS_H",
        '#include "text/msg_ids.h"',
    ]
    for name, _, _ in tbs:
        if name == "message":
            continue
        if name in shared:
            lines.append(f"#define {name} ((s32){name})")
        else:
            lines.append(f"#define {name} ((s32)MsgB1{name[3:]})")
            lines.append(f"#define TEXT_MESSAGE_NUMBER_{name} "
                         f"TEXT_MESSAGE_NUMBER_MsgB1{name[3:]}")
    lines += ["#endif", ""]
    write(ROOT / "games/book1/include/b1_msg_ids.h", "\n".join(lines))


def write(path, text):
    """Leaves an unchanged file alone, so nothing rebuilds for it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


if __name__ == "__main__":
    main()
