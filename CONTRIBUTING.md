# Contributing

Issues and pull requests are welcome. If something is wrong, poorly named, or
hard to follow, [open an issue](https://github.com/PascalPixel/alchemy/issues);
if you know the fix, send a PR.

Ways you can help:

- [Solve a fake match](#solving-a-fake-match)
- [Write the C for code still in assembly](#assembly-or-c)
- [Give something a better name](#names)
- [Make code easier to read](#code)
- [Write or fix a comment](#layout-and-comments), or answer an `XXX:` open
  question
- [Improve the documentation](#documentation)
- [Fix an image, table, or build tool](#pictures-sound-text-and-tables)

## What to work from

Work from your own retail ROMs, this repository, and public technical references
(such as GBATEK and SGL's manual). Never commit, attach, or distribute any ROM,
original or modified.

## Verification before opening a PR

Set up the build as described in [`README.md`](README.md#build), then run:

```bash
make             # build all 12 editions and verify every SHA-1 against rom.sha1
make test        # run build-tool tests, clang-format-20 checks, and ags-check
```

`make` must report `OK` for all twelve ROMs, and `make test` must pass with zero
violations. CI runs both (plus `make modern`) on every push and pull request.

Additional helpful targets:

```bash
make compare-tla-de   # build and verify one edition: {tbs,tla}-{ja,en,de,es,fr,it}
make modern           # compile all 12 editions' C through GCC 13.2.1 (arm-none-eabi-gcc)
make test-linking     # insert dummy scene/map/resource rows to verify symbol-based linking
make help             # list all targets
```

If incremental builds behave strangely after switching branches or renaming
files, delete `out/*/deps.mk` and `out/*/objects.mk` and rebuild.

## Code

The game source is C89 with 2000-era GNU extensions, styled after
[SGL](https://www.infochunk.com/saturn/segahtml_en/sgl/sglr/), Sega's Saturn
library on which Camelot modeled its system library.

- Access structured data through structs and enums, and replace magic numbers
  with named constants once understood.
- Use decimal for ordinary numbers; use hex where a programmer of the period
  naturally would (bitmasks, hardware addresses, register bits, flags).
- Use SGL types and macros: `Uint8`–`Sint32`, `Bool` (`TRUE`/`FALSE`),
  `ON`/`OFF`, `OK`/`NG`, fixed-point `toFIXED(0.3)`, angles `DEGtoANG(45)`.
  Plain pixel coordinates are plain integers.
- Guard behavioral differences between editions with descriptive feature macros
  in `games/<game>/include/edition.h` (e.g., `LUCKY_DICE_HELP_AFTER_LOSS`),
  queried with `#if FEATURE` or `WHEN(FEATURE, on, off)`. Language-specific text
  and layout use `JAPANESE_OR(ja, others)`, `<LANGUAGE>_OR`, or
  `BY_LANGUAGE(ja, en, de, es, fr, it)`.

## Names

Functions start with a two-letter subsystem prefix followed by `PascalCase`
words (`fdActorGetById`, `btEffectRunCastingImpact`):

| Prefix | Subsystem                                                      |
| ------ | -------------------------------------------------------------- |
| `sy`   | System library and sound (`system/`, `sound/`)                 |
| `bt`   | Battle engine and battle effects (`battle/`, `battle_effect/`) |
| `fd`   | Field engine (`field/`)                                        |
| `mn`   | Menus, windows and shops (`window/`, `menu/`, `shop/`)         |
| `gm`   | Game data and rules (`game/`)                                  |
| `sc`   | Scene scripts (`scene/`)                                       |
| `db`   | Debug scenes (`debug/`)                                        |

Where SGL defines the same routine, the system library uses SGL's name with `sy`
in place of `sl` (`sySetEvent`, `sySynch`, `syRotX`; see
[`games/tbs/src/system/README.md`](games/tbs/src/system/README.md#sgl-lineage-and-call-reference)).

- **Globals & tables:** `PascalCase` (`TickCount`, `Formations`)
- **Types (`struct`/`enum`/`typedef`):** `UPPER_SNAKE_CASE` (`ACTOR`, `UNIT`)
- **Fields & locals:** `camelCase`
- **Constants & macros:** `UPPER_SNAKE_CASE`
- **Spelling:** Write words out in full, except standard C abbreviations (`ptr`,
  `buf`, `src`, `dest`, `len`, `str`, `msg`, `init`, `min`, `max`, `num`, `tmp`,
  `err`, `ctx`, `args`, `info`, `pos`, `prev`, `addr`, `param`, `config`, plus
  `i`/`j`/`k` loop counters).
- **Terminology:** Prefer _Golden Sun_'s English text first, then standard GBA
  terms, then plain English — one word per concept. The glossaries in
  [`docs/tbs/glossary.md`](docs/tbs/glossary.md) and
  [`docs/tla/glossary.md`](docs/tla/glossary.md) hold the settled terms (for
  example, a **tick** is one game-loop step; a **frame** is one hardware screen
  refresh).

## Layout and comments

Formatting uses **clang-format 20** with [`.clang-format`](.clang-format):
4-space indentation, Allman braces, and aligned declarations, assignments,
macros, and trailing comments. `make test` enforces formatting.

Write comments with `//` explaining _what the code does for the game_, wrapped
to 100 columns. Reserve `/* ... */` for comments inside multi-line macros or
inline with code. Standard annotations:

| Marker                 | Meaning                                                            |
| ---------------------- | ------------------------------------------------------------------ |
| `/* BUG: */`, `BUGFIX` | Preserved retail bug with an opt-in fix behind a `FIX_` flag       |
| `/* UB: */`, `UBFIX`   | Preserved C undefined behavior with a clean version behind `UBFIX` |
| `/* DEAD: */`          | Code kept for ROM matching that cannot affect runtime output       |
| `Unused:`, `UNUSED`    | Code or data nothing in the game reaches                           |
| `XXX:`                 | Open question describing what needs investigation                  |

Answering an `XXX:` is a great first contribution: `grep -rn "XXX:" games`.

## Solving a fake match

A fake match is C shaped awkwardly to force the historical compiler to emit
matching machine code. Each is annotated with the clean intent:

```c
/* FAKEMATCH(temporary): the bits held in a local; as *flags |= bits. */
```

Find them with `grep -rn "FAKEMATCH(" games`. To solve one, write the clean form
and test with `make compare-tla-en` (or the relevant edition). If it matches,
remove the comment and verify all 12 editions with `make`. If not, experiment
with declaration order, local types, or inverted branches — never trade a mild
fake match (`dead`) for a severe one (`signature` or `volatile`).

Assembly is in `.s` files, or inline in the system library function that does
the work, in the header that declares it (`syDMAXCopy`, `syUnitMatrix`,
`syMulFXArm`, `BiosStop`), as SGL's headers have it. The asm that is there only
to steer the compiler, a local pinned to a register or a statement that emits
nothing, is a fake match: the `ASM_` macros in `include/system/asm.h`.

## Assembly or C

Code is assembly only when an instruction in it is one that no pattern of the
compiler used for that code can emit. Cite that instruction and its line in the
routine's `Why assembly:` comment. Anything else is C still to be written, and
its comment says so: matching C is the only proof that it was C. Find it with
`grep -rn "C still to be written" games`.

The authority is the compiler's machine description, read with the backend C its
output templates call:

- Thumb: alchemy-gcc's `gcc/config/arm/arm.md` (game C) and old_agbcc's
  `agbcc/gcc/thumb.md` (the sound and flash libraries)
- ARM: GCC 2.95.2's `arm/sources/gcc-2.95.2/gcc/config/arm/arm.md`, in
  alchemy-gcc

## Documentation

Division overviews live in [`docs/`](docs) (`docs/tbs/` and `docs/tla/`), and
per-folder guides live in each directory's `README.md` under `games/`
(`ags-check` permits only `README.md` for markdown files under `games/` and
`tools/`). [alchemy.pascalpixel.com](https://alchemy.pascalpixel.com) builds
directly from both — update the relevant page in the same pull request whenever
you change documented behavior.

## Pictures, sound, text, and tables

- **Pictures:** Indexed PNGs carrying their real GBA palettes, oriented as
  displayed in game.
- **Sound & text:** WAV samples, MIDI songs, and gettext `.po` files under
  `games/<game>/text/`.
- **Tables:** Tab-separated `.tsv` files with a lowercase header row, decimal
  numbers, one value per cell, and no blank or comment lines (enforced by
  `tools/ags-check`).
- **Build tools:** Small standalone C utilities under `tools/` with unit tests,
  encoding general file formats rather than hardcoding game-specific knowledge.
  No raw binary blobs.
