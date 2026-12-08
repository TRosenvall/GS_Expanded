# The editor build: the larger save chip

The game keeps its saves on a 64 KB flash chip: fifteen sectors of saves and one for the map
editors' edits, 510 of them, which painting fills quickly. The Game Boy Advance also had a
128 KB flash chip, two banks of 64 KB chosen by a command, and an emulator gives a game that
chip when it thinks the game was made for it. The **editor build** is the game built to ask for
that chip: its saves stay where they are, in the first bank, and the editors' edits go to the
second, with room for 510 of the World Map's and 4,433 of the local maps' (6,656 before 8
December, when an entry was 8 bytes: one is 12 now, its columns and rows halfwords, and a
store of the older form is widened where it lies as the game starts). The ordinary build
is unchanged, byte for byte.

This began as a test (playtest 165) of whether an emulator gives our ROM the larger chip and
keeps its second bank: it does, in Delta and in mGBA (the test and its result are at the end).

## The build

    python3 tools/gs-book1/cut_playtest.py --same --bigsave

builds the editor build first and keeps it as `out/gs-en/gs-en-playtest-N-bigsave-trimmed.gba`
(its symbols as `out/gs-en/gs-en-bigsave.elf`), then builds the ordinary ROM again in the same
place, so `out/gs-en/gs-en.gba` and `gs-en-playtest-N-trimmed.gba` are the ordinary game as
always. By hand the switch is `make gs-en GS_PLAYTEST=1 GS_BIGSAVE=1`
(`games/common/sdk/bigsave.h` holds its default, 0; touch that file when changing the switch).

What the switch changes:

- **The name the ROM carries.** Emulators that look through a ROM for its save type look for the
  name of Nintendo's save library. The game's is `FLASH_V123` (64 KB flash); the editor build's
  is `FLASH1M_V103`, the 128 KB library's, at an address that divides by 4, and the other name
  is gone (`games/common/sdk/flash/flashtab.c`). VBA-M, which Delta's Game Boy Advance core is
  built on, takes the first of `EEPROM_`, `SRAM_`, `FLASH1M_`, `FLASH512_`, `FLASH` it finds
  (written from memory of its source, `utilGBAFindSave`; that source is not in this project).
  mGBA, which the project's own headless emulator uses, does not look at the name at all: it
  knows the game by its code (`AGFE`, The Lost Age's, which says 64 KB) and turns the chip into
  the larger one the first time the game chooses bank 1 (`src/gba/savedata.c`,
  `_flashSwitchBank`).
- **The chips the game knows.** A 128 KB chip answers with another id (both emulators answer
  with Sanyo's, 0x1362), which the 64 KB library takes for no chip at all and would stop saving.
  The editor build's list has Sanyo's and Macronix's 128 KB chips, with the Macronix functions.
- **Bank 0 for the saves.** Every sector the saves use is in bank 0, the bank a chip starts in.
  Bank 1 is chosen only inside the store's own functions (`system_bup.c`, from `syBigSaveBank`
  on), which choose bank 0 again before they return. The command is 0xAA to 0x5555, 0x55 to
  0x2AAA, 0xB0 to 0x5555, then the bank's number to address 0.
- **The edits' store, in bank 1.** Laid out in
  [map_edits.h](../games/tla/include/book1/map_edits.h), "The editor build":

  | bank 1's sector | file offset | holds |
  | --- | --- | --- |
  | 0 | 0x10000 | the header: `GSEB`, version 1, the local list's count, the joined places' layout, and for each data sector its sum, the maps it has entries for and the chunks they write to |
  | 1 | 0x11000 | the header's copy, written after it |
  | 2 | 0x12000 | the World Map's list, in sector 15's form (`GSME`, 510 entries at most) |
  | 3 to 15 | 0x13000 | the local maps' list: 341 entries of 12 bytes a sector, 4,433 in all (version 3; before it 512 of 8 bytes, 6,656) |

  Sector 15 of bank 0, the ordinary build's list, is never written by the editor build.
- **As the game starts** (`syBigSaveBoot`): a chip that says it is a 128 KB one and has no
  store in bank 1 has it made. The empty header is written first, with bank 0's sector 0 read
  before and compared after: if the write landed there (a chip with one bank after all) the
  sector is written back and no store is made, and nothing of the editors is saved in that
  session. Then a valid list in sector 15 is copied in, once: its World Map edits to the World
  Map's list, the local maps' to the local list, a checkpoint to each list that has edits since
  its last. A store made under another layout of the joined places (a place grown north or
  west since) has its local entries moved, as the ordinary build moves sector 15's.
- **Memory.** The World Map's list is in memory as before (`FreeRoamMapEdits`, 4 KB). The local
  maps' editor holds the list's last entries only, in the 4 KB it always had (254 as it opens;
  at 510 it writes them and goes on from the last 254), so a paint finds its quarter's own
  entry among the last 254 to 510 and an older one takes a new entry. The loaders
  (`fdLocalEditsApply`, `fdSeamEditsApply`) read a sector at a time into 4 KB of the heap, as
  they read sector 15, and only the sectors the header says have something for the map (a bit
  for the map's number, modulo 32) and, in a joined place, for the chunks being loaded.
- **Writing.** Leaving an editor writes the data sectors its entries lie in (one or two), then
  the header, then the header's copy, each only if the chip does not already hold those bytes.
  Cut short between the data and the header, the old header still counts the old entries: right
  when entries were only added; if an old entry had been rewritten in that sector (a quarter
  painted again, or a cut and new entries), the sector fails its sum and its entries, 512 at
  most, are left out until the list is next written. Cut short in a header, the copy is whole.
  Going back to a checkpoint only lowers the count; the entries past it stay on the chip,
  uncounted.
- **Cell pictures.** A paint or stamp gives its cell a picture of its own in the map's table.
  The ordinary build goes through the whole table for each (some 60,000 to 120,000 cycles a
  paint, a second or more for a few hundred). The editor build keeps notes at the table's end
  (`LOCAL_PICTURES`): new pictures go after the last, a cell painted again has its own picture
  changed, and only the last 32 made are compared.

## What it shows

Title screen, **Extras**, then the row **Golden Sun: Expanded**: before the credits page a box
shows one line, until A is pressed.

| The line | What it means |
| --- | --- |
| `Editor save 128K: 37 edits` | the second bank holds the store; the number is the World Map's entries and the local maps' together |
| `Editor save: none, chip 1B32` | no store: the emulator gave the game a 64 KB chip (1B32, 1CC2, D4BF, 3D1F), or a 128 KB one (1362, 09C2) whose second bank did not hold. The editors still open, and say `Save failed!` on leaving |

## Loading times

Measured in the headless emulator, in cycles of the machine's clock (280,896 a frame), with a
store of 4,000 entries:

| | cycles | frames |
| --- | --- | --- |
| reading one data sector and checking its sum | 193,000 | 0.7 |
| going through a store with nothing for the map (the header, eight times) | 55,000 | 0.2 |
| Vault, 300 of the 4,000 its own, spread over all eight sectors | 2,180,000 | 8 |
| Vault, all 4,000 its own paints | 8,150,000 | 29 |
| Vale's joined ground as it is entered (four chunks), 1,500 of the 4,000 its own | 3,030,000 | 11 |
| the same, all 4,000 its own, some 2,500 in the four chunks | 6,760,000 | 24 |
| (for scale: loading Vault's map itself) | 4,590,000 | 17 |

Before the notes on the picture table the two Vale rows were 117 million and 485 million cycles
(7 and 29 seconds), and Vault's 300 paints 19 million.

## Chunks added in the game

Only the editor build has it: in the local maps' editor a joined place can be given rows and
columns of empty chunks (L and R held, the pad pushed outward at the place's edge). The steps
are in [editing-maps-by-hand.md](editing-maps-by-hand.md), how it works in
[ideas/seamless-maps.md](ideas/seamless-maps.md), the header's bytes (version 2, 276 bytes; a
version 1 header is read and written back as 2) in
[map_edits.h](../games/tla/include/book1/map_edits.h).

## Limits

- A 128 KB chip is needed: on an emulator that gives the editor build a 64 KB chip the saves
  work and the editors cannot keep anything.
- The ordinary build does not read the store: edits made in the editor build are not seen by
  the ordinary build on the same save, only those it had made itself (still in sector 15).
- The map's bit in the header is the map's number modulo 32, so a sector may be read for
  another map with the same remainder; nothing wrong is shown, it only costs the read.
- The cell pictures: 4,094 a map, its own among them. Vale's joined ground has 2,583 of its
  own, so some 1,500 painted cells can show at once, and since a joined place keeps the
  pictures of chunks it has walked away from until the map is next loaded, fewer after much
  walking. Past the room a paint is left out (the editor says `No room`).
- A joined place's chunk loaded while walking (one row or column of chunks, not the four of
  entering) was not timed: the headless runs could not walk that far. It reads the same
  sectors by the same rule, for half the cells.

## The test that came first (playtest 165)

The first editor build kept nothing in bank 1 but a pattern and a count of starts in its
sector 0, and showed `Big save: new`, `Big save: OK 2` (the count) or `Big save: none`, each
with the chip's id. A save that went through that build has the pattern there, which the
present build takes for no store and writes its header over.

### What was seen here

Only with the project's headless emulator (mGBA's core, `tools/out/gs-shot`), which is not
Delta's core: see the changelog entry of the playtest this was added in. Delta itself has not
been tried.

### Result on Delta (7 December 2026)

The user, on playtest 165's test build in Delta: "It says Big save: Ok 3 (chip 1362)". Delta
gives the ROM the 128 KB chip and keeps bank 1 across closing the app. The editors' data can be
kept there.
