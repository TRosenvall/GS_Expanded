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
   are copied into the editor build's lists (Title, Extras, Golden Sun: Expanded shows
   `Editor save: 128 KB chip`, then how many edits and drawn tiles it holds and the room left
   for each).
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
6. Title, Extras, Golden Sun: Expanded shows how many tiles are drawn and how many more fit.
   Tiles and edits share the cartridge's room: with 2,000 edits there is room for 714 tiles.
7. Send the save and run `save_edits.py` as for the other edits (step 3 above), and build.
   You do not have to forget the drawn tiles afterwards: the first time a map is loaded on the
   new build, the game sees that the build has the tile and takes it off the cartridge by
   itself. (Do still forget the edits, as before.)

Limits: a tile has the 16 colours of one palette row, the first of them clear; colours
themselves cannot be changed yet, nor the people and objects (the sprites).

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
a joined place can be given chunks without the Mac, from the local maps' editor:

1. In Vale (not the plaza, which is a map of its own) open the editor: hold L, press SELECT.
   Stay in the copy modes (the first line of the panel says `All`, `Pict`, `Grnd`, ...; L+SELECT
   switches between copying and painting).
2. Move the cursor to the place's outermost row or column on the side you want to grow: hold R
   and the pad to go fast, until the cursor stops.
3. Hold **L and R together**, then press the pad **outward** (Up on the top row, Down on the
   bottom row, Left on the leftmost column, Right on the rightmost). The panel asks, for
   example, `North: A add, SELECT remove`.
4. **A** adds one row (or column) of empty chunks all along that side. The editor says `Adding
   chunks...`, opens again and says `Chunks added`; the cursor is on the same spot of the map
   (its row number is 32 higher after growing north, its column after growing west). **B**
   does nothing. **SELECT** takes the outermost row or column back, if it was added this way
   and nothing was built on it or copied from it.
5. The new chunks are blank walls. Copy ground onto them as on any chunk (mode `All` carries
   the pictures and the ground). In the editor build the source of a copy can be anywhere in
   the place, any distance away, as long as it is ground the map had from the start; a copy of
   something you built yourself still has to be within about 30 cells of it.
6. START leaves the editor. Walk onto what you laid; save and continue as anywhere.

The refusals, as the panel says them:

| The panel | What it means |
|---|---|
| `Only a joined place grows` | The map is not a joined place (a town's room, a cave, the plaza). |
| `No more: 63 across, 8 down` | The place would be more than 63 chunks wide or 8 chunks (256 cells) tall. Vale's is 2 wide and 4 tall in the ROM today, so 61 more columns and 4 more rows in all. Chunks added in the game cost no ROM; baking them in does (7 chunks' room today). |
| `No: edits would leave reach` | Growing north or west moves every edit of the place 32 cells, and one of them would land past what an edit can say. Since 8 December an edit counts to cell 65,535, so this is not met any more. |
| `No added chunks on that side` | SELECT, but that side has none added from the game (chunks the ROM has are taken away on the Mac, `grow_place.py ... -1`). |
| `Not empty: edits touch them` | SELECT, but an edit writes to that row or column, or copies from it. Undo those first (L+B, or back to a checkpoint). |
| `The save could not be written` | The chip is not a 128 KB one, or the write failed. Nothing changed. |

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
the place. The new ROM has the chunks itself; when it starts on the same save it sees that its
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
