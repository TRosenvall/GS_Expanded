# Packs: how the menu and the rules work

A pack is a change to the games that a save file can have on. With every pack off, a file is the
faithful game. This page is the reference for adding a pack or changing how one behaves; the
decisions behind the design are in [ideas/small-changes.md](ideas/small-changes.md).

Everything here is in the expanded build only (`#if GS_EXPANDED`).

## Where a file's packs are kept

`MainRoutineStateWork.packs[2]` in
[definitions.h](../games/tla/include/system/definitions.h): sixteen bits, low byte first, one bit a
pack. The field is part of the saved state, so the packs travel with the save file.

| Bit | Name in code | Row in the menu |
|---|---|---|
| 0 | `GS_PACK_PLAYTEST` | Playtest |
| 1 | `GS_PACK_PROLOGUE_SKIP` | Book 1 Prologue Skip |
| 2 | `GS_PACK_BOOK2_PROLOGUE_SKIP` | Book 2 Prologue Skip |
| 3 | `GS_PACK_WORLD` | Book 2 Map in Book 1 |
| 4 | `GS_PACK_QUALITY_OF_LIFE` | Quality of Life |
| 5 | `GS_PACK_RELOADED` | Golden Sun: Reloaded (see below) |
| 6 | `GS_PACK_STAR` | Fallen & Risen Star (a row and its credit only, so far) |
| 7 | `GS_PACK_FREE_ROAM` | none: Free Roam is chosen where a new game asks its book (see below) |

Code tests a pack with `MainRoutineStateWork.packs[0] & GS_PACK_...`. A pack with bit 8 or above
is in `packs[1]`; no pack is there yet, and every test written so far reads `packs[0]` only.

## The pack table

`GsPacks[]` in [screens_save.c](../games/tla/src/window/screens_save.c) has one entry a pack, and
**an entry's place in the table is its bit**. Each entry is:

| Field | Meaning |
|---|---|
| `name` | The row's text. A `static const Uint8` array, not a string written in place (a string in place goes to a section the ROM's layout has no room for). |
| `needs` | Bits of the packs this one requires. |
| `conflicts` | Bits of the packs this one cannot be on with. One side naming the other is enough. |
| `flags` | `GS_PACK_ADDABLE`, `GS_PACK_REMOVABLE`, both, or neither; and `GS_PACK_HIDDEN` for a pack that is not a row of the menu (Free Roam). |

The table ends with a `NULL` name; `mnPacksCount()` counts up to it.

## The rules (`mnPacksToggle`)

Turning a pack **on** turns on every pack it needs, then turns off every pack that conflicts with
any of those, then turns off whatever needed a pack just turned off. If the pack cannot stay on
after that, nothing changes.

Turning a pack **off** turns off every pack that needs it.

For a file **already started**, the change is refused if any pack would come on that is not
`GS_PACK_ADDABLE`, or go off that is not `GS_PACK_REMOVABLE`. This covers packs changed as a side
effect too. Before a file starts there is no such limit.

| `flags` | Before the file starts | Once started | Used by |
|---|---|---|---|
| both | on or off | on or off | Playtest, Book 2 Map in Book 1, Quality of Life |
| `GS_PACK_ADDABLE` only | on or off | can be turned on, never off | none yet |
| `GS_PACK_REMOVABLE` only | on or off | can be turned off, never on | none yet |
| neither (`0`) | on or off | fixed as it was chosen | the two Prologue Skips, Reloaded, Fallen & Risen Star |

A pack that must be chosen at the start and then stay for the whole file, such as a rebalance, is
an ordinary row with `flags` of `0`. Two packs that must not be combined each name the other in
`conflicts`.

A **hidden** pack (`GS_PACK_HIDDEN`, Free Roam alone) is never changed by the menu, started file
or not: a change that would turn one on or off, as a side effect too, is refused. So in a Free
Roam file Reloaded, Fallen & Risen Star and the two Prologue Skips (which conflict with it) cannot
be turned on, and Book 2 Map in Book 1 (which it needs) cannot be turned off; Playtest and Quality
of Life are chosen as in any file.

## The menu (`mnPacksMenuRun(packs, started)`)

It shows a row for each pack that is not `GS_PACK_HIDDEN` (seven today; the rows are the packs in
`shown[]`, so the list has no gap): **yellow** when on, **red** when off and in conflict with a pack that is
on, **white** otherwise. Under the rows a window of two lines shows by turns, every three seconds,
what can still be done with the pack the cursor is on (`MsgGsPackBoth`, `MsgGsPackAddable`,
`MsgGsPackRemovable`, `MsgGsPackFixed`) with the keys, and where its notes are: `MsgGsPacksSeeExtras`
("For more, see Extras:") with the pack's name under it. A hidden pack that is on counts for the
colours: in a Free Roam file the four packs it conflicts with are red, Book 2 Map in Book 1 is
yellow, and on any row A would refuse there the first line is `MsgGsPackFixed`.

- **A** turns the pack under the cursor on or off by the rules; a refused change plays the cancel
  sound.
- **Start** accepts and returns the set.
- **B** returns -1, and the caller leaves the packs as they were.

`started` is 0 when the file is being made and 1 for a saved file.

### Limits to know before adding a row

- **Rows shown.** With five rows or fewer every row is shown (`GS_PACK_MAX`). With more, four
  are shown at a time (`GS_PACK_SCROLL`) and the list scrolls. While there are rows past the last
  one shown the cursor stops on the row before it, and on the second row while there are rows
  before the first, so a row still to come is always in sight (`LIST_FOLLOW_CURSOR`, which the
  Extras menu uses too); at either end of the list the cursor reaches the edge row, and from the
  last pack it goes round to the first.
- **About 110 letters.** The File Screen's windows draw letters as sprites, and the screen holds
  about 110 with the notes. Five names and a sixth ran out (a trial name was cut short), which is
  why a longer list shows four. Keep any four names in a row under about 66 letters together, not
  counting spaces, and the notes to two lines.
- **Names are drawn only when a colour may have changed.** Redrawing on every cursor move made the
  letters shiver; the cursor is the file list's highlight bar laid over the saved window.

## Where the menu is run

All in [clear.c](../games/tla/src/scene/clear.c), the File Screen:

| From | Call | What happens to the result |
|---|---|---|
| **New Game**, after the book is chosen | `mnPacksMenuRun(0, 0)`; after Free Roam is chosen `mnPacksMenuRun(GS_PACK_FREE_ROAM \| GS_PACK_WORLD, 0)` | Stored in the new file. B goes back to the File Screen. |
| **Packs** icon, after a saved file is chosen | `mnPacksMenuRun(packs, 1)` | If changed: stored, the Playtest pack's outfit applied (turned on) or taken back (turned off, `gmPackPlaytestTakeBack`: the relics from all eight, one Hermes' Water or Empty Bottle in Book 1 if the party holds one more than the story has given, and the stats worked out again), and the file written back at once. |
| **Debug**, after the book is chosen | `mnPacksMenuRun(0, 0)` | Stored in the test file; B keeps none. |

The Packs icon says so when the build has no packs, and when no file is saved.

**The book question.** New Game asks `mnBookMenuChoose(BOOK_MENU_FOR_NEW_FILE)`: three rows,
"Book 1: The Broken Seal", "Book 2: The Lost Age" and "Free Roam" (`MsgGsMenuFreeRoam`, in all
six languages' files, English in each as the packs' other texts are). Free Roam returns
`BOOK_MENU_FREE_ROAM`, and the file is then a Book 1 file with bits 7 and 3 set, which is what
choosing the Free Roam row of the Packs menu made it before playtest 169. Debug's and Battle's
book questions (`BOOK_MENU_FOR_NEW_GAME`, `BOOK_MENU_FOR_BATTLE`) keep two rows: a Debug file's
packs menu has no Free Roam row either, so a Debug file cannot be a Free Roam one.

## Packs and the hand-off from Book 1 to Book 2

Finishing Book 1 resets the state with `gmMainRoutineStateInitDefaults()`, which clears the packs.
The hand-off (`CLEAR_BOOK1_HANDOFF` in clear.c) saves `packs[0]` and `packs[1]` before that call
and puts them back after, so a file keeps its packs into Book 2. A pack meant to span both books
depends on this.

A new game of either book also starts from `gmMainRoutineStateInitDefaults()`; the packs are
chosen after it.

## Extras: a row for each pack

(The editor build shows three rows of its own first: `Editor save: what it holds`, `Sprite
editor` and `Consolidate saves into one`; they are numbered after the packs' rows, so the rows
below keep their numbers. [bigsave-test.md](bigsave-test.md).)

Extras (`mnExtrasMenuChoose` in [screens_save.c](../games/tla/src/window/screens_save.c)) lists
four fixed rows (The Broken Seal's credits, The Lost Age's prologue, its credits, and the build's
own page) and then **a row for each pack, by the pack's name** (hidden packs too: Free Roam's row
and its notes, `MsgGsPackNotesFreeRoam`, are here). It shows five rows at a time and
scrolls as the cursor passes the first or last, going round from the last row to the first.

Choosing a pack's row shows that pack's notes: message `MsgGsPackNotes` plus the pack's number,
so the messages `MsgGsPackNotes`, `MsgGsPackNotes2`, and so on in `games/book1/text/*.po` (all six
languages) must be consecutive and in table order. Lines are at most about 27 characters, three to
a page. After the notes, or the build's own page, Extras opens again on the same row
(`extrasRow` in [clear.c](../games/tla/src/scene/clear.c)).

A pack's notes say what it changes and, for a pack made from another author's work, whose work it
is and that it is included with their permission. Whenever a pack gains or changes a feature, its
notes are updated in the same round.

The old single "Pack Notes" row, which paged through every pack in turn, is gone; its label
message `MsgGsMenuPackNotes` is left in the text files unused.

## The Reloaded pack

Golden Sun Reloaded is Caledor's rebalance of both games, included with their permission; its notes
in Extras say so. The hack's ROMs are not in the repository. What is:

- `tools/gs-packs/reloaded.py CLEAN.gba RELOADED.gba [--check]` reads the hack's tables out of the
  patched Golden Sun ROM and writes them, in this build's layouts, to
  `games/tla/src/book1/reloaded_tables.inc`. `--check` turns the clean ROM's tables the same way
  and requires them to equal Book 1's own tables in the build byte for byte, which proves the
  turning. Add a table to it only with that check passing.
- `GS_BOOK1_RELOADED` (definitions.h) is the test for "a Book 1 file with the pack on". Each of
  Reloaded's rules is written in the engine under it, beside the game's own.

**The tables and the code go together.** Reloaded's numbers are written for its own rules: its
class multipliers are twentieths where the game's are tenths, so its class table without its rule
doubled every stat. Bring a table in only with the code that reads it.

What Reloaded changes in Golden Sun was read out of the two ROMs on 4 December and is written
down in [docs/reloaded/](reloaded/): `tbs-stat-code.md`, `tbs-battle-rules.md` (every changed
function, with addresses), `tbs-data.md` and `tbs-text-changes.tsv` (its 226 changed messages).
Those are the specification; check a rule against them before changing it.

Done for Book 1 (playtest 132):

- Tables: classes, characters, items, abilities, element presets, enemies, and the two tables of
  status chances. Items, abilities and presets are The Lost Age's tables with each field Reloaded
  changed set to its value; the enemies are Book 1's rows found by their contents.
- Stat rules (`game_units.c`, `game_levels.c`): fixed level-up gains, class multipliers in
  twentieths, element cap 255, Defense and Resistance stages, the equipment effect that adds to
  status chances (kept in `UNIT.unused[0]`), the class's share of Psynergy damage (kept in
  `UNIT.unused[1]`).
- Battle rules (`battle_ability.c`, `game_battle_arithmetic.c`): status chances and their roll,
  Psynergy power growing with max PP, summons' share of max HP, Total Defense, revival, the
  effects Reloaded gave new meanings (`btReloadedEffect`), durations of two-stage boosts and the
  curse, Luff's seal, Ember, the haunting's backlash.

Added in playtest 133: the smaller rules (a deluded unit never unleashing and missing 180 times
in 256, healing's halved element bonus, the early end of stat changes and statuses, the stronger
summons held back on a battle's first two turns in `btRun`, revival and exact stat items from the
menu, the item screen's amounts for two effects, the status screen's Resistance); the Djinn and
shop tables and the two changed formations; and 218 of its 226 reworded messages
(`tools/gs-packs/reloaded_text.py` writes them at the end of the text files and
`mnMessageFind` reads them in place of the build's own).

Not done for Book 1: the eight reworded lines of dialogue; eleven icons; the battle animations it
gave 33 abilities (`AbilityBattleEffects`, numbered differently in the two games); two rare-item
entries; nine World Map cells whose encounter region it changed; cosmetic changes (menu layout,
Djinn sheets in two animations, one battle sprite's palette); one byte it sets in ten enemy rows
(offset 30, spare in the clean ROM, no reader found). Nothing has been compared with the hack
itself running.

**The Lost Age half** was read out on 4 December (`tla-code.md`, `tla-data.md`,
`tla-text-changes.tsv` and the `tla-*.txt` lists in `docs/reloaded/`). Most of its rules are the
Golden Sun half's, so the tests are `GS_RELOADED` (the pack is on), with `GS_BOOK1_RELOADED` and
`GS_BOOK2_RELOADED` where the halves differ.

Done for Book 2 (playtest 134):

- Tables, each the hack's own whole (`reloaded.py` with the third ROM, `reloaded2_tables.inc`):
  items, abilities, enemies, classes, characters, Djinn, element presets, shops, formations,
  experience, summons, the class series by elements, and the share of max HP each ability adds.
- The shared rules switched on for both books, and the differences: Shade against Psynergy and
  summons (Total Defense as the game has it), the summons' table and the class share on every
  power, effect 40 (Attack up four stages), four more effects, Aroma and Ether, Bind's bias and
  exact stat items left to Book 1, the classes worked out by character (`gmClassDetermine`), and
  summons held back over a battle's first six turns.
- All 633 reworded messages, dialogue too (`reloaded_text.py`, searched by halves in
  `mnMessageFind`).

The held-back summons are cut from the party's summon mask, which is also the only record of the
summons learned from tablets; `btSummonUpdateAvailability` keeps those in
`MainRoutineStateWork.unused` (a spare saved word, the one the hack uses) and puts them back.

Added in playtest 135: a Book 2 file's 500 coins and Piers's Frost in place of Douse
(`gmReloadedBook2Begin`, called once the packs are known); Poseidon's three rows and Dullahan's
(`btAIChooseAction`); Chill and Mud changing places (the two scenes alter their own placement and
cue tables in memory as they hand them over); and eight more tables copied whole and read through
`GS_TABLE2` (chest and spot contents, the forge, the scene and World Map encounter rules, the
rare-item counters, weapon kinds, battle sprites, and the battle animations, which both books read
with the pack on since they number the abilities alike).

Added in playtest 136: the icons of both books (`reloaded_icons.inc`; `mnReloadedIcon` in
`window_icons.c`: Book 1's item and ability tables name the pack's pictures by numbers from 0x200,
since the two games number their icons differently, and Book 2's pictures stand for the game's
icons of the same numbers, nine of them new) and the World Map cells whose encounter region
changed (`fdWorldMapGetBattleEnvironment`: 85 in Book 2, nine in Book 1).

Left out, all small: Book 1's two rare-item entries; the
landing and beach flags of eleven of Book 2's changed cells where anything but the battle
environment reads them; the Blue Crab's scale and one Merman animation; the hack's cosmetic
changes to battle effects and menu layout. Three faults of the hack's own are not copied: its
turn counter in the sound work area (the turn is btRun's own here), a new game's message speed,
and effect 75's jump into the middle of a handler (plain Attack down is used). Two packs, this and
the one planned from Fallen Star and Risen Star, are to name each other in `conflicts`.

**Nothing has been compared with the hack running.** Every rule was written from its machine
code. What to look at first in a comparison: a character's stats at the same level and class; a
Psynergy's damage against the same enemy; whether a status takes on an ordinary enemy and on a
boss; a summon's damage and which summons a battle's first turns offer; revival; an enemy's stats
and drops; shop stock; class names as Djinn are set.

The Debug file now asks its packs before it makes its party, so a pack shapes the party.

A table added to `reloaded.py` needs a placeholder in `reloaded_tables.inc` first (an empty array
of its name), since the tool reads the build and the build needs the table.

The first five packs' notes are the messages `MsgGsPackNotes` and on; this pack's is
`MsgGsPackNotesReloaded`, at the end of the text files, and `clear.c` picks it by the pack's
number. A seventh pack needs the same.

## The Fallen & Risen Star pack

Golden Sun: Fallen Star (for Book 1) and Risen Star (for Book 2) are VanishMantle's hacks,
included with their permission as one pack, `GS_PACK_STAR`; its notes in Extras say so. It and
Reloaded name each other in `conflicts`. What the two hacks change was read out on 4 December and
is in [docs/star/](star/): `fallen-code.md`, `fallen-data.md`, `risen-code.md`, `risen-data.md`,
the two text lists and Risen Star's table lists.

**They are tables and text.** Neither hack changes a scene (every scene unpacks to the game's
own; the hacks' editor only packed them again), an icon or a map. Fallen Star changes no code but
five stray bytes; Risen Star changes six small things.

How it is built:

- `tools/gs-packs/reloaded.py --pack star CLEAN.gba FALLEN_STAR.gba RISEN_STAR.gba` writes
  `star_tables.inc`, `star2_tables.inc` and `star_icons.inc`, the twins of Reloaded's files, with
  every name Star in place of Reloaded. The engine reads either pack's table of a name through
  `GS_PACK12(name)` under `GS_REBALANCED` (definitions.h), so a table both packs have needs
  nothing more.
- For Book 1 the tool also writes what only Fallen Star changes: its four new enemies, given
  spare rows of The Lost Age's enemy table (`SPARE_ENEMY_ROWS`; `docs/star/fallen-enemy-rows.tsv`
  lists every row); Book 1's formations (the clean table, turned, must be Book 1's own); and The
  Lost Age's battle sprites, battle animations, experience table and summons with Fallen Star's
  changes, the sprite and animation numbers turned to The Lost Age's by the rows both games hold.
- `tools/gs-packs/reloaded_text.py` writes both packs' text: Fallen Star's 299 names and
  descriptions and Risen Star's 637 messages. From playtest 140 nothing of either pack's text
  is left out: Reloaded's eight reworded lines of Book 1's dialogue are in (a line of Book 1's
  own is numbered 12463 on from its number in The Broken Seal), and the banners Fallen Star and
  Risen Star show in place of the saving messages (the user: "Let's include the exact language of
  the mod. Let's use the version banners while saving for FS and RS.").
- Risen Star's rules, under `GS_BOOK2_STAR`: HP and PP up to 9999; the curse lasting four turns;
  the four of Book 2 taking class series twenty on and two more class items (`gmClassDetermine`);
  Jenna knowing Move and Piers not knowing Douse (`gmReloadedBook2Begin`, clear.c); the battles'
  random numbers started from the play time as a file loads. Both packs give battle effect kind
  48 a handler (`battle_effect_dispatch.c`).

Left out: Fallen Star's rare-item
stock numbers for 23 items (The Lost Age counts rare items its own way); its five stray bytes in
the Djinn trade preview. Risen Star starts all eight at level 50 with an experience table that
holds 1 at nearly every level, and turns two dungeons' random battles into boss fights by their
formations and encounter rules: both are its design and are carried as they are. Nothing has been
compared with the hacks running.

**The game's bank of code is nearly full.** `game.o` (0x080ad000 to 0x080c8000) had 24 bytes free
when this pack went in; the expanded build now keeps The Lost Age's experience table with its own
tables (`experience_table.c`, `GS_MOVED_TABLES`), which left about 3 KB. A function called from
one overlay only can live in that overlay (`gmReloadedBook2Begin` does).

## The Free Roam pack

Free Roam is chosen as a book is, not in the Packs menu (playtest 169): New Game, then "Free
Roam", the third row of the book question; the Packs menu that follows offers Playtest and
Quality of Life. Inside, it is still pack bit 7 on a Book 1 file with the World pack (bit 3), so
every `GS_FREE_ROAM` test, the saves made before and the File Screen's "FR" badge are as they
were. The keys for a new Free Roam file from power on, as the test helpers press them:
`wait:300 mash:START:600 wait:120 press:A wait:60 press:DOWN wait:15 press:DOWN wait:15 press:A
wait:60 press:START wait:20 press:A wait:100 press:START wait:20 press:A wait:1000`.

A new file with it starts after the story (`scPackFreeRoamStart` in
[clear.c](../games/tla/src/scene/clear.c)): Vale's plaza, all eight at level 60 (30 until playtest 159; an older file is brought up as it is continued) with what each
starts with, the seventeen items that give Psynergy handed round and equipped, Ivan's Reveal, and
the story flags of [free_roam_flags.tsv](../tools/gs-packs/free_roam_flags.tsv). It needs the
World pack, which the choice brings, and conflicts with both rebalance packs and both Prologue
Skips; it is `GS_PACK_HIDDEN`, so the menu neither turns it on or off nor lets those four on or
the World pack off in its file.

**A file of both books (playtest 147).** A Free Roam file's `book` is the book of the scene that
is running. `syFreeRoamFollowScene` ([system_flags.c](../games/tla/src/system/system_flags.c)),
called by `gmMainRoutineRun` as each scene loads, sets it from the scene's row of the scene table
(325 to 529 are Book 1's); a battle or a minigame keeps the book of the scene it began in, and the
title and the File Screen leave it alone. So everything that goes with a place (maps, scripts,
exits, encounters, enemies, shops, treasure, music, area names, the flags' numbers below) is asked
of the right book by the same tests of `book` as before. What must not change at a door tests
`GS_FILE_IS_BOOK1` ([definitions.h](../games/tla/include/system/definitions.h)): a Book 1 file
that is not a Free Roam file. By that test a Free Roam party's classes, character definitions and
class names are The Lost Age's everywhere, and the hand-off to Book 2 and the debug menus do not
take the file for a Book 1 file. The party still sets out with The Broken Seal's starting levels
and equipment (the pack is set aside while the characters are made, `clear.c`). The File Screen
reads a file's packs with its book (`BUP_SUMMARY_PACKS`) and shows such a file as **FR**; the area
beside it is named by the saved scene's book.

**The World Map is The Lost Age's own scene.** Book 1's World Map scene is not loaded in a Free
Roam file, but for the visit to Crossbone Isle (its entrances 74 to 77, which keep Book 1's own
world as before). What that scene knew is read out of its source by
`tools/gs-packs/free_roam_places.py` into `free_roam_places.inc` (three lists in the ROM,
`games/tla/src/book1/tables.c`, described in
[free_roam.h](../games/tla/include/book1/free_roam.h)), and The Lost Age's scene has the pack's
part in `games/tla/src/book1/scene/shared/free_roam_world_map.c`:

- **Out of a Book 1 place.** A Book 1 scene leaves for Book 1's World Map by entrance N as
  always; `syFreeRoamFollowScene` makes that The Lost Age's World Map at entrance 128 + N, and
  the scene's `scGetEntrances` puts the party where Book 1's entrance N does, 4,096 pixels
  further east and south (`FreeRoamEntrances`). The story's own entrances (the caravan, the
  crossing, the lighthouses lit, the ending) are given the ordinary arrival nearest each.
- **Into a Book 1 place by its picture.** The 39 pictures of Book 1's towns and caves
  (`FreeRoamAreas`) are made and released as the camera passes, as The Lost Age's own are; the
  leader touching one raises step cue 204, and the place is entered by the entrance Book 1's
  scene takes, the other one from the other side for the places with two (Vault's north gate
  and Kolima's east edge with the Quality of Life pack only). The Lost Age's own six pictures of
  Book 1's lands, which lead nowhere, are not placed in such a file.
- **Into a Book 1 place by a cell.** Twelve of Book 1's place codes are ways in (the deserts,
  the Alpine Crossing, Mogall Forest's sign, Venus Lighthouse, Suhalla Gate, the barricade's
  east side). `fdWorldMapWriteLayerMetatileTile` lays them over The Lost Age's cells 8 tiles
  along as codes 192 to 203, which no cell or picture of The Lost Age's raises
  (`FreeRoamCellDoors`); Book 1's other coded cells are cleared, since The Lost Age's map still
  has The Broken Seal's numbers on most of them and would take them for its own Djinn's grounds
  and exits. The ship passes over them.
- The Lost Age's own places and cues are as in Book 2, in the state the finished-story list
  below leaves them. Echo's lesson does not play in such a file.

The overlay of The Lost Age's World Map must end before 0x02010000 like Book 1's; the link now
fails if any overlay of the expanded build passes it. About 2,100 bytes are left in this one.

**The map.** With the pack on, the mountain between the coast road west of Vale and Vale's valley
is gone, a road runs through the gap and trees fill the rest. The changed cells are listed in
[free_roam_world.tsv](../tools/gs-packs/free_roam_world.tsv) (The Broken Seal's cell column and
row, the layer, the cell's four small tiles); `tools/gs-packs/free_roam_world.py` gives each the
metatile with those four tiles, adding the ones The Lost Age lacks after the snow view's, and
writes `free_roam_world.inc`, which `fdWorldMapWriteLayerMetatileTile` lays over the tile as it is
loaded. What may be walked on follows from the small tiles, so nothing else has to change. A
layer has 256 small tiles and no more can be added: new ground is made by recombining them. Run
the tool after `snow_view.py` if that one's count of added metatiles changes.

The road is also the flying ship's way in from the sea (the user, 6 December: "The boat can't fly
over trees, so a path is needed"): the ship flies over grass, sand and water but not forest or
mountain, so no forest stands within a small tile of the road. Keep that when changing the cells.

**The ship.** A Free Roam file has The Lost Age's own ship on The Lost Age's World Map, moored at
`FREE_ROAM_SHIP_X/Z` ([world.h](../games/tla/include/book1/world.h), Book 1's pixels; the file
holds them 4,096 further on). The start sets three of The Lost Age's flags for it by their own
numbers (`scFreeRoamSetShipFlags`, `clear.c`): `FLAG_SHIP_CAN_SAIL`, `FLAG_SHIP_FLIES` and
`FLAG_SHIP_TOOK_OFF` (the first flight's scene is behind it), with 0xaa7
(`FLAG_FREE_ROAM_BOTH_BOOKS`) to mark the file. A file of an earlier playtest is brought over as
it is loaded (`scFreeRoamMoveFlags`): the flags, the mooring moved, the party's classes worked
out again; one saved on Book 1's World Map arrives afresh by the entrance it last came onto the
map by. The stopgap ship in Book 1's World Map scene
(`games/book1/src/scene/shared/free_roam_ship.c`) is no longer reached.

**The Djinn.** A Free Roam file has all seventy-two from the start (`scFreeRoamGiveDjinn`):
each element's eighteen go to its two Adepts, nine each, set, and every Djinni's found flag is
set. `FLAG_FREE_ROAM_ALL_DJINN` (0xaa8) marks a file that has had them.

**No treasure chests.** A Free Roam file has no chest and no Mimic in either book (the user,
6 December: "every treasure chest should be removed completely"). `fdPlaceTreasureSpots`
([field_engine_treasure_spots.c](../games/tla/src/field/field_engine_treasure_spots.c)) makes no
actor for a row of kind `CONTAINER_CHEST` or `CONTAINER_MIMIC`, and lets go a chest a Book 1
scene stands on the spot itself; the rows are not taken out, because a scene names its other
treasure by its place among them (`FIELD_TREASURE_ACTOR + n`). Nothing of a chest is in either
book's map art, so that is all there is to see, and the spot can be walked over. A Book 1 chest
also has an examine cue on its metatile: `fdFreeRoamChestCue` is true of it, and the search
(`fdActorGetCueMetatileAheadOfCurrent`) and Reveal's markers pass it over, so A there opens the
menu as on bare ground. Psynergy Stones and summon tablets are as before. Four of The Lost Age's scenes that reach for a chest's actor
without asking whether it is there now ask (Champa, the Madra Catacombs' bookshelf, the Lemurian
ship's hold, Jupiter Lighthouse's upper hall). What only a chest gave is not given by
anything: each such door is opened by its own flag in the two lists below (the Ruin Key's red door
in the Madra Catacombs, the Aquarius Stone's pool and door in Aqua Rock, Sol Sanctum's Small Jewel
statues, Babi's Mystic Draught, Tret's Hermes' Water), so no key item is handed out at the start.

**No finds.** Nor is anything found in a jar, a barrel, a wooden box, an oven, a bed, a grave,
a pillar, a pond or on or in the ground, in either book (the user, 6 December: "no items in jars,
barrels or on the ground. Though examine text can remain"). The Lost Age's such finds are rows of
`SceneItems` (33 jars, 24 barrels, 14 boxes, a grave, 44 on or in the ground, 5 ponds), each with
the flag set as it is taken: `fdFreeRoamTakeFinds`
([field_engine_treasure_spots.c](../games/tla/src/field/field_engine_treasure_spots.c)) sets the
flag of every such row of every scene by its own number, as each scene loads and before its cues
and placements are asked for, so each of The Lost Age's scenes is as it is once its finds are
taken, a state every scene already has: no actor, no icon on the ground, no sparkle under Reveal,
and the jar's own "but didn't find anything". `fdPlaceTreasureSpots` also makes no actor for such
a row. The story's own among them (the three prongs, the Red and Blue Keys, the Dancing Idol, the
Tomegathericon, both Mythril Silvers, the Golem Cores, the Dark Matter, the Cloud Brand, the
ponds' rusty weapons) are therefore not to be had; the doors and trades they opened are opened by
the flag list below. Book 1's finds are examine cues (25 jars, 31 barrels, 5 boxes, 3 ovens, 2
beds, 2 graves, a pillar, Tolbi's jar and the Turtle Boots' ground): `fdBook1ExamineFind` answers
each as emptied and Reveal's markers pass them over; their flags are left alone. Scoop turns
nothing up on bare ground either (`field_psynergy_scoop.c`). What a scene's own script hands over
is the scene's affair and is as before.

**Book 1's battles on the map.** On The Lost Age's World Map a Free Roam party on foot meets Book
1's battles where Book 1's own World Map has them. The rule is by the cell (32 pixels): the cell
of Book 1's map for the spot (8 tiles back west and north) has one of Book 1's eight encounter
regions (`FreeRoamRegionRows` and `FreeRoamRegionRuns`, `tables.c`, written by
`tools/gs-packs/free_roam_regions.py` from `games/book1/src/world/blocks.tsv`: 6,290 cells).
There Book 1's rules decide wholly, no battle included; on every other cell (the sea, The Lost
Age's own lands, and the land of that square only The Lost Age walks, such as the coast west of
Vale where the ship lies), and aboard the ship, The Lost Age's rules stand, and flying has none.
`fdEncounterRollWorldMap` ([field_engine_encounter.c](../games/tla/src/field/field_engine_encounter.c))
makes the roll with the file's book set to Book 1 (rules, zone, rate, formation, tune, backdrop)
and puts it back; the ground is The Lost Age's cell's, the snow told by Book 1's region. The
formation is marked `FREE_ROAM_BOOK1_BATTLE` (0x4000), and `syFreeRoamFollowScene` makes the book
Book 1 as the battle loads, so the enemies are Book 1's rows; the World Map loaded after it sets
the book back. The battle's tune is one of Book 1's own songs (`Book1SongMap`, most often
`MUS_BATTLE`, 766), which `sySoundPlay` finds only while the book is Book 1, and it is first
asked for on the map, as the screen closes: `fdStartEncounterTransition`
(`script_commands_exit_animations.c`) plays it with the book set to Book 1 for that call. (Until
playtest 162 it did not: The Lost Age's song table has an empty row at that number, so nothing
started, the World Map's tune played on through the battle, and the battle did not start the
song either, its number being the one already current.) The tunes otherwise are The Lost Age's
own rules: on foot `MUS_JOURNEY_TO_SAVE_THE_WORLD` everywhere, since `FLAG_REUNION` is set
(`SceneMusicRules`), and in a battle of The Lost Age's lands `MUS_BATTLE_THE_BROKEN_SEAL`
while Isaac is in the front row without Felix (`fdEncounterSelectBattleMusic`). The party's classes and Djinn are the file's and do not change.

**Defeat.** The Broken Seal's restart rules were not in this engine: a Book 1 scene set no
restart point, and a defeat with none led to scene 0, the title. In a Free Roam file
`fdSetRestartPoint` reads them for Book 1's scenes (`Book1SceneRestartRules`, `tables.c`), and the
file starts with Vale's Sanctum as its restart point (`scFreeRoamSetRestartPoint`, `clear.c`; a
file loaded with none takes it too). A plain Book 1 file is as it was, with none.

**Flags by book.** A Free Roam file is to play both books' places, and the two games use the same
flag numbers for different things: from 0x800 up, at 0x180 to 0x1ff and in the shops' rows. In
such a file, while it is in Book 1, `syGameFlagOfBook` ([system_flags.c](../games/tla/src/system/system_flags.c))
keeps each of Book 1's flags of those kinds so many numbers along, where The Lost Age has none:

| Book 1's flags | Kept at |
|---|---|
| story, 0x800 to 0x9ff | 0xc00 to 0xdff |
| treasure, 0xec0 to 0xfff | 0xac0 to 0xbff |
| places visited, 0x180 to 0x1ff | 0xe80 to 0xeff |
| shops' rows, 0x400 to 0x439 | 0xe07 to 0xe40 |

Everything that reads or sets a flag goes through those functions, so Book 1's scenes and the
flag lists are unchanged. Code that reaches into `GameFlagBytes` itself must mind this, and so
must code that names a flag of the other book than the scene's: `GS_FLAG_SET_AS_NUMBERED` and
`FREE_ROAM_BOOK1_STORY_FLAG` (free_roam.h) are for that. 0xaa6 (`FLAG_FREE_ROAM_FLAGS_BY_BOOK`)
marks a file kept so and 0xaa7 a file of both books, 0xaa8 one that has its Djinn and 0xaa9 one that has The Lost Age's
finished-story flags; 0xaaa to 0xabf are still free.

**The flag list.** `free_roam_flags.tsv` has every named story flag of Book 1 (0x800 to 0x9ff)
with whether the start sets it, its kind and the reason, read out of the scenes' code;
`tools/gs-packs/free_roam_flags.py` writes the set ones to `free_roam_flags.inc`. To change the
state a place starts in, change the `set` column and run the tool. The kinds: SET (a milestone
true once the place's story is done), CLEAR-TRANSIENT (on only during a stretch of the story, or
a branch not taken), CLEAR-PUZZLE (a dungeon puzzle left to solve), CLEAR-OPTIONAL (optional
things left to do, Crossbone Isle among them), DECIDED (chosen against the plain reading; the
reason says why).

**The Lost Age's list.** `free_roam_book2_flags.tsv` is the same for Book 2: every flag from 0x800
to 0xebf that The Lost Age's code or data uses (611 rows, the computed ranges one row a number)
and three treasure flags above that range, with the same columns and kinds; the same tool writes
the set ones to `free_roam_book2_flags.inc`. `scFreeRoamSetBook2Flags` (`clear.c`) sets them by
The Lost Age's own numbers (`GS_FLAG_SET_AS_NUMBERED`: the file's book is Book 1 at the start,
when the flag functions would take them for Book 1's), once a file: at the pack's start, and as a
file of an earlier playtest is loaded, after its Book 1 flags have been moved. 0xaa9
(`FLAG_FREE_ROAM_BOOK2_FINISHED`) marks a file that has had them. The same function sets
`FLAG_REUNION` (the flag alone, not the reunion's function), teaches what the four tablets teach
(Reveal to Sheba, Sand to Felix, Parch to Piers, Blaze to Jenna; the tablets' flags are set so
that their scenes do not play), and clears Book 1's 0x879 in an older file.

What the list leaves each of The Lost Age's places as:

- Every story scene has played and every story boss is beaten (Chestbeaters, King Scorpion,
  Briggs, Aqua Hydra, the Serpent, Avimander, Poseidon, Moapa, Karst and Agatio, the Flame
  Dragons). Optional bosses and finds are left (Valukar, the Sentinel, the Star Magician,
  Dullahan, the Mad Plants).
- Gates the story opens are in their opened state: Madra's gate and drawbridge guards, the
  Kibombo Mountains' watchers gone and the village by day, the Gabomba Statue's mouth and
  passages, the Alhafran Cave's inner part, Gaia Rock's entrance faces, Aqua Rock's moai and
  drained pool, the Sea of Time calm, Lemuria's guards aside, Shaman Village's gate and doors,
  Loho's wall and the Northern Reaches' ice broken, Jupiter Lighthouse's main gates and its red
  and blue doors, the Anemos Inner Sanctum's door, the thawed Mars Lighthouse with its four
  flames lit and the way to its aerie open.
- Hand puzzles (pillars, weeds, dug spots, the inner rooms of the Rocks and lighthouses) are left
  to solve: the party has every Psynergy. Air's Rock is wholly left so.
- Alhafra is as after Briggs has sailed (only that state opens the cave's inner part and leaves
  no scene waiting on the pier): the town's boat is gone. Champa is fed. Prox is as before its
  beacon (`FLAG_MARS_BEACON_LIT` left clear: set, Prox cannot be saved in and its clan bars the
  road north, and the farewell that leads to the credits opens).
- The Trident waits over Obaba's forge (the three prongs count as taken); the Magma Ball and the
  Sea God's Tear are left where they lie (neither is a row of `SceneItems`); the islets' trade is
  done by its flags.
- The data-transfer flags (0x800 to 0x826) are all clear: nothing was transferred. Set,
  `FLAG_TRANSFERRED_WON_COLOSSO` would have gladiators ambush a party with Isaac in it.

**What is done by code and not by flags.** In The Lost Age's scenes (each a test of
`GS_FREE_ROAM` under `GS_EXPANDED`): the step before Mars Lighthouse's beacon does nothing
(`mars_lighthouse_aerie.c`), so no voice speaks and the Doom Dragon's battle and the ending do not
start; Jupiter Lighthouse's top is quiet by its flags alone. Lemuria's House of the Senate, which
the story locks for good, is not locked (`lemuria.c`). Alhafra's two manor soldiers stand either
side of the door, where they stand once Briggs is caught, not in it (`alhafra.c`). Landing at
Lemuria's quays leaves Isaac the leader (`lemuria_entrance.c`). `fdActorLookup` gives the leader's
actor for `ACTOR_FELIX` when Felix has none, since The Lost Age's scripts name the leader so. In
Book 1's: Kalay Tunnel's fence beside the guard is drawn open as the guard leaves it for Hammet
(`kalay.c`; the flag alone only turns the guard), and the man below Sol Sanctum stands aside
(`sol_sanctum_entrance.c`; the game has no such place for him). Nothing in The Broken Seal gates the top of Venus
Lighthouse, so with the pack on its scene does not play, Saturos, Menardi, Sheba and Felix are
stood out of sight and the step before the beacon does nothing (`venus_lighthouse_aerie.c`).
Mercury's top is quiet by its own two flags.

**Decided on the way** (also in the list): the flag for the party's return from Venus Lighthouse
is left clear, since set it walls Lalivero's north gate and turns the party back at the south
one, and it is what opens the wharf and the ending; no Black Orb is given. Sol Sanctum's
door is unlocked (0x879 left clear) and its rooms are open, still rumbling as after the eruption
(0x814 stays set: clear, the star room's scenes are armed); the portal to the star room stays
shut. Lunpa's south gate and fortress guards, Lalivero's wharf and the Tolbi-bound ship have no
opened state of their own and are as they were. Vale and Vault are in their state after Kalay. No ship crosses the
Karagol (Colosso is over); the cave under Gondowan is the way round and its two puzzles are
solved.

**Since playtest 152** (these replace what is said above where they differ):

- **Prox is calm.** `FLAG_MARS_BEACON_LIT` (0xa3d) and 0xa3c are set, and `prox.c` tests
  `GS_FREE_ROAM` for what the flag would otherwise bring: saving and Retreat stay allowed, the
  three villagers stand either side of the road north, the farewell party is not placed and
  `scProxSayFarewell` returns at once. Mars Lighthouse's outside and ledges have no rain. The
  World Map round Prox keeps its blizzard look, which goes by the map's region, not the flag.
- **Lunpa's south gate is open.** The game has no opened gate, so one is made: four new metatiles
  in `b1_lunpa` (a gate post each side, nothing between), drawn over the gate's leaves by
  `lunpa.c` with the two middle columns walkable. The fortress gates' guards stand a step
  further out and neither warn off nor catch the party.
- **No Psynergy Stones and no tablets; every summons known.** `FREE_ROAM_KEEPS_SPOT` keeps
  nothing now, so `fdFreeRoamTakeFinds` sets the stones' and the tablets' flags too and no actor
  is made for them; a Book 1 stone's cue is passed over like a chest's. A tablet's flag is its
  summons' number, but the flag only marks the tablet as read: a summons is known, and listed
  in battle, by its bit of the party's summon mask (`gmSummonLearn`, bits 16 to 28;
  `gmSummonListLearned`). `scFreeRoamTeachSummons` (`clear.c`) sets the thirteen flags and
  learns the thirteen summons at the start and on Continue (until playtest 162 it set the flags
  alone, and the party knew none of them). The sixteen of both books are earned by the Djinn
  held, as ever, and the list is the same whichever book the battle is of.
- **The map west of Vale tidied:** the forest scraps left by clearing the ship's corridor are
  gone, forest edges redrawn and lone trees kept whole (`free_roam_world.tsv`, 69 cells).

**Editing the map by hand.** `tools/gs-maps/world_tiled.py export` writes the World Map as a
Free Roam file has it (three tiles by three round Vale unless told otherwise) to
`out/tiled/free_roam_world.tmx` for Tiled (mapeditor.org); after painting and saving there,
`tools/gs-maps/world_tiled.py import` rewrites `free_roam_world.tsv` from it and runs
`free_roam_world.py`. Two layers of small tiles, each with its own sheet of 256; see the tool's
own notes. The road west of Vale must stay clear of forest for the flying ship.

**The map editor (in the game).** In a Free Roam file, on The Lost Age's World Map and on foot,
holding L (the view zooms out) and pressing SELECT opens an editor at the party's place; START
leaves it, back to where the party stood. It is a scene of its own
([map_editor.c](../games/tla/src/book1/scene/map_editor.c), the row `MapEditor` after Book 1's in
the scene table, so a Book 2 scene): the same map seen from steeper, nobody on it (the towns'
pictures are the World Map scene's and are not shown), a flashing cursor one small tile in size
that the view follows, and a panel of two lines at the top. The party goes there and back as it
does for a battle (`fdMapEditorOpen`: its actors kept, `FLAG_KEEP_PARTY_POSITION`). It does not
open aboard the ship, in a script, or in any other kind of file.

| Keys | |
| --- | --- |
| Pad | moves the cursor a small tile (16 pixels of the world); held, it repeats |
| R + Pad | eight small tiles a step |
| B, then B | marks one corner, then the other, and copies that patch (both layers), 32 by 32 small tiles at most; twice on one spot copies one small tile |
| A | pastes the clipboard with its top left at the cursor |
| SELECT | what a paste writes: both layers, the ground only, the upper only |
| L + B | takes back the last paste (not past a checkpoint set after it) |
| L + A | sets a checkpoint: the map as it is now, to go back to |
| L + R + START | goes back to the last checkpoint: the edits made since are forgotten, and that checkpoint with them, so the next time goes back to the one before; with no checkpoint, forgets every edit. It asks first and says which (A yes, B no), and writes the cartridge at once |
| START | writes the edits to the cartridge and leaves |

The panel's first line: what a paste writes, the entries used of 510 (edits and checkpoints),
the number of checkpoints (`c2`), the clipboard's size, the cursor's small tile (column, row; the world is 1,024 each way). The second: what was just done,
or the keys in turn.

The edits are the cartridge's, not a file's: they are kept in flash sector 15 (offset 0xF000 of
a 64 KB save file), the one sector of sixteen the saves never use, and are there whichever file
is loaded and whether or not the game is saved. Only a Free Roam file on The Lost Age's map
reads the sector (`syMapEditsLoad`, as the map's view is set up) and only the editor writes it
(`syMapEditsSave`, [system_bup.c](../games/tla/src/system/system_bup.c)); erasing the save files
from the title leaves it. The layout is in
[map_edits.h](../games/tla/include/book1/map_edits.h): the magic `GSME`, a version, a count, a
checksum, then an edit of 8 bytes for each changed cell of a layer (The Lost Age's cell column
and row, the layer in the row's top bit, the cell's four small tiles). The editor works by the
small tile and writes the whole cell it changes, and a paste that changes nothing costs nothing.
The entries are in the order they were made and a later one wins. A checkpoint is an entry too
(column 0xFFFF), kept on the cartridge like the edits, so checkpoints outlast the editor and a
reset; going back to one cuts the list there. Since the last checkpoint a cell of a layer has
one edit, which pasting over it rewrites at no cost; an edit from before the last checkpoint is
left alone and the paste adds another after it, which is what lets the checkpoint bring the
older one back. So a checkpoint costs one entry, and one more for each older cell pasted over
after it. The sector is version 3; a version 1 sector (playtest 154's, no checkpoints) or a
version 2 one (no local maps, below) is read as it is and written back as version 3. At 510 the
list is full: a paste stops where it is,
says so, and can be taken back; a checkpoint is refused.

While such a file is on the map the list is in memory (`FreeRoamMapEdits`, 4 KB the World Map
leaves unused), and `fdWorldMapWriteLayerMetatileTile` lays it over each tile as it is loaded,
after the pack's own cells. Entry number *i* is shown through a metatile of its own, the *i*-th
after the last one `free_roam_world.py` adds (`fdMapEditsInstall`), so nothing is searched. The
metatile buffer has room for 1,191 after those today; if the pack's own list ever leaves fewer
than 510, the edits past the room are kept but not shown. What may be walked on follows from
the small tiles, as for every cell.

`tools/gs-maps/save_edits.py SAVE.sav` reads the sector out of a save file, checks it, writes
each edit into `free_roam_world.tsv` (a cell that ends as The Lost Age's own map has it is
dropped) and runs `free_roam_world.py`; `--list` only prints the edits. It merges every edit
the save holds, the later of two for a cell, and says how many checkpoints lie among them. A save of before the
editor has the sector erased and holds none. Once the edits are built into the game the same
edits still on the cartridge draw what the map now has, and do no harm; forget them in the
editor to have the room back.

**Where the edits are kept, by build.** All of the above is the ordinary build: one list of 510
entries in sector 15, shared by the World Map's editor and the local maps' (below). The
**editor build** (`cut_playtest.py --bigsave`, [bigsave-test.md](bigsave-test.md)) declares the
128 KB save chip and keeps the edits in its second bank instead, the second half of a 128 KB
save file, in two lists:

| | ordinary build | editor build |
| --- | --- | --- |
| World Map's edits | sector 15, with the rest: 510 entries in all | a sector of their own (bank 1, sector 2): 510 |
| local maps' copies, paints, stamps | the same 510 | bank 1, sectors 3 to 15: 4,433, less 341 for each sector of drawn tiles |
| tiles drawn in the pixel editor | none | bank 1, from sector 15 down: 102 a sector |
| sprite frames redrawn in the sprite editor | none | bank 1, any data sector the other two have not reached (the header's `sprites` word says which), about 11 of a person's frames a sector; and bank 0's sectors 6 to 14 once the saves are consolidated |
| checkpoints | one set for both editors | each editor its own |
| "forget all" | every edit | the list of the editor it is asked in |

The World Map's entries are the same 8 bytes. The local maps' are 12 bytes since 8 December
(the store's version 3): the same three kinds with their columns and rows in halfwords, so
that a joined place's size is not what an entry can say (it was 256 cells, and 128 for a
stamp). A store of version 1 or 2 is widened where it lies as the game starts, sector by
sector from the last, and an ordinary build's list is widened as it is carried over; the
ordinary build's own list in sector 15 keeps the 8-byte entries. What still limits a place is
listed in [seamless-maps.md](ideas/seamless-maps.md), "What still limits a place". The layout (a header and its copy in sectors 0 and 1, with
the count, each data sector's sum, and which maps and which chunks of 32 cells each data sector
has something for) is in [map_edits.h](../games/tla/include/book1/map_edits.h), "The editor
build". The World Map's code is the ordinary build's, reading and writing its own sector. The
local maps' editor holds only the list's last entries in memory (254 as it opens, 510 at most;
at 510 it writes them, says "Saving the edits..." and goes on from the last 254), and the
loaders read the list a sector at a time, skipping the sectors the header says have nothing for
the map, or for the chunks being loaded of a joined place. A save from the ordinary build is
carried over the first time the editor build starts on it: sector 15's list is copied into the
two lists and left where it is. `save_edits.py` reads either kind of save file and says which
it read. In the editor build a paint or stamp also takes its cell picture differently (below,
"A paint", the last paragraph).

**Chunks added in the editor (the editor build).** On a joined place the editor build's local
editor adds a row or a column of empty chunks: in a copy mode, L and R held and the pad pushed
outward from the place's outermost row or column, then A (SELECT takes one back, B cancels).
See [editing-maps-by-hand.md](editing-maps-by-hand.md), "Adding chunks from inside the game".

**The map editor on a local map.** In a Free Roam file every one of Book 1's towns, caves and
rooms has the editor too: on foot, with the leader in hand, holding L and pressing SELECT opens
it on the map the party stands in, at the leader's cell; START leaves it, back to the same scene
and place, the map loaded again with the edits. It is a second scene
([local_map_editor.c](../games/tla/src/book1/scene/local_map_editor.c), the row `LocalMapEditor`
after `MapEditor`), with no map of its own: it keeps the one the scene before it had loaded
(`gmMainRoutineRun`) and the book that scene was of. The map is loaded afresh with its edits and
without the scene's own changes (a door a scene copies in is shown shut), nobody is on it, and
it is seen flat: the camera is kept at height 0, so every cell of the grid is drawn at its own
place, where on raised ground the scene shows it some rows further north. It has two kinds of
edit. In copy mode, the one it opens in, an edit is a rectangle of the map's own cells copied to
another place of the same map (nothing is copied to a clipboard). In paint mode (L + SELECT,
below, "Paint mode") an edit is one 8-pixel tile of the map's tileset put on a quarter of a cell,
which makes cell pictures the map did not have.

| Keys | |
| --- | --- |
| Pad | moves the cursor a cell (16 pixels); held, it repeats |
| R + Pad | eight cells a step |
| B, then B | marks one corner, then the other: that rectangle is the one copied (any size) |
| A | copies the rectangle to the cursor, its top left there, cut at the map's edge |
| SELECT | the layer mode, what a paste copies (below) |
| L + SELECT | to paint mode, and from it back to copy mode |
| L + B | takes back the last paste of this map, and the one before it, as long as the list ends with one |
| L + A | sets a checkpoint, as on the World Map |
| L + R + START | goes back to the last checkpoint, as on the World Map (the list is one, so the World Map's edits made since go too) |
| START | writes the edits to the cartridge and leaves |

| Mode | A paste copies |
| --- | --- |
| `All` | the pictures of the three layers and the ground |
| `Pict` | the pictures of the three layers |
| `Grnd` | the ground: the cell's behavior (255 is a wall), its attribute, its shape (height and slope), and the layer and priority it gives someone standing there |
| `Lay0` `Lay1` `Lay2` | the picture of one layer: the ground layer, the middle, the overhead |

The cells a paste would write are shown lighter and darker in turn, and so is the rectangle
copied (the screen's two windows and the brightness effect; the map's own blending is off while
the editor is open). The panel moves to the half of the screen the cursor is not in. Its first
line: the mode, the entries used of 510, the copied rectangle's size, the cursor's cell (the
map's own column and row; on a joined map the joined ground's). The second: the ground of that
cell on the ground layer, its behavior (255 is marked `wall`), its attribute after `a` and its shape after `s`. The third:
what was just done, or the keys in turn. A cell is counted in each layer from that
layer's own start in the map's grid of 128 by 128, so one cursor names the same spot of all
three layers.

Such an edit is one entry of the same list of 510, 8 bytes: the first halfword has bit 15 set
(no World Map edit's column has, and it is never 0xFFFF), the mode in bits 12 to 14 and the
map's row of `MapsWork` in the low twelve; then the source's column and row, the destination's,
the width and the height, a byte each. It says what was copied where, not what the cells hold,
so a rectangle of any size costs one entry. `fdLocalEditsApply`
([field_map_grid.c](../games/tla/src/field/field_map_grid.c)) plays the loaded map's entries in
order as the field engine loads a map, in a Free Roam file on a Book 1 map only: after the grid
is decoded and before any of the scene's own code, so what a scene copies into its map as it
starts lands on top, and a copy may take cells an earlier one changed (a joined place's are
played on its window instead, below). A rectangle may lie over its own copy. The edits go by the map,
not the scene: two scenes of one map both show them (and two rows of `MapsWork` that share a
layout, such as Vale and Vale in the eruption, are two maps here). Taking a paste back, or going
back to a checkpoint, drops entries, writes the cartridge and opens the editor again, which
loads the map with what is left; the rectangle copied and the mode are kept over that (in
`MainRoutineStateWork`, with the scene to go back to). The local maps' cell pictures take the
memory the World Map's list has, so the editor and the loader read the sector into a list of
their own (`syMapEditsRead`, `syMapEditsWrite`).

**Paint mode.** L + SELECT changes between copy mode and paint mode. In paint mode the cursor
moves by the quarter of a cell, 8 pixels, on one picture layer (`Pnt0` the ground layer, `Pnt1`
the middle, `Pnt2` the overhead; a layer the map does not show is passed over), and paints with
the pen: one tile of the tileset, with its flips and its palette row.

| Keys in paint mode | |
| --- | --- |
| Pad | moves the cursor a quarter of a cell (8 pixels); held, it repeats |
| R + Pad | eight quarters a step |
| A | paints the cursor's quarter with the pen; held while the pad moves, it paints every quarter passed. With a stamp for the pen: lays the stamp, its top left at the cursor (once a press; holding A while moving lays no more) |
| B, tapped | picks the pen up from the map: the tile, flips and palette row of the cursor's quarter (as B is let go) |
| B, held while the pad moves | marks the quarters from where B went down to the cursor; as B is let go they become the pen, a stamp (below) |
| R + B | opens the sheet of the layer's tiles (below) |
| SELECT | the next layer to paint |
| L + SELECT | back to copy mode |
| L + B, L + A, L + R + START, START | as in copy mode: take back the last edit, set a checkpoint, go back to the last one, leave |

| Keys on the sheet | |
| --- | --- |
| Pad | moves over the tiles; held, it repeats; the sheet scrolls |
| L, R | the palette row before, the next (0 to 13, round again) |
| SELECT | flips left to right |
| START | flips upside down |
| A | takes the tile, with that row and those flips, for the pen |
| B | leaves the pen as it was |

The panel's first line in paint mode: the mode, the entries used of 510, the cursor's cell and
its quarter (`TL`, `TR`, `BL`, `BR`). The second: the pen and what the map has in that quarter,
each as tile/palette row and `h`, `v` for its flips. The cursor's quarter is lightened and
darkened in turn, and every other half second it shows the pen as a paint would leave it (on
the screen only). The sheet is the 1,024 tiles the layer can show, 32 a row, in the order of
their numbers, drawn with the pen's palette row and flips on the layer's own background while
the other layers and the people are hidden; a tile is numbered as the layer counts it (by its
character base in the map's header), so the same tile of the tileset can have another number on
another layer, and a map whose ground layer counts from the screen's own tiles (Vault's does)
shows the game's letters in the first 512, which are not the map's to paint with:
`save_edits.py` refuses them. Picking a tile up from the map with B is the quick way to the
right tile and palette row.

**The pixel editor (the editor build only).** On the sheet the editor build has more keys, and
its first line ends with what the tile is: `used` (a picture of the map's table shows it,
counting the pictures paints have added), `free` (none does) or `anim` (the map's tileset
animation writes it).

| More keys on the editor build's sheet | |
| --- | --- |
| L + A | opens the pixel editor on the tile |
| R + A | first press: this tile is the source; second press, on another tile: the source's pixels are copied into this one (`Copied to the free slot`, or `Copied over a tile in use`). R + A on the source again forgets it |
| R + SELECT | moves to the next free tile |
| L, R | change the palette row as they are let go (so that they can be held for the keys above) |

The pixel editor shows the tile eight times its size (a pixel of the tile is 8 by 8 of the
screen), under it the 16 colours of the palette row with a small arrow under the one chosen,
and to the right the tile at its real size, once and then three by three to show how it
repeats. The pixel under the cursor is lightened and darkened in turn. Colour 0 is clear (the
layers under it show through): its square has a dot in the middle, in the swatches and in the
enlarged tile.

| Keys in the pixel editor | |
| --- | --- |
| Pad | moves over the 8 by 8 pixels; held, it repeats |
| A | sets the pixel to the chosen colour; held while moving, it draws |
| B | chooses the colour of the pixel under the cursor |
| L, R | the colour before, the next (as the button is let go) |
| SELECT | the next palette row to look at the tile with (0 to 13, round again) |
| L + B | the tile as it was when the pixel editor opened |
| L + SELECT | the ROM's own tile |
| START | leaves; a changed tile is kept (`Tile kept`) |

The panel's first line: the tile and the palette row (`Tile 588/3`), the cursor's pixel
(`3,5`), and the colour chosen (`colour 7`, or `clear`).

What a drawn tile is, and what it changes:

- A tile is 8 by 8 pixels, each a number 0 to 15: a colour of whichever palette row a picture
  shows the tile with. The pixel editor changes the numbers only. SELECT changes the row it is
  looked at with, not the tile; the same tile shown with another row by another picture has the
  same shapes in that row's colours. No colour can be added to a row or changed yet.
- A change shows at once everywhere the map uses the tile, flipped where the picture flips it
  (the tile itself is kept unflipped), in the editor and in the scene. Every map drawn with the
  same sheet shows it too: Vault's cave rooms and Altin Peak's share sheets, for one. A joined
  place has one tileset of its own, so a tile drawn in Vale's joined ground changes that place
  and not the Vale of an ordinary file.
- To make new art without changing a tile in use: find a free tile (R + SELECT), copy a tile
  into it to start from (R + A on the source, R + A on the free one), draw it (L + A), take it
  for the pen (A) and paint with it.
- A tile the tileset animation writes (`anim`) is not drawn: the animation would write over it
  (`Animated tile: not drawn`). Nor are the animation's own source tiles (the fourth sheet).
- On a map whose ground layer counts from the screen's own tiles (Vault's), the letters in the
  sheet's first 512 are not the map's (`Not a tile of the sheets`).
- While a tile is being drawn, 18 other slots of the sheet hold the colour squares; they are
  put back as the pixel editor is left, and the map is not on the screen meanwhile.

Where they are kept: in the editor build's store, 40 bytes a tile (`MAP_TILE`,
book1/map_edits.h, "The drawn tiles"), written as the pixel editor is left or a copy is made.
The tiles take whole sectors from the end of the store's 13 data sectors and the local list
takes them from the start; 102 tiles fit a sector and 341 edits do, so each started sector of
tiles lowers the edits' limit by 341 (the panel's `37/4433` then says `37/4092`), and a tile
that would need a sector the list has reached is refused (`No room: tile not kept`), as an edit
is that would need a sector the tiles have. With 2,000 edits there is room for 714 tiles; with
none, 1,326. Extras, `Editor save: what it holds`, shows both counts and the room left (and the
sprite frames', which share the same sectors: a sector they hold is neither the list's nor the
tiles', and when either needs it the frames are moved to another first). As a map is
loaded its sheets' drawn tiles are written over the ROM's (`fdMapTilesApply`, field_map_grid.c).
A tile drawn back to exactly the ROM's (L + SELECT, then START) leaves the store.

Into the sources: `save_edits.py` writes an ordinary map's drawn tiles into the tileset's
`tiles_a.png`, `tiles_b.png` or `tiles_c.png`, and a joined place's into its `tiles.tsv`, which
`join_maps.py` lays over the place's tileset after numbering it: over the tile it was drawn
over, wherever that tile is numbered now, or, for a tile drawn in a free slot, as a custom tile
(`custom:N`) that keeps a number of its own and that the save's paints name. Once the build has
a tile, the game drops its record from the store by itself the first time a map with that sheet
is loaded: a record remembers what the ROM's tile was when it was drawn (16 bits made of it),
and one whose ROM tile has changed is dropped rather than drawn. (The same rule keeps a drawn
tile from landing on the wrong tile when a joined place's tileset has been numbered afresh.)

What palettes and sprites would need next (not built):

- **Palette colours.** A map's palette is 14 rows of 16 colours, loaded with the sheets; a
  colour is 15 bits. A record of the same store could hold a row (the palette's resource as a
  sheet's is named, the row, 32 bytes of colours: the tiles' record with another kind), laid
  over the palette as the tiles are over the sheets; the pixel editor's swatches would open a
  three-slider screen. To settle first: the map's fades and palette scripts start from the
  loaded palette and would have to start from the edited one; a joined place's rows are fitted
  by the join, so a baked colour has to go back to a map's own row through origins.tsv; and
  rows are shared by many tiles, which the screen should show before a colour is changed.
- **Sprites.** A person or an object is drawn from sprite sheets of frames of many sizes,
  compressed, loaded into the sprite tiles as needed, with 16 colours of a sprite palette. The
  same enlarged view works a frame at a time (a frame is up to 64 by 64: the view must scroll or
  show 4 pixels to a pixel), but the store needs a record per frame of varying size, the loader
  a hook where a frame is decoded, and the tool a way back into the sprite sources. The
  editor would be opened on a person on the map, not from the tile sheet.

**The stamp.** Hold B and move the cursor: the quarters between where B went down and the cursor
are marked (lightened and darkened, as copy mode's rectangle is) and the panel's second line
says `Select` and their size. Let B go and they are the pen: the line says `Stamp 4x3`, the
quarters it was taken from stay marked, and the quarters it would land on, top left at the
cursor, are marked too (cut at the map's edge). A lays it there on the layer being painted
(`Stamped`); SELECT changes the layer and the same rectangle is then copied on that layer, so
a thing drawn on two layers takes a press on each. R still gives eight quarters a step while B
is held. A stamp is 16 quarters (8 cells) a side at most: the marked rectangle stops growing
there, and the panel says `Stamp taken: 16x16 at most`. A tap of B, or a rectangle of one
quarter, picks one tile up as before and ends the stamp, as does taking a tile on the sheet.
Holding A while the cursor moves does not lay the stamp again: each one laid is an entry, and
a stamp dragged a quarter at a time would use the list up and be no pattern anyone wants.
Laying it where it was taken from is refused (`That is where it was copied`).

A stamp is one entry however large, of mode 7 (`LOCAL_EDIT_STAMP`, a `LOCAL_STAMP`), and like a
copy it says what was copied where, not what the tiles are: the first halfword as a copy's; the
source's column and row and the destination's, four bytes, in quarter cells (a cell's column
times 2, plus 1 for its right half); a byte with the width less 1 in bits 0 to 3 and the height
less 1 in bits 4 to 7; a byte with the layer in bits 0 and 1. It is played in its turn
(`fdLocalEditStampCells`, field_map_grid.c): the source's tiles are read as the layer has them at
that moment, all before any is written, so a stamp may lie over its own source; then each cell
the destination touches takes, once, the picture that is its own with those quarters changed,
found in the table or added (a stamp of 16 by 16 touches 81 cells at most, and the editor
refuses one the table may not have room for). It is never rewritten, and it stops the search
for a quarter's own paint as a copy does. A byte counts quarters to 255, which is cell 127: every
ordinary map, and all of the joined Vale (64 by 128 cells); a joined place grown past 128 cells
can be stamped only in its first 128 each way in the ordinary build (`Stamps: cells 0-127
only`), and a stamp on the cartridge that growing the place would push past that is left out
as the list is read. The editor build's entries count quarters in halfwords and have no such
limit.
`save_edits.py` plays a stamp on an ordinary map's `metatile_tiles.tsv` and `grid_picture.tsv`
as it plays a paint; for a joined place it adds a row of `edits.tsv` with a copy's six fields
in quarter cells and the mode `stamp0`, `stamp1` or `stamp2`, which `join_maps.py` plays in its
turn and turns into tiles after its numbering (a quarter taken from a painted quarter carries
that paint; one taken from a picture carries the picture's quarter; no limit of 255 there), and
which `grow_place.py` moves by twice a copy's columns and rows. On a joined place in the game
the limits are the copies': a chunk that comes in is stamped only where the stamp lands in it,
and only from source quarters the window of two by two chunks holds then (a quarter whose
source is outside is left as the ROM has it), read as the window has them, which for a source
in a chunk that stayed is after its own edits. Baked in by the join there are no such limits.

A paint is one entry of the list, of mode 6 (`LOCAL_EDIT_PAINT`, a `LOCAL_PAINT`): the first
halfword as a copy's; the cell's column, its row; a halfword that is the tile as the table of
cell pictures holds one (bits 0 to 9 the tile's number, bit 10 flipped left to right, bit 11
upside down, bits 12 to 15 the palette row); a byte with the quarter in bits 0 and 1 (0 top
left, 1 top right, 2 bottom left, 3 bottom right) and the layer in bits 2 and 3; a zero byte.
One painted quarter is one entry, so the list's 510 are 510 quarters at most (less the copies,
the World Map's cells and the checkpoints): send the save and bake the edits in
(`save_edits.py`), then forget them, before painting more. (The editor build's list of the
local maps holds 4,433 (less 341 for each sector of drawn tiles, below), and its panel says so: `37/4433`. There the room for cell pictures is
the nearer limit: a map's table holds 4,094 pictures, its own among them (Vault's 869, Vale's
joined ground's 2,583), and every painted cell needs one of its own. In that build a cell
painted again changes the picture it was given rather than taking another, and only the last
32 pictures made are looked through for one that is the same, so that loading a map with
thousands of paints does not go through the table for each: `fdLocalPictureSet`,
`LOCAL_PICTURES` in map_edits.h. On a joined place the pictures made for cells that have left
the window are dropped as chunks come in, `fdLocalPicturesCollect`: before 8 December they
stayed, each chunk that came in again took new ones, and with many paints the table was full
after a few crossings, after which no paint or stamp took, in the scene or in the editor.)

A paint or a stamp made under another layer's picture says so (`Done, but under layer 2
here`). A tree may be drawn on either upper layer, and where two maps of a joined place meet,
on layer 1 on one side and layer 2 on the other (west of Vale's river, Kraden's trees against
Vale's, about place column 30, rows 74 to 79: the same canopy alternates between the two layers
cell by cell). A tile painted on the ground there shows nothing, and one painted on one upper
layer changes only the cells whose canopy is on that layer: paint the layer the notice names.
Painting a quarter again rewrites
its entry rather than adding one, if that entry was made since the last checkpoint and after the
map's last copy; painting a quarter with what it already shows does nothing. The version of the
sector is still 3: a build of before the paints plays the copies and leaves the paints out.

A paint is played in its turn among the copies (`fdLocalEditPaintCell`): the cell's picture is
read from the map's table of cell pictures in memory, the quarter changed, and the same picture
looked for in the table; with none it is added after the table's last, and the cell takes its
number. The table in memory has room for 4,095 pictures whatever the map has (Vault has 865,
the joined Vale 2,583), and the loader fills the room after a Book 1 map's own with pictures of
four 0xFFFF tiles in a Free Roam file, which is how the end is found. With no room left the
paint is left out, and the editor says so (`No room: 4095 cell pictures`). On a joined place the
paints of a chunk are played again whenever the chunk is copied in from ROM, and find the
pictures they added the first time, so walking about adds nothing. The pen is kept where the
4,096th picture would be (`LOCAL_PEN_AT`), which is how it stays through an edit taken back.
Looking a picture up goes through the whole table, once for each paint as the map is loaded: a
map with thousands of pictures and hundreds of paints loads slower for it (not measured).

`save_edits.py` lists these edits with the map's folder, and without `--list` plays them on the
map's tables in `games/book1/src/map/<map>/`, every language's edition, exactly as the game does
(the whole grid of a map edited both ways has been compared word for word). For a joined place
(`b1_vale_west`) it adds the rectangles to `tools/gs-maps/joined/<name>/edits.tsv` instead, which
`join_maps.py` plays on the joined ground after `seam.tsv`, and joins the place again. A copy
played twice is not always the same as once: bring a save's local edits in once, build, and
forget them on the cartridge.

A paint on an ordinary map becomes a row of the map's `metatile_tiles.tsv` (a new one at its end
unless the table has that picture already) and the cell's number in `grid_picture.tsv`, every
language's edition. On a joined place the game's tile is a slot of the place's one tileset and a
row of its one palette, which `join_maps.py` numbers again whenever its maps change; so the join
writes `tools/gs-maps/joined/<name>/origins.tsv` (for each slot the map and that map's own slot
it came from, for each palette row the maps' own rows), `save_edits.py` turns a paint through it
into a map's own slot and row before adding it to `edits.tsv`, and the join turns it back after
it has numbered the tiles. A paint adds no tile and moves none; one whose tile has left the
tileset, or sits in a slot its layer cannot show, stops the join with a message naming the row
of `edits.tsv`. Bring a save in against the place as it was joined for the build the save was
made with.

**On a joined place** (`b1_vale_west`: Vale whole with Kraden's cottage's ground, 60 by 94
cells, and 32 empty rows north of them since 7 December) only a window of 64 by 64 cells is in memory at a time, moved as the view moves
([seamless-maps.md](ideas/seamless-maps.md), "Built: step 3"). The editor is a place of the
joined map like its scenes, so its cursor goes over the whole place and the window follows it. An
entry's cells are the place's own (bytes, so up to 255; this place needs 128). What that changes
for now:

- A paste shows only as far as both its source and its destination are in the window at that
  moment. Copy and paste within about 30 cells of each other and all of it shows.
- The entry is kept whole on the cartridge all the same. As the party walks and chunks come in,
  the place's entries are played again on the chunks just loaded (`fdSeamEditsApply`,
  [field_seam.c](../games/tla/src/field/field_seam.c)), each cell copied only from a cell the
  window holds then. So three cases come out differently from a map loaded whole: a cell whose
  source is outside the window is left as the ROM has it; a source that a later entry (or a
  door a scene opened) has since changed gives what it holds now, not what it held when the
  paste was made; and a destination in a chunk that stayed loaded while its source came in
  later is not played again until the place is next loaded there.
- `save_edits.py` has none of these limits: it plays the entries on the whole place's tables.
  Bake a save's edits in before trusting a long-distance copy.

**A joined place grown.** A joined place may have empty chunks beyond its maps
(`tools/gs-maps/grow_place.py`, [editing-maps-by-hand.md](editing-maps-by-hand.md), "Giving a
joined place more ground"): blank walls the camera may show, which the editor's cursor reaches
like any cell of the place. Since 7 December `b1_vale_west` has a row of two such chunks north of
Vale, so the place is 60 by 126 cells (2 chunks by 4), Vale's own first row is the place's row
32 and Kraden's ground's is row 53. Growing north or west moves every cell of the place, and an
entry counts in the place's cells, so the sector's word at 0x0C (zero until then) now holds the
layout the list was made under: the sum of the joined places' layout numbers, 256 for each chunk
grown on the north plus 1 for each on the west. A build that reads a list made under another layout
moves its entries for the joined place by as many chunks (`syMapEditsRead`,
[system_bup.c](../games/tla/src/system/system_bup.c)), so edits made before the place was grown
stay where they were made; the cartridge has them moved once the editor next writes the list.
An entry that would leave the place is left out, and so are all of them if there is ever more
than one joined place (one word cannot say which place moved). The World Map's entries, the
other local maps' and the checkpoints are not touched. `save_edits.py` does the same, with a
message. A build of before 7 December does
not look at the word.

What it does not do: it cannot change what a scene's code copies in or the people and objects,
it shows no walls at a glance (the panel's second line reads the cursor's cell), and with the Quality
of Life pack on, L also turns the party's order before SELECT is pressed.

**Free Roam: a slope west of Vale's river.** In the joined place `b1_vale_west` only (its
`seam.tsv`; `b1_vale` itself is as it was, so the ordinary game's Vale is too), the lawn west
of the river (height 16) and the strip beside the river north of the west bridge's post
(height 12) are joined by a slope two cells long and two rows wide: place cells (34, 85) and
(34, 86) fall from 16 to 14 and (35, 85) and (35, 86) from 14 to 12, shape kind 1 (a slope
across a cell, west height to east height), which Vale's own map uses a few rows north and
south of there. Before, the two levels did not meet anywhere along that edge: the party was
stopped (nothing there hops). `seam.tsv` took a new change for it, `shape` (join_maps.py).

**Quality of Life: L and R on local maps.** (`fdQolRotateParty`, `fdQolChoosePsynergy`,
`fdQolWheelRun` in `games/tla/src/field/field_engine_run.c`.) A tap of L turns the party's order
by one: the whole order, every member the party has (up to eight), so the second member leads,
the fifth joins the four who fight (the first four of the order, as Status's rearranging has
it) and the old leader goes to the back; eight taps come round again. L held for a third of a
second (`QOL_WHEEL_HOLD_TICKS`, 20) shows the party standing in a ring round the leader, all of
them; Left and Right turn it and letting go turns the order to the one in front, by as many
places as the ring was turned. A ring let go within 12 ticks of showing with nothing turned
(`QOL_WHEEL_TAP_TICKS`) is a tap that was slow, and turns the order by one. A party of six or
more stands in a wider ring (`QOL_WHEEL_RADIUS_WIDE`). R is the same for the front member's
field Psynergy (a tap casts the one that member used last). In a Free Roam file on a Book 1
map, SELECT pressed while L is held, before the ring shows or with it open, leaves the order
as it was and opens the map editor (the editor's "hold L, press SELECT"). The World Map has no
ring: L zooms the view out there as always, and SELECT in the zoom opens its editor.

**Quality of Life: a place to wake.** Book 1's eighteen restart rules (`Book1SceneRestartRules`)
apply to an ordinary Book 1 file with the Quality of Life pack on, as they do to a Free Roam file
(`fdSetRestartPoint`, `field_engine_encounter.c`). Without them a Book 1 file has no restart place
and a lost battle goes to the title.

## Adding a pack: the steps

1. Add `GS_PACK_<NAME>` with the next free bit in
   [definitions.h](../games/tla/include/system/definitions.h).
2. Add a name array and an entry at the same place in `GsPacks[]`, before the `NULL` entry, with
   its `needs`, `conflicts` and `flags`.
3. Add its `MsgGsPackNotes<N>` message after the last one, in all six `.po` files. Extras gets its row
   from the table by itself.
4. Check its name against the letter limit above with the three names on either side of it.
5. If its bit is 8 or above, test it in `packs[1]`.
6. Guard each of its changes with the pack's test, so the game with the pack off is unchanged.
7. Update the table at the top of this page.

## Testing with a pack on

The scratch test runner takes `PACK=` with the rows to turn on, counted from 0 and in rising
order: `PACK=4` for Quality of Life, `PACK=3,4` for two. It presses Down that many times and A in
the menu a new game shows, so it follows the menu's row order, not the bit values (the two are the
same today for the seven rows). `PACK=3,7` (or any list with 7) still means a Free Roam file: the
runner then chooses Free Roam at the book question and leaves 3 and 7 out of the rows it presses.
