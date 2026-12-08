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
  | 0 | 0x10000 | the header, 296 bytes: `GSEB`, version 5 (1 to 4 are read and carried over as the game starts: 3 and 4 by writing the header again, the data sectors untouched), the local list's count, how many of the last data sectors hold drawn tiles, the joined places' layout, for each data sector its sum, the maps it has entries for and the chunks they write to, and (version 5) which sectors hold redrawn sprite frames and whether the saves are consolidated |
  | 1 | 0x11000 | the header's copy, written after it |
  | 2 | 0x12000 | the World Map's list, in sector 15's form (`GSME`, 510 entries at most) |
  | 3 to 15 | 0x13000 | the local maps' list, from sector 3 up: 341 entries of 12 bytes a sector, 4,433 with all 13 sectors (version 3 on; before it 512 of 8 bytes, 6,656). And, from sector 15 down, the tiles drawn in the pixel editor (version 4): 102 records of 40 bytes a sector. A sector belongs to one or the other; each takes sectors as it needs them and is refused the one the other has reached. And the redrawn sprite frames (version 5), in sectors neither has reached: see "Sprite frames" below |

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

Title screen, **Extras**. The editor build's list starts with three rows of its own: **Editor
save: what it holds**, **Sprite Editor** and **Consolidate Saves Into One**. The first shows a
box of six lines, until A is pressed. (Until playtest 171 the box was part of the row "Golden
Sun: Expanded".)

| The lines | What they mean |
| --- | --- |
| `Editor save: 128 KB chip` | the second bank holds the store |
| `Edits 812, room for 3621` | the World Map's entries and the local maps' together; and how many more local edits fit beside the tiles drawn |
| `Tiles 37, room for 1187` | the tiles drawn in the pixel editor; and how many more fit beside the edits made |
| `Frames 12, sectors 2, free 11` | the sprite frames redrawn; the sectors they are in; and the sectors they could still take |
| `All three share the room` | the rooms are the same 13 sectors: each sector of 341 edits is 102 tiles or about 11 frames, so one number falls as another is used |
| `Saves: three files` or `Saves consolidated: one file` | whether the saves were consolidated (below) |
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

## Drawn tiles

The pixel editor (docs/packs.md, "The pixel editor") keeps each drawn tile as a record of 40
bytes: the map it was drawn on and which of its three sheets, the slot, a number made of the
ROM's tile it was drawn over, and the 64 pixels. Maps that share a sheet share the tile. A
record has its own check, so a write cut short loses at most the sector being written (102
tiles), and the header is written after the data and then copied, as for the edits.

| With this many edits | this many tiles fit |
| --- | --- |
| 0 | 1,326 |
| 1,000 (3 sectors) | 1,020 |
| 2,000 (6 sectors) | 714 |
| 3,000 (9 sectors) | 408 |
| 4,092 (12 sectors) | 102 |

Seen in the headless emulator on 8 December 2026: with 12 sectors of edits and one of tiles a
further tile in that sector is kept and an edit is refused (`Full!`); with that sector's 102
taken, or with 4,433 edits, a tile is refused (`No room: tile not kept`), and the store's sums
and counts are as they were. A store of version 3 made by playtest 170 becomes version 4 as
the game starts, its data sectors untouched. Vault loaded with 200 drawn tiles for its sheet
takes 0.54 million cycles longer (two frames' worth; 0.03 s) than with none; with no tiles the
load costs under nine thousand cycles more than playtest 170's.

Once a build has the tiles (`save_edits.py`, then a build), a map's first load on that build
drops their records: that load writes the store, about a second in the emulator.

Going back to playtest 171's editor build with a version 5 store is not safe either, for the
same reason. Going back to playtest 170's editor build with a version 4 store is not safe: it does not know
the version, takes the bank for one without a store and makes an empty one over it.

## Sprite frames

The sprite editor (Extras, **Sprite Editor**; how to use it is in
[editing-maps-by-hand.md](editing-maps-by-hand.md), "The sprite editor") keeps each redrawn
frame as a record: 12 bytes (the sprite's row, the picture, the size, the length, a check, a
number made of the ROM's own picture) and the frame packed as the game packs a raw picture, a
byte a pixel with runs of clear pixels in one byte. The layout is in
[map_edits.h](../games/tla/include/book1/map_edits.h), "The redrawn sprite frames".

- **Where.** In whole sectors, named by a word of the header (`sprites`): any of the 13 data
  sectors that the edits (from sector 3 up) and the tiles (from sector 15 down) have not
  reached, taken from the middle of the gap; and, once the saves are consolidated, the first
  bank's sectors 6 to 14, which are taken first. When the edits or the tiles grow into a sector
  the frames hold, its records are moved to another free sector and the header written before
  the sector is given up; only with nowhere to move them is the edit or tile refused (`Full!`,
  `No room`).
- **How many.** A person's 32 by 32 frame packs to 348 bytes on average with its head (the
  ROM's own 10,201 such pictures; 1,040 at most), 11 a sector. A 64 by 64 frame, 725 on average
  and up to 3,092, 5 a sector. A 16 by 16 object, 126, 32 a sector.

  | | sectors for frames | people's frames | 64 by 64 frames |
  | --- | --- | --- | --- |
  | no edits, no tiles | 13 | about 143 | about 73 |
  | 2,000 edits (6 sectors), 102 tiles (1) | 6 | about 66 | about 33 |
  | the same, saves consolidated | 6 + 9 | about 165 | about 84 |
  | no edits, no tiles, saves consolidated | 13 + 9 | about 240 (the index's limit is 255) | about 124 |

  The game keeps an index of the frames in memory, 255 at most (170 until playtest 173; `No
  room: frame not kept` past that).
- **Added animations** (the sprite editor's "Give This Its Own Frames"; map_edits.h, "Added
  animations"). Two more kinds of record in the same sectors, told by a byte of the head that a
  redrawn frame has zero: an animation's script (56 bytes at most) and each of its new
  pictures, numbered after the sheet's last. The store's version is still 5. As the game
  starts the scripts are copied into memory after the index, eight at most; the field takes a
  sprite's script from there before the ROM's, and draws the new pictures from their records
  (a new picture with no record is drawn as nothing; the ROM's list is never read past its
  end). A script whose ROM animation is no longer the stand-in it was made over is not played,
  and the sprite editor takes it and its pictures off the chip as it opens: that is how a
  built-in animation leaves the store. Playtests 172 and 173 do not know these records: their
  game ignores them, and their sprite editor deletes them as it opens.
- **In the game.** The index (6 bytes a frame, in the first 2,048 bytes of the EWRAM heap with
  the added animations' scripts,
  which the editor build's heap starts after) is made as the game starts. The field looks a
  picture up in it before drawing (`fdSpriteComposePicture`); only for a redrawn picture is
  the chip read, some 350 bytes. The first use of a record since the start also unpacks the
  ROM's picture once, to see that it is still the one the frame was drawn over.
- **Into the ROM.** `tools/gs-maps/save_sprites.py` writes the frames into the sprites' sheets
  (`--list` only shows them). On the build made from those sheets the records are no longer
  shown, and the sprite editor takes them off the chip when it next opens.
- **Written.** A frame is written when the drawing screen is left with START or a frame is
  loaded into another: one sector (two when the frame moves to another sector), and the header
  when a sector is taken or freed. A write cut short loses the frames of the sector being
  written, 11 or so, as with the tiles.

## One save file

Extras, **Consolidate Saves Into One** (the steps and the warning are in
[editing-maps-by-hand.md](editing-maps-by-hand.md)). The first bank's sectors 0 to 14 are five
places of three sectors; a save is written to a free place before the old copy is invalidated,
so one file needs two places.

| first bank's sectors | before | consolidated |
| --- | --- | --- |
| 0 to 2, 3 to 5 | any file's part, or free | the one file (part 0): one of the two places holds it, the other is where the next save is written |
| 6 to 8, 9 to 11, 12 to 14 | any file's part, or free | the sprite frames' (36 KB), a sector at a time |
| 15 | the ordinary build's list of edits | the same: never written by the editor build |

What it does, in order: reads the file to keep (if it does not read back whole, nothing is
changed); if that file is not already file 1 in one of the first two places, clears one of
those two (deleting the other file that was there) and writes the kept file there as file 1;
invalidates every other part on the chip; then sets the header's flag (both copies). A cut of
power before the flag leaves the saves not consolidated, with the kept file whole.

Afterwards the editor build's saves look at the first two places only, the File Screen's list
has one row and a line `(consolidated: one file)`, New Game and saving use that file, and Copy
finds no free file.

**The ordinary build on a consolidated save** does not read the second bank and knows none of
this: it shows three files (the kept one as the first), loads and plays it, and leaves the
save untouched as long as nothing is saved. If a file is saved with it, the save may be written
to sectors 6 to 14: any sprite frames in those sectors are overwritten (their sector then ends
at the first record that fails its check, so they are dropped, not misread), and the editor
build does not see a save written there. There is no "undo": the flag is only cleared by
starting from a .sav without the store.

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
