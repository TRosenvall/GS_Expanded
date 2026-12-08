# Editing maps by hand, without help

Everything here runs on the Mac from the project's folder in Terminal. Nothing needs Claude.
(`python3` and the build tools are already set up on this machine.)

## Which ROM to edit in

Either. The ordinary playtest (`gs-en-playtest-N-trimmed.gba`) keeps 510 edits in all, the
World Map's and the local maps' together. The **editor build**
(`gs-en-playtest-N-bigsave-trimmed.gba`, made by `python3 tools/gs-book1/cut_playtest.py --same
--bigsave`) keeps 510 for the World Map and 6,656 for the local maps, in the second half of a
128 KB save file; use it when painting. Everything below works the same in both, and
`save_edits.py` reads the save file of either (it says which kind it read).

To carry a save over from the ordinary build to the editor build:

1. In Delta, add the editor build as a game of its own and give it the ordinary game's save
   (export the .sav from the one, import it into the other), or on the Mac just use the same
   .sav file with the other ROM.
2. Start it once. The saved files are as they were, and the edits the ordinary build had made
   are copied into the editor build's lists (Title, Extras, Golden Sun: Expanded shows
   `Editor save 128K: N edits`).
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
   build, 6,656 in the editor build: the panel's first line says, `37/6656`), so send the save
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
4. Build a playtest (below). Then, in the game, forget the cartridge's edits (L+R+Start until
   it asks "Forget ALL edits?"): the ROM has them now, and left on the cartridge they would be
   copied a second time on top.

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
- A place is 8 chunks each way at most.
- To take chunks away again, give a negative count (`grow_place.py b1_vale_west north -1`);
  what was built on them goes with them.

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
