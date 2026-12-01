#!/usr/bin/env python3
"""Folds the six per-language outputs of the Book 1 converters into one file.

The converters write Book 1 for one language at a time. Where their output
differs by language, the frozen tree holds one file with every language's
lines, each marked for its edition as the Alchemy project's own files are:

  *.tsv   the row's "edition" column (the build wraps it in .ifdef)
  *.s     .ifdef TLA_EDITION_XX ... .endif
  *.h     #ifdef TLA_EDITION_XX ... #endif

  merge_languages.py DIR FILE...

DIR holds a folder per language (en, de, es, fr, it, ja) with each FILE as
that language's converter wrote it; the merged FILE is written under
games/book1. Used once, to freeze games/book1.
"""
import difflib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LANGS = ["ja", "en", "de", "es", "fr", "it"]


def common(a, b):
    blocks = difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks()
    return [line for i, _, n in blocks for line in a[i:i + n]]


def segments(lines, anchors):
    """The lines before each anchor, and after the last: len(anchors) + 1 lists."""
    out, at = [], 0
    for anchor in anchors:
        end = lines.index(anchor, at)
        out.append(lines[at:end])
        at = end + 1
    out.append(lines[at:])
    return out


def merge(versions, mark):
    anchors = versions[LANGS[0]]
    for lang in LANGS[1:]:
        anchors = common(anchors, versions[lang])
    parts = {lang: segments(versions[lang], anchors) for lang in LANGS}
    out = []
    for k in range(len(anchors) + 1):
        for lang in LANGS:
            if parts[lang][k]:
                out += mark(lang, parts[lang][k])
        if k < len(anchors):
            out.append(anchors[k])
    return out


def main():
    source = Path(sys.argv[1])
    for name in sys.argv[2:]:
        versions = {lang: (source / lang / name).read_text().split("\n") for lang in LANGS}
        if name.endswith(".tsv"):
            column = versions["en"][0].split("\t").index("edition")

            def mark(lang, lines):
                rows = []
                for line in lines:
                    row = line.split("\t")
                    assert len(row) <= column or row[column] == "", (name, line)
                    rows.append("\t".join(row[:column] + [""] * (column - len(row)) + [lang]))
                return rows
        elif name.endswith(".s"):
            def mark(lang, lines):
                return [f"\t.ifdef TLA_EDITION_{lang.upper()}"] + lines + ["\t.endif"]
        else:
            def mark(lang, lines):
                return [f"#ifdef TLA_EDITION_{lang.upper()}"] + lines + ["#endif"]
        (ROOT / "games/book1" / name).write_text("\n".join(merge(versions, mark)))


if __name__ == "__main__":
    main()
