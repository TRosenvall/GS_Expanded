# Free Roam on a Book 2 base (a plan, not started)

The user, 6 December 2026: "this free roam should effectively be all of book 1 rebuilt into book
2". Today a Free Roam file is a Book 1 file. This is the plan for making it a Book 2 file that
Book 1's 81 places are entered from. It is Claude's plan from a survey of the code on 6 December;
nothing here is built, and the open choices at the end are the user's.

## What the survey found

- **A scene's number already says its book.** Scenes 0 to 324 are The Lost Age's; 325 to 529 are
  Book 1's (507 to 511 are the engines and filler). Title and the File Screen serve both.
- **Every story flag goes through ten functions** in `games/tla/src/system/system_flags.c`. Book
  1's scenes reach them through the same functions.
- **The two books' flags collide** from 0x800 up (story and treasure), at 0x180 to 0x1ff (places
  visited) and in the shop rows at 0x400. Below that they are shared on purpose: the party, the
  Djinn, the system flags, the enemies met.
- **A save slot is full**, 12,272 bytes copied straight from memory. About 1,400 bytes at the end
  of `InventorySnapshot` look unused, which would hold a second set of flags (512 bytes) with no
  change to the save's layout. That has to be proven first: every scene that keeps state there
  checked.
- **The engine asks "which book" in about 175 places.** About 80 should follow the scene being
  played (maps, exits, encounters, shops, treasure, music), about 25 the file (classes, levels,
  the File Screen), and about 15 need a choice (Flint's lesson, enemy strength, the save's area
  name).
- **A Flag number cannot grow past 4095** (the bit above is used for "this flag set" in the
  scenes' tables), so the second set has to be a second array, not higher numbers.

## The steps

1. **Prove the spare room** at the end of `InventorySnapshot`, and put Book 1's flags there:
   a second array of 512 bytes, cleared with a new file, plus one byte in the file marking it as a
   file of both books.
2. **A scene's book, held while the scene runs.** Set from the scene's number as the scene
   loads, kept through its battles, worked out again from the saved scene on Continue. Not read
   from the next scene's number, which changes while the old scene is still running.
3. **Send the flag functions to the right array.** While a Book 1 scene runs in a file of both
   books, flags 0x800 and up, 0x180 to 0x1ff and the shop rows go to Book 1's array; the rest
   stay shared. Code that always means one book (the ship, the reunion, the debug flag editor)
   names its book.
4. **Split the "which book" tests** into the scene's and the file's, one at a time, with the
   doubtful ones decided and written down.
5. **Join the maps.** The Lost Age's World Map answers Book 1's place codes as well as its own,
   and a Book 1 scene's way out to the map comes out on The Lost Age's map at the same spot
   (Book 1's place plus 4,096 pixels each way).
6. **Move Free Roam over:** the start in Vale's plaza, the list of finished flags (into Book 1's
   array), The Lost Age's own flags finished to match, the map cells west of Vale (they stay as
   they are), the ship (The Lost Age's own; the one added to the Book 1 file is dropped).

Each step can be built and tried on its own; the first playtest that looks different is after
step 5.

## Notes while preparing (6 December, Claude's)

- **Flags, the user's question:** "Why do we need additional flags? Can't we just use what's
  already present?" The Lost Age's code names almost no flag from 0xb00 to 0xdff. If its data
  (chests, map changes) leaves that block alone too, Book 1's flags can be read so many numbers
  further on while a Book 1 scene runs, inside the 4,096 a file has, and step 1's second array is
  not needed. A survey of The Lost Age's flag use, data included, decides it.
- **Steps 2 and 4 the other way round:** let the file's `book` be the book of the scene that is
  running (set as each scene loads, in a file of both books), and give the 25 or so tests that
  mean the file a name of their own. That changes 25 places, not 80.
- **Step 5 in detail:** a World Map scene has a table from a cell's place code to a scene and its
  entrance (`SCENE_EXIT`), and a list of where each of its own entrances puts the party. The Lost
  Age's scene takes Book 1's 81 rows, on codes it does not use itself (a code is a byte, and both
  books count theirs from 1), and Book 1's entrances moved 4,096 pixels each way; a Book 1
  scene's way out to Book 1's World Map is sent to The Lost Age's at the matching entrance.

## Risks

- A flag written just after a scene asks to leave, or during a battle, going to the wrong book.
- Book 1's scripts take it that Isaac leads and that his three friends are the party. A Book 2
  file has Felix leading. Free Roam has all eight; who leads has to be chosen.
- Shared counters whose meaning may differ by book (`RareItemStock`, `SoundFlags`).
- A file made before this has no second array: Free Roam files of playtests 142 to 144 would not
  carry over.

## Open choices (the user's)

- Who leads in Free Roam: Isaac, as now, or Felix as in The Lost Age.
- Whether the party's classes and levels follow The Lost Age's tables everywhere (Claude's
  suggestion: yes, the file's book decides, so the party does not change at a door).
- Whether Book 1's enemies keep The Broken Seal's strength inside Book 1's places (Claude's
  suggestion: yes, as the combined ROM's rule for Book 1 says).

## Progress

- **Step 1, done another way (playtest 146).** The survey found The Lost Age uses no flag from
  0xaa6 to 0xdff, 0xe07 to 0xe40 or 0xe79 to 0xeff, so no second array is needed, as the user
  asked: Book 1's flags are kept in that room of the same 4,096, by the flag functions, while a
  Free Roam file is in Book 1 (docs/packs.md, "Flags by book"). The save is untouched.
- Still to sort in step 3: engine code that reads one of The Lost Age's own flags of those ranges
  while a Book 1 scene runs (the ship's, the transferred data's, Trial Road's) has to name its
  book, and Book 1's numbers named in engine code (Colosso's 0x952, Vault's bridge 0x90a, 0x901,
  0xf26) already follow the file's book through the functions.
- **Steps 2, 4 and 5 and the ship of step 6, built (playtest 147).** Done the other way round, as
  the notes above suggest: the file's `book` follows the scene (`syFreeRoamFollowScene`), and the
  tests that mean the file use `GS_FILE_IS_BOOK1`. The Lost Age's World Map scene answers Book
  1's places and Book 1's scenes leave to it; the ship is The Lost Age's own. docs/packs.md,
  "The Free Roam pack", has how; docs/book1/GAPS.md what was seen and what is left.
- Still open after that: the battles on the map in Book 1's lands are The Lost Age's, by the
  region numbers its map has there; Book 1's four Djinn of the map, the Turtle Boots and the
  wreck have no way to be met; The Lost Age's places are in the state a new Book 2 file has
  them in, with scripts written for Felix; step 6's list of The Lost Age's finished flags.
