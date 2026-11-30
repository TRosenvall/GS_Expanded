# <img src="https://alchemy.pascalpixel.com/icon.svg" width="32" height="32" alt="The Alchemy Project"> The Alchemy project

The Alchemy project reconstructs the source code of both Golden Sun games on
Game Boy Advance for study and preservation. It is a 100% matching
decompilation.

Camelot Software Planning created these games between 2000 and 2003, and their
source code was never released. They are two connected role-playing games on one
custom engine, with pseudo-3D effects running on a 16.8 MHz handheld that has no
3D graphics chip. Their scale is enormous, a match for the JRPGs on home
consoles of the time.

Before these games, Camelot had made Shining Force III for the Sega Saturn, and
a lot of the code’s design seems to carry forward from SGL, Sega’s library for
the Saturn, rewritten for the Game Boy Advance. That makes them a brilliant case
study in how games were made at the time.

You can study how every scene, battle, and menu works, because everything is
kept as readable source:

- Code is in C (`.c`, `.h`), with a little assembly (`.s`).
- Sprites and tilesets are images (`.png`).
- Dialogue is in translation catalogs (`.po`).
- Maps are plain text tables (`.tsv`).
- Music is MIDI (`.mid`).
- Sound effects are WAV (`.wav`).

Alchemy is for reading and study. Nintendo re-released both games on Nintendo
Switch Online in 2024, and that is the way to play them.

## Documentation

[![Alchemy’s documentation on the field menus: Isaac opens the menu in Vale, above a diagram of what opens each menu, beside the guide’s sidebar](https://alchemy.pascalpixel.com/docs.png)](https://alchemy.pascalpixel.com)

How the games work is written down too: searchable guides, every town and
dungeon as a rendered map, and a cross-linked C reference, at
**[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com)**.

You can also browse the docs directly in this repository. Start at
[`games/README.md`](games/README.md).

## Build

The project covers both games in each of the six languages they were released
in:

| Edition  | Title                             | Language | Year |
| -------- | --------------------------------- | -------- | ---- |
| `tbs-ja` | 黄金の太陽 開かれし封印           | 日本語   | 2001 |
| `tbs-en` | Golden Sun                        | English  | 2001 |
| `tbs-de` | Golden Sun                        | Deutsch  | 2002 |
| `tbs-es` | Golden Sun                        | Español  | 2002 |
| `tbs-fr` | Golden Sun                        | Français | 2002 |
| `tbs-it` | Golden Sun                        | Italiano | 2002 |
| `tla-ja` | 黄金の太陽 失われし時代           | 日本語   | 2002 |
| `tla-en` | Golden Sun: The Lost Age          | English  | 2003 |
| `tla-de` | Golden Sun: Die vergessene Epoche | Deutsch  | 2003 |
| `tla-es` | Golden Sun: La Edad Perdida       | Español  | 2003 |
| `tla-fr` | Golden Sun: L’âge perdu           | Français | 2003 |
| `tla-it` | Golden Sun: L’era perduta         | Italiano | 2003 |

To build it, start with what your system needs:

**Linux** (Debian or Ubuntu; install the equivalent packages on other distros):

```bash
sudo apt install build-essential binutils-arm-none-eabi git libpng-dev
```

**macOS**, with [Homebrew](https://brew.sh):

```bash
xcode-select --install
brew install arm-none-eabi-binutils libpng
```

**Windows:** run `wsl --install` in PowerShell, restart, open **Ubuntu**, and
follow the Linux step inside it.

Then clone Alchemy and its compilers,
[alchemy-gcc](https://github.com/PascalPixel/alchemy-gcc), side by side, install
the compilers into Alchemy (once), and build:

```bash
git clone https://github.com/PascalPixel/alchemy
git clone https://github.com/PascalPixel/alchemy-gcc
make -C alchemy-gcc install
cd alchemy
make
```

- `make -C alchemy-gcc install` builds the compilers, the assembler and libgcc,
  and copies them into `alchemy/tools/alchemy-gcc/`, as pret installs agbcc.
- `make` builds all twelve editions into `out/<edition>/<edition>.gba` and
  checks each ROM against `rom.sha1`.
- `make tbs-en` or `make tla-en` builds one edition (`tbs` or `tla`, followed by
  `ja`, `en`, `de`, `es`, `fr`, or `it`). Run `make compare-tbs-en` to verify
  its SHA-1 checksum at the same time.
- `make test` runs the host tool unit tests and naming checks (`ags-check`). Run
  `make help` to see every target.

## Contributing

Issues and pull requests are welcome. If something is wrong, poorly named, or
hard to follow, say so. [CONTRIBUTING.md](CONTRIBUTING.md) lists the ways to
help and the checks a change has to pass.

## Acknowledgements

_Golden Sun_, its characters, music, art, and original code were made by Camelot
Software Planning and published by Nintendo. Alchemy is an unofficial fan
project; neither company is involved with it or endorses it.

Alchemy builds on the following public work and references:

- [pret](https://github.com/pret), whose decompilations set the standard, and
  whose [agbcc](https://github.com/pret/agbcc) builds the games’ sound and save
  code.
- [GBATEK](https://problemkaputt.de/gbatek.htm), nocash’s hardware reference,
  for GBA hardware names and ARM7TDMI timings.
- [SGL](https://www.infochunk.com/saturn/segahtml_en/sgl/sglr/), Sega’s library
  for the Saturn, whose names and layout the code follows.
- Tarpman, Karathan, and Coaltergeist, for earlier public work identifying the
  GCC 2.96 compiler snapshot and `-fcall-used-r4`.
- [simonlindholm](https://github.com/simonlindholm), for
  [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), used to
  find matching code.
- Telago, whose GameFAQs walkthroughs of
  [The Broken Seal](https://gamefaqs.gamespot.com/gba/468548-golden-sun/faqs/39216)
  and
  [The Lost Age](https://gamefaqs.gamespot.com/gba/561356-golden-sun-the-lost-age/faqs/44287)
  gave many places their names.
