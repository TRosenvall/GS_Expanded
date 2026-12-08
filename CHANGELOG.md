# Changelog

Changes to Golden Sun: Expanded, newest first. Builds are numbered by playtest; the number is shown
in Extras, under "Golden Sun: Expanded". There has been no public release yet.

Playtests before 39 were not recorded one by one. Their work is summed up under
[Foundation](#foundation-playtests-1-to-38). Faults still open are in [docs/book1/GAPS.md](docs/book1/GAPS.md).

## Playtest 175 (2026-12-08)

- **Editor build: a spare chunk on every side of a joined place.** In the local map editor the
  cursor may go one chunk beyond the place on every side, onto blank ground. The first paste,
  paint or stamp there grows the place on that side (a whole row or column of chunks; at a
  corner both), lands where it was put, and leaves a blank ring beyond again. A grown row or
  column with no edit in it is given back as the editor is left. Where the place cannot grow
  (8 chunks down, 63 across) there is no ring on that side and the panel says why. Walking about,
  nothing changes.
- `tools/gs-maps/save_edits.py` leaves out an empty outermost grown row or column when it bakes.

## Playtest 174 (2026-12-08)

- **Editor build, sprite editor: an animation a character lacks can be added.** On one of the six
  other party sheets, on an animation above 4 that is a stand-in (`?` or `=N`), START offers
  `Give This Its Own Frames`: Isaac's or Felix's is taken as the pattern, with its steps,
  timings and facings, and every frame is made anew from the leader's with its colours matched to
  the character, to be drawn over. It then reads `Push (added)`. `Remove Its Own Frames` takes
  it away again. Push is 15 frames, the six climbing animations 16 together.
- Editor build: an added animation plays in the field, and with the Quality of Life pack the
  front member makes that pose as himself where the leader used to show as Isaac or Felix.
- Editor build: added frames and scripts are kept in the same store (still version 5; playtests
  172 and 173's sprite editor would delete them). Up to 255 kept frames (was 170) and eight added
  animations at a time. `tools/gs-maps/save_sprites.py` writes an added animation into the
  sheet, its scripts and the Quality of Life pack's list of poses.
- Editor build, sprite editor: the pad answers a press as it is made.

## Playtest 173 (2026-12-08)

- Editor build, sprite editor: the browser names the animation (`an 2/40 Walk`). The names are
  the game's own for the leaders' sheets; on the other six of the party a pose that is not surely
  the leader's carries a question mark, and a number that plays another's frames says so
  (`=17 Cast`). Townspeople have names for standing, walking, nodding and shaking the head;
  sprites that number their animations their own way show none.
- Editor build, sprite editor: L/R go through one facing's frames and then the next facing's,
  and a small window shows the facing and the place within it (`SE 3/6`). R held with Up/Down
  goes to the next facing at the same step.
- Menu rows that are labels are in title case: Extras' `Editor Save: What It Holds`, `Sprite
  Editor` and `Consolidate Saves Into One`, the sprite editor's and the consolidation's menus,
  and the Code menu's `Show This File's Code` and `Enter a Code`.
- Editor build, consolidation: a box before the file list says the list is headed Copy and
  nothing is copied; with no file kept the last box says every file is deleted.

## Playtest 172 (2026-12-08)

- **Editor build: a sprite editor.** Title, Extras, `Sprite editor`. Left/Right choose the
  character or object (hold R for ten at a time), Up/Down the animation, L/R the frame. A draws
  the frame on the pixel editor's screen (SELECT a board of all the colours, R+SELECT zoom, L+B
  the frame as opened, L+SELECT the game's own, START keep). B takes a frame and SELECT loads
  it into the frame shown, its colours matched to the ones that sprite uses or as they are; a
  frame of another size is centred and cut. START offers to forget a redraw. Redrawn frames show
  in the field.
- Editor build: redrawn frames are kept on the cartridge (store version 5; older stores are
  carried over) in the room the edits and tiles have not reached: about 143 frames of 32 by 32
  in an empty store. `tools/gs-maps/save_sprites.py` lists them and writes them into the sprite
  sheets.
- **Editor build: Extras, `Consolidate saves into one`.** One file is kept (or none), the other
  two are deleted after a warning and a second question, and the room they had goes to redrawn
  frames (about 100 more). The file screens then show one file. It cannot be undone, and such a
  save should not be saved to with the ordinary ROM.
- Editor build: Extras, `Editor save: what it holds`, a row of its own.
- Fixed: with the Quality of Life pack and Sheba in front, the leader lay on the ground whenever
  he stood still facing south or east. The leader's idle animation is drawn only on Isaac's and
  Felix's sheets (Sheba's has her lying down under that number, Mia's and Piers's other poses);
  shown as one of the other six he now stands as they do.
- Fixed: on Vale's joined place the camera stopped gliding and jumped to its point every tick
  once the leader had gone onto Kraden's ground and come back (the hand-over moved a value of the
  camera's that means "at once").

## Playtest 171 (2026-12-08)

- **Editor build: a pixel editor for map tiles.** On the paint mode's tile sheet, hold L and
  press A: the tile is shown large with its 16 colours; the pad moves, A draws, B takes a
  colour, L/R change colour, SELECT changes the palette row it is viewed with, L+B undoes,
  L+SELECT brings back the game's own tile, START keeps it. The change shows everywhere the tile
  is used, on every map drawn with the same sheet.
- Editor build: the tile sheet says whether a tile is `used`, `free` or `anim`; R+A copies a tile
  into another slot, R+SELECT jumps to the next free slot, so new tiles can be made without
  changing ones in use. Animated tiles cannot be drawn.
- Editor build: drawn tiles are kept on the cartridge beside the edits (store version 4; older
  stores are carried over). Tiles and edits share the room: 1,326 tiles with no edits, 714 with
  2,000 edits.
- Editor build: Extras, "Golden Sun: Expanded", shows `Editor save: 128 KB chip`, the edits and
  tiles held, and the room left for each.
- Tools: `save_edits.py` lists drawn tiles and writes them into the tilesets' PNGs, or for Vale's
  joined ground into `tiles.tsv` (with custom tiles for new art, which paints can name);
  `join_maps.py` lays them over the place's tileset. Once a build has a tile, the game takes it
  off the cartridge by itself.
- The ordinary build is unchanged but for its number.

## Playtest 170 (2026-12-08)

- Quality of Life: L shows and turns the whole party, up to eight. A tap moves everyone up one
  place; the ring shows all members (wider for six or more) and turns the order to the one
  picked.
- Quality of Life: a quick tap of L or R is reliably a tap. The ring opens after a third of a
  second, and letting go just as it opens still counts as a tap.
- Quality of Life: in a Free Roam file, SELECT while L is held opens the map editor, before the
  ring shows or with it open.
- Free Roam: west of Vale's river, the lawn and the strip beside the river north of the west
  bridge post are joined by a short slope; before, that edge stopped the party. The ordinary
  game's Vale is unchanged. `seam.tsv` takes a `shape` change.
- Fixed, map editor (editor build): paints and stamps no longer stop taking after the party
  crosses a joined place a few times; cell pictures left behind by chunks leaving the window are
  now dropped.
- Map editor: a paint or stamp made under another layer's picture says so (`Done, but under
  layer 2 here`). Trees on the Vale and Kraden's border sit on different upper layers on each
  side.
- Map editor (editor build): edits count columns and rows to 65,535 (12-byte entries, store
  version 3, 4,433 entries). An older store is widened as the game starts. A joined place can
  be grown to 63 chunks across; 8 chunks tall remains the limit, and the ROM has room for 7
  more baked chunks today.
- `save_edits.py` reads store versions 1 to 3 and sector 15. `join_maps.py` allows places up to
  63 chunks across.

## Playtest 169 (2026-12-07)

- **Free Roam is chosen where a new game asks its book:** New Game, then The Broken Seal, The
  Lost Age or Free Roam. It is no longer a row of the Packs menu; a Free Roam file's Packs menu
  offers Playtest and Quality of Life, and old Free Roam saves are unchanged.
- **Editor build: chunks can be added to a joined place from inside the local map editor** (L+R
  and the pad pushed outward at the place's edge; A adds, SELECT takes an empty one back).
  `save_edits.py` bakes them into the sources, and the next ROM clears the save's counts.
- Editor build: a copy on a joined place can take its source from anywhere in the place (cells
  outside the window are read from the ROM); pastes not yet saved survive the cursor crossing a
  chunk.
- Fixed: opening the local editor in the lower part of Vale hung the game (since playtest 164,
  when the place was grown north).

## Playtest 168 (2026-12-07)

- Fixed, Book 2, Trial Road (reported by Neo): the chests by each stage's door offer Use again,
  so items can be placed and the doors open. The Item and Psynergy menus no longer overwrite
  the stage's ground shapes while open (the same fault as Colosso's races in playtest 45: the
  heap growing into the map's shape grid).

## Playtest 167 (2026-12-07)

- Fixed, Book 2 (reported by Neo): the Spirit Gloves (Shaman Village's chest) no longer carry
  the first playtests' debug stats; the row is the retail one in every build, and Sol Sanctum's
  chest holds its Herb again. Boosted stats come only from the Playtest pack's relic.
- Book 2, Taopo Swamp (reported by Neo): jumping off Flower's ledge once Flower is gone now
  falls to the room below beside Flower, where The Lost Age itself left the leader hidden on the
  cliff face with no map change.
- Debug file: a test start patched into the ROM now also starts a Book 2 Debug file (Felix's
  four) at a chosen scene.
- Open: "Trial Road is broken" (Neo) was not reproduced; details and a save are wanted.

## Playtest 166 (2026-12-07)

- The larger save chip works on the user's emulator (Delta kept the second bank across closing).
- **The editor build** (`cut_playtest.py --bigsave`, the file ending `-bigsave-trimmed.gba`)
  keeps the map editors' edits in the 128 KB chip's second bank: 6,656 entries for the local
  maps (was 510 shared) and 510 of the World Map's own. The panel says `37/6656`. The ordinary
  build is unchanged, byte for byte.
- A save from the ordinary build is carried over the first time the editor build starts on it:
  sector 15's edits are copied into the new store, and the saved files and sector 15 are left
  as they were.
- In the editor build each editor has its own checkpoints, and "forget all" empties only that
  editor's list.
- In the editor build, loading a map with thousands of paints no longer goes through the picture
  table for each one (Vale with 4,000 paints: 0.4 s where it took 29 s). A cell painted again
  reuses its picture.
- `save_edits.py` reads a 128 KB save's second bank, or sector 15 of any save, and says which.
- Extras, "Golden Sun: Expanded", reads `Editor save 128K: N edits` in the editor build.
- Known: in a joined place the room for cell pictures (about 1,500 in Vale) is now the limit
  before the entry count is.

## Playtest 165 (2026-12-07)

- **Paint mode: hold B and move to mark several tiles** (up to 16 by 16 quarters), let go to
  take them as a stamp, press A elsewhere to copy the whole patch onto the layer being painted.
  One edit a stamp; a tap of B still picks up one tile. `save_edits.py`, `join_maps.py` and
  `grow_place.py` know the new entry (mode 7; `stamp0` to `stamp2` rows in a joined place's
  `edits.tsv`).
- A test build for the larger save chip: `cut_playtest.py --bigsave` also cuts
  `gs-en-playtest-N-bigsave-trimmed.gba`, which declares the 128 KB flash chip, keeps
  everything in bank 0, and shows `Big save: new / OK n / none` under Extras, "Golden Sun:
  Expanded" ([docs/bigsave-test.md](docs/bigsave-test.md)). The ordinary ROM is unchanged by it.

## Playtest 164 (2026-12-07)

- Joined places: the camera returns to the party at 2 pixels a tick, not 4, where a blank
  stretch beside the map ends; a view that jumps 8 pixels or more across in a tick is redrawn
  whole. The tile artifacts the user reported were not reproduced.
- **Joined places can be given empty chunks to build on:**
  `tools/gs-maps/grow_place.py NAME north|south|west|east [CHUNKS]`. Vale's place has a row of
  two north of Vale; the editor reaches them and the camera shows them.
- The edits sector's word at 0x0C records the joined place's layout; edits made before a place
  was grown north or west are moved with it by the game and by `save_edits.py`.

## Playtest 163 (2026-12-07)

- Fixed, Free Roam: a Book 1 battle on the World Map plays Book 1's battle theme; the World Map
  tune no longer carries on through it (`fdStartEncounterTransition`).
- Fixed, Free Roam: a new file has Vale's music in the plaza from the start instead of silence.
- Fixed, Free Roam: the thirteen tablet summons are known, at the start and when an earlier file
  is loaded (`scFreeRoamTeachSummons` now calls `gmSummonLearn`); all 29 are listed in battle
  in either book.
- Open: the Djinn menu scrolling through Isaac's list before moving right (the user, playtest
  162) was not reproduced.

## Playtest 162 (2026-12-07)

- **The local map editor has a paint mode** (L+SELECT inside the editor): the cursor moves by
  8-pixel quarters on one picture layer, B picks a tile up from the map, R+B opens a sheet of
  the layer's 1,024 tiles (L/R palette row, SELECT/START flips), and A paints, making cell
  pictures the map did not have. Undo, checkpoints and forgetting work as for pastes.
- A paint is one entry of the cartridge's list (mode 6: cell, layer, quarter, tile with flips and
  palette row); the sector stays version 3. The game replays paints with the copies at map load
  and as a joined place's chunks come in, adding new cell pictures after the map's own (4,095
  at most).
- `save_edits.py` lists paints and bakes them in: new rows of a map's `metatile_tiles.tsv` and
  its `grid_picture` tables, or for a joined place rows of `edits.tsv` named by source map, slot
  and palette row.
- `join_maps.py` writes `origins.tsv` (where each tile slot and palette row of a joined place
  came from) and replays paints after numbering, so a paint never changes the numbering.

## Playtest 161 (2026-12-07)

- **Free Roam: all of Vale is one place with Kraden's cottage's ground.** The fade partway down
  Vale is gone; you can walk from Kraden's cottage to the bottom of Vale and back without a load.
- Under it, a first chunk-streaming basis: the place is kept as chunks of 32 by 32 cells in ROM
  (92 KB, not packed) and a window of two chunks by two moves through the map grid as the party
  walks. Free Roam only; ordinary files and the other packs load their maps as before.
- `join_maps.py` joins a place of any size and writes its cells as plain tables; a new
  `chunks.tsv` for a place (the scene in charge, and columns for area name, music and encounters
  that the game does not read yet).
- The local map editor covers the whole joined place. For now a paste shows at once only within
  about 30 cells of its source; `save_edits.py` is right at any distance.
- Not in yet: Vale's plaza (its colours do not fit Vale's palette with the tool as it is), so
  Vale to the plaza keeps its fade.
- Tools: `ags-graphics` form `cells`; `gs-shot` step `cycles:ADDR:N`.

## Playtest 160 (2026-12-07)

- Fixed, Free Roam: the status page read 0 for each element's Djinn. The pack had given each
  element twenty numbers, its two unused spares among them, so each Adept held ten and the
  page's one digit showed 0. A new file gets the eighteen, nine to each Adept; a file from
  before has the spares taken back as it is continued.

## Playtest 159 (2026-12-07)

- Free Roam: all eight start at level 60 (it was 30); a Free Roam file from before is brought
  up to 60 as it is continued.
- Free Roam and the two Prologue Skips exclude each other in the Packs menu.

## Playtest 158 (2026-12-07)

- **The map editor now works in Book 1's towns, caves and rooms.** In a Free Roam file, on foot,
  hold L and press SELECT. A rectangle of the map's cells is copied to another place of the same
  map (B, B then A); SELECT chooses all, pictures, ground, or one picture layer; L+B takes pastes
  back, L+A sets a checkpoint, L+R+START goes back to it, START leaves. The edits show at once,
  with their walls and heights, and stay on the cartridge.
- Local map edits share the World Map editor's list of 510 on the cartridge (flash sector 15,
  now version 3; versions 1 and 2 still read). Each is one entry saying what was copied where.
- `tools/gs-maps/save_edits.py` lists the local maps' edits and writes them into the maps'
  tables, or into a joined place's new `edits.tsv`, which `join_maps.py` plays after the seam.
- Docs: `docs/packs.md` ("The map editor on a local map") and
  [docs/editing-maps-by-hand.md](docs/editing-maps-by-hand.md).

## Playtest 157 (2026-12-07)

- The seamless trial: Kraden's cottage's ground sits one row higher against Vale, where the
  user saw it was a row too low. `tools/gs-maps/bump_map.py` moves a map of a joined ground up,
  down, left or right by cells.
- Since, with no new build (tools only): `tools/gs-maps/town_tiled.py` takes any of Book 1's
  174 local maps to Tiled and back (three picture layers; behavior, attribute and shape as
  number layers), and joins again a joined place the map is part of. The steps are in
  [docs/editing-maps-by-hand.md](docs/editing-maps-by-hand.md).

## Playtest 156 (2026-12-07)

- **A first seamless join, in Free Roam: Vale and Kraden's cottage's ground.** The party walks
  between them through both passes with no fade and no loading: the ground is one, the view
  scrolls across, and each place's people, doors and events take over as the line is crossed.
  A trial: the seam is a rough draft (trees are cut at the line), only Vale's upper two thirds
  are joined (walking south past them fades into Vale's own map, and back), and people of the
  place being entered appear as the line is crossed.

## Playtest 155 (2026-12-07)

- **The map editor has checkpoints.** L+A sets one. L+R+Start now goes back to the last
  checkpoint and removes it; pressed again, to the one before; with none left it forgets every
  edit, as before. Checkpoints are kept on the cartridge with the edits (each takes one of the
  510 places). Edits made with playtest 154 are kept.
- **The trees west of Vale are back as playtests 144 to 151 had them** (the cut-off ones too),
  to be mended in the editor.

## Playtest 154 (2026-12-07)

- **A map editor in the game, for the World Map in a Free Roam file.** On foot on the map, hold
  L and press Select. A cursor moves by the small tile (R: eight at a time); B twice marks and
  copies a rectangle, A pastes it, Select chooses both layers, the ground or the upper, L+B
  undoes the last paste, Start leaves. The edits are kept on the cartridge (not in a file) and
  drawn on the map at once; up to 510 cells. L+R+Start, then A, forgets them all.
- The save file can be sent in: `tools/gs-maps/save_edits.py` reads the edits out of it into the
  project's map list, so the next build has them for everyone.

## Playtest 153 (2026-12-06)

- Lunpa's fortress gate guards greet a Free Roam party with a bandit's gruff welcome.
- The Quality of Life pack's notes say that a lost battle in Book 1 wakes the party in the last
  Sanctum's town; the Free Roam pack's notes describe it as it is now.

## Playtest 152 (2026-12-06)

- **Free Roam: every summons, and no tablets or Psynergy Stones.** A Free Roam file knows the
  thirteen summons the stone tablets teach; no tablet and no Psynergy Stone stands anywhere.
- **Free Roam: Prox is calm.** No storm, the people in their fair-weather places, saving allowed,
  the road north open, and no farewell that leads to the credits.
- **Free Roam: Lunpa's south gate stands open,** and the fortress gates' guards let the party by.
- **Free Roam: the trees by the removed mountain are tidied.** The cut-off scraps are gone.
- **Quality of Life: a place to wake after a lost battle in Book 1.** With the pack on, an
  ordinary Book 1 file wakes in the last Sanctum's town; without it a loss still goes to the title.

## Playtest 151 (2026-12-06)

- **Free Roam: nothing to find.** Jars, barrels, boxes, graves, ovens, beds, ponds and the ground
  give nothing in either book; looking still answers ("...but didn't find anything."). Scoop
  turns nothing up. Psynergy Stones and the summons' tablets stay.
- **Free Roam: Book 1's battles in Book 1's lands.** On the World Map, where Book 1's own map
  has battles, the party meets Book 1's (Vermin and Bats by Vale, Maulers by Imil), on Book 1's
  backdrops and at Book 1's strength; elsewhere, and aboard the ship, The Lost Age's.
- **Free Roam: losing a battle.** A lost battle wakes the party in the last Sanctum's town
  (Vale's at first), not at the title. Book 1's restart places were missing from this engine.
- Checked, no change needed: The Lost Age's towns are left as they are entered; the ship lands
  after a flight; Teleport and Retreat work (Teleport offers The Lost Age's places only).

## Playtest 150 (2026-12-06)

- **Free Roam: The Lost Age's places are as their stories leave them, and the gates are open.**
  A list of 614 of Book 2's story flags (249 set) is applied at the start, as Book 1's is: Madra's
  guards let the party in, Kibombo's ceremony is over, the lighthouses are lit or thawed with no
  one at the top and no last battle, the reunion counts as held, and the doors that needed a key
  from a chest are open. Felix, Sheba, Piers and Jenna know the Psynergy the stone tablets teach.
- Book 1: the fence beside Kalay Tunnel's guard is drawn open, and Sol Sanctum's door is unlocked.
- Left as they are, for the user to decide: Prox stays in its storm (lit, it bars its own road and
  leads to the credits); Alhafra is as after Briggs sails; Air's Rock and the lighthouses' inner
  puzzles are unsolved; Lunpa's south gate, Lalivero's wharf and Sol Sanctum's inner portal stay
  shut. A Free Roam file from an earlier playtest gets all this as it is loaded.

## Playtest 149 (2026-12-06)

- **Free Roam has no treasure chests.** In both books' places no chest and no Mimic stands:
  nothing is drawn there, the spot can be walked over, and nothing is found. Psynergy Stones and
  the summons' tablets stay, as do the finds in jars, barrels and the ground.

## Playtest 148 (2026-12-06)

- **Free Roam starts with all 72 Djinn.** Each element's eighteen go nine and nine to its two
  Adepts (Venus to Isaac and Felix, Mars to Garet and Jenna, Jupiter to Ivan and Sheba, Mercury
  to Mia and Piers), set, and none waits in the field. A Free Roam file from an earlier playtest
  gets them as it is loaded.

## Playtest 147 (2026-12-06)

- **Free Roam is a file of both books, on The Lost Age's own World Map.** Out of Vale's gate the
  map is Book 2's scene: its ship (moored west of Vale, with its wings), its map screen, its own
  places entered as in Book 2. Book 1's places stand on it where they belong and are entered and
  left as before. The file is in Book 1 inside Book 1's places and in Book 2 everywhere else.
- Changed with it: the party's classes and stats follow The Lost Age's tables everywhere in Free
  Roam; the File Screen marks such a file "FR"; battles on the map are The Lost Age's, also in
  Book 1's lands, while battles inside Book 1's places stay Book 1's.
- Not in this mode yet: the four Djinn met on Book 1's map (Flint, Vine, Corona, Hail) and Echo,
  the Turtle Boots' spot, Crossbone Isle from the map. The Lost Age's places are as a new Book 2
  file has them, not finished.
- A Free Roam file from an earlier playtest is brought over as it is loaded; one saved on the map
  comes back on foot by the place it last left.

## Playtest 146 (2026-12-06)

- **Free Roam: Book 1's flags have their own place in the file.** Nothing to see: a first step
  towards a Free Roam file that plays both books' places. Book 1's story, treasure, visited-place
  and shop flags are kept at numbers The Lost Age never uses, so the two books' flags no longer
  share numbers in such a file. A Free Roam file from playtests 142 to 145 is moved over as it is
  loaded.

## Playtest 145 (2026-12-06)

- **Free Roam: the ship.** The Lost Age's ship is moored at the beach by the river's mouth west
  of Vale, with its wings from the start. A beside it boards; A at a shore lands; B takes off and
  comes down, and Hover works from the Psynergy menu. It flies over grass, road and water, not
  forest or mountain, so the new road is its way to Vale, where it can set down beside the town.
  Places are entered on foot: aboard, the ship does not go into towns. A Free Roam file from
  before this build gets the ship too. The ship's cabins are not in.

## Playtest 144 (2026-12-06)

- **Free Roam: the road west of Vale is a clear corridor.** The flying ship cannot cross forest,
  so the trees beside the new road are cleared: open grass and road run all the way from the
  coast to the ground by Vale, wide enough for the ship by the game's own flight rules. Trees
  remain only away from the road.

## Playtest 143 (2026-12-06)

- **Free Roam: the mountain west of Vale is gone.** With the Free Roam pack on, the mountain
  between the coast road and Vale's valley is taken off the World Map, a road runs through the gap
  from the coast road to the road by Vale, and trees fill the rest. The west coast is a short walk
  from Vale's gate. The boat is not there yet.

## Playtest 142 (2026-12-06)

- Added: a Free Roam pack, its first step. A new Book 1 file with it starts in Vale's plaza, by
  the Psynergy Stone's pond, with the story over: all eight characters at level 30, every item
  that gives Psynergy handed round and equipped, Ivan knowing Reveal, and 200 story flags set so
  that each place is as its own story left it. Djinn, chests and equipment are not given. It
  turns on Book 2 Map in Book 1, cannot be on with Golden Sun: Reloaded or Fallen & Risen Star,
  and stays for the file.
- With the pack on, no one waits at the top of either lighthouse and no battle starts there.
- Not yet in this step: the boat by Vale, the opened mountain, the places of The Lost Age.

## Playtest 141 (2026-12-05)

- Fixed: the Playtest Relic works only while equipped. Until now carrying it was enough, so Equip
  and Remove in the Item menu changed nothing. It is handed out equipped. On a file from before
  this build the relics are not equipped: equip one to have the stats at their limit again.
- Fixed: turning the Playtest pack off on a saved file takes the relics back from everyone and
  works the stats out again. In Book 1 it also takes back the Hermes' Water the pack gave, one
  at most, and none if the party has only the bottle from Imil's chest.

## Playtest 140 (2026-12-04)

- Added: every line the hacks reworded. Golden Sun: Reloaded's eight changed lines of Book 1's
  dialogue, and the version banners Fallen Star and Risen Star show while saving.

## Playtest 139 (2026-12-04)

- Changed: the Reloaded pack is named "Golden Sun: Reloaded" in the menus.

## Playtest 138 (2026-12-04)

- Changed: in the Packs and Extras menus the list scrolls before the cursor reaches the edge, so
  a row still to come is always in sight.
- Changed: the Packs menu's note says, by turns, "For more, see Extras:" with the pack's name.
- Added to the Playtest pack's notes: it lets Fuchin Temple be reached before Mercury Lighthouse
  is done, where the game can crash; get Mia first.

## Playtest 137 (2026-12-04)

- Added: a Fallen & Risen Star pack, from Golden Sun: Fallen Star and Risen Star, VanishMantle's
  work, included with their permission. Fallen Star is Book 1 and Risen Star Book 2. It has their
  items, Psynergy, enemies and bosses, classes, formations, summons, experience, names and
  descriptions, and the few rules Risen Star changes (HP and PP to 9999 among them). A file has
  this pack or Reloaded, not both. Not yet checked against the hacks themselves.

## Playtest 136 (2026-12-04)

- Added to the Reloaded pack: its icons in both books, and the stretches of the World Map where
  it changed which enemies appear. The pack now has all of Golden Sun Reloaded and The Lost Age
  Reloaded but small touches; it has not yet been checked against the hacks themselves.

## Playtest 135 (2026-12-04)

- Added to the unfinished Reloaded pack, for Book 2: 500 starting coins and Piers knowing Frost;
  Poseidon's and Dullahan's changed turns; the Djinn Chill and Mud changing places; its contents
  for 22 chests and spots, its forge recipe, encounter rules, rare items, weapon kinds and enemy
  sprites; and battle animations for the abilities it named, in both books.

## Playtest 134 (2026-12-04)

- Added to the unfinished Reloaded pack, for Book 2: The Lost Age Reloaded's classes, growth,
  items, Psynergy, enemies, Djinn, shops, formations, summon costs, battle rules and all 633 of
  its reworded names and lines. Not yet: its changed chests and bosses, the two Djinn it swaps,
  icons and battle animations.
- Changed: a Debug file asks its packs before it makes its party.

## Playtest 133 (2026-12-04)

- Added to the unfinished Reloaded pack, for Book 1: its names and descriptions for classes,
  Psynergy, items and enemies; its Djinn and shop stock; and its smaller battle rules (delusion,
  healing, how soon stat changes and statuses wear off, stronger summons held back on a battle's
  first two turns, revival and stat items from the menu). Book 2 still has none of it.

## Playtest 132 (2026-12-04)

- Added to the unfinished Reloaded pack, for Book 1: its items, Psynergy and other abilities,
  enemies and their elements, and most of its battle rules (status chances, Psynergy growing with
  max PP, summons, Total Defense, revival, the effects it gave new meanings, durations). Still
  missing: Djinn, shops, names and descriptions, some smaller rules, and all of Book 2.

## Playtest 131 (2026-12-04)

- Changed: the Reloaded pack's notes say "their permission".

## Playtest 130 (2026-12-04)

- Added, unfinished: a Reloaded pack, from Golden Sun Reloaded, Caledor's work, included with their
  permission. It is chosen as a file starts and stays for that file. So far it gives Book 1
  Reloaded's classes, its characters' growth and starting kit, level-ups that give the same gains
  every time, and elemental power and resistance up to 255. Its items, Psynergy, enemies, battle
  rules and text are not in yet, and nothing of it reaches Book 2, so its balance cannot be judged
  from this.

## Playtest 129 (2026-12-03)

- Changed: Extras lists each pack on a row of its own, which shows that pack's notes, in place of
  one Pack Notes row that paged through them all. The list scrolls, and reading a page comes back
  to the row it was opened from.

## Playtest 128 (2026-12-03)

- Fixed: Reveal's sparkle over a hidden item in Book 1 showed one or two tiles above the jar, box
  or barrel that holds it. It is drawn at the floor the thing stands on.
- Added: the Packs menu scrolls when there are more than five packs, showing four at a time.
  Nothing changes with the five packs there are now.
- Added: `docs/packs.md`, how the packs, their rules and their menu work.

## Playtest 127 (2026-12-03)

- Fixed: Sheba walked on the spot where she should hang from the edge of Venus Lighthouse's
  aerie. She is drawn from The Broken Seal's own pictures for the scene.
- Fixed: Isaac showed a wrong pose as he tossed a coin or medal into Tolbi's spring.

## Playtest 126 (2026-12-03)

- Fixed (not yet confirmed in a playthrough): Iodem could come out of Faran's house in Lalivero
  standing at roof height and stay there through his farewell.

## Playtest 125 (2026-12-03)

- Changed, Book 2 Prologue Skip: Book 2 shows its intro ("Camelot presents") and then starts as
  Felix wakes on Idejima, both for a new game and when Book 1's end leads into Book 2. Before, a
  new game showed no intro and the end of Book 1 played the whole prologue.
- Fixed: a file's packs were turned off as Book 1 became Book 2.

## Playtest 124 (2026-12-03)

- Fixed, in the Quality of Life pack: with a companion in front, arriving in a room by a fall, a
  lift or a slide showed Isaac landing (the platform to Venus Lighthouse's aerie). The companion
  now stays until a scene's first line of text, or until he appears in the scene himself.

## Playtest 123 (2026-12-03)

- Changed, in the Quality of Life pack: with a companion in front, a pillar or crate is pushed as
  the leader, who has the pose of leaning into it; the companions have none and pushed at a slow
  walk. He is the companion again when the push is done.

## Playtest 122 (2026-12-03)

- Fixed, in the Quality of Life pack: with a companion in front, leaving a place for the World
  Map could walk the party straight back in (Goma Cave towards Vault, with Mia in front).

## Playtest 121 (2026-12-03)

- Fixed, with "Book 2 Map in Book 1" on: the Suhalla Desert's pink tornado set the party down in
  open sea. It sets them down on Crossbone Isle's beach again.

## Playtest 120 (2026-12-03)

- Fixed, in the Quality of Life pack: the party's ring on L is drawn in front of whatever stands
  on the map, as the Psynergy ring on R is. A pillar or a person inside the ring used to be drawn
  over its band. The members standing in the ring cast no shadow while it shows.

## Playtest 119 (2026-12-03)

- Fixed, in the Quality of Life pack: the rings on L and R no longer cover their own name box.
  The box goes to the top of the screen when the ring would reach it at the bottom.

## Playtest 118 (2026-12-03)

- Fixed, with "Book 2 Map in Book 1" on: the green patches left among the snow north of the
  mountains by Bilibin Cave, seen from the green lands. The snowy ground there is now The Broken
  Seal's own, cell for cell.

## Playtest 117 (2026-12-03)

- Changed, in the Quality of Life pack: bathing in one of Mercury Lighthouse's pools is shown as
  the leader when the front member's sprite has no pictures for it (none of the companions' has).
  The jump into the pool is the front member's own.

## Playtest 116 (2026-12-03)

- Fixed, in the Quality of Life pack: the rings on L and R, and the party standing in L's, are
  drawn in front of every layer of the map. Walls and roofs drawn over the ground used to cover
  them (Colosso's waiting rooms, Mercury Lighthouse).

## Playtest 115 (2026-12-03)

- Changed, in the Quality of Life pack: a front member whose sprite has no pictures for a climb
  makes it as the leader (Isaac, or Felix in Book 2) and is themself again on the ground. Garet
  climbs ladders as himself; Ivan, Mia and Sheba have no climbing pictures at all. Before, Mia
  went up a ladder standing side-on.

## Playtest 114 (2026-12-03)

- Fixed, with "Book 2 Map in Book 1" on: patches of green among the snow behind the mountains
  south of Imil, seen from the green lands. Most are snow now; a sliver can still show at a
  mountain's foot.

## Playtest 113 (2026-12-03)

- Changed, in the Quality of Life pack: with a companion in front, a hop, a push or a climb is
  made as that companion. Before, any scripted movement turned the leader's picture back to
  Isaac's for as long as it lasted. He shows as himself when a scene plays as a place is entered,
  and otherwise from the first line of text.

## Playtest 112 (2026-12-03)

- Fixed, for everyone: a file loaded on the Tolbi-bound ship's rowing deck while the Kraken is on
  deck showed none of the passengers chosen to row. This is The Broken Seal's own fault (its code
  seats them only in the scene before); they now sit where that scene left them.

## Playtest 111 (2026-12-03)

- Changed, with "Book 2 Map in Book 1" on: each middle leg of the Tolbi-bound ship's crossing now
  begins with the view on the ship, where before the view travelled to it as the leg began and
  could be seen panning down over the sea.

## Playtest 110 (2026-12-03)

- Fixed, with "Book 2 Map in Book 1" on: as each leg of the Tolbi-bound ship's crossing opened,
  the view still slid a few pixels onto the ship for a moment. It now rests on the ship before the
  screen opens.

## Playtest 109 (2026-12-03)

- Fixed, in the Quality of Life pack: with a companion in front, the leader was still left as a
  shadow in scenes that begin with him standing still (seen on the Tolbi-bound ship's rowing deck
  at the island). Playtest 105's fix only worked when he had been walking.

## Playtest 108 (2026-12-03)

- Fixed, with "Book 2 Map in Book 1" on: a black square on the snow south-west of Bilibin Cave's
  northern mouth. The snowy north around Imil now uses The Broken Seal's own ground there.

## Playtest 107 (2026-12-03)

- Changed: the Playtest pack's ring is a relic, an item of the kind the Douse Drop is. It is
  carried and not worn, takes no place among a character's equipment, cannot be dropped or sold,
  and puts every stat at its limit for whoever carries it. A file that already has the rings
  finds them turned into relics.

## Playtest 106 (2026-12-03)

- Fixed, with "Book 2 Map in Book 1" on: each time the Tolbi-bound ship set off again between
  attacks, the view flew over the sea to reach it. The view now reaches the ship before the
  screen opens.

## Playtest 105 (2026-12-03)

- Fixed, in the Quality of Life pack: with a companion in front, the leader could be left as a
  shadow with nobody standing over it when a scene began (seen at the Kraken's attack with Garet
  in front). He now shows the moment his picture changes.

## Playtest 104 (2026-12-03)

- Fixed: on the Packs screen the letters shivered as the cursor moved. The names are no longer
  drawn again on each move; the cursor is the file list's highlight bar.

## Playtest 103 (2026-12-02)

- Changed, in the Quality of Life pack: each ring is drawn as a band of white, a fifth
  see-through, under the Psynergy icons or on the ground under the party. In the party's ring the
  leader stands aside, so whoever is in front is seen once, on the ring.

## Playtest 102 (2026-12-02)

- Changed, in the Quality of Life pack: the two wheels are drawn as rings round the leader, after
  the ring of lights in Altmiller Cave, in place of the small lists of names. Held R shows the
  front member's field Psynergy as icons in a ring, the one chosen at the top; held L shows the
  four who fight standing in a ring on the ground, the one chosen in front. Left and Right turn
  the ring, and a box at the foot of the screen names the one chosen.

## Playtest 101 (2026-12-02)

- Added to the Quality of Life pack, on local maps: held, L shows a wheel of the four who fight,
  turned with Up and Down; letting go puts the one chosen in front. A tap of L still turns the
  order by one.
- Changed: both wheels (L's and R's) are turned with Left and Right while the button is held;
  Up and Down still work too.

## Playtest 100 (2026-12-02)

- Added to the Quality of Life pack, on local maps (towns, caves and the like; not the World Map):
  - L turns the order of the four who fight, the one in front going to the back, and the party
    is shown as whoever is in front. During a scene the leader shows as himself again.
  - R is the front member's field Psynergy (Move, Mind Read, Frost and the like). A tap casts the
    one that member used last; held, R shows a wheel of them, turned with Up and Down, and letting
    go casts the one chosen. Each character's last choice is kept in the save.
  With the pack on, the L and R shortcuts set in the Psynergy menu do not apply on local maps.

## Playtest 99 (2026-12-02)

- Changed back, with "Book 2 Map in Book 1" on: the map on R shows The Lost Age's picture as it
  is, with Idejima on Indra's coast. The moved island of playtest 98 and the sea patch of
  playtest 96 are both gone, while a redrawn picture is made.

## Playtest 98 (2026-12-02)

- Changed, with "Book 2 Map in Book 1" on: the map on R shows Idejima against Gondowan's
  south-east coast, with land running south from it, in place of the patch of plain sea playtest
  96 drew there.

## Playtest 97 (2026-12-02)

- Changed, with "Book 2 Map in Book 1" on: Kalt Island stands where The Lost Age has it, and
  Crossbone Isle is no longer laid over it. The visit to Crossbone Isle (the ship's landing, the
  isle's shore, the way back aboard) plays on The Broken Seal's own World Map instead, whole, and
  the map on R there says the place is not on the map.

## Playtest 96 (2026-12-02)

- Changed, with "Book 2 Map in Book 1" on: Idejima is part of Gondowan again, east of Venus
  Lighthouse, with the land south of it as The Broken Seal has it. The Lost Age's map had it
  broken away and run aground on Indra. The map on R no longer shows it on Indra's coast.

## Playtest 95 (2026-12-02)

- Added, with "Book 2 Map in Book 1" on: Crossbone Isle and the sea round it are on the World Map
  as The Broken Seal has them. The Lost Age's map has Kalt Island there, in an icy sea. Only a
  Book 1 file with the pack sees the change; Book 2 is untouched.

## Playtest 94 (2026-12-02)

- Added to the Quality of Life pack: in Book 1, Kolima is entered at its east edge when walked
  onto from the east; from the west, and with the pack off, at its west edge as in The Broken
  Seal.

## Playtest 93 (2026-12-02)

- Fixed, with "Book 2 Map in Book 1" on: a sand-coloured patch on a mountain between Bilibin and
  Bilibin Cave, and other stray pieces like it around Imil's mountains, brought in by playtest
  87's snowy view.

## Playtest 92 (2026-12-02)

- Fixed, for everyone: the stray white marks on the rain while the storm stands still in the
  prologue's lightning are gone. This mends a fault The Broken Seal itself has, a small departure
  from the original made on purpose.
- Added to the Quality of Life pack: in Book 1, once Flint has joined he asks "Shall I teach you
  how to use us Djinn?" On "No" he joins at once, set, with no lesson and no lesson battle. In
  Book 2 a "No" to Echo's own offer of a lesson ends it at once the same way.
- Added to the Quality of Life pack: running away counts the sides' Agility. The chance is 50
  percent, 20 more for each failed try, 2.5 for each level the party's average is above the
  enemies' (half what it was), and up to 40 more or less by Agility: 40 times the difference of
  the two sides' averages over the larger one. Striking first still always gets away.

## Playtest 91 (2026-12-02)

- Added: Extras has a fifth row, "Pack Notes", which lists what each pack changes, a page or more
  a pack. The Packs screen points to it: its second line shows the keys and "Extras: Pack Notes"
  by turns.
- Fixed: the screen where Isaac is named at the start of Book 1 showed him as a child. It shows
  him grown, as The Broken Seal does; the childhood starts after it.
- Fixed: on the Packs screen "Start: done" was cut short for a pack that is fixed once the file
  starts.

## Playtest 90 (2026-12-02)

- Changed: in Book 1's prologue, while the storm stands still in the lightning as the Boulder
  comes down the river, stray white marks show on the rain. The Broken Seal has this fault too;
  here the marks were drawn from other pictures than the original's (a window's letters could
  show). They are now drawn as The Broken Seal's code draws them.

## Playtest 89 (2026-12-02)

- Changed: with the Playtest pack on, Isaac also carries a Hermes' Water in Book 1, from the
  start of the file or from the pack being turned on. It is given once.

## Playtest 88 (2026-12-02)

- Fixed: Packs on the File Screen answered "Failed to load." when no file had been saved. It
  says there is no saved file yet, and that a new game's packs are chosen as it starts.

## Playtest 87 (2026-12-02)

- Fixed, with "Book 2 Map in Book 1" on: seen from the green lands (Bilibin Cave's mouth, the
  road north of Bilibin), the land around Imil beyond the mountains showed green with a white
  fringe. It shows as snow, as in The Broken Seal.

## Playtest 86 (2026-12-02)

- Added: the pack "Quality of Life", fifth in the list, for small conveniences the original
  games do not have. It can be turned on and off on a started file. Its first: in Book 1, Vault
  is entered by its north gate when walked onto from the north; from the south, and with the pack
  off, by its south gate as in The Broken Seal.

## Playtest 85 (2026-12-02)

- Fixed, with "Book 2 Map in Book 1" on: the bridge south of Vault was missing altogether before
  the Manticore is beaten. It shows broken, as in The Broken Seal.

## Playtest 84 (2026-12-02)

- Fixed: after the map on R was opened and closed on Book 1's World Map, stepped rows of
  scrambled tiles could run across the ground until it was drawn afresh. This was the fault seen
  at Flint's meeting, and it did not need a pack.
- Changed, with "Book 2 Map in Book 1" on: the map on R shows The Lost Age's map picture, the
  part of it where Book 1 is played, with Book 1's own markers and names on it.

## Playtest 83 (2026-12-02)

- Added: the pack "Playtest", for either book. Every character carries a Playtest Ring from the
  start of the file, or from joining, and wearing it puts every stat at its limit (1999 HP and
  PP, 999 Attack, Defense and Agility, 99 Luck, 200 in each element's power and resistance). Taken
  off, or with the pack turned off, the character is as normal. The pack can be turned on and off
  on a started file.
- Added: the pack "Book 2 Prologue Skip". A new Book 2 file with it on starts as Felix wakes on
  Idejima, with Jenna, Sheba and Kraden still to wake. Names are the defaults.
- Changed: the packs are now, in order, Playtest, Book 1 Prologue Skip, Book 2 Prologue Skip and
  Book 2 Map in Book 1. Their places in a file changed with the order, so a file started on
  playtests 77 to 82 shows the wrong packs on; set them again from Packs on the File Screen (the
  map pack and Playtest can be; the two skips only matter as a file starts).

## Playtest 82 (2026-12-02)

- Fixed, with the map pack on: rocks of The Lost Age's sea came into view as the Tolbi-bound ship
  crossed open water between attacks. The ship sails that stretch further south there, over clear
  water.

## Playtest 81 (2026-12-02)

- Changed: "Book 1: skip the prologue" is the first pack in the list and "Book 1 on Book 2's map
  (test)" the second. The four test packs of playtest builds are gone. The two packs changed
  places in a file too, so a file started on playtests 77 to 80 with only one of them on now
  shows the other one on; a file with both, or neither, is unchanged.

## Playtest 80 (2026-12-02)

- Fixed: in Flint's lesson on the World Map, the row of menu icons stood at the left of the screen
  with no label. It is centred with its label, as in The Broken Seal.
- Fixed, with the trial pack "Book 1 on Book 2's map" on: the bridge south of Vault was whole from
  the start, so Kalay could be reached before the story allows. It is gone until the Lamakan
  Desert's Manticore is beaten, as the broken bridge is in The Broken Seal. The map on R still
  shows The Broken Seal's picture under the pack.

## Playtest 79 (2026-12-02)

- Added: a second pack, "Book 1: skip the prologue". A new Book 1 file with it on starts as the
  village sees Isaac and Garet off at Vale's gate: the two at level 3, the story as it stands
  after Sol Sanctum, and no chest there or in Vale opened. It is chosen when the file starts and
  cannot be changed afterwards.

## Playtest 78 (2026-12-02)

- Added: a first pack, as a trial: "Book 1 on Book 2's map (test)". With it on, a Book 1 file's
  World Map is The Lost Age's, which holds the same land at the same scale. Tried from Vale to
  Vault only, where Hammet's caravan leaves as it does on Book 1's own map. Known: the bridge south
  of Vault shows whole, since the broken one is a piece of map The Lost Age does not have.
- Added: Debug asks for a test file's packs too.

## Playtest 77 (2026-12-02)

- Added: the packs menu. A new game asks for its packs after the book; the File Screen's Packs
  shows a file's packs and writes the file back when they change. A pack that is on is yellow, one
  that cannot be combined with a pack that is on is red, the rest white. Turning a pack on turns
  on what it needs and turns off what cannot go with it. Once a file is started, only a pack
  marked addable can be turned on and only one marked removable turned off.
- There are no packs yet: a build for players says so. Playtest builds have four test packs that
  change nothing, to try the rules with.
- Fixed (found while building it): constants in the expanded build's own C code had no place in
  the ROM's layout and sat ahead of the code the game copies to RAM as it starts; an odd size
  there gave a black screen. They have a place of their own now.

## Playtest 76 (2026-12-02)

- Added: in a Debug file's Pause menu, Select turns random battles off or on and says which. (It
  is the developers' own switch, so poison and PP coming back by walking stop with them.)

## Playtest 75 (2026-12-02)

- Added: a file started from Debug has the developers' own tools, which both games shipped with
  switched off: the scene selector (hold B, press Start), the flag editor (hold B, press Select),
  walking through walls (hold L), fast-forward in scenes (R on, L off) and the rest listed in
  `games/tla/src/debug/README.md`. Every other file is as before.
- Added: in a Book 1 Debug file the scene selector lists Book 1's scenes, by The Broken Seal's
  codes.

## Playtest 74 (2026-12-02)

- Added: Debug starts a test file. It asks the book, then begins in Vale with Isaac, Garet, Ivan
  and Mia at level 30, or in Daila with all eight at level 54; each party has all its book's Djinn,
  set, late equipment and 100,000 coins. Nothing is saved unless you save.

## Playtest 73 (2026-12-02)

- Added: the File Screen's row of icons scrolls. It shows seven at a time and slides under the
  cursor, which keeps one icon between it and either end until the first or last is in view.
- Added: two icons after Extras, Packs and Debug. Neither does anything yet; each says so. Their
  pictures are stand-ins (the Artifacts and Repair icons).
- Added: cdubb_2 joins the playtesters in the build's credits.

## Playtest 72 (2026-12-02)

- Fixed: at Kalay Docks the man who speaks to Garet stands until he does, where he had walked in
  place. Any wandering person a Book 1 scene holds still as it starts is now standing.
- Changed: on Crossbone Isle a Mimic's chest can no longer be pushed like the cave's pillars.

## Playtest 71 (2026-12-02)

- Fixed: in the prologue, Isaac and Garet wear the tunic Dora hands over, as in The Broken Seal.
- Changed: a jar, box or barrel that holds nothing can be searched where it stands higher than the
  leader, as The Broken Seal allows.

## Playtest 70 (2026-12-02)

- Fixed: Colosso could not be finished. The opponent never ran his course, so the race had no end
  once Isaac reached the arena. (Broken since playtest 63.)
- Changed: a chest searched from a distance (Mercury Lighthouse's Psynergy Armor, Crossbone Isle's
  two outside) now opens on screen when its find is taken.

## Playtest 69 (2026-12-02)

- Fixed: in Book 1, Reveal now puts a sparkle on each jar, box, barrel or bare spot nearby that
  still holds something, as in The Broken Seal. Before, it marked nothing.

## Playtest 68 (2026-12-02)

- Fixed: in Mercury Lighthouse, a glowing layer showed as a dark solid shape for a moment after a
  fade: the goddess's glow on falling into her room, and the platforms in the room whose water
  rises. Any Book 1 map with such a layer gets it back as soon as a fade in ends.

## Playtest 67 (2026-12-01)

- Fixed: coming down a vine inside Tret, the leader arrived above the doorway he had come
  through, so climbing down led straight back to the floor above. He now arrives below it, as in
  The Broken Seal. The same holds for every ladder and vine a Book 1 scene is entered on.
- Added: the build's credits (Extras, Golden Sun: Expanded) name the playtesters: NeoRhaek,
  MrEmptySet, Xeyzov_Qayly, PyroBob and IcyFire90.

## Playtest 66 (2026-12-01)

- Fixed: in Book 1, a shadow now takes its sprite's size, mirroring and turn, and every shadow lies
  under every sprite, as in The Broken Seal. Before, anything a scene drew smaller, larger or
  turned kept a full-size level shadow, and a shadow could cover the foot of a tall sprite just
  above it.

## Playtest 65 (2026-12-01)

- Fixed: in Goma Cave, the stump pushed with Move in the room of two pillars dropped straight to
  the floor below and vanished. It now rocks on the edge, sheds dust and falls, as in The Broken
  Seal. Anything Move pushes in Book 1 now stays on the upper map layer afterwards, as it did
  there.

## Playtest 64 (2026-12-01)

- Added: German, Spanish, French, Italian and Japanese builds (`make gs-de` and so on) work again
  on the current code.
- Added: the build's own text is translated in those five languages: the book menu, Extras, Code,
  their notes and the credits page. The translations are the build's own, not Camelot's.
- Fixed: the German, Spanish, French and Italian builds failed over the title screen's lettering
  table.
- Changed: Book 1 is source now. `games/book1` is checked in with all six languages, and the build
  no longer converts it from `games/tbs` each time. The six ROMs are byte for byte what they were.

## Playtest 63 (2026-11-30)

- Changed: rebuilt on the Alchemy Project's current code (932 upstream commits merged). No change
  to the game is intended; anything that plays differently from playtest 62 is a fault.
- Changed: playtest aids are off unless the build is run as `make gs-en GS_PLAYTEST=1`.

## Playtest 62 (2026-11-30)

- Changed: the build's credits name each role: "Decompilation: Pascal Pixel", "Design and direction,
  Playtesting: Tarosie", "Programming: Claude".

## Playtest 60

- Added: the build's own credits page in Extras, after the playtest number.

## Playtest 59

- Changed: in a Book 2 start, pressing Select three times on the name screen now names Garet, Ivan
  and Mia as well as Isaac and Felix's party.

## Playtest 57

- Added: a Book 2 file can enter Book 1's Battle Arena with Isaac, Garet, Ivan and Mia as the file
  holds them.
- Fixed: the arena's pause menu no longer offers Save.

## Playtest 56

- Changed: Book 1 now ends at its save prompt and goes straight into The Lost Age's opening. The
  scene of Jenna and Kraden on the World Map and "To Be Continued" are gone.
- Changed: the story crawl no longer plays between the books. It is in Extras as "Prologue: The Lost
  Age", and still plays for a file that starts in Book 2.
- Changed: the File Screen's Credits is now Extras, with four rows: The Broken Seal's credits, The
  Lost Age's prologue, The Lost Age's credits, and the build's own page.
- Changed: Battle accepts any file, then asks which book's arena. A file that cannot enter is told
  why.

## Playtest 55

- Fixed: Iodem stood on the roof of Faran's house during his farewell in Lalivero. The fix is the
  one later editions of The Broken Seal made; it was not reproduced in testing first.

## Playtest 54

- Fixed: the battle with Deadbeard crashed, because The Lost Age has no picture for him. He now
  appears as he does in The Broken Seal.
- Fixed: Lich and Kobold were drawn with The Lost Age's looks in place of The Broken Seal's.

## Playtest 48

- Fixed: the file list showed the wrong names for a Book 1 file.
- Fixed: chests in six of The Broken Seal's scenes.
- Fixed: doors stood half open in Babi's Palace.

## Playtest 47

- Fixed: Cloak ended as soon as it was cast.

## Playtest 45

- Fixed: Colosso's races ran through walls.

## Playtest 41

- Added: Code on the File Screen, in place of Update. It shows a file's Golden Sun code, or takes
  one for a Book 2 start.

## Playtest 39

- Added: a Book 1 start names Isaac and then Felix; Select three times names all eight.
- Added: Credits on the File Screen, under The Lost Age's unused Send icon.
- Changed: all staff credits play at the end of Book 2.

## Foundation (playtests 1 to 38)

- The Broken Seal's scenes, maps, tilesets, World Map, text, sprites, portraits, music and sound
  effects are generated into The Lost Age's build by `tools/gs-book1`.
- A save file records its book. New Game asks which book to start in, and the File Screen shows a
  "B1" or "B2" badge.
- Book 1 uses The Broken Seal's character, class, enemy, formation, encounter and shop tables, so
  its balance is unchanged.
- Finishing Book 1 hands the file to Book 2 through The Lost Age's own transfer code.
- Book 1's Battle Arena runs on The Lost Age's engine.
- The original editions still build byte for byte; the hack is a separate target, `make gs-en`.
