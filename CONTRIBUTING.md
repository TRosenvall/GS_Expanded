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
library on which Camelot modeled its system library. Where pret settles a
question, follow it, and never be stricter.

- Access structured data through structs and enums, and replace magic numbers
  with named constants once understood.
- Use decimal for ordinary numbers; use hex where a programmer of the period
  naturally would (bitmasks, hardware addresses, register bits, flags).
- Use SGL types and macros: `Uint8`–`Sint32`, `Bool` (`TRUE`/`FALSE`),
  `ON`/`OFF`, `OK`/`NG`, fixed-point `toFIXED(0.3)`, angles `DEGtoANG(45)`.
  Plain pixel coordinates are plain integers. `INTtoFIXED` stays only where
  `toFIXED` compiles to other instructions.
- Guard behavioral differences between editions with descriptive feature macros
  in `games/<game>/include/edition.h` (e.g., `LUCKY_DICE_HELP_AFTER_LOSS`),
  queried with `#if FEATURE` or `WHEN(FEATURE, on, off)`. Language-specific text
  and layout use `JAPANESE_OR(ja, others)`, `<LANGUAGE>_OR`, or
  `BY_LANGUAGE(ja, en, de, es, fr, it)`.
- Write a macro that makes more than one call as a comma expression:
  `do { } while (0)` compiles differently in every edition.
- `system.h` is the system library's one header, taking its types from
  `system/definitions.h` and its variables from `system/globals.h`. A module's
  main header declares each function of its stub table once, in table order,
  with the definition's signature, and nothing else declares them; a stub entry
  is its target's name plus `Stub`. A C file includes only what its code needs.
- A type keeps its tag (`typedef struct ACTOR { ... } ACTOR`) and is declared
  ahead as `struct ACTOR;`, since the old compilers refuse a repeated typedef.
- A second name for a symbol is a label beside its definition or a line of the
  linker script, never an asm label on a C declaration.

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
- **Abbreviations:** Hardware and format abbreviations stay in capitals
  (`syIRQLock`, `syDecompressByteLZ`). A variant of an SGL routine keeps SGL's
  stem and adds a word (`sySquartIWRAM`), a routine resident in IWRAM is
  `syIWRAM…`, and a comment citing SGL writes SGL's own name (`slDMAXCopy`). The
  BIOS calls, the development kit's libraries and assembler-built ids keep their
  own names.
- **Order:** The linker places a global with no starting value by a hash of its
  name, so renaming one can move it. Choose a name that keeps the ROM's order
  (`IodemActor`, `WorldMapBlendWork`).
- **Terminology:** Prefer _Golden Sun_'s English text first, then standard GBA
  terms, then plain English — one word per concept. The glossaries in
  [`docs/tbs/glossary.md`](docs/tbs/glossary.md) and
  [`docs/tla/glossary.md`](docs/tla/glossary.md) hold the settled terms (for
  example, a **tick** is one game-loop step; a **frame** is one hardware screen
  refresh). **VBlank** names only the hardware event, its interrupt and
  `EVENT_PASS_VBLANK`, and one drawing of an animation is a **picture**.

## Layout and comments

Formatting uses **clang-format 20** with [`.clang-format`](.clang-format):
4-space indentation, Allman braces, and aligned declarations, assignments,
macros, and trailing comments. `make test` enforces formatting.

Write comments with `//` explaining _what the code does for the game_, wrapped
to 100 columns. Reserve `/* ... */` for comments inside multi-line macros or
inline with code. A file opens with a comment saying what it is.

A comment says what the code cannot: what the player sees, units, why a form is
forced, the evidence for a name. Delete one that the name or the code already
says, and don't narrate what the next line plainly does: a programmer on the
team would comment two or three lines in a hundred, and a routine's summary
stays. Comments say nothing about the ROM, the compiler, addresses or matching
beyond the marks below. An event's message call has the line it shows above it,
quoted from the English text (`// "Is Jenna back yet?"`, a question with its
`Yes:` and `No:` answers), wherever the message is certain; a quote is never
guessed.

Standard annotations:

| Marker                  | Meaning                                                            |
| ----------------------- | ------------------------------------------------------------------ |
| `// BUG:`, `BUGFIX`     | Preserved retail bug with an opt-in fix behind a `FIX_` flag       |
| `// UB:`, `UBFIX`       | Preserved C undefined behavior with a clean version behind `UBFIX` |
| `// DEAD:`              | Code kept for ROM matching that cannot affect runtime output       |
| `// LEFTOVER(kind):`    | Camelot's code that does nothing here but shapes the bytes         |
| `// FAKEMATCH(kind):`   | A form kept only so the old compiler emits the same code           |
| `/* VIEW(part): ... */` | A part of a merged file that sees a name differently (unfinished)  |
| `Unused:`, `UNUSED`     | Code or data nothing in the game reaches                           |
| `XXX:`                  | Open question describing what needs investigation                  |

Answering an `XXX:` is a great first contribution: `grep -rn "XXX:" games`.

## Solving a fake match

A fake match is C shaped awkwardly to force the historical compiler to emit
matching machine code. Each is annotated with the clean intent:

```c
// FAKEMATCH(temporary): the bits held in a local; as *flags |= bits.
```

To tell one, write the form the plain way. If the bytes stay the same, the plain
way is the source. If they change, ask whether a programmer would have written
the form for the program's sake; if not, it is a fake match. The kinds, worst
first, since each misleads a reader, a modern compiler or someone changing the
game more than the next:

- **`signature`:** a false type: a return, parameter, declaration or local typed
  other than what it holds, a `const` left off, or a call through a function
  type the callee does not have.
- **`volatile`:** `volatile` on anything but hardware or memory an interrupt
  shares.
- **`asm`:** an asm with instructions, an asm label, or a register name.
- **`barrier`:** an empty asm, or an asm operand or clobber that does not say
  what the asm does.
- **`wrapper`:** a call layer that exists only for the compiler.
- **`temporary`:** a copy of a parameter, global or local, a pointer standing in
  for a local's own address, or a local holding one constant or pointer, where
  the plain expression compiles differently.
- **`dead`:** a store, read, test, branch or update that cannot change the
  result and leaves no instruction of its own: updates that cancel, a
  self-assignment, a test never true, two arms alike, a taken address, or an
  empty once-only block or loop that no macro expands to.

Plain C, needing no tag:

- `goto`, and a default set where a local is declared or at the top of its
  function (`// Default:`).
- An equivalent spelling: `p[n]` for `*(p + n)`, `*&`, a cast that changes no
  type's meaning, a library routine called by name.
- A local that holds a global or state pointer across calls, or names one
  constant where it is declared (one assigned later in the body is a
  `temporary`), and one variable carrying two values in turn.
- A range test wider than the loop that feeds it, `volatile` on hardware, and
  the original's own undefined behavior behind `UBFIX`.
- A layer that explains a habit of the whole game (`script.h`, `iwram_call.h`,
  `system_call.h`).
- A macro or inline helper shared by four or more sites of one kind, where one
  definition with no device in it gives the same code at every site in every
  edition. A helper below that bar, or whose sites share nothing but the need to
  match, keeps its tag: wrapping a device removes no fake match.

Code whose own instructions are in the ROM but cannot change the result is
Camelot's: write it as the ROM has it and mark it `// DEAD:`; leaving it out is
not its plain way. Code of Camelot's that leaves no instruction of its own and
still shapes the bytes is a leftover, which names its evidence:
`LEFTOVER(frame)` is storage the ROM's stack frame reserves and no instruction
touches, two words or more; `LEFTOVER(template)` is a shape copied from sibling
routines that use it. Any other leftover names another edition, the other game,
or the siblings that use the thing. Without evidence it is a fake match.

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
per-folder guides live in each directory's `README.md` under `games/`. Those are
the only Markdown files besides this guide and the root `README.md`, and
`make test` checks it.
[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com) builds directly from
both — update the relevant page in the same pull request whenever you change
documented behavior.

- **Reader:** A programmer opening this code for the first time, or one already
  in it looking for where something lives. A page gives the model of its
  subject, why it is built that way and where its files are, a level above the
  code and never what a comment in the source already says. Field layouts, list
  sizes, row formats and which routine calls which belong to the source.
- **Once:** Every mechanism, value, diagram and recording has one owning page,
  and other pages link to it; a recording alone may open a section on each page
  that has one about it. What the project is is said only in `games/README.md`,
  and a sentence every page would repeat is said once, at the layer it
  describes.
- **Voice:** Written by someone who loves this game, for a reader who does too
  (`games/README.md` sets the voice). A page may greet the reader and enjoy
  itself. Plain English, in short paragraphs of one thought each. Open on what
  the reader can see or do and name the term after; give the reason right after
  the definition; choose one vivid example over an inventory; say a claim once,
  in its plainest sentence. A programmer's own words need no explaining; the
  game's and the console's (a task, an overlay, VBlank) are explained once,
  where first needed, or linked to the glossary. Name a function or file only
  where the reader will go and read it. Every fact stays exact. No retelling of
  the plot, and nothing about how the decompilation was made beyond the
  introduction. `You` is the reader; headings name their subject or ask the
  reader's question. A page that reads like a specification is redone.
- **Names and numbers:** Places, people and events are checked against the
  game's text and data and named as the game names them, never by an internal
  number. A number is given by the name the code gives it and in the player's
  units; a number with no name gets one in the code first. Hex appears only as
  data a reader meets, in code formatting, and a cell behavior is said by what
  it does, never by its number.
- **Pictures:** Recordings and screenshots of the game itself, made with the
  build and with no text baked in. Each shows what its caption says, at a moment
  the player can reach; code the game never reaches is shown only staged and
  captioned so. Small Mermaid diagrams, in the docs' colours and with the
  concept emoji (🏡 the field, ⚔️ a battle, 🎲 Lucky Dice, 🎰 Lucky Wheels, 🚩 a
  flag, 🎵 music, 📣 a sound effect), show a structure or order no recording
  can. Never a hand-drawn picture or a data dump.
- **Pages and links:** A folder's README is its page, with a unique `#` heading.
  Link a glossary word at its first use, once; where a word comes from is said
  only in the glossary's `Evidence:` lines and a folder's `## Evidence`. Prose
  names the games, never ☀️ or ⚓️, and cites no rule. Rename a heading other
  pages link to only together with those links. The site's settings live with
  the site, never as markup in the source.

## Pictures, sound, text, and tables

- **Pictures:** Indexed PNGs carrying their real GBA palettes, oriented as
  displayed in game; an all-grey palette only where the build writes that
  palette from it.
- **Sound & text:** WAV samples, MIDI songs, and gettext `.po` files under
  `games/<game>/text/`.
- **Tables:** Tab-separated `.tsv` files with a lowercase header row, decimal
  numbers, one value per cell, and no blank or comment lines (enforced by
  `tools/ags-check`); no JSON. A table the code reads is a C array in a file
  named for what it holds where it can be, and assembler-macro rows that name
  what they mean where it holds a scene or a resource.
- **Packing patches:** The `*_patch.tsv` files hold the few bytes where a
  shipped asset differs from the one Camelot's packer saw, each with its proof.
  They and the `left` columns of the `*.list.tsv` files exist only for
  byte-identical output and don't grow.
- **Build tools:** Small standalone C utilities under `tools/` with unit tests,
  encoding general file formats rather than hardcoding game-specific knowledge;
  no other language beyond a command line, and tooling nothing needs is removed.
  Every file an encoder reads is a prerequisite of its rule. No raw binary
  blobs, and every rule of the Makefile can be read.

The repository is short C files, pictures, music and tiny tools, as pret's are:

- Every tracked file under `games/` is read by the build, or is a folder's
  `README.md`.
- Nothing a script can produce from the source is committed; the build or the
  docs site produces it.
- A fact lives once, beside the thing it is about: no registries kept by hand,
  no per-asset recipe files, no stored offsets or sizes, one rule for each kind
  of asset.
- Notes and plans stay out of the repository.
- Add no file, table, section or line to look thorough; every new file says what
  reads it.
