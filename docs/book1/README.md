# Golden Sun: Expanded

Golden Sun: Expanded puts both Game Boy Advance Golden Sun games in one ROM. Golden Sun: The Broken
Seal ("Book 1") runs on The Lost Age's engine, and a finished Book 1 file carries on into The Lost
Age ("Book 2") without a password or a link cable.

It is built on [the Alchemy Project](https://github.com/pascalpixel/alchemy), Pascal Pixel's
reconstruction of both games' source code. The original editions still build byte for byte from the
same tree; everything the hack changes sits behind one switch.

This is a playtest build. Book 1 has been played from start to finish once. Book 2 has been played
far less on this build. See [Status](#status).

## What it does

- **One file, two books.** New Game asks which book to start in. A Book 1 file becomes a Book 2 file
  when Book 1 ends, and only moves forward. A file started in Book 2 plays as The Lost Age always
  has.
- **Book 1 keeps its balance.** Characters, classes, enemies, formations, encounters and shop stock
  are The Broken Seal's own. Where The Lost Age changed an enemy, Book 1 has its own row.
- **The hand-off is built in.** Book 1 ends with its save prompt and goes straight into The Lost
  Age's opening. Levels, items, Djinn and names carry over as they would by link cable.
- **Names.** A Book 1 start names Isaac, then Felix. Pressing Select three times on the name screen
  lets you name everyone, in either book.
- **File Screen.** Each file shows a "B1" or "B2" badge. Two new icons sit on the icon row:
  - **Extras:** The Broken Seal's credits, The Lost Age's prologue, The Lost Age's credits, and this
    build's own credits.
  - **Code:** shows a file's Golden Sun code, or takes one for a Book 2 start.
- **Battle.** Choose a file, then a book. A Book 2 file can enter Book 1's arena with Isaac, Garet,
  Ivan and Mia as that file holds them. A file with no Djinn is told why it cannot enter.
- **Still a Game Boy Advance game.** The ROM runs on real hardware and any accurate emulator. It
  uses no emulator-only features.

## Status

- Book 1 is playable from the opening to the Fusion Dragon and the hand-off.
- All six languages build (`make gs-de`, `gs-es`, `gs-fr`, `gs-it`, `gs-ja`). Only English has been
  played through; the others have been checked at the File Screen and Book 1's opening.
- The patch file for players is not built yet. For now the only way to get the game is to build it.
- Playtest aids are off by default. `make gs-en GS_PLAYTEST=1` puts them in: a chest in Sol Sanctum
  holds overpowered gloves, and Isaac starts with Grand Gaia
  ([`playtest.h`](../../games/tla/include/book1/playtest.h)).

What is unfinished or unchecked is listed in [GAPS.md](GAPS.md). Ideas that would depart from the
original games are in [IDEAS.md](IDEAS.md). The history is in [CHANGELOG.md](CHANGELOG.md).

## Build

Set up the tools and compilers as [CONTRIBUTING.md](../../CONTRIBUTING.md) describes under
Building (the compilers come from the separate `alchemy-gcc` repository), then:

```bash
make gs-en
```

The ROM is written to `out/gs-en/gs-en.gba` (32 MB). The first build takes a while, because it
converts The Broken Seal's scenes, maps, text and sprites into `games/book1/` (generated, not
checked in).

To check that the hack has not disturbed the original game:

```bash
make compare-tla-en
```

It should end with `out/tla-en/tla-en.gba: OK`.

## How it is put together

- Every change to The Lost Age's code is under `#if GS_EXPANDED` in C and the linker script, and
  `.ifdef GS_EXPANDED` in assembly.
- A file's book is one byte in the save (`MainRoutineStateWork.book`). Code that differs between the
  books tests it.
- [`tools/gs-book1/`](../../tools/gs-book1) generates Book 1's side of the build from `games/tbs`:
  scenes, maps, tilesets, the World Map, text, sprites, music and id headers.
- [`games/tla/src/book1/`](../../games/tla/src/book1) and
  [`games/tla/include/book1/`](../../games/tla/include/book1) hold the hand-written Book 1 code and
  tables.
- [`tools/gs-shot/`](../../tools/gs-shot) is a headless tester that runs a ROM, presses buttons and
  saves screenshots.

## ROMs and copyright

This repository holds no ROM, and none should be added to it. Built `.gba` files are ignored by
git. Golden Sun and Golden Sun: The Lost Age belong to Nintendo and Camelot. Please do not share
built ROMs.

## Credits

- **Decompilation:** Pascal Pixel
- **Design and direction, playtesting:** Tarosie
- **Programming:** Claude
