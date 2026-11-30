# 🌋 The Alchemy Project

The Alchemy Project reconstructs the complete source code of both Game Boy
Advance Golden Sun games: ☀️ Golden Sun: The Broken Seal (`tbs`) and ⚓️ Golden
Sun: The Lost Age (`tla`). Every edition across all six retail languages (`ja`,
`en`, `de`, `es`, `fr`, and `it`) compiles byte-for-byte into the original
cartridge from readable C, assembly, and editable assets.

Sprites and tilesets live as indexed PNGs. Dialogue lives in `.po` catalogs.
Maps live as plain text `.tsv` tables, and music and sound effects live as MIDI
and WAV files. You can read how every scene, battle, and menu works and verify
the reconstructed source directly against all twelve original cartridges.

## Documentation

[![Alchemy's documentation on the interface: Isaac talks to Garet's sister in Vale, beside the guide's sidebar](https://alchemy.pascalpixel.com/docs.png)](https://alchemy.pascalpixel.com)

Read the searchable documentation, rendered town and dungeon maps, and
cross-linked C reference at
**[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com)**.

You can also browse the docs directly in this repository. Start at
[`games/README.md`](games/README.md) (the site's homepage), jump straight into
[`games/tbs/`](games/tbs/README.md) or [`games/tla/`](games/tla/README.md), or
read the architecture guides under [`docs/`](docs).

## Build

**macOS**, with [Homebrew](https://brew.sh):

```bash
xcode-select --install
brew install arm-none-eabi-binutils libpng
```

**Linux** (Debian or Ubuntu; install the equivalent packages on other distros):

```bash
sudo apt install build-essential binutils-arm-none-eabi git libpng-dev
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

## Repository layout

| Path                                      | Contents                                                                                                                                              |
| ----------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| [`games/README.md`](games/README.md)      | Documentation homepage and entry point for [alchemy.pascalpixel.com](https://alchemy.pascalpixel.com)                                                 |
| [`games/tbs/`](games/tbs/README.md)       | ☀️ **The Broken Seal:** source code, maps, sprites, audio, text, and build rules                                                                      |
| [`games/tla/`](games/tla/README.md)       | ⚓️ **The Lost Age:** source code, maps, sprites, audio, text, and build rules                                                                         |
| [`games/common/`](games/common/README.md) | Reconstructed flash and MusicPlayer2000 (`m4a`) routines matching the libraries linked into both cartridges ([SDK notes](games/common/sdk/README.md)) |
| `docs/tbs/`, `docs/tla/`                  | Architecture guides, retail debug references, and glossaries for each game                                                                            |
| `tools/`                                  | Host asset compilers and checkers (`ags-graphics`, `ags-audio`, `ags-music`, `ags-text`, `ags-overlays`, `ags-check`, etc.)                           |

## Contributing

Issues and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for
matching guidelines, naming conventions, `BUGFIX` and `UBFIX` markers, and the
`ags-check` verification standard.

## Acknowledgements

_Golden Sun_, its characters, music, art, and original code were made by Camelot
Software Planning and published by Nintendo. Alchemy is an unofficial fan
project; neither company is involved with it or endorses it.

Alchemy builds on the following public work and references:

- [pret](https://github.com/pret), whose decompilations set the standard, and
  whose [agbcc](https://github.com/pret/agbcc) builds the games' sound and save
  code.
- [GBATEK](https://problemkaputt.de/gbatek.htm), nocash's hardware reference,
  for GBA hardware names and ARM7TDMI timings.
- [SGL](https://www.infochunk.com/saturn/segahtml_en/sgl/sglr/), Sega's engine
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
