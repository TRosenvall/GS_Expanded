# Editing maps by hand, without help

Everything here runs on the Mac from the project's folder in Terminal. Nothing needs Claude.
(`python3` and the build tools are already set up on this machine.)

## Which ROM to edit in

Either. The ordinary playtest (`gs-en-playtest-N-trimmed.gba`) keeps 510 edits in all, the
World Map's and the local maps' together. The **editor build**
(`gs-en-playtest-N-bigsave-trimmed.gba`, made by `python3 tools/gs-book1/cut_playtest.py --same
--bigsave`) keeps 510 for the World Map and 4,433 for the local maps, in the second half of a
128 KB save file; use it when painting. Everything below works the same in both, and
`save_edits.py` reads the save file of either (it says which kind it read).

To carry a save over from the ordinary build to the editor build:

1. In Delta, add the editor build as a game of its own and give it the ordinary game's save
   (export the .sav from the one, import it into the other), or on the Mac just use the same
   .sav file with the other ROM.
2. Start it once. The saved files are as they were, and the edits the ordinary build had made
   are copied into the editor build's lists (Title, Extras, **Editor Save: What It Holds**
   shows `Editor save: 128 KB chip`, then how many edits, drawn tiles and sprite frames it
   holds and the room left for each).
3. Keep editing in the editor build from then on. Going back to the ordinary build with that
   save works for the saved files, but the ordinary build only sees the edits it had made
   itself, not those made since in the editor build.


There are two ways to change it. Both end in the same list of changed cells,
`tools/gs-packs/free_roam_world.tsv`, which the build reads.

### In the game

1. In a Free Roam file, on foot on the World Map: hold L, press Select. Copy with B then B,
   paste with A; L+A sets a checkpoint; L+R+Start goes back to the last checkpoint; Start
   leaves. (The full table is in docs/packs.md, "The map editor (in the game)".)
2. The edits are on the cartridge as soon as you leave the editor, and show on the map.
3. To build them into the ROM, get the emulator's save file (.sav) onto the Mac, then:

       python3 tools/gs-maps/save_edits.py --list path/to/file.sav    # only shows what it holds
       python3 tools/gs-maps/save_edits.py path/to/file.sav           # writes them into the list

4. Build a playtest (below). Afterwards, in the game, forget the cartridge's edits (L+R+Start
   until it asks "Forget ALL edits?"), since the ROM has them now.

### In Tiled

    python3 tools/gs-maps/world_tiled.py export          # the three tiles by three round Vale
    open -a Tiled out/tiled/free_roam_world.tmx

Paint, save (keep the CSV format), then:

    python3 tools/gs-maps/world_tiled.py import

`export 9 1 3 3` names the tiles: column, row, how many across and down (a tile is 512 pixels;
Vale is in column 11, row 2). Paint the ground layer with the ground sheet and the upper layer
with the upper sheet only. Keep the road west of Vale free of forest and mountain, or the ship
cannot fly along it.

## Towns, caves and rooms (Book 1's maps), in Tiled

Any of Book 1's 174 local maps can be opened in Tiled, painted and built back in.

    python3 tools/gs-maps/town_tiled.py list vale      # the maps with "vale" in their name
    python3 tools/gs-maps/town_tiled.py export b1_vale
    open -a Tiled out/tiled/b1_vale/b1_vale.tmx
    (paint, then save with Cmd+S)
    python3 tools/gs-maps/town_tiled.py import b1_vale

then build a playtest (below). The import says how many cells changed and which files it
rewrote; with nothing changed it writes nothing.

What you see in Tiled, a cell being 16 pixels:

- **ground, middle, overhead**: the three picture layers. Each cell holds one of the map's own
  cell pictures; the sheets on the right list every one the map has. Paint the ground layer from
  the `ground` sheet and the two upper layers from the `upper` sheet (the same square of the
  two sheets is the same picture number, shown with each layer's own tiles). A picture the map
  does not have yet cannot be drawn here. Erasing a cell of an upper layer empties it.
- **behavior, attribute, shape**: hidden until you tick them in the Layers panel. They say how
  the ground is walked, as numbers (the `numbers` sheet, in hexadecimal). `FF` in behavior is a
  wall; no number is open ground; the others are the map's doors, ledges, water and the like.
  `shape` is the ground's height and slope.

Two things to know:

- **A picture does not block the way.** A tree painted on grass is walked through until its
  behavior is there too. The easy way: in the Layers panel select all six layers (click the
  first, Shift-click the last), drag a rectangle with the Stamp or Select tool over something
  that already looks and walks as you want, copy, and paste. Picture and ground travel together.
- **Raised ground is walked south of where it is drawn.** On a cliff top or a roof the numbers
  sit a few rows below the picture they belong to (one row for every two steps of height).
  Copying whole cells with all six layers keeps them right as long as the copy stays at the
  same height.

Not in Tiled: people and objects (they are the scene's code), doors' and bridges' spare pictures
a scene copies in, and animated tiles' motion (they show their first picture). A map's size
cannot be changed. Tiles may not be flipped or turned in Tiled (the import says so and stops).

Vale and Kraden's cottage's ground are also parts of the joined place (next section): importing
either joins the place again by itself, so the edit shows in Free Roam too.

To throw away edits you have imported but not kept (see "Keeping the work"):
`git checkout games/book1/src/map` and, for Vale, run the import's join again with
`python3 tools/gs-maps/join_maps.py b1_vale_west`.

### In the game

A town, cave or room can also be edited in the game, as the World Map can, by copying parts of
the map onto other parts of it.

1. In a Free Roam file, on foot in the place: hold L, press Select. The editor opens at the
   leader's cell, with the map seen flat. Mark a rectangle with B at one corner and B at the
   other, move, and paste it with A. Select changes what a paste copies: `All` (pictures and
   how the ground is walked), `Pict` (pictures only), `Grnd` (how it is walked only), or one
   picture layer (`Lay0` the ground, `Lay1`, `Lay2`). L+B takes the last paste back; L+A sets a
   checkpoint; L+R+Start goes back to the last checkpoint; Start leaves. (The full table is in
   docs/packs.md, "The map editor on a local map".)

   To draw with the small 8-pixel tiles instead, which can make pictures the map does not have
   yet: hold L and press Select inside the editor. That is paint mode (hold L and press Select
   again for copy mode). The cursor now moves by the quarter of a cell. Put it on a tile you
   want and press B to pick that tile up; move and press A to paint it (hold A while moving to
   paint a line). To copy several tiles at once, hold B, move the cursor over them (they are
   marked as you go, 16 quarters a side at most) and let go: the panel says `Stamp` and the
   size. Move somewhere else, where a second marked patch shows where it will land, and press A:
   the whole patch is copied there, and takes one edit of the 510 whatever its size. Press A
   again elsewhere for another copy; tap B on a tile to go back to painting single tiles. Select changes the layer painted: `Pnt0` the ground, `Pnt1`, `Pnt2`. To choose
   any tile of the tileset, hold R and press B: a sheet of the layer's tiles opens. On it the
   pad moves, L and R change the palette row (the colours), Select and Start flip the tile, A
   takes it and B closes the sheet without taking one. L+B, L+A, L+R+Start and Start work as in
   copy mode. Each painted quarter takes one of the cartridge's edits (510 in the ordinary
   build, 4,433 in the editor build, less 341 for each started 102 drawn tiles: the panel's first line says, `37/4433`), so send the save
   and build (steps 3 and 4) before the count gets near the limit.
2. The edits are on the cartridge as soon as you leave the editor, and show in the place.
3. Get the emulator's save file (.sav) onto the Mac, then:

       python3 tools/gs-maps/save_edits.py --list path/to/file.sav    # only shows what it holds
       python3 tools/gs-maps/save_edits.py path/to/file.sav           # writes them into the maps

   Run the second one once only for a save: a copy written twice can come out differently.
   For Vale's joined ground the edits go to `tools/gs-maps/joined/b1_vale_west/edits.tsv` and
   the place is joined again by itself. If the tool refuses a paint (a tile that is not the
   map's, such as the letters the sheet shows on some maps' ground layer), nothing is written:
   take that paint back in the game, or paint over it, and send the save again.
   Tiles drawn in the pixel editor (below) are in the same save and are written by the same
   command: an ordinary map's into its tileset's `tiles_a.png`, `tiles_b.png` or `tiles_c.png`
   under `games/book1/src/graphics/tileset/`, Vale's joined ground's into
   `tools/gs-maps/joined/b1_vale_west/tiles.tsv`. `--list` prints each drawn tile as eight
   rows of digits.
4. Build a playtest (below). Then, in the game, forget the cartridge's edits (L+R+Start until
   it asks "Forget ALL edits?"): the ROM has them now, and left on the cartridge they would be
   copied a second time on top.

### Drawing the tiles themselves (the editor build)

The editor build can also change the 8-pixel tiles a map is drawn with, pixel by pixel.

1. Open the editor (hold L, press Select), go to paint mode (hold L, press Select again), put
   the cursor on a tile you want to change and press B to pick it up.
2. Hold R and press B: the sheet opens on that tile. The first line ends with `used` (the map
   shows this tile somewhere), `free` (it shows it nowhere) or `anim` (the water and other
   moving tiles, which cannot be drawn).
3. Hold L and press A: the pixel editor. The tile is shown large, its 16 colours in a row
   under it with an arrow under the one you draw with, and to the right the tile at its real
   size, alone and nine together. The first square of the row, with a dot, is "clear": what is
   behind the tile shows through.
   - Pad: move over the pixels. A: draw (hold it and move to draw a line).
   - B: take the colour under the cursor. L, R: the colour before, the next.
   - Select: look at the tile with the next palette row (the tile does not change, only the
     colours it is shown with; pictures can use the same tile with different rows).
   - Hold L, press B: the tile as it was when you opened it. Hold L, press Select: the tile as
     the game came with it.
   - Start: done. The panel says `Tile kept`.
4. The tile changes everywhere the map uses it, at once, and on every map drawn with the
   same sheet of tiles (the three rooms of Vault's cave, for one). In Vale's joined ground it
   changes the joined ground only.
5. To make a new tile and leave the old one alone: on the sheet put the cursor on the tile to
   start from, hold R and press A (`Source`); hold R and press Select to jump to the next free
   tile; hold R and press A again (`Copied to the free slot`); hold L and press A and draw it;
   Start; then A takes it for the pen, and you paint it onto the map as any tile.
6. Title, Extras, "Editor Save: What It Holds" shows how many tiles are drawn and how many more fit.
   Tiles and edits share the cartridge's room: with 2,000 edits there is room for 714 tiles.
7. Send the save and run `save_edits.py` as for the other edits (step 3 above), and build.
   You do not have to forget the drawn tiles afterwards: the first time a map is loaded on the
   new build, the game sees that the build has the tile and takes it off the cartridge by
   itself. (Do still forget the edits, as before.)

Limits: a tile has the 16 colours of one palette row, the first of them clear; colours
themselves cannot be changed yet. The people and objects (the sprites) have an editor of their
own: "The sprite editor", further down.

## Joined places (the seamless trial)

In a Free Roam file Vale and Kraden's cottage's ground are one place, all of Vale's 94 rows, with
no fade anywhere in it; only the part round the party is in memory, and it moves as you walk. The
editor in the game works there as on any map, with one thing to know for now: copy and paste
within about 30 cells of each other. A paste further off than that is kept on the cartridge but
may not show in the game; `save_edits.py` (above) writes it into the place correctly whatever
the distance.

Where two places are joined into one ground, `tools/gs-maps/joined/NAME/places.tsv` says which
map sits where. To move one of them by a cell:

    python3 tools/gs-maps/bump_map.py b1_vale_west b1_vale_kradens_cottage up 1

(`up`, `down`, `left` or `right`, and how many cells.) It builds the joined map again; then build
a playtest. If the pictures meet but one side stands a step higher than the other, change that
map's `raise` in places.tsv by hand (2 for each row) and run
`python3 tools/gs-maps/join_maps.py b1_vale_west`. The tool's `borders.tsv` in the same folder
lists the border rows where the two sides do not continue.

### Giving a joined place more ground

A joined place can be given empty chunks (32 by 32 cells each, a whole row or column of them) on
any side, to build on in the game's editor. The steps, for a row of chunks north of Vale:

1. If the save file has edits you made in the game and have not brought in yet, bring them in
   first. This matters when growing north or west, because the whole place moves down or right
   and the cartridge's edits count in the place's cells:

       python3 tools/gs-maps/save_edits.py path/to/your.sav

2. Grow the place (`north`, `south`, `west` or `east`, and how many chunks, 1 if left out):

       python3 tools/gs-maps/grow_place.py b1_vale_west north

   It keeps the count in `tools/gs-maps/joined/b1_vale_west/grow.tsv`, moves the place's other
   tables when the side is north or west, and joins the place again.

3. Build a playtest (below) and start or continue a Free Roam file.

4. In Vale, open the editor (hold L, press SELECT) and move the cursor onto the new chunks: they
   are blank. Copy ground and pictures there from anywhere in the place (mode `All`, or `Pict`
   and `Grnd` apart); within about 30 cells of the source, as above. START leaves the editor
   and you can walk onto what you laid, as far as you laid a way to it.

5. When you want the new ground kept in the sources, bring the save's edits in again (step 1's
   command) and build.

Things to know:

- The new cells are walls until something walkable is pasted on them, and the camera may show
  them (it is kept off the other blank parts of a place).
- On raised ground a cell's picture is drawn north of where it is walked on, by half its height
  in cells (Vale's top plateau is 28 steps high: 14 rows). The editor shows the grid flat, so
  the ground you walk on and the picture you see there are two different rectangles. A paste in
  mode `All` of a tall enough rectangle carries both.
- While the party is on a new chunk the nearest map's scene stays in charge (Vale's, north of
  Vale); `chunks.tsv` can name another.
- Edits still on the cartridge from before the place was grown north or west are moved with
  it, by the game when it reads them and by `save_edits.py` (it says so), so nothing lands a
  chunk off. Bringing them in first (step 1) is still the tidy order. Growing south or east
  moves nothing.
- A place is 8 chunks (256 cells) high at most and 63 chunks across; the ROM has room for 7
  more chunks today (docs/ideas/seamless-maps.md, "What still limits a place"). The ordinary
  build's editor makes no edit past cell 255 of a place wider than 256 cells.
- To take chunks away again, give a negative count (`grow_place.py b1_vale_west north -1`);
  what was built on them goes with them.

### Adding chunks from inside the game (the editor build)

In the editor build (the ROM named `...-bigsave-trimmed.gba`, [bigsave-test.md](bigsave-test.md))
a joined place grows by itself where you build past its edge, without the Mac.

**New ground all round.** In Vale (not the plaza, which is a map of its own) open the editor:
hold L, press SELECT. The cursor and the view now go one chunk (32 cells) past the place on
every side, onto blank ground that is stored nowhere. While the cursor is there the panel's last
line says `New ground: an edit adds it`, and its column or row is shown below 0 on the west and
the north (`31,-4`). At the far end of that chunk the cursor stops and the panel says `Lay an
edit to go further`.

**The first edit there grows the place.** A paste, a paint or a stamp that writes even one cell
of the new ground adds a row of chunks on that side (or a column; both at a corner), with no
question. The panel says `Adding chunks...`, the editor opens again and says `Grown north`
(`Grown south`, `Grown west`, `Grown east`, or two of them: `Grown north, west`). The edit is
where you put it, the cursor on the same spot of the map; rows count 32 higher after growing
north and columns after growing west, and every older edit, the rectangle copied and the stamp
taken are moved with them. Beyond the new chunks there is new ground again, so you can go on
outward, a chunk at a time.

Things to know:

- A paste or a stamp laid near the edge is no longer cut at the edge: what hangs over lands on
  new ground and grows the place.
- Nothing can be copied from new ground (`New ground: nothing to copy`): set both corners of a
  copy, and take a stamp, on the place itself. In paint mode B on new ground picks up the blank
  tile.
- The new chunks are blank walls. Copy ground onto them as on any chunk (mode `All` carries the
  pictures and the ground). In the editor build the source of a copy can be anywhere in the
  place, any distance away, as long as it is ground the map had from the start; a copy of
  something you built yourself, and every stamp, still has to be within about 30 cells of its
  source.
- In Vale's place the ground ends 4 cells before its last chunk does on the east and 2 on the
  south. An edit on those cells counts as one on new ground: the place grows there, and the
  game shows them from then on.

**Empty chunks are given back.** When you leave the editor with START, every outermost row or
column of added chunks that no edit writes to or copies from is taken away again, one after
another from the outside in, on each side. So an edit undone (L+B) or forgotten (back to a
checkpoint) leaves nothing behind: the place is as large as what is built on it. A row with
nothing on it stays only while a row further out has something. The ROM's own chunks are never
taken. Walking about, nothing has changed: the new ground beyond the place is the editor's
only, not seen and not walked on.

**Where it stops.** A place is 8 chunks down and 63 across at most. On a side where it cannot
grow there is no new ground: the cursor stops on the place's last row or column and the panel
says `No more rows: 8 chunks down` or `No more columns: 63 across` (`No new ground on this
side` if the save chip has no room for the editor's store at all).

**By hand.** The older way is still there, in the copy modes (the first line of the panel says
`All`, `Pict`, `Grnd`, ...; L+SELECT switches between copying and painting):

1. Move the cursor to the place's outermost row or column on the side you want (or past it,
   onto new ground).
2. Hold **L and R together**, then press the pad **outward** (Up at the top, Down at the bottom,
   Left, Right). The panel asks, for example, `North: A add, SELECT remove`.
3. **A** adds one row (or column) of empty chunks all along that side; the editor says `Adding
   chunks...`, opens again and says `Chunks added`. **B** does nothing. **SELECT** takes the
   outermost row or column back, if it was added in the game and nothing was built on it or
   copied from it (`Chunks removed`).

You would use it to reach further than one chunk in one sitting before anything is built (add
two rows, build on the far one: the empty one between stays, since the outer one holds
something), and SELECT to be told why a row is not given back (`Not empty: edits touch
them`). Chunks added by hand and left empty are given back like any others when you leave the
editor.

The refusals, as the panel says them:

| The panel | What it means |
|---|---|
| `Only a joined place grows` | The map is not a joined place (a town's room, a cave, the plaza). |
| `No more: 63 across, 8 down` | The place would be more than 63 chunks wide or 8 chunks (256 cells) tall. Vale's is 2 wide and 4 tall in the ROM today, so 61 more columns and 4 more rows in all. Chunks added in the game cost no ROM; baking them in does (7 chunks' room today). |
| `No: edits would leave reach` | Growing north or west moves every edit of the place 32 cells, and one of them would land past what an edit can say. Since 8 December an edit counts to cell 65,535, so this is not met any more. |
| `No added chunks on that side` | SELECT, but that side has none added from the game (chunks the ROM has are taken away on the Mac, `grow_place.py ... -1`). |
| `Not empty: edits touch them` | SELECT, but an edit writes to that row or column, or copies from it. Undo those first (L+B, or back to a checkpoint). |
| `The save could not be written` | The chip is not a 128 KB one, or the write failed. Nothing changed. |
| `Full! Send the save, forget` | An edit on new ground, but the list has no room for it. The place is not grown. |

Copies, paints and stamps reach every cell of the place, however wide (the editor build's
edits count columns and rows to 65,535). A rectangle copied is 255 cells a side at most
(`Copies: 255 cells at most`).

**Keeping them (baking).** Chunks added in the game are only numbers in the save file, with
the edits you made on them. To put them in the sources:

    python3 tools/gs-maps/save_edits.py --list path/to/your.sav     (to look first)
    python3 tools/gs-maps/save_edits.py path/to/your.sav
    python3 tools/gs-book1/cut_playtest.py --same --bigsave

The first line of what it prints names the chunks (`run-time chunks: 1 on the north, ...`). It
grows the place by them exactly as `grow_place.py` would, then brings the edits in, then joins
the place. An outermost row or column with nothing on it is not baked (`1 empty row of run-time
chunks on the north left out`), by the rule the editor gives one back by: a save taken while
the editor was open, or made before 9 December, may still count one. The new ROM has the chunks itself; when it starts on the same save it sees that its
place is no longer the one the counts were added to, clears them, and leaves your edits where
they are, so nothing is there twice. Do this **before** growing the same place by hand with
`grow_place.py`: if the sources have been grown some other way since the save's ROM was built,
`save_edits.py` says so and writes nothing, and a ROM built anyway drops the save's counts (the
edits on its north and west chunks then show on whatever cells have those numbers, and those
on chunks that no longer exist are not shown).

The ordinary build has none of this: its editor has no such key and its saves hold no counts.

A chunk of 32 by 32 cells can be given to one scene whole, and has columns for an area name, a
tune and an encounter table of its own, in `tools/gs-maps/joined/NAME/chunks.tsv` (the game does
not read the last three yet). `charge.tsv` still says by rectangles whose code runs where.

## The sprite editor (the editor build)

The editor build can redraw the pictures of the people and objects: every frame of every
animation of the field's sprites (both books' party, the townspeople, chests, boats, effects).
A redrawn frame is kept in the save file and the game shows it in place of its own, on the same
save, from then on.

**To open it:** Title screen, then the row of icons, **Extras**, then **Sprite Editor** (the
second row of the list in the editor build). No file has to be loaded. It comes back to the
same screen when you leave it.

### Looking through the sprites

The screen shows one frame: large on the left, at its real size on the right.

- The panel's first line is the sprite's number and name, with `REDRAWN` when the frame shown
  is one you drew.
- The second line is the animation: `an 2/40 Walk` is animation 2 of 0 to 40, and its name.
- The small window at the bottom right is the frame: `SE 3/6` is the third of the six frames
  facing south-east, and under it `p57 32x32`, picture 57 of the sprite's sheet, 32 by 32
  pixels.

**The animation's name** is what that number is for people (Still, Stand, Walk, Nod, Shake
Head, and for the party Run, Push, Climb, Cast and so on).

- Isaac's and Felix's sheets have them all; the other six of the party do not have every pose,
  and put something else under some numbers. Where the editor is not sure, the name has a
  question mark: `an 9/30 Look Around?` on Sheba is the number that is "look around" on
  Isaac, and her sheet has her lying on the ground there.
- `an 12/30 =17 Cast` means this number plays the very same animation as number 17: the sheet
  has no pose of its own for it.
- Townspeople have the first five names only. Animals, objects and effects number their
  animations their own way and get no name, apart from a few the game's code names (the
  Djinn, the Move hand, the floating logs, the stump).

**The facings.** A person is drawn for each way they can face, and L and R go through one
facing at a time: every frame of the animation facing south, then every frame facing
south-east, east, north-east, north. The west side is not drawn separately: the game shows
the east pictures mirrored, so a frame redrawn facing east is also the one facing west (and
SE is SW, NE is NW). Most townspeople have three facings, shown as `Front`, `Side` and `Back`.

| Button | What it does |
| --- | --- |
| Left, Right | the sprite before, the next |
| R held + Left, Right | ten sprites at a time |
| Up, Down | the animation before, the next. After the last one comes `an all`: every picture of the sprite's sheet, also those no animation uses |
| L, R (press and let go) | the frame before, the next: through one facing, then on to the next facing |
| R held + Up, Down | straight to the facing before, the next, at the same step of the animation |
| A | draw this frame (below) |
| B | take the frame shown as a source |
| Select | load the taken frame into the frame shown (asks how; below) |
| Start | a menu: `Back to the Sprites`, `Forget This Redraw` (the frame is the game's own again), `Leave the Editor`, and on some animations `Give This Its Own Frames` or `Remove Its Own Frames` (below). The panel's last line then says how much is kept, as `Kept 12/255, sectors 2+11` |

Going to another sprite keeps the animation's and the frame's number where the other sprite
has them, so Isaac's and Garet's frames of the same pose are a Left or Right apart.

Some rows are the same pictures under two names (Book 1's Dora is The Lost Age's Dora): a
frame redrawn under either is redrawn for both.

### Drawing a frame

Press A on a frame. The frame is shown at four times its size or more, with the 16 colours of
one row of the palette at the right and an arrow under the colour you draw with; the frame at
its real size stays above them. The pixel under the cursor blinks.

| Button | What it does |
| --- | --- |
| Pad | move over the pixels (a large frame scrolls) |
| A | draw the pixel; hold it and move to draw a line |
| B | take the colour under the cursor (the quickest way to a colour: point at it) |
| L, R (press and let go) | the colour before, the next, of all 224; colour 0 is `clear`, what is behind the sprite shows through |
| Select | choose among all 224 colours on a board: Pad, A to choose, B to go back |
| R held + Select | the size shown: 2, 4 or 8 times |
| L held + B | the frame as it was when you pressed A |
| L held + Select | the frame as the game came with it |
| Start | keep the frame and go back to the sprites. The panel says `Frame kept` |

A sprite has no palette of its own: all sprites share the same 224 colours, so any colour can
be used on any sprite. (In the game some sprites are shown recoloured, a townsperson in
another shirt; the recolouring is applied to your frame as it is to the game's.)

### Loading a frame into another

To start Garet's pushing frame from Isaac's:

1. Go to Isaac's frame and press B (`Taken. SELECT loads it here`).
2. Go to Garet's frame (Right once, the same animation and frame number) and press Select.
3. Choose `Load: Match Colours` or `Load: As It Is`.
   - **Match colours** (the first, the usual one): every colour of the taken frame that Garet's
     own sheet never uses is changed to the nearest colour his sheet does use, so the result is
     in Garet's colours.
   - **As it is**: the pixels as they are.
4. The frame is kept at once as a redraw of Garet's (`Loaded, colours matched`). Press A to
   draw on it.

If the two sprites are not the same size, the taken frame is put with its middle on the
frame's middle and what sticks out is cut off; the panel says so (`Centred: 64x64 cut to
32x32`).

### Giving a character an animation it lacks

Isaac and Felix have every pose; the other six of the party lack some (pushing, most of the
climbing, looking around, tumbling in water, crossing a rope) and fill those numbers with
another pose, which the editor shows as `Push?` or `=10 Climb?`. Such an animation can be given
frames of its own:

1. Go to the character and the animation, for example Garet, `an 8/30 Push?`.
2. Start, then the fourth row, **Give This Its Own Frames** (the row is only there on an
   animation that can take it: one of the six, a number above 4 that a leader has and that is
   not already the sheet's own).
3. `Pattern: Isaac's` or `Pattern: Felix's`: whose animation to copy the steps, timings and
   facings from. The pattern's first frame is shown, with how many frames will be made (Push is
   15: three steps in five facings). `Make the Frames` goes on.
4. It makes the frames one by one (`Making frame 4/15`; about a second each). Each starts as
   the leader's frame with its colours changed to the nearest ones the character's own sheet
   uses, so it is the leader's shape in the character's colours: a starting point to draw over.
5. The animation now reads `an 8/30 Push (added)` and its frames are gone through and drawn
   like any others (A to draw, B and Select to take and load a frame, and so on).

In the game, on that save, the character plays the new animation wherever the game asks for
that number. With the Quality of Life pack the front member used to be shown as Isaac or
Felix for a pose his sheet lacked; for an added pose he is now shown as himself.

To take it back: on the animation, Start, **Remove Its Own Frames**. All its frames are
deleted and the old stand-in is back.

How much it takes: Push is 15 frames (about 5 KB), the six climbing animations together 16,
Tumble 15, Look Around 25 or 30 (it is made of standing frames, each made anew), Swing 5 or 6,
Cross Rope 3 or 5. The save keeps 255 frames and eight added animations at a time; build them
in (below) to make room for more.

Limits: only the six party members other than Isaac and Felix, and only from a leader's
pattern; a pattern of more than 28 steps does not fit (none of the leaders' is longer than
17); a sheet can have 238 pictures in all with its new ones.

### Seeing it in the game, and how much fits

Load a file: the sprite shows your frames wherever the game shows those pictures. They stay in
the save file (close the emulator, open it again: still there), in this build only; the
ordinary build shows the game's own until the frames are built in (next).

Extras, **Editor Save: What It Holds** shows `Frames 12, sectors 2, free 11`. A frame of a
person takes about 350 bytes, so about 11 fit in a sector of 4,096 bytes; a 64 by 64 frame
takes about 700 (some up to 3,000). The frames share the second bank's thirteen sectors with
the map edits and drawn tiles: with nothing else kept about 140 people's frames fit, with six
sectors of edits and one of tiles about 65. The game keeps 255 frames at most at a time (170
until playtest 173).
Consolidating the saves (below) gives the frames nine sectors more, about 100 people's frames,
which they use first.

### Building the frames into the ROM

Get the save file onto the Mac, then:

    python3 tools/gs-maps/save_sprites.py --list path/to/file.sav    # only shows what it holds
    python3 tools/gs-maps/save_sprites.py --png out/frames path/to/file.sav   # each frame as a small picture, to look at
    python3 tools/gs-maps/save_sprites.py path/to/file.sav           # writes them into the sprites' sheets

It writes each frame into its sprite's sheet, `games/book1/src/graphics/sprite/NAME.png` (a
strip of pictures one under another). An added animation is written whole: its pictures at the
end of the sheet, its steps into `NAME.tsv` and `NAME.animations.tsv` beside it, and, for the
Quality of Life pack, the pose into `games/tla/src/field/qol_baked_poses.inc`; nothing has to
be edited by hand. Then build a playtest (below): the ordinary ROM has your
frames. You do not have to forget them in the game: the game notices that the ROM's picture is
now a different one than the frame was drawn over, stops using the kept frame, and the sprite
editor takes it out of the save the next time it is opened.

(You can also open a sheet in any pixel editor that keeps the picture's palette as it is, and
draw there. Most sheets in that folder are links to The Lost Age's own in
`games/tla/src/graphics/sprite/`; never save over those, the plain Lost Age build is made from
them. `save_sprites.py` replaces a link with a copy before it writes.)

Limits: only the field's pictures are redrawn where the field draws them the usual way. The
battle's party pictures can be browsed and drawn but that has not been tried in a battle;
monsters are not in the list; and a few effects that take a sprite's picture apart themselves
(sand, the Scoop and Grind animations) show the game's own.

## One save file instead of three (the editor build)

The game keeps three save files. In the editor build they can be made one, which gives the
sprite editor nine sectors (36 KB) more: about half as much room again as the second bank's
64 KB.

**This deletes saved files, and it cannot be taken back.** Copy the .sav file somewhere first
if there is anything in it you might want.

1. Title screen, Extras, **Consolidate Saves Into One**.
2. Read the warning; A goes on, B cancels.
3. `Keep One File` (a box says the game's own list comes next; it is headed "Copy", nothing
   is copied; choose the file to keep in it), or `Keep None: Delete All`.
4. `Yes: Delete, Consolidate`. The cursor starts on `No: Change Nothing`.
5. `Done: one save file now.` (or `Done: every file is deleted.`). The file you kept is now the first and only file; New Game,
   Continue and saving all use it, and the list of files says `(consolidated: one file)`.
   Copy has nowhere to copy to.

After that, do not save with the **ordinary** build on that .sav file: it does not know about
any of this, still offers three files, and may write a save over the sprite frames (the frames
it lands on are lost; the editor build then does not see that save either). Loading and
playing the file in the ordinary build without saving is harmless. There is no way back to
three files short of a fresh .sav.

## Building a playtest yourself

    python3 tools/gs-book1/cut_playtest.py

It takes the next playtest number, builds, checks that the plain Lost Age build still matches,
and writes `out/gs-en/gs-en-playtest-N-trimmed.gba`, the file for the phone. It takes several
minutes and stops with a message if a step fails. `--same` builds again under the same number.

## Keeping the work

    git add -A tools games docs && git commit -m "Map edits by hand" && git push expanded expanded:main

Never add a .gba or .sav file (the project's settings already keep .gba out).

## If something goes wrong

- A build that fails after a map change: `git checkout tools/gs-packs/free_roam_world.tsv`
  puts the list back as it was at the last commit; build again.
- The map looks wrong in the game but the list is right: old edits on the cartridge override
  the ROM. Forget them in the editor.
- An earlier playtest's ROM is still in out/gs-en/ under its number.
