# Editing maps by hand, without help

Everything here runs on the Mac from the project's folder in Terminal. Nothing needs Claude.
(`python3` and the build tools are already set up on this machine.)

## The World Map (Free Roam)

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

## Joined places (the seamless trial)

Where two places are joined into one ground, `tools/gs-maps/joined/NAME/places.tsv` says which
map sits where. To move one of them by a cell:

    python3 tools/gs-maps/bump_map.py b1_vale_west b1_vale_kradens_cottage up 1

(`up`, `down`, `left` or `right`, and how many cells.) It builds the joined map again; then build
a playtest. If the pictures meet but one side stands a step higher than the other, change that
map's `raise` in places.tsv by hand (2 for each row) and run
`python3 tools/gs-maps/join_maps.py b1_vale_west`. The tool's `borders.tsv` in the same folder
lists the border rows where the two sides do not continue.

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
