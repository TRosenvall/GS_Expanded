# 🌋 The Alchemy Project

The Alchemy Project reconstructs the complete source code of both Game Boy
Advance Golden Sun games — ☀️ The Broken Seal (`tbs`) and ⚓️ The Lost Age
(`tla`) — across all six retail languages (`ja`, `en`, `de`, `es`, `fr`, `it`).
Every ROM builds byte-for-byte identical to the original cartridge from clean C,
assembly, and editable assets (PNG, WAV, MIDI, `.po`, `.tsv`).

## Documentation

[![Alchemy's documentation on the interface: Isaac talks to Garet's sister in Vale, beside the guide's sidebar](https://alchemy.pascalpixel.com/docs.png)](https://alchemy.pascalpixel.com)

Read the searchable documentation, rendered town/dungeon maps, and cross-linked
C reference at **[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com)**.

You can also browse the docs directly in this repository: start at
[`games/README.md`](games/README.md) (the site's homepage), jump into
[`games/tbs/`](games/tbs/README.md) or [`games/tla/`](games/tla/README.md), or
read the conceptual division guides under [`docs/`](docs).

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

Then clone (including the `alchemy-gcc` compiler submodule) and build:

```bash
git clone --recurse-submodules https://github.com/PascalPixel/alchemy
cd alchemy
make
```

- `make` builds the pinned compilers once (into `tools/out/compilers/`), builds
  all twelve editions into `out/<edition>/<edition>.gba`, and verifies each
  against `rom.sha1`.
- `make tbs-en` / `make tla-en` builds one edition (`tbs` or `tla`, then `ja`,
  `en`, `de`, `es`, `fr`, or `it`); `make compare-tbs-en` also verifies its
  SHA-1 checksum.
- `make test` runs the host tool unit tests and naming checks (`ags-check`).
  `make help` lists all targets.

## Repository layout

| Path                                      | Contents                                                                                                                    |
| ----------------------------------------- | --------------------------------------------------------------------------------------------------------------------------- |
| [`games/README.md`](games/README.md)      | Documentation homepage (entry point for [alchemy.pascalpixel.com](https://alchemy.pascalpixel.com))                         |
| [`games/tbs/`](games/tbs/README.md)       | ☀️ **The Broken Seal** — source, maps, sprites, audio, text, and build rules                                                |
| [`games/tla/`](games/tla/README.md)       | ⚓️ **The Lost Age** — source, maps, sprites, audio, text, and build rules                                                   |
| [`games/common/`](games/common/README.md) | Nintendo GBA SDK flash and MusicPlayer2000 (`m4a`) sound libraries ([SDK notes](games/common/sdk/README.md))                |
| `docs/tbs/`, `docs/tla/`                  | Conceptual architecture guides, modding cookbooks, and glossaries for each game                                             |
| `tools/`                                  | Host asset compilers and checkers (`ags-graphics`, `ags-audio`, `ags-music`, `ags-text`, `ags-overlays`, `ags-check`, etc.) |

## Contributing

Issues and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for
matching guidelines, naming conventions, `BUGFIX`/`UBFIX` markers, and the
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
