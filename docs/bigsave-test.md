# The test of the larger save chip

The game keeps its saves on a 64 KB flash chip: fifteen sectors of saves and one for the map
editor's edits, all in use. A pixel editor would need more room. The Game Boy Advance also had a
128 KB flash chip, two banks of 64 KB chosen by a command, and an emulator gives a game that chip
when it thinks the game was made for it. This test finds out whether the emulator a ROM is
played on gives **our** ROM the larger chip when the ROM asks. It is a probe, not the save
layout: nothing the game keeps is moved, and the ordinary build is unchanged.

## The build

    python3 tools/gs-book1/cut_playtest.py --same --bigsave

builds the test first and keeps it as `out/gs-en/gs-en-playtest-N-bigsave-trimmed.gba` (its
symbols as `out/gs-en/gs-en-bigsave.elf`), then builds the ordinary ROM again in the same place,
so `out/gs-en/gs-en.gba` and `gs-en-playtest-N-trimmed.gba` are the ordinary game as always.
By hand the switch is `make gs-en GS_PLAYTEST=1 GS_BIGSAVE=1` (`games/common/sdk/bigsave.h`
holds its default, 0; touch that file when changing the switch). With the switch off the ROM is
byte for byte what it was.

What the switch changes:

- **The name the ROM carries.** Emulators that look through a ROM for its save type look for the
  name of Nintendo's save library. The game's is `FLASH_V123` (64 KB flash); the test's is
  `FLASH1M_V103`, the 128 KB library's, at an address that divides by 4, and the other name is
  gone (`games/common/sdk/flash/flashtab.c`). VBA-M, which Delta's Game Boy Advance core is
  built on, takes the first of `EEPROM_`, `SRAM_`, `FLASH1M_`, `FLASH512_`, `FLASH` it finds
  (written from memory of its source, `utilGBAFindSave`; that source is not in this project).
  mGBA, which the project's own headless emulator uses, does not look at the name at all: it
  knows the game by its code (`AGFE`, The Lost Age's, which says 64 KB) and turns the chip into
  the larger one the first time the game chooses bank 1 (`src/gba/savedata.c`,
  `_flashSwitchBank`).
- **The chips the game knows.** A 128 KB chip answers with another id (both emulators answer
  with Sanyo's, 0x1362), which the 64 KB library takes for no chip at all and would stop saving.
  The test's list has Sanyo's and Macronix's 128 KB chips, with the Macronix functions.
- **Bank 0 for everything.** Every sector the game reads or writes today is in bank 0, the bank
  a chip starts in; the test chooses bank 1 only inside its own two functions and chooses bank
  0 again before they return (`syBigSaveBoot`, `syBigSaveLine`, `system_bup.c`). The command is
  0xAA to 0x5555, 0x55 to 0x2AAA, 0xB0 to 0x5555, then the bank's number to address 0.
- **The test.** Each time the game starts (a reset counts), it asks the chip what it is with
  bank 1 chosen. A 128 KB chip has sector 0 of bank 1 read: if it holds the test's pattern
  (4,096 bytes: "GSBS", a count, the count's check, then a fixed pattern) the count goes up by
  one and the sector is written again; if not, it is written with the count 1. Anything else
  (a 64 KB chip) is not written to. As a guard, bank 0's sector 0 is read before the write and
  written back if the write turned out to have landed on it.

## What it shows

Title screen, **Extras**, then the row **Golden Sun: Expanded**: before the credits page a box
shows one line, until A is pressed.

| The line | What it means |
| --- | --- |
| `Big save: new (chip 1362)` | bank 1 took the pattern for the first time on this start |
| `Big save: OK 2 (chip 1362)` | a start found the pattern there: the number is how many starts have, counting the first. The second bank is real and was kept |
| `Big save: none (chip 1B32)` | no pattern in bank 1: the emulator gave the game a 64 KB chip, or the write did not hold |

The number in brackets is the chip's id as the emulator answers: 1362 or 09C2 is a 128 KB chip,
1B32 (and 1CC2, D4BF, 3D1F) a 64 KB one.

## The steps on the phone

1. Put `gs-en-playtest-N-bigsave-trimmed.gba` in Delta as a game of its own (keep the ordinary
   one). To check that an ordinary save lives through it, give it a copy of a save you can
   spare, or start a file in it and save.
2. Start it. Title, Extras, Golden Sun: Expanded. The line should read `Big save: new`.
3. Go into a file, save in the game's own way (not a save state), and close Delta fully (swipe
   it away), then open it and the game again.
4. Extras, Golden Sun: Expanded again. `Big save: OK 2` means Delta kept the second bank:
   128 KB of save room is there. `new` again means the bank worked while the game ran but was
   not kept in the save file. `none` means Delta gave the game the 64 KB chip.
5. Continue the file: it should load as it was saved.

Loading a save state from before a start puts the chip back as it was then, as with any save.

## What was seen here

Only with the project's headless emulator (mGBA's core, `tools/out/gs-shot`), which is not
Delta's core: see the changelog entry of the playtest this was added in. Delta itself has not
been tried.
