# Golden Sun: Expanded

Golden Sun: Expanded puts both Game Boy Advance Golden Sun games in one ROM. Golden Sun: The Broken
Seal ("Book 1") runs on The Lost Age's engine, and a finished Book 1 file carries on into Golden
Sun: The Lost Age ("Book 2") without a password or a link cable.

It is built on [the Alchemy project](https://github.com/pascalpixel/alchemy), Pascal Pixel's
reconstruction of both games' source code, and would not exist without it. This repository is a
fork of Alchemy with the expanded build added; see [How this relates to Alchemy](#how-this-relates-to-alchemy).

> Both games remain commercially available. This project is unofficial, holds no ROM, and is not a
> substitute for either game.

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
- **Six languages.** English, German, Spanish, French, Italian and Japanese, as the original games
  had.
- **Still a Game Boy Advance game.** The ROM runs on real hardware and any accurate emulator. It
  uses no emulator-only features.

## Status

- Book 1 is playable in English from the opening to the Fusion Dragon and the hand-off.
- The other five languages build and show their own text. They have been checked at the File Screen
  and Book 1's opening, not played through. The build's own lines (menus, notes, credits) were
  translated by the build's author and have not been reviewed by native speakers.
- There is no patch file for players yet. For now the only way to get the game is to build it.

What is unfinished or unchecked is listed in [docs/book1/GAPS.md](docs/book1/GAPS.md). Ideas that
would depart from the original games are in [docs/ideas/](docs/ideas/README.md). The history
is in [CHANGELOG.md](CHANGELOG.md).

## Build

You need a Unix shell, the ARM binutils and libpng.

**macOS**, with [Homebrew](https://brew.sh):

```bash
xcode-select --install
brew install arm-none-eabi-binutils libpng
```

**Linux** (Debian or Ubuntu):

```bash
sudo apt install build-essential binutils-arm-none-eabi git libpng-dev
```

**Windows:** install WSL (`wsl --install` in PowerShell), then follow the Linux step inside Ubuntu.

The compilers come from a separate repository,
[alchemy-gcc](https://github.com/PascalPixel/alchemy-gcc), cloned beside this one and installed
into it once:

```bash
git clone https://github.com/TRosenvall/GS_Expanded
git clone https://github.com/PascalPixel/alchemy-gcc
make -C alchemy-gcc install ALCHEMY=../GS_Expanded
cd GS_Expanded
make gs-en
```

The ROM is written to `out/gs-en/gs-en.gba` (32 MB). The other languages are `make gs-de`, `gs-es`,
`gs-fr`, `gs-it` and `gs-ja`.

`make gs-en GS_PLAYTEST=1` adds two playtest aids: a chest in Sol Sanctum holds overpowered gloves,
and Isaac starts with Grand Gaia.

To check that the expanded build has not disturbed the original game:

```bash
make compare-tla-en
```

It should end with `out/tla-en/tla-en.gba: OK`.

## Where things are

| Path | What it holds |
| --- | --- |
| `games/tla/` | The Lost Age's source, which is the engine for both books. Every change the expanded build makes to it is under `#if GS_EXPANDED` (C and the linker script) or `.ifdef GS_EXPANDED` (assembly). |
| `games/book1/` | Book 1: The Broken Seal's scenes, maps, tilesets, World Map, text, sprites and music, converted to run on The Lost Age's engine. |
| `games/tla/src/book1/`, `games/tla/include/book1/` | Hand-written Book 1 code, its tables, and the header that lets The Broken Seal's scene code compile against The Lost Age's engine. |
| `games/tbs/` | The Broken Seal's original source, as Alchemy has it. The expanded build does not use it; see [games/tbs/README.md](games/tbs/README.md). |
| `tools/gs-book1/` | The converters that first produced `games/book1/` from `games/tbs/`. Kept for reference. |
| `tools/gs-shot/` | A headless tester that runs a ROM, presses buttons and saves screenshots. |
| `docs/book1/` | What is unfinished or unchecked in the expanded build ([GAPS.md](docs/book1/GAPS.md)). |
| `docs/ideas/` | Everything proposed but not started, from small changes to the camp system. |
| `docs/tbs/`, `docs/tla/`, `games/README.md` | Alchemy's own documentation of the two games' code, unchanged. |

A file's book is one byte in its save (`MainRoutineStateWork.book`). Code that differs between the
books tests it.

## How this relates to Alchemy

Alchemy reconstructs the two games exactly: each of the twelve retail editions builds to a binary
identical to its cartridge. This fork keeps that. The twelve editions still build byte for byte
here, and that is the check that the expanded build's changes stay behind their switch.

What this fork adds is one more build, `make gs-<language>`, and the Book 1 layer it needs. Alchemy's
method, findings and code conventions are described in
[its own CONTRIBUTING.md](https://github.com/pascalpixel/alchemy/blob/main/CONTRIBUTING.md) and at
[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com). For working on this fork, see
[CONTRIBUTING.md](CONTRIBUTING.md).

## ROMs and copyright

This repository holds no ROM, and none should be added to it. Built `.gba` files are ignored by
git. _Golden Sun_, its characters, music, art and original code are the work of Camelot Software
Planning and were published by Nintendo. Neither company is involved in this project or endorses
it. Please do not share built ROMs.

## Credits

- **Decompilation:** Pascal Pixel, and the Alchemy project's own acknowledgements: pret, GBATEK,
  decomp-permuter, Telago's walkthroughs, and the Golden Sun community's earlier research.
- **Design and direction, playtesting:** Tarosie
- **Playtesting:** NeoRhaek, MrEmptySet, Xeyzov_Qayly, PyroBob, IcyFire90, cdubb_2
- **Programming:** Claude
