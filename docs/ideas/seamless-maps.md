# Seamless maps of 32 by 32 cells (steps 1 to 3 built as a basis, in Free Roam)

The user's aim (4 to 7 December 2026, their words are in small-changes.md): every place cut into
maps of 32 by 32 cells, the ones round the party kept loaded, and walking between them (Vale,
Kraden's cottage, the cave entrance) without a loading screen; doors and stairs may load; later
the DS's hardware gives the room the GBA lacks, so this is built to carry over and meets the
GBA's limits plainly. This is Claude's plan from a survey of the engine and of Vale's maps on
7 December; nothing is built, and the choices at the end are the user's.

## What the survey found

- **The grid holds two by two maps of 32, not nine.** A scene's grid of 128 by 128 cells holds
  all three layers of a map side by side (ground, middle, overhead: bridges and roofs need all
  three). A layer's own window is at most 64 by 64 cells, which is two maps of 32 by two. What
  was written before ("nine maps in the grid", "sixteen places, seven spare") overlooked the
  layers. Two by two is enough: the screen is 15 by 10 cells, and the four maps kept are the
  ones round the view, moved as the party crosses the middle of a map.
- **A map of 32 can be copied in from ROM in under a frame.** Today a map is one packed stream
  for the whole grid and cannot be cut; the maps of 32 need a store of their own in ROM, not
  packed (about 15 KB each; Vale whole is about 180 KB; the ROM has 10 MB free).
- **A scene's code cannot be merged.** A scene's code has 32 KB of room; Vale's is 30.8 KB
  already. So two joined places stay two scenes, and the scene is handed over as the party
  crosses the seam: the map stays, the code, the people and the events of the place entered
  take over (a frame or two). Each place's scripts, positions and people stay as they are.
- **Vale's outdoor places share room for one set of pictures.** Vale with Kraden's cottage's
  ground: 1,152 of 1,536 tiles, 127 of 210 colours, 2,582 of 4,096 map pictures. Vale with the
  plaza fits too. All four outdoor places together are at the limit of map pictures.
- **Insides cannot be in memory with the outdoors.** Vale with either of the houses' room maps is
  over the tiles and the colours by a third. A door therefore keeps a short fade in which the
  pictures are swapped; what can be saved is the rest of the loading. On the DS this limit goes.
- **The places were not drawn to join.** Kraden's cottage's ground sits west of Vale and the
  plaza south-east of it, and their passes line up to within a cell, but cliffs and rows of
  trees stop at each map's edge: every seam needs a strip redrawn by hand. The cave mouth
  overlaps Kraden's map by ten rows and has to be fitted.
- **About 55 places in the engine and the scenes read the grid without wrapping**; each has to
  go through one helper before maps can move through the grid. A missed one breaks walking there
  with no error.

## The steps

1. **A tool that joins two places' data**: one set of tiles, colours and map pictures for both,
   the two maps laid out as they sit, the edge exits taken off, and the maps of 32 written to
   ROM. Kept as data that does not depend on the GBA.
2. **The trial: Vale's top part with Kraden's cottage's ground**, which fit the grid as they
   are, joined, with the scene handed over at the seam. No loading screen between them. This
   proves the joined ground, the people and the scripts without yet moving maps through the
   grid.
3. **Maps moving through the grid**: the grid read through the helper everywhere, and the four
   maps round the view copied in as the party walks. Then the whole of Vale, the plaza and the
   cave mouth; then a place bigger than the grid (the enlarged Vale).
4. **Doors**: the inside's pictures swapped in a short fade, the rest kept; later.

## The user's choices

- Who redraws each seam, and how (the editors so far are for the World Map; a place's map needs
  the same: Tiled first, since a seam is many cells).
- Whether the cave mouth stays a place of its own (its own name, music and battles) once joined.
- Whether a script may reach across a seam (a person called from the next place), or keeps to
  its own place for now.

## Agreed with the user, 7 December

The user, as written: "Once we get the first two done, I think as we're working on chunk
streaming, we can expanded the editor to local maps and I can help with the expanded vale by
building it out by hand, yeah? That should kill the guess work you'd have to make"

So: steps 1 and 2 first (the joining tool, then the trial of Vale's top part with Kraden's
cottage's ground, its seam drafted by Claude only as far as the trial needs). Then, alongside
step 3, the editor in the game is widened to a place's own map, and the user builds the enlarged
Vale by hand in it. That editor will need more room on the cartridge than the 510 cells of the
World Map's (a place's cell has three layers and more to it): the user's idea of giving up two
of the three files for the room (small-changes.md, 7 December) comes in with it.

The user, 7 December, on the three choices, as written: "I'm not sure how to handle who redraws
the seams. Each map should be stitched to the next on every boarder tile. Vale already works
that way. Yes, I think the cave entrance should stay with its own name, music, and battles, but
it should also be streamed. Like since these are smaller maps, we can conceivably have more
granular control over enemy spawn tables and location music. And I agree with the script across
the seam. Not yet for now, but yes eventually."

Decided by that:

- Maps meet along the whole of every border, cell to cell, not only at the passes.
- The cave mouth keeps its own name, music and battles, and is streamed with the rest. So the
  name, the music and the battle table belong to a map of 32 (or a group of them), not to a
  scene: walking onto a map with another name, tune or table changes it there, without a load.
  This also lets a place's parts differ where the user wants (a tune for one corner, battles
  only in one field).
- A script reaching across a seam: not in the trial; wanted later.

On who redraws seams (Claude's, not decided): a place drawn as one picture and then cut on the
32-cell lines has its seams already stitched, which is how the enlarged Vale will be made, by
the user in the editor. Redrawing is only needed where two of the game's own maps, drawn apart,
are laid side by side, as in the trial; there Claude drafts and the user mends in the editor.
The joining tool can list every border cell where the two sides do not continue (ground against
cliff, a tree cut in half), so the mending has a list to work from.

## Built on 7 December: steps 1 and 2, as a trial

- **The tool** is `tools/gs-maps/join_maps.py` (its head says what it reads and writes); the trial's
  tables are in `tools/gs-maps/joined/b1_vale_west/`, and `borders.tsv` there lists every cell of
  the border and whether the pictures and the ground continue across it.
- **Heights decide where a map sits.** A map draws ground of height h (steps of 8 pixels) h steps
  north of where it is walked on, and each map counts heights from a level of its own: Vale's west
  passes are at 20 and 16, the same passes in Kraden's map at 4 and 0. Kraden's map is therefore
  raised 16 steps: its pictures lie from row 14 of the joined ground and its ground from row 22.
  Laid by the rows of the exits alone (22 for both), as the survey did, the pictures are eight
  rows out.
- **The hand-over** is `games/tla/src/field/field_seam.c` (`field/seam.h`), for a Free Roam file
  only. Each scene keeps its own pixels; the layers' starts are moved instead.
- Vale's rows 64 to 93 are not in the joined map: south of row 58 Vale's own map is loaded with a
  fade at the same spot, and the joined one again north of row 56. (Gone with step 3, below: all of
  Vale is in the place.)

The user, 7 December, on playtest 156, as written: "Hm… we should have a way to bump maps up,
down, left, or right. Currently the Kraden map is offset down by 1 tile too many."

Done in playtest 157: Kraden's map is at row 13 (was 14), and `tools/gs-maps/bump_map.py` moves
a map by cells. With the move the tool counts 45 border rows whose pictures do not continue,
against 60 before. Both passes were walked again in the emulator.

## Chunk streaming: where it starts (the user, 7 December, after playtest 160)

The user: "Let’s get that setup, we might have some bugs, we’re going to want to not replace the
current maps for the other packs yet or vanilla, but let’s try to get a basis for chunk streaming
setup in free roam and then we’ll merge things over into the main game and replace the graphics
display code outright shortly thereafter. I think we can clear up some space ultimately by doing
that but we’ll start off smaller, is that good?"

So: chunk streaming is built for Free Roam files only at first; an ordinary file of either book
and the other packs keep their maps and the game's own map code untouched. Once it holds, it is
carried into the main game and the map display code replaced outright.

Also asked for (the user, same day: "Am I able to create new map chunks using the in game
editor?"): after streaming, a "new chunk" action in the editor and copying anywhere within a
joined place. (Claude's, not decided: copying from an unrelated town would be a Mac tool that
merges chosen pieces in, with a check against the tile and colour limits.)

## Built: step 3, a basis (7 December, after playtest 160; not yet in a numbered playtest)

For a Free Roam file only, as asked. An ordinary file of either book and the other packs load
their own maps by the game's own code; the one thing they run of this is a check at the top of
the layers' scroll that finds no joined place and returns.

**What exists.**

- **A place of any size, in the tool.** `join_maps.py` lays the maps out on a ground as large as
  they make it, in whole chunks of 32 by 32 cells. The trial is all of Vale (94 rows) with
  Kraden's cottage's ground: 60 by 94 cells, kept as 2 by 3 chunks. Its cells are five plain
  tables in `games/book1/src/map/b1_vale_west/` (`place_picture`, `place_behavior`,
  `place_attribute`, `place_actor`, `place_shape`: a number a cell, a row a row of the place, the
  three layers one under another), with nothing of the GBA in them. One tileset, palette,
  picture table and shape table for the whole place, as before.
- **The cells in ROM.** The build packs the first four tables into a word a cell, as the engine's
  grid holds one, and the shapes into a byte a cell, neither compressed (ags-graphics' new form
  `cells`; 15,360 bytes a chunk, 92,160 for this place). Not compressed on purpose: a chunk is
  copied straight in, and the ROM has the room.
- **A table of chunks**, `tools/gs-maps/joined/b1_vale_west/chunks.tsv`: for each chunk the scene
  in charge of it whole (empty: by `charge.tsv`'s rectangles, which work as before), and columns
  for the area's name, the music and the encounter table. The scene's column is read by the
  engine; the other three are carried into the engine's table and not read yet.
- **The window** (`field_seam.c`). The grid's three layer quarters hold two by two chunks of the
  place. Each tick, before the layers scroll, the engine looks at what must be in memory: the
  view with a cell round it, and the ground under the point the view follows (which is south of
  where it is drawn by half its height). When that comes within two cells of the window's far
  edge, or reaches its near edge, the window moves one chunk: the two chunks kept are copied to
  the window's other half, the two new ones copied in from ROM, and the three layers' starts
  moved 32 cells the other way. Nothing else is shifted: a scene's pixels, the party, the
  people, the camera and its bounds all stay what they were, because the layers' starts are
  what tie a scene's pixels to the grid (the idea of the hand-over, used again). A chunk is 512
  pixels, twice the screen map's 256, so the picture on the screen is already right and nothing
  is drawn again. If the view jumps out of the window (a script's camera), the window that
  holds it is loaded whole and the screen drawn again.
- **The stashes** (door pictures a scene copies from) stay in the grid's fourth quarter and are
  the map resource's own grid now; the three quarters of the resource are blank and the engine
  fills them.
- **A scene's map copies** go through the `scSeam…` routines as before; they now find the cells
  in the window and cut a rectangle down to what the window holds. Five more of the engine's
  reads of "the whole grid" go through the offset.
- **The cartridge's edits** of the place are played on the chunks just copied in, and
  `edits.tsv` is in the place's tables as before. The editor is a place of the joined map, so it
  goes over the whole place.
- **Saving and Continue** needed nothing new: the saved position is the scene's own pixels, and
  the window is chosen from where the party arrives.

**Seen in the emulator** (by the agent that built it):

- From Kraden's cottage's ground east into Vale, south to the bottom of Vale and back north: no
  fade, pictures right throughout. After a move north and back south the whole grid (cells and
  shapes) is word for word what a fresh load at the same spot gives.
- Two spots walked the same way in an ordinary file's Vale and in Free Roam end at the same
  place with the same picture (the river's motion and a person's step apart).
- People present after moves, one spoken to. The house in the south (rows 76 to 78) entered and
  left after the window had moved north and back: the door's pictures land right. Kraden's
  cottage entered and left after two hand-overs and a window move south and back. Garet's house
  and the Sanctum do not open in the test file, in an ordinary file either.
- The river still moves after moves. A save in the south part and Continue: same spot, right
  surroundings. Arriving from the plaza at the east gate, out to the plaza and back.
- The editor on the place: a paste at row 81 and one at row 30, both on the cartridge, both in
  memory again after the window had left them and come back; `save_edits.py` bakes both.
- A window move takes about 202,000 cycles of the 280,896 in a frame. The scroll went on a
  pixel a frame through the move sampled: no frame lost there.
- East and west moves were run on a test layout (the place pushed ten columns east to make it
  three chunks wide) and then taken out again: the place itself only moves north and south.

**Not seen:** arriving from the World Map (it opens onto the plaza, which is not in the place);
a script's camera jumping out of the window; Psynergy near a chunk's edge; any sound; real
hardware.

**Limits and known wrongs.**

- **The plaza is not in.** The tool stops at the palette: the plaza's row 11 finds no row of
  Vale's with room for its colours. It needs a better fitting of colours (or a row redrawn)
  before the counts of tiles and pictures can even be taken. Vale to the plaza keeps its fade,
  and so the World Map still arrives through the plaza's own map.
- **A move is most of a frame.** With more people on screen than in the tests it may cost a
  frame. The kept half could be left where it is if the grid were read through a wrap, which is
  what replacing the display code would bring.
- **Outside the window there is no ground.** A person standing or walking where the window is
  not reads whatever memory is there (north of the window in Vale that is the scene's own
  code, read only). Nobody was seen misplaced, but a person who wanders by the ground could
  stray. Anything that writes a cell by a scene's own pixels outside the window, other than
  through the `scSeam…` routines, would write outside the grid: nothing in the two scenes
  does.
- **A scene's changes to its map are not kept past a chunk's leaving.** A chunk that comes
  back is as the ROM has it, plus the cartridge's edits. Vale and Kraden's cottage change
  nothing at their start, so nothing shows; a scene that opens a way by a flag will have to
  run that again as chunks come in.
- **The cartridge's edits across chunks** come out differently in three cases (docs/packs.md,
  "On a joined place"). Within about 30 cells they are right.
- **Pictures Psynergy changed** are forgotten when the window moves (the kept chunks still
  show them until they leave).
- **Heights.** The window holds the view and the leader's ground together for ground up to 40
  steps high, which is Vale's highest. Higher ground needs a taller window or shorter chunks.
- **A chunk's name, music and encounters** are columns only.
- The window is checked every tick, but the scene's hand-over only while the player walks, as
  before.

## Built: ground to grow into, and the camera's return (7 December, on playtest 163's code)

**Empty chunks.** A joined place can be given empty chunks on any side
(`tools/gs-maps/grow_place.py NAME north|south|west|east [CHUNKS]`, which keeps the counts in
the place's `grow.tsv` and runs `join_maps.py`; the steps for the user are in
[editing-maps-by-hand.md](../editing-maps-by-hand.md)). What a grown chunk is:

- Cells of the place and of its store in ROM like any other: blank pictures on the three
  layers, walls (behavior 255), flat. Nothing new in the engine holds them.
- Not in the camera's boxes, so the camera shows them and what is built there is seen. The other
  blank parts of a place (west of Vale beside Kraden's ground) stay boxed.
- In the charge of the nearest map's scene: the tool writes that scene as the chunk's own in the
  engine's table of chunks unless `chunks.tsv` names one. The engine already read a chunk's
  scene, so the scene simply stays in charge as the party walks on, with its people and code
  running. No scene's rectangles were widened: a scene's map copies still reach only its own
  map's cells.
- A scene's own pixels are still counted from its own ground's corner, so on a chunk north of
  Vale the leader's z is negative in Vale's pixels. The engine finds a cell by shifting, which
  is right for negative numbers; the saved position is the same signed pixels.
- Growing north or west moves the place: `grow_place.py` adds the chunks' cells to the maps'
  rows in `places.tsv`, to `charge.tsv`, `seam.tsv`, both ends of each copy and each paint's
  cell in `edits.tsv`, and to the chunks of `chunks.tsv`. Growing south or east moves nothing;
  the place's bounds then reach the grown edge.
- The cartridge's edits count in the place's cells, so the engine's table has a layout number
  (256 for each chunk on the north, 1 for each on the west) and the edits' sector keeps the one
  its list was made under; the joined place's entries of a list of another layout are moved by
  as many chunks as it is read (docs/packs.md, "A joined place grown").

The trial: `b1_vale_west` grown by one row of chunks on the north, so the place is 60 by 126
cells, 2 chunks by 4, 122,880 bytes of cells in ROM.

**Seen in the emulator** (by the agent that built it): six walks in Vale and Kraden's ground,
with both hand-overs, end at the same pixel with the same picture as before the place was grown
(five of six frames identical, the sixth a person's step apart). Arrivals at six of Vale's
entrances and three of Kraden's. Vale's north stairs still lead to Sol Sanctum's entrance. In
the editor the cursor reaches the new rows (row 6 read as a wall); three pastes in mode `All`
laid a strip of Vale's top plateau from row 55 up to row 20, twelve rows into the new chunk;
out of the editor the leader walked up it onto the new chunk (Vale's z of -200, Vale's scene
still in charge) and back. With the leader moved by hand to the south of Vale and back, the
window went from the place's row 0 to row 64 and back to 0 and the pasted strip was there
again. A save on the new chunk and Continue: the same spot. The save's edits baked with
`save_edits.py` and the game built again: the same walk, save and Continue with nothing on the
cartridge. A list stamped with the old layout (a paste over Vale's north stairs and a paint, in
the old rows): the game played the paste 32 rows down, where it was meant, and `save_edits.py`
listed both moved. The test's pastes were then taken out again; the grown layout was kept.

**Not seen:** a place grown west, east or south (the tool's moves of the tables were only run
for north); a window move east or west on a place wider than two chunks, which is the same code
as north and south and was last run on the temporary layout of step 3; a house door entered
after growing; a chunk given to another scene by `chunks.tsv`; taking chunks away with a
negative count; Psynergy, people or a battle on a grown chunk.

**What still limits a place** (8 December; each with its cause). The editor's entries are
no longer one of them: the editor build's are 12 bytes with columns and rows in halfwords
(65,535 cells; a stamp's quarter cells, 32,767 cells), `map_edits.h`, "The editor build".

| Limit | Number | Cause |
| --- | --- | --- |
| Rows (north to south) | **8 chunks, 256 cells**: what the editor and `join_maps.py` enforce | `MAP_LAYER.originY` is 16 bits and holds a layer's start in the grid as rows times 128. The window's code (`fdSeamWindowCorner`, `fdSeamShiftLayers`), the editor (`edShowMarks`) and the engine's own grid code read it; as a signed number it reaches 255 rows either way between a scene's corner and the window's, which a place of 8 chunks never passes and one of 9 can. Lifting it means keeping the window's corner somewhere wider and going through every reader of `originY` (about 90 places in the field code). |
| Columns (west to east) | **63 chunks, 2,016 cells**: what the editor (`MAP_STORE_CHUNKS_WIDE`) and `join_maps.py` enforce | A scene's pixels are 16.16 numbers and its tables' (entrances, people, camera boxes) signed halfwords: 2,047 cells either way from the scene's corner. Nothing narrower was found for columns (`originX` holds columns, 32,767 either way). Tried in the emulator to 10 chunks, 320 cells: pasted, painted and stamped past cell 255, the window moved there, saved and continued. Not tried wider. |
| Run-time chunks a side | 255 | `MAP_STORE_GROWN.sides` are bytes, as are `SEAM_MAP.chunksX` and `chunksY` (the ROM's chunks). Beyond the two limits above, so not reached. |
| Layout number | 255 chunks north, 255 west | 256 for each chunk on the north and 1 for each on the west, a byte each (`SEAM_MAP.layout`, the store's layout word, the record's `layout`). Not reached either. |
| The store's chunk filter | none | Each data sector's 64 bits are by a chunk's row and column in eights (`& 7`): a place of more than 8 chunks a way shares bits, which can cost a loader one sector read for nothing and never keeps it from a sector it needs. |
| A copy's rectangle | 255 by 255 cells | An entry's width and height are bytes (`Copies: 255 cells at most`). A stamp is 16 by 16 quarter cells. |
| The store | 4,433 local entries | 13 sectors of 341 entries of 12 bytes (it was 6,656 of 8). |
| The ordinary build's editor | cell 255 (a stamp: cell 127) | Its list in sector 15 keeps the 8-byte entries, columns and rows in bytes. On a place wider than 256 cells it refuses a paste or a paint past that (`Past cell 255: editor build`); `join_maps.py` says so when it joins such a place. Run-time chunks are the editor build's only. |
| Chunks in ROM | **7 more today** | A chunk is 15,360 bytes not packed (a word a cell and a byte for its shape, three layers). Book 1's maps, World Map and voices are linked between 0x08300000 and the resource directory at 0x08680000 (`RESOURCE_DIRECTORY_START`, `games/tla/ld_script.ld`), and 121,128 bytes of that are free: the link fails past it (`cannot move location counter backwards`; seen with Vale's place at 10 by 4 chunks, 614,400 bytes). The ROM itself has 10.9 MB free after its last byte (21.6 MB used of 32); a place of 16 by 8 chunks would be 1.97 MB, and 16 by 16, if rows were not the limit, 3.93 MB: both fit the ROM but not that region, so the places' cells (`place.cells`, `place_shape.plane`) would have to be linked after the resources first. Run-time chunks cost no ROM at all: they are blank and what is built on them is entries. |
| Cell pictures | 4,094 a place (the ordinary build 4,095) | The table's index is 12 bits of a cell's word. Every painted or stamped cell needs one of its own; Vale's place has 2,583 of its own. |
| Loading | about 2 frames more than before | With 4,000 entries in the store: Vault (300 of them its own) 9 frames before and 11 now, Vale (1,500) 13 and 15, measured from a test start in each. An entry is half as long again and the same entries take 12 sectors where they took 8. |

**Limits of a grown chunk.** A place is 8 chunks high and 63 across at most (above). A grown chunk has no people, no cues of its own (a cue's behavior pasted there is not
answered: the ground is not the scene's own), no name, music or encounters of its own. A paste
in mode `All` from raised ground carries the pictures and the ground of the same cells, which
on ground 28 steps high are 14 rows apart; a tall rectangle carries both.

## Built: run-time chunks, added in the game's editor (7 December, the editor build only)

The user: "I'll be able to add new chunks in the in game editor?" Built for the editor build
(`GS_BIGSAVE`, [bigsave-test.md](../bigsave-test.md)); the ordinary build's ROM is byte for byte
what it is without it.

**The idea.** A chunk added in the game needs no stored cells: it starts as blank wall, and what
is built on it is ordinary edit entries. So the save keeps only four counts for a joined place,
how many rows or columns of chunks were added on the north, south, west and east on top of the
ROM's, in the store's header (`GSEB` version 2, `MAP_STORE_GROWN`, room for four places;
[map_edits.h](../../games/tla/include/book1/map_edits.h) has the bytes). The user's steps and
keys are in [editing-maps-by-hand.md](../editing-maps-by-hand.md).

**The engine.** The ROM's tables stay as they are, and so does everything counted by them: each
scene's corner, its rectangles, the rectangles of charge, a scene's own pixels and so a saved
position (seen: a file saved on a run-time chunk continues on the same pixel, before and after
the chunks are baked). The run-time chunks lie *outside* the ROM's cells: at negative columns
and rows on the west and north, past the ROM's last on the east and south. What changes
(`field/seam.h`, "Run-time chunks"; all under `GS_BIGSAVE`):

- `SEAM_GROWN`, 40 bytes kept with the loaded map's state in the place of the fourth layer,
  which a field map never had (`MAPGRID_FIELD_STATE_SIZE` is 40 bytes larger in the editor
  build, on the EWRAM heap): the place's first cell (`left`, `top`, 0 or negative), where its
  ground and its chunks end, and a copy of the editor's place with its corner there. Set by
  `fdSeamGrownLoad` (field_map_grid.c) from the store's header each time a joined place is
  loaded (`fdSeamMapLoaded`), which is also when the editor opens.
- The window's limits and the camera's bounds are taken from it (`SEAM_STEP_X/Y`,
  `fdSeamSetCamera`); the editor's place is the RAM copy (`fdSeamCurrentOf`).
- A chunk outside the ROM's is made as it comes into the window (`fdSeamChunksIn`): the blank
  picture of each layer, behavior 255, attribute 0, nothing for an actor, the flat shape. Those
  are the tool's own blank cell, which `join_maps.py` now writes beside the table as
  `SEAM_<NAME>_BLANK` (for Vale's place 0x00FF0000 on the ground layer and 0x00FF0001 on the two
  upper ones, shape 0). The cartridge's entries are then laid over it as over any chunk.
- The entries count in the place's cells *with* the run-time chunks: the ROM's column plus 32
  for each column of chunks on the west, and the rows alike. The loader takes `left` and `top`
  off the window's corner before it plays them; the editor's cursor counts the same way.
- The layout number in force is the ROM's plus 256 for each run-time row on the north and 1 for
  each column on the west (`syMapStoreLayout`), so adding on the north or west moves the store's
  entries by the mechanism a ROM grown on the Mac already uses (`syMapStoreRelayout`).
- No scene is handed over on a run-time chunk (`fdSeamUpdate` already left cells outside the
  ROM's alone): the scene the leader walked in with stays in charge, which is the nearest ROM
  chunk's unless he walks along the place's edge past another scene's chunk. No camera box
  covers a run-time chunk.
- A copy's source cell that the window does not hold is read from the ROM (`fdSeamRomCell`)
  where the ordinary build leaves the cell out. Without this nothing could be built on a chunk
  more than a window away from real ground, and a file continued on such a chunk found it
  blank. A cell read this way is the ROM's own, without what other edits made of it, so a copy
  of a copy is right only while its source is in the window with it.
- When the view leaves the window but the window one chunk on would hold it (the editor's
  cursor goes eight cells a step), the window is moved, not set anew, so the chunks kept keep
  the editor's pastes that are not on the cartridge yet.

**Adding and taking back** is `syMapStoreGrow(map, side, change)` (system_bup.c), called by the
editor's `edGrow`: at most 8 chunks high and 63 across ("What still limits a place", above);
north and west only while there is one joined place (the layout word cannot say which of several
moved); refused when an entry of the place would be moved past what its halfwords can say
(cell 65,535, which no place reaches). Taking back is refused when an entry reads from or writes to the row or column.

**Baking, and not counting twice.** A record of counts also holds the layout number and the
chunks of the ROM place it was added to. `save_edits.py` on a 128 KB save reads the records,
grows the sources by them first (the same code as `grow_place.py`), then brings the entries in;
the next build's ROM has the chunks, and its layout number is exactly the one in the store's
header. As the game starts (`syBigSaveBoot`) a record whose place no longer has the record's
layout number and chunks is dropped; the header's layout then equals the ROM's and the entries
stay where they are. Seen: after the bake the same save continues on the same pixel with the
same picture, the place is 3 by 5 chunks (not 4 by 6), the counts are zero and the eleven
entries unchanged. Running `save_edits.py` on the save again grows nothing ("the sources have
those chunks already").

**Seen in the emulator** (by the agent that built it, on the editor build): a row added north
and a column east of Vale's place from the editor; an edit made before is on the same cells of
the map after (its entry moved 32 rows; and 32 columns after a column added west); ground pasted
into the north row and the east column from Vale's own ground, 56 rows away; a walk along the
north row from column 30 to 83 and back, with the window moving east and then west on a place
three chunks wide, the grid and the shapes compared word for word with a fresh load at each end
(16,384 words and 16,384 bytes, none differing); a save on a north chunk and one on an east
chunk, reset, Continue: same pixel, same picture; Vale and Kraden's ground walked with both
hand-overs, frame for frame what an ungrown file shows, after growing north and east and after
growing west; the refusals (8 chunks then; 63 across and 8 down now; an entry out of reach, a stamp out of reach, nothing to
take back, not empty); a version 1 header read and written back as version 2.

**Not seen:** Psynergy, people or a battle on a run-time chunk; more than one row added on a
side and then walked; taking back a north or west row that had entries elsewhere on the place
(the entries' move back by 32 is the same code as the move forward); a real cartridge.

**Limits and known wrongs.**

- A stamp reaches cells 0 to 127 only, and Vale's place is 128 rows already: a stamp on its
  bottom chunk row stops it growing north until the stamps are baked.
- A copy of a copy whose source is outside the window when its chunk comes in copies the ROM's
  cells, not the built ones. Build from the map's own ground, or keep such copies near.
- Growing north or west writes the store's data sectors and then its header. Power lost between
  the two leaves the old header with moved sectors, which fail their sums and are left out (as
  when a ROM grown on the Mac first moves a store).
- If the sources are grown by hand before a save's run-time chunks are baked, the next ROM
  drops the counts and the edits on them are stranded; `save_edits.py` refuses that save.
- **A hang found on the way, fixed in the editor build only.** Since the place was grown north
  in the ROM, the editor's place starts 32 rows above Vale's, and opening the editor with the
  leader in the lower part of Vale (seen at Vale's pixel 200, 600) made the first scroll ask for
  the old view and the cursor's ground at once, 46 rows; `fdSeamWindowFit` then steps the window
  back and forth without end. The editor build limits the followed point's ground to 28 rows
  past the view, as the leader's already was (`fdSeamWindowUpdate`). The ordinary build was to
  stay byte for byte, so it still hangs there (not at Vale's 200, 150): taking that `#if
  GS_BIGSAVE` away is the whole fix.

**The camera where a box ends.** Reported on playtest 162: the camera jumping back to the
middle with tile artifacts where blank ground beside the party gives way to a map. Measured:
where a camera box stops applying, or the nearer of its edges changes, the point the camera
keeps to jumps by up to 110 pixels, and the camera went to it at its usual top speed of 4
pixels a tick, about a third of a second for the whole way. It never moved further than 4
pixels in a tick in any walk tried, and no stale tile was found after one (a settled frame set
against a fresh load at the same spot, six walks): the artifacts were not reproduced. On a
joined place the follow's top speed is now 2 pixels a tick (the leader runs at 1.5), so the
return takes about twice as long and is the same when a hand-over or a window move falls in it;
within 16 pixels of its point the step is what it was. As a net, when the view has moved 8
pixels or more across in one tick on a joined place, the screen is drawn whole instead of one
column (`fdMapGridUpdateLayerScroll`): seen with the camera pushed 80 pixels in one tick, the
picture whole. The window now also keeps the ground under the leader, whom a box may hold up to
96 pixels from the camera's point. Nothing changes on any other map.

## A tile sheet and a palette for each chunk (the user, 8 December, after playtest 171)

The user's words:

> The pixel editor works very well. Is it possible for each map chunk to have its own tile sheet?
> And if so, is there a way to manually switch between the color pallet of each map chunk? I
> noticed that vale and vale plaza, the latter of which doesn’t have its own chunk streaming
> enabled, has a different tile sheet altogether.

(Claude's, not decided.) Possible, within what the screen can hold at once. The window keeps
four chunks loaded, and the screen can show parts of all four, so whatever the four use must
be in video memory together: 1,536 tiles and 14 rows of 16 colours in all. A way to build it:

- **Tiles loaded as chunks come in.** Each chunk lists the tiles it uses, drawn from any map's
  sheet; tiles are copied into video memory when a chunk enters the window and freed when the
  last chunk using them leaves. A chunk's "own sheet" is then only a list, and the limit is
  1,536 tiles among the four chunks loaded, not for the whole place.
- **Palettes by chunk, with the rows shared out.** Colours cannot be swapped under a chunk that
  is on screen, so chunks seen together share the 14 rows. Each chunk names the rows it uses (a
  palette set of its own or a neighbour's); the loader gives each set in the window rows of its
  own and writes the tiles' row numbers to match. Two full 14-row sets cannot meet at a seam:
  where Vale meets its plaza, one side has to be fitted into fewer rows (the palette fitter
  already planned) or the two stay apart behind a door with a short fade.
- **In the editor:** a chunk settings screen: pick the chunk's palette set from the place's sets
  or from any map's, and browse any map's sheet on the tile sheet screen to bring tiles in. The
  screen says how many tiles and rows the four loaded chunks use, and refuses a choice that
  does not fit beside its neighbours.

This is the "tilesets and palettes by chunk group" step already listed, and what lets the plaza
and the cave mouth join Vale's place.

### The palette limit, and no split down the screen (the user, 8 December)

The user's words, after the limit was explained (16 rows of 16 colours on screen, 14 of them the
map's; a tile draws with one row only; colours can be changed between screen lines, so a place
above and one below could each have a full palette, but not two side by side):

> That seems much less of a problem then. But I do wish there were an easier way to handle it or
> reduce the problem to a set of restrictions that human creators didn’t have to worry about.
> But it’s a hardware limit it appears. If discard the top bottom pallet swap thing for the
> screen. Technically possible is fine, but I don’t see how it can be used nicely in chunk
> streaming.

Decided by the user: the change of colours partway down the screen is not to be used.

Measured the same day: Vale's and its plaza's palettes have 8 of 14 rows the same, 20 different
rows between them, and 177 different colours in all, under the 210 that 14 rows hold.

(Claude's, not decided.) What a creator would have to know can be one rule: no screenful may use
more than 14 colour rows. The tools do the rest: a creator picks any tile from any sheet; the
loader shares rows that are the same and gives out the others as chunks come into view; the
editor shows a count for the view ("rows 11 of 14") and, when a tile would take the view over,
offers the tile recoloured to the nearest row already there.

The user, the same day, on the one-rule design above:

> I think that’s a very good idea. I believe Kolima Forest, especially the map transition to
> around Tret has a large pallet swap. It would be beneficial to have the editor handle things as
> you described

Agreed by the user: the editor and loader handle the rows as described (any tile from any sheet,
rows shared and given out by the game, a count for the view, a recoloured tile offered when a
view would go over 14). Kolima Forest and its way to Tret is the user's example of a large
change of palette between neighbouring maps, to be measured and used as a test (Claude's note:
not measured yet).

## Built: a spare chunk on every side in the editor (the user, 8 December, after playtest 174; the editor build only, not yet in a numbered playtest)

The user's words:

> Very good, is there a chance we can make it so one additional chunk is available in every
> direction in the editor. And when saving, we just discard the empty chunks? Then if a chunk
> gets an edit, an additional chunk is just automatically added next to it?

Built as a ring, since a place is a rectangle of chunks and grows by whole rows and columns
(the grow records of playtest 169). The user's steps, keys and panel texts are in
[editing-maps-by-hand.md](../editing-maps-by-hand.md), "Adding chunks from inside the game".

**How.**

- **The ring is the window's and the camera's only.** While the editor is the scene,
  `fdSeamGrownLoad` (field_map_grid.c) moves `SEAM_GROWN`'s limits one chunk out on every side
  the place could still grow on (under 8 chunks down, under 63 across, a store on the chip).
  A chunk outside the ROM's was already made blank as it comes into the window, so nothing else
  was needed to show it. `SEAM_GROWN.editor`, the editor's place, keeps the real corner, and
  the entries, the cursor and `fdSeamRomCell` now count from that (`SEAM_FIRST_X`, `_Y` in
  field_seam.c), so the cursor's column and row are negative in the ring's west and north. In
  any other scene the limits are what they were: seen, the camera's bounds before the editor,
  in it (a chunk more each way) and after it in one session.
- **An edit in the ring** (local_map_editor.c, `edRing`): before a paste, a paint or a stamp
  takes its entry, the sides of the ring its cells lie in are grown by the code the hand-made
  adding uses (`edGrowDo`: the list written, `syMapStoreGrow`, the list read again, the cursor,
  the rectangle copied and the stamp taken moved with the cells). The entry is then added in
  the cells as they now count and the editor opens again, the loader laying it with the rest.
- **Giving back** (`edGiveBack`): as the editor is left for the scene, `syMapStoreGrow` is
  asked to take the outermost row or column back on each side until it refuses, which it does
  for one an entry reads from or writes to, and for the ROM's own. Not on the way to opening
  again (an undo), so the cells do not move under the cursor in a sitting.
- **The ground's end.** Vale's place has 60 columns and 126 rows of ground in chunks that end
  at 64 and 128, and the camera shows those last cells only while the place has run-time chunks
  on that side. So they count as the first added column's or row's: an edit on them grows the
  place, and that one is not given back while an entry touches them (`syMapStoreGrow`; the
  record keeps the two gaps for `save_edits.py`, in the halfword that was zero).
- **`save_edits.py`** leaves out an empty outermost row or column by the same rule before it
  grows the sources, moves the entries when that was on the north or the west, and says so.

**Seen in the emulator** (by the agent that built it): the cursor in the ring on all four
sides of Vale's place and stopped at its far end; a paint and a stamp in the north ring, a
paste across the west edge, pastes over the east and south ends of the ground, a paste at the
north-west corner (two sides at once), each landing where it was put, with the older entries
moved (compared picture for picture); the same after leaving the editor and after a fresh
boot, walking on ground pasted west and east, and after a game save there and Continue (the
west); an edit undone, and
one forgotten back to a checkpoint, and the row gone from the store after leaving; four rows
added by hand, then no ring north or south and the panel's reason; a save made with playtest
174's ROM (a row with ground on it, an empty column) showing the same picture, the empty
column given back once the editor was opened and left. The ordinary build's ROM is byte for
byte what it was.

**Not seen:** a real bake of such a save into the sources (the listing and a dry run only); a
side refused part way (one side of a corner grown, the other not: the editor then opens again
without the edit); the 63-column limit; a chip without the store; a real cartridge.

**Known wrongs.** The ring is as black as any blank chunk, and nothing on the screen marks
where the place ends (the panel's last line and the cell numbers do). A paint or stamp laid in
the ring is not checked for room in the table of cell pictures the way one on the place is. A
stamp whose source is more than a window away shows nothing, on new ground as anywhere (an
older limit).
