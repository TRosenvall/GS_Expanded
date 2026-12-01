#!/usr/bin/env python3
"""Writes the playtest's number into the build's credits page in each language.

  set_playtest.py NUMBER

The number is shown in Extras, under "Golden Sun: Expanded", so that a build
can be told from the last one. It is the last word of the second line of
MsgGsExpandedCredits in games/book1/text/LANG.po; tools/gs-book1/playtest.txt
keeps it too.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main():
    number = str(int(sys.argv[1]))
    for path in sorted((ROOT / "games/book1/text").glob("*.po")):
        text = path.read_text()
        at = text.index('msgctxt "MsgGsExpandedCredits"')
        head, tail = text[:at], text[at:]
        tail, count = re.subn(r'(\n"[^"\n]*?)\d+(\{page_break\}")', r"\g<1>" + number + r"\2",
                              tail, count=1)
        if count != 1:
            raise SystemExit(f"{path}: no playtest number found")
        path.write_text(head + tail)
    (ROOT / "tools/gs-book1/playtest.txt").write_text(number + "\n")


if __name__ == "__main__":
    main()
