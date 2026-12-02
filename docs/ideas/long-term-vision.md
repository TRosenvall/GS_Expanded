# Long-term vision

Where Tarosie wants the project to end up, as stated on 1 December 2026. None of it is started, and
none of it comes before the faithful GBA release. The goals are recorded as given; the sections
after them are commentary added by Claude when filing.

## The goals

1. **Cross-platform play, together and against each other.** People on different platforms play
   co-operatively and also compete.
2. **A dungeon generator.**
3. **Improved graphics and resolution on PC.**
4. **All of it also works on the Nintendo DS.**
5. **Mods that can be added, and enabled or disabled from the main menu.**
6. **Golden Sun: Dark Dawn brought into this engine,** back-ported to 2D graphics, and made easier
   to mod than it is on its own.

7. **A deeper world: Weyard's cultures.** A system, or an expansion of the existing ones, that
   explores more of Weyard's cultures: how each people lives, what it believes, its traditions.
   Sources to draw on:
   - *In Awe of Ataraxia*.
   - The Daft Monk posts.
   - Tarosie's own thinking on Gnostic philosophies and where they meet and part from Daoist
     traditions. Still to be written down.

**What this project is.** Stated with the goals: the present project is the foundation, and it is
nearly all it needs to be. What remains is testing it end to end so that everything works. The
ideas in this folder begin after that.

The camp system ([camp-system.md](camp-system.md)) and Harvest of Weyard
([harvest-of-weyard.md](harvest-of-weyard.md)) are the first two large mods this is meant to carry.

## What the goals have in common

Every one of them needs the same thing first: the game's rules separated from the Game Boy Advance.

Today the code draws by writing GBA video registers, plays sound through the GBA's mixer, and saves
to a GBA flash chip, and these are woven through the game's logic. A PC build, a DS build, play
between them, and mods that work on both all need one shared core (maps, scenes, battles, menus,
saves as data) with a thin layer per platform underneath for drawing, sound, input, storage and
networking.

Having the whole game as C source is what makes that possible. It is still the largest single piece
of work in this list, and everything else here is much cheaper once it exists.

## Each goal against that

- **PC build with better graphics.** The first platform layer to write, because it is the easiest
  to debug. Higher resolution has two meanings that cost very differently: showing more of the map
  at the original art's size is mostly engine work; redrawn high-resolution art is an art project
  for every tileset and sprite in two games.
- **DS build.** The second layer. The DS has two 256 by 192 screens, 4 MB of memory and Wi-Fi. It
  cannot show PC-resolution art, so "works on the DS" means the same game and mods at the DS's
  resolution, not the same pixels.
- **Cross-platform play.** Needs both builds to run the same rules on the same data and to agree on
  what is shared. [ds-port-and-multiplayer.md](ds-port-and-multiplayer.md) already works through
  hosting, what to synchronise, and why puzzle co-op comes before combat.
- **Dungeon generator.** Independent of platform. It needs rooms described as data the engine can
  assemble (the camp system's layout variants are a small version of the same idea), and Psynergy
  puzzles that are guaranteed solvable, which is the hard part.
- **Mods switched on and off from the main menu.** This needs content to be data the game loads,
  not code compiled in: maps, text, tables, scripts, each mod a bundle, with rules for load order
  and for two mods changing the same thing. Saves must record which mods they depend on. On the
  GBA cartridge this can only ever be mods chosen at build time; a real in-game mod list is a PC
  and DS feature.
- **Competing as well as co-operating.** The games already have competition between two players in
  the Battle Arena over a link cable, with its own rules for which party each brings. That is the
  natural starting point for play against each other; co-op is the newer problem
  ([ds-port-and-multiplayer.md](ds-port-and-multiplayer.md)).
- **Weyard's cultures.** This is a writing and design project before it is a code one, and it does
  not depend on any platform. Where it lands in the game is already sketched: the camp system's
  conversations and visitors are a place for people to talk about how they live, and Harvest of
  Weyard's village, festivals and relationships are a place to show it. The two named sources have
  not been read for this document, and Tarosie's own notes are not written yet; both come before
  any design. Golden Sun's alchemy, its four elements and its sealed knowledge already lean on
  the traditions named, so the material has somewhere to attach.
- **Dark Dawn in this engine.** The biggest and least certain item:
  - There is no reconstruction of Dark Dawn's code as there is for the first two games. Its data
    (maps, text, tables, models) would have to be extracted and understood first.
  - It is a 3D game. Its areas and battles would be redrawn as 2D maps and sprites, which is a
    remake of its art, not a conversion.
  - Its rules differ from the GBA games (classes, Djinn count, summons, the encyclopedia), so the
    engine would need a third book with its own tables, as Book 1 has now.
  - Like the first two games, it is Nintendo's and Camelot's. A release would again have to take a
    player's own copy as input and ship none of the game's content.

## An order that follows from this

1. The faithful GBA release (in progress).
2. The camp system on the GBA, as the first expansion and the first test of "departs from the
   originals behind a switch".
3. The shared core and a PC build.
4. Mods as loadable data, with the camp system moved onto it as the first one.
5. The DS build.
6. Play between PC and DS.
7. Harvest of Weyard and the dungeon generator, as mods.
8. Dark Dawn.

Steps 3 and 4 are where the project stops being a ROM hack and becomes an engine. That is the
decision point worth thinking hardest about, since the present rule is that this stays a true GBA
game.

## Packs on the main menu

The user, 1 December 2026, on how the departures from the original games should ship: "Shipping is
a big one. I've been thinking that on the main menu, a list of packs should be available. Like if
I wanted to play vanilla, all options are off. If I wanted to play the golden sun fallen/risen
stars mods, they should be a toggleable option. If I select a modification, compatible additional
mods should remain white and can be selected, otherwise incompatible ones should be greyed out and
unselectable. This camp mod should simply be an additional toggle in that menu."

Decided:

- **One ROM, with a list of packs on the main menu.** Everything off is the original games.
- **Each pack is a toggle.** Choosing one leaves compatible packs selectable and greys out the
  ones it cannot be combined with.
- **The camp system is one of those toggles,** not a separate build.

Notes (Claude's, not decided):

- This is goal 5 in the list above, moved to the front: it is the frame everything else in
  [docs/ideas](README.md) ships in, so it is the first thing to build after the faithful release.
- **A file has to remember its packs.** A save started with camps on holds things a save without
  them does not. The choice is best made when a file is started and kept with it, as the book is
  today.
- **On a Game Boy Advance every pack is inside the one ROM.** Nothing can be loaded from outside,
  so a pack is code and data that is always present and switched on by the file. The ROM has
  about 11 MB free of its 32.
- **The Fallen Star and Risen Star are other people's work,** and they exist as patches to the
  retail ROMs, not as source. To be a toggle here each would have to be rebuilt in this source
  tree, and that needs its authors' agreement first.
- **Permission for Reloaded and the Fallen Star / Risen Star** (the user, 1 December 2026): "I
  have permission from the original creators to implement both golden sun reloaded and golden sun
  fallen/risen star. Both of those are hacks that modify which psynergies are available to the
  characters, as well as change items, item locations, item stats, and enemy stats. I can pull the
  files, and I know what tool was used to create them, but I'm not sure how to get you the data
  for them, thoughts?" This answers the note above about the authors' agreement, and adds Golden
  Sun Reloaded as a third pack. Not started; both wait for the faithful release like every pack.
  - *How the data would come in (Claude's, not decided):* each hack is a patch to a retail ROM.
    Patched onto the user's own ROM in a folder outside the repository, it can be compared byte
    for byte with the retail build this tree makes (`make tbs-en`, `make tla-en`), and the link
    map names the table every changed byte falls in. Changed tables (enemies, items, classes'
    Psynergy, chests, shops) come out as rows of this tree's own source. Changed code, moved
    tables and anything written into free space do not come out that way and would be read by
    hand, with the authors' notes if they have any. No patched ROM and no patch file goes into
    the repository.
- **Compatibility is a table:** for each pair of packs, whether they can be on together. The
  menu's greying-out reads it.
