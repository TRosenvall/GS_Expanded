# Contributing

Issues and pull requests are welcome. If something is wrong, poorly named, or
hard to follow, [open an issue](https://github.com/PascalPixel/alchemy/issues);
if you know the fix, send a PR.

Ways you can help:

- [Solve a fake match](#solving-a-fake-match)
- [Write the C for code still in assembly](#assembly-or-c)
- [Give something a better name](#names)
- [Make code easier to read](#code)
- [Write or fix a comment](#layout-and-comments), or answer an `XXX` open
  question
- [Improve the documentation](#documentation)
- [Fix an image, table, or build tool](#pictures-sound-text-and-tables)

## What to work from

Alchemy is a clean-room matching decompilation: all of its information comes
from our own cartridge dumps and publicly available information, such as
Telago's walkthroughs on GameFAQs
([The Broken Seal](https://gamefaqs.gamespot.com/gba/468548-golden-sun/faqs/39216),
[The Lost Age](https://gamefaqs.gamespot.com/gba/561356-golden-sun-the-lost-age/faqs/44287)),
[GBATEK](https://problemkaputt.de/gbatek.htm) and a
[mirror of Sega's SGL manual](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/).
Never commit, attach, or distribute any ROM, original or modified.

## Verification before opening a PR

Set up the build as described in [`README.md`](README.md#build), then run:

```bash
make             # build all 12 editions and verify every SHA-1 against rom.sha1
make test        # run build-tool tests, clang-format-20 checks, and ags-check
```

`make` must report `OK` for all twelve ROMs, and `make test` must pass with zero
violations. CI runs both, plus `make modern`, on every push and pull request.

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
library on which Camelot modeled its system library. Where pret settles a
question, follow it, and never be stricter.

- Access structured data through structs and enums, and replace magic numbers
  with named constants once understood.
- Use decimal for ordinary numbers, and hex where a programmer of the period
  would (bitmasks, hardware addresses, register bits, flags).
- Use SGL types and macros: `Uint8`–`Sint32`, `Bool` (`TRUE`/`FALSE`),
  `ON`/`OFF`, `OK`/`NG`, fixed-point `toFIXED(0.3)`, angles `DEGtoANG(45)`.
  Plain pixel coordinates are plain integers.
- Guard behavioral differences between editions with descriptive feature macros
  in `games/<game>/include/edition.h` (e.g., `LUCKY_DICE_HELP_AFTER_LOSS`),
  queried with `#if FEATURE` or `WHEN(FEATURE, on, off)`. Language-specific text
  and layout use `JAPANESE_OR(ja, others)`, `<LANGUAGE>_OR`, or
  `BY_LANGUAGE(ja, en, de, es, fr, it)`.
- Write a macro that makes more than one call as a comma expression, since
  `do { } while (0)` compiles differently in every edition.
- `system.h` is the system library's one header. A module's main header declares
  each function of its stub table once, in table order, and a stub is its
  target's name plus `Stub`. A C file includes only what its code needs.
- A type keeps its tag (`typedef struct ACTOR { ... } ACTOR`) and is declared
  ahead as `struct ACTOR;`, since the old compilers refuse a repeated typedef.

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
  `i`/`j`/`k` loop counters). Hardware and format abbreviations stay in capitals
  (`syIRQLock`, `syDecompressByteLZ`), and the BIOS calls and the development
  kit's libraries keep their own names.
- **Order:** The linker places a global with no starting value by a hash of its
  name, so renaming one can move it: choose a name that keeps the ROM's order.
- **Terminology:** Prefer _Golden Sun_'s English text first, then standard GBA
  terms, then plain English — one word per concept. The glossaries in
  [`docs/tbs/glossary.md`](docs/tbs/glossary.md) and
  [`docs/tla/glossary.md`](docs/tla/glossary.md) hold the settled terms (for
  example, a **tick** is one game-loop step; a **frame** is one hardware screen
  refresh).

## Layout and comments

Formatting uses **clang-format 20** with [`.clang-format`](.clang-format):
4-space indentation, Allman braces, and aligned declarations, assignments,
macros, and trailing comments. `make test` checks it when `clang-format-20` is
installed, and CI always does.

Write comments with `//`, wrapped to 100 columns, saying what the code can't:
what it does for the game, what the player sees, units, why a form is forced. A
file opens with one saying what it is. Don't narrate what the next line plainly
does, and say nothing of the ROM, the compiler or addresses beyond the marks
below. An event's message call has the line it shows above it, quoted from the
English text (`// "Is Jenna back yet?"`), wherever the message is certain.

| Marker                  | Meaning                                                            |
| ----------------------- | ------------------------------------------------------------------ |
| `// BUG:`, `BUGFIX`     | Preserved retail bug with an opt-in fix behind a `FIX_` flag       |
| `// UB:`, `UBFIX`       | Preserved C undefined behavior with a clean version behind `UBFIX` |
| `// DEAD:`              | Code kept for ROM matching that cannot affect runtime output       |
| `// LEFTOVER(kind):`    | Camelot's code that does nothing here but shapes the bytes         |
| `// FAKEMATCH(kind):`   | A form kept only so the old compiler emits the same code           |
| `/* VIEW(part): ... */` | A part of a merged file that sees a name differently (unfinished)  |
| `Unused:`, `UNUSED`     | Code or data nothing in the game reaches                           |
| `XXX:`                  | Open question, with what would settle it                           |

Answering an `XXX` question is a great first contribution:
`grep -rn "XXX" games`.

## Solving a fake match

A fake match is C shaped awkwardly to force the historical compiler to emit
matching machine code. Each is annotated with the clean intent:

```c
// FAKEMATCH(temporary): the bits held in a local; as *flags |= bits.
```

To tell one, write the form the plain way. If the bytes stay the same, the plain
way is the source; if they change and no programmer would have written the form
for the program's sake, it's a fake match. The kinds, worst first:

- **`signature`:** a false type, a `const` left off, or a call through the wrong
  function type.
- **`volatile`:** `volatile` on anything but hardware or memory an interrupt
  shares.
- **`asm`:** an asm with instructions, an asm label, or a register name.
- **`barrier`:** an empty asm, or an asm operand that doesn't say what the asm
  does.
- **`wrapper`:** a call layer only the compiler needs.
- **`temporary`:** a copy or a local that exists only to change how the code
  compiles.
- **`dead`:** a store, test or block that can't change the result and leaves no
  instruction of its own, such as `*&x = value` on a word-sized local.

Plain C needs no tag: `goto`; a default set where a local is declared
(`// Default:`); an equivalent spelling (`p[n]` for `*(p + n)`); a local that
holds a pointer across calls or names one constant where it's declared; one
variable carrying two values in turn; a range test wider than its loop;
`volatile` on hardware; and a macro shared by four or more sites of one kind
whose one plain definition matches them all.

Code whose instructions are in the ROM but can't change the result is Camelot's:
write it as the ROM has it and mark it `// DEAD:`. Camelot's code that leaves no
instruction of its own but still shapes the bytes is a `LEFTOVER`: `frame` for
stack the frame reserves and nothing touches (two words or more), `template` for
a shape copied from sibling routines. It names its evidence, such as another
edition or the other game; without evidence it's a fake match.

Find them with `grep -rn "FAKEMATCH(" games`. To solve one, write the clean form
and test with `make compare-tla-en` (or the relevant edition). If it matches,
remove the comment and verify all 12 editions with `make`. If not, experiment
with declaration order, local types, or inverted branches — never trade a mild
fake match (`dead`) for a severe one (`signature` or `volatile`).

Assembly is in `.s` files, or inline in the system library function that does
the work, in the header that declares it (`syDMAXCopy`, `syUnitMatrix`,
`syMulFXArm`, `BiosStop`), as SGL's headers have it: we think Camelot kept these
as a small library of inline functions mirroring SGL's. Every asm in the C is
still a fake match and carries a `FAKEMATCH(asm)` tag. The asm that is there
only to steer the compiler, a local pinned to a register or a statement that
emits nothing, is the `ASM_` macros in `include/system/asm.h`.

## Assembly or C

Code is assembly only when it holds an instruction that no pattern of its
compiler's machine description can emit: alchemy-gcc's `gcc/config/arm/arm.md`
for the game's Thumb C, `agbcc/gcc/thumb.md` for the sound and save libraries,
and `gcc-2.95.2/gcc/config/arm/arm.md` for ARM code. Cite that instruction and
its line in the routine's `Why assembly:` comment. Anything else is C still to
be written, and its comment says so, since matching C is the only proof that it
was C: `grep -rn "C still to be written" games`.

## Documentation

Division overviews live in [`docs/`](docs), and each folder's guide is its
`README.md` under `games/`. Those are the only Markdown files besides this guide
and the root `README.md`, and `make test` checks it.
[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com) builds directly from
both, so update the relevant page in the same pull request whenever you change
documented behavior.

- **Reader:** a programmer new to this code, or one looking for where something
  lives. A page gives the model of its subject, why it's built that way and
  where its files are, a level above the code; field layouts and which routine
  calls which belong to the source.
- **Once:** every mechanism, value, diagram and recording has one owning page,
  and others link to it.
- **Voice:** written by someone who loves this game, for a reader who does too,
  in plain English and short paragraphs. Open on what the reader can see or do,
  give the reason right after the definition, and choose one vivid example over
  an inventory. Every fact stays exact; no plot retelling.
- **Names and numbers:** places, people and events as the game's text names
  them, and numbers by the name the code gives them, in the player's units.
- **Pictures:** recordings and screenshots of the game itself, with no text
  baked in, at moments the player can reach; small Mermaid diagrams only for a
  structure or order no recording can show.
- **Links:** a folder's README has a unique `#` heading; link a glossary word at
  its first use, and rename a heading only together with the links to it.

## Pictures, sound, text, and tables

- **Pictures:** Indexed PNGs carrying their real GBA palettes, oriented as
  displayed in game.
- **Sound & text:** WAV samples, MIDI songs, and gettext `.po` files under
  `games/<game>/text/`.
- **Tables:** Tab-separated `.tsv` files with a lowercase header row, decimal
  numbers, one value per cell, and no blank or comment lines (enforced by
  `tools/ags-check`); no JSON. A table the code reads is a C array where it can
  be.
- **Packing patches:** The `*_patch.tsv` files hold the few bytes where a
  shipped asset differs from the one Camelot's packer saw, each with its proof,
  and don't grow.
- **Build tools:** Small standalone C utilities under `tools/` with unit tests,
  encoding general file formats rather than game-specific knowledge. No raw
  binary blobs.

Keep the repository to what the build reads, as pret's are: nothing a script can
produce is committed, a fact lives once beside the thing it's about, and a new
file says what reads it.
