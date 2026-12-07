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
