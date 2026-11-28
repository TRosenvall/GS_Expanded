# 🌋 The Alchemy Project

The Alchemy Project reconstructs the complete source code of both Game Boy
Advance Golden Sun games — ☀️ The Broken Seal (`tbs`) and ⚓️ The Lost Age
(`tla`) — across all six retail languages (`ja`, `en`, `de`, `es`, `fr`, `it`).

It is a **100% matching decompilation**: readable C, assembly, indexed PNGs, WAV
samples, MIDI songs, `.po` text catalogs, and `.tsv` tables that build all
twelve original ROMs byte for byte.

## Documentation

[![Alchemy's documentation on the interface: Isaac talks to Garet's sister in Vale, beside the guide's sidebar](https://alchemy.pascalpixel.com/docs.png)](https://alchemy.pascalpixel.com)

- **Read online:** [alchemy.pascalpixel.com](https://alchemy.pascalpixel.com)
  builds a searchable documentation site from these markdown files and C source
  comments, paired with gameplay recordings,
  [Places](https://alchemy.pascalpixel.com/tbs/places), and
  [Unused](https://alchemy.pascalpixel.com/tbs/unused).
- **Read in this repository:** Start at [`games/README.md`](games/README.md).
  Each division's overview lives in [`docs/`](docs) (`docs/tbs/` and
  `docs/tla/`), and each source folder under `games/` has a `README.md` mapping
  the code inside it.

## Build

**macOS**, with [Homebrew](https://brew.sh):

```bash
xcode-select --install
brew install arm-none-eabi-binutils libpng
```

**Linux** (Debian/Ubuntu; install equivalent packages on other distributions):

```bash
sudo apt install build-essential binutils-arm-none-eabi git libpng-dev
```

**Windows:** run `wsl --install` in PowerShell, restart, open **Ubuntu**, and
follow the Linux step inside WSL.

Clone with submodules and build:

```bash
git clone --recurse-submodules https://github.com/PascalPixel/alchemy
cd alchemy
make
```

`make` bootstraps the pinned historical compilers (once, on the first run),
builds all twelve editions, and verifies every ROM against its original SHA-1
hash in [`rom.sha1`](rom.sha1). To build a single edition, pass `<game>-<lang>`,
e.g. `make tbs-en` or `make compare-tla-ja`. Run `make help` for all targets.

## Contributing

Issues and pull requests are welcome. See [`CONTRIBUTING.md`](CONTRIBUTING.md)
for clean-room rules, coding conventions, finding fake matches or `XXX:` open
questions, and running the full verification suite.

## Acknowledgements

_Golden Sun_, its characters, music, art, and original code were made by Camelot
Software Planning and published by Nintendo. Alchemy is an unofficial fan
preservation project, and neither company is involved with or endorses it.

Thank you to:

- [pret](https://github.com/pret), whose decompilations set the standard, and
  whose [agbcc](https://github.com/pret/agbcc) compiles the SDK sound and flash
  libraries.
- [Coaltergeist](https://github.com/Coaltergeist),
  [Karathan](https://github.com/SBird1337), and
  [Tarpman](https://github.com/tarpman), whose earlier public work identified
  the compiler and flags behind _The Broken Seal_.
- [simonlindholm](https://github.com/simonlindholm), for
  [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), used to
  find matching codegen.
- [GBATEK](https://problemkaputt.de/gbatek.htm), nocash's hardware reference,
  for GBA hardware terminology.
- [SGL](https://www.infochunk.com/saturn/segahtml_en/sgl/sglr/), Sega's Saturn
  library, whose naming and design Camelot's system library follows.
- Telago, whose GameFAQs walkthroughs of
  [The Broken Seal](https://gamefaqs.gamespot.com/gba/468548-golden-sun/faqs/39216)
  and
  [The Lost Age](https://gamefaqs.gamespot.com/gba/561356-golden-sun-the-lost-age/faqs/44287)
  informed many place names.
- Everyone at [r/GoldenSun](https://www.reddit.com/r/GoldenSun/) who cheered
  Alchemy on and builds with it.
