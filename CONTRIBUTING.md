# Working on Golden Sun: Expanded

This covers the expanded build. For the reconstruction underneath it (how the original code was
matched, the naming and comment conventions, what is still assembly), read
[Alchemy's CONTRIBUTING.md](https://github.com/pascalpixel/alchemy/blob/main/CONTRIBUTING.md). Its
conventions apply to the code here too.

Setting up and building is in the [README](README.md#build).

## Rules

1. **The original game must still match.** Every change to `games/tla/` goes under
   `#if GS_EXPANDED` in C and the linker script, or `.ifdef GS_EXPANDED` in assembly. Run
   `make compare-tla-en` before you commit; it must end with `out/tla-en/tla-en.gba: OK`.
2. **Book 1 plays as The Broken Seal did.** Its balance, scenes and text are the original's. A
   change that departs from the original is an idea, not a fix: write it in
   [docs/book1/IDEAS.md](docs/book1/IDEAS.md) and wait for a decision.
3. **Code that differs by book tests the file's book**: `MainRoutineStateWork.book == BOOK_1`.
4. **No emulator-only features.** The ROM has to run on a Game Boy Advance.
5. **No ROMs in the repository,** and no saves or other files that contain game data.

## Where a change goes

- **A Book 1 scene, map or line of text:** edit it in `games/book1/`. Those files are the source
  now. `tools/gs-book1/` produced them from `games/tbs/` once and is not run by the build.
- **How The Broken Seal's scene code meets The Lost Age's engine** (a function one game names
  differently, a structure laid out differently): `games/tla/include/book1/prelude.h`, which every
  Book 1 scene starts with.
- **Book 1's tables and its hand-written code:** `games/tla/src/book1/`.
- **The engine itself:** `games/tla/src/`, behind the switch.

`games/tbs/` is not part of the expanded build. Leave it as Alchemy has it.

## Checking a change

- Build the language you touched: `make gs-en`, or `gs-de`, `gs-es`, `gs-fr`, `gs-it`, `gs-ja`. A
  change to text or to anything with a `LANGUAGE` test needs each language it affects.
- Run it. `tools/gs-shot/` drives a ROM without a window and saves screenshots, which is enough to
  confirm a scene loads or a menu draws; it does not replace playing the scene.
- Say what you checked and what you did not. [docs/book1/GAPS.md](docs/book1/GAPS.md) lists what is
  unfinished or unplayed. Add an entry when you leave something behind, and remove one when it is
  closed and checked in the emulator.
- Add a line to [CHANGELOG.md](CHANGELOG.md) for anything a player would notice.

## Taking Alchemy's changes

Alchemy is the `upstream` this fork merges from. After a merge:

1. `make compare-tla-en` first.
2. Check that every `GS_EXPANDED` block survived, file by file. Upstream renames and splits files.
3. Build all six languages and run them.

Upstream's later changes to `games/tbs/` do not reach Book 1 by themselves, since `games/book1/` is
its own source now. Port the ones that matter by hand.
