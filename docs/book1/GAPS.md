# Book 1 on The Lost Age's engine: gaps to come back to

What the expanded build (`make gs-en`) does not yet do for Book 1, or does
wrongly. Add to it when a port leaves something behind; strike an entry when it
is closed and checked in the emulator.

## Base

Synced with upstream `main` at `2506829bc8` (2026-11-30, playtest 63), a merge of 932 commits that
renamed files, functions and fields in both games and moved the compilers to a sibling repository
(`alchemy-gcc`, installed into `tools/alchemy-gcc`). After it the generated Book 1 files were
compared with the ones from before: the song map, sprite rows, portraits, shop stock, enemy rows,
flags and maps are the same but for upstream's renames. Checked in the emulator: the File Screen
with a finished Book 1 file, Extras, Code and Battle's notes; the hand-off into Book 2's opening;
the prologue, Vale, Tolbi, Goma Cave, Kolima Forest and the World Map; the Venus Djinni joining on
the World Map; the pause and Psynergy menus; one random battle in Kolima Forest, fought and won.
Not replayed: any scripted battle, Colosso, the lighthouses, the ship, the ending, the arena, or
anything in Book 2 past its opening.

- **Alchemy's own checks do not pass on this fork.** `make test` holds every file under `games/`
  and `tools/` to Alchemy's standard (`ags-check`) and allows no Markdown at the root but
  README.md and CONTRIBUTING.md. On 2026-12-01 it reported 409 files against the standard, in
  `games/book1`, `tools/gs-book1` and `tools/gs-shot` (blank lines in `.tsv` tables, `.inc`,
  `.py`, `.sh` and `.txt` files), and CHANGELOG.md is a third Markdown file at the root.
  `make modern` has not been tried. The GitHub workflow therefore runs only
  `make compare-editions`, which passes there for all twelve editions, and does not run for a
  change to the documents alone. It matters if any of this is ever offered back to Alchemy.
- **Names in this file** written before the sync use the old style
  (`Party_EndChildhood` for `gmPartyEndChildhood`, and so on).

## Scenes

- **Not yet tried in play:** Vale's cutscenes, the log-rolling puzzle and its
  Psynergy events compile and link but have not been exercised. The prologue
  has been played from Isaac's bedroom to the first steps outside in the
  storm, no further.
- **The interlude after the prologue:** The Broken Seal's title intro (the
  rise up the peak to the sun, then the title picture) now plays before
  "Three years later...", its own code compiled into Book 1's Title scene.
  Seen from a test start in the Title scene, not by playing through the
  plaza fight. Its tune is The Lost Age's unused copy of "The Passage of
  Time" (`MUS_UNUSED_TITLE_AFTER_PROLOGUE`), not listened to. The two other
  entrances of the Title scene are The Broken Seal's own too (below).
- **Staff credits:** the ending scrolls The Broken Seal's own credits (its
  menu/credits.c, compiled into the Title scene) over its battle backdrops,
  drawn with the decoder and font The Lost Age kept. Watched from a test
  start to their end and on to the save. Two of its backdrops are Book 1's
  stand-ins elsewhere too: Goma Cave's is brought over, and Fuchin Falls
  Cave's is The Lost Age's Imil and Fuchin Falls picture. Its tune
  (`MUS_THE_BROKEN_SEAL_ENDING`) was not checked for being one of the silent
  ones.
- **Names and credits** (agreed 29 November 2026; built, playtest 39).
  - *Names:* a Book 1 start names Isaac, then Felix; with either button code
    (Select three times) all eight in order. The hand-off no longer asks
    Felix's name and carries Felix's, Jenna's, Sheba's and Piers's names
    across. A Book 2 start keeps The Lost Age's own name screens. Seen: both
    sequences; a renamed Felix in The Lost Age's story crawl after the
    hand-off. Not seen: a renamed Felix, Jenna or Sheba in Book 1's own
    lines.
  - *Credits:* Book 1's ending goes straight to its save; The Broken Seal's
    staff credits play after Book 2's epilogue, before its save
    (`B1_TITLE_CREDITS_AFTER_BOOK_2`). The File Screen's row of icons ends
    with Credits, under The Lost Age's unused Send icon (the row holds seven
    icons now and is shown with no files too, as New Game and Credits):
    Book 1's, Book 2's (its six pages on black; the ending shows
    them between scenes), and the expanded build's own, one message
    (`MsgGsExpandedCredits` in `tools/gs-book1/merge_text.py`) with no names
    yet. Seen: all three from the menu, and Book 1's ending reaching the
    save. Not seen: the roll after Book 2's epilogue; whether Book 1's
    ending song is missed where the credits were.
  - *The file list's names* (fixed, playtest 48): while a Book 1 file was
    played, a Book 2 file's area and class were named from The Broken Seal's
    lists (a file at Venus Lighthouse read "Vault Sanctum"), because a
    message is found by the loaded book. Each row and the panel now draw
    with the file's own book. Not seen: no Book 2 save to test with.
  - *Battle:* after the file, Battle asks whose arena. A Book 1 file enters
    Book 1's Battle Arena, started as The Broken Seal's File Screen starts
    it (before this every file went to Book 2's lobby); a Book 2 file
    enters Book 2's lobby. The other book's arena is refused with a message:
    it would read the file's story flags by the other game's numbers and
    save its tallies back. Letting a Book 2 file into Book 1's arena needs
    Book 1's monster records kept at the hand-off and a state of its own to
    fight in. Seen: the menu, the refusal and the arena's welcome with a
    Book 1 file. Not seen: an arena battle, its tallies, a Book 2 file.
  - *Code* (playtest 41): the File Screen's Update is Code, for every file.
    A finished Book 1 file (the one that continues at the hand-off) shows
    its Golden Sun password at any level, packed from the file by The Lost
    Age's own unused packer and encoded as The Broken Seal's File Screen
    does. A Book 2 file asks "Show this file's code" or "Enter a code":
    the code shown is the one kept in the save when its data arrived (Gold
    at the hand-off; the level typed, when a password was entered), in two
    runs of the game state no code names (134 and 44 bytes); entering is
    Update's own flow, refused after the reunion. Seen: a Book 1 file's
    Gold code, six pages, which The Lost Age's decoder takes back with a
    good checksum; the bytes kept at the hand-off and unchanged through
    The Lost Age's opening. Not seen: a Book 2 save showing its code,
    entering a code, the refusals, the kept bytes over long play, a code
    typed into a real cartridge. Not done: data sent by cable keeps no
    code. The file list's heading reads "Code" in English
    (`ui/menu_titles/code_en.png`, made of the other headings' letters);
    the other languages still show their Update heading.
  - *Later:* a Send option brought over from The Broken Seal (perhaps friend
    codes) is wanted much later; Credits has its icon until then.
  - *Rough:* the Credits label is "Credits" in every language. A row of
    seven icons starts a tile from the left with its icons 22 pixels apart
    (not 24), so that the label keeps its width and the row fits the screen. From the File Screen, B or Start ends
    either book's credits and returns there (seen for both); the rolls at
    the end of Book 2 cannot be ended early.
- **After the ending, Book 1 becomes Book 2** (agreed 29 November 2026).
  The order is The Broken Seal's: staff credits, "Save your adventure?",
  Jenna and Kraden's epilogue on the World Map, "To Be Continued". Then, in
  place of the logos, the Clear scene's `CLEAR_BOOK1_HANDOFF`
  (`games/tla/src/scene/clear.c`): the game's state as it stands is put
  where a link transfer leaves The Broken Seal's save, a new game of The
  Lost Age is started, and `gmDataTransferApply` takes the image as data
  sent by cable. Felix is named and the story crawl begins. The play time
  runs on and the file's slot is kept.
  - The save at the end is still a Book 1 file ("Continue from this data to
    begin The Lost Age."), set to continue at the hand-off; declining it
    hands off all the same. The file list calls it "Clear data".
  - Seen from test starts (Isaac and Garet at level 40, 20,300 coins): "To
    Be Continued" to Felix's name, the crawl and Jenna's first scene in
    Venus Lighthouse; right after the transfer the book is 2, the party is
    Felix and Jenna, Isaac and Garet keep level 40 and their names, 20,300
    coins wait as transferred coins, and the transferred and by-link flags
    are set; the save, the epilogue's first lines, and Continue on the saved
    file from a fresh boot.
  - Not seen: the real ending leading here (Venus Lighthouse, the ship,
    the credits into the save), the epilogue played to "To Be Continued",
    a save in Book 2 turning the file's badge to B2, the reunion at Contigo
    with a party that has Djinn, a full inventory and the six story flags,
    and Book 1's classes read by The Lost Age's tables there.
  - Open: the new message is English in every language; Felix's name entry
    shows over the file screen's logo; whether a Book 1 file saved inside
    Colosso (equipment held) can reach here is not a case, since the palace
    gives it back first.
- **Debug rooms:** The Broken Seal's three debug rooms are brought over
  (the eight test scenes, the item and level room, the menu test) and their
  ten scenes load from a test start; none of their helpers was talked to.
  The test scenes' maps are the empty map (The Broken Seal's are copies of
  it). Their scene rows come after every scene of the story. Nothing in
  play leads to them; a test start does
  (`tools/gs-book1/fastload.py`). The item room offers The Broken Seal's
  270 items by number.
- **The prologue from the plaza on:** played only as far as the first steps
  outside. The walk to the plaza, the boulder, the fight and the scenes at
  Kraden's and the Sanctum have not been run.
- **Scene numbers 507 to 511:** the engine keeps these (the Lucky games, the
  battle, an exit table's end). Book 1's scene rows now step over them
  (`tools/gs-book1/gen_ids.py`) and the main routine's test is narrowed to
  507 to 510. Built; no scene numbered past 511 has been entered yet, and any
  other code that compares a scene number against 507 has not been looked for.
- **Scripted battles:** Book 1's scenes start The Broken Seal's own encounter
  zones and formations. The Djinn lesson's Zombie fight was played to its end (after the lesson was
  made to lead Isaac, not Felix); the
  prologue's fight with the two travellers was not.
- **Battle music and backdrops:** a Book 1 file reads The Broken Seal's
  tables for both (`games/book1/src/rules.s`). A World Map battle was seen on
  its grassland backdrop; no scene's own backdrop and no battle with its own
  tune has been checked. A tune this build lacks falls back to the engine's
  choice. Fuchin Falls Cave uses The Lost Age's Imil and Fuchin Falls
  backdrop, which may not be the same picture; Goma Cave's backdrop is
  brought over from The Broken Seal and has not been seen in a battle.
- **Felix as a bystander:** The Lost Age's Felix is a party member, so a
  Book 1 scene that placed `SPRITE_FELIX` placed no bystander and every actor
  after him took the wrong slot (in Sol Sanctum's star room, Alex drew for
  Felix and the Wise One for Alex). Book 1 now has The Broken Seal's Felix as
  a sprite row of its own, with The Lost Age's adult Felix portrait. Built
  from the playtest report; not yet seen fixed in play.
- **Goma Cave to Mercury Lighthouse and Fuchin Temple:** Goma Cave, Bilibin
  and its barricade, McCoy's palace, Kolima, Kolima Forest, Tret, Bilibin
  Cave, Imil, Fuchin Falls Cave, Mercury Lighthouse and Fuchin Temple
  compile, and each of their 42 scenes loads from a test start. None of
  their story was played. Seen in the load test and not explained: striped
  grey patches at the edge of some Kolima Forest, Mercury Lighthouse and
  Fuchin Falls Cave screens.
- **Mogall Forest to Lalivero and the Lemurian ship:** 34 more overlays
  compile and each of their 99 scenes loads from a test start
  (`tools/gs-book1/fastload.py`, which patches `Book1TestStart` in the built
  ROM). None of their story was played. Fixed since: areas numbered past
  127 (Tolbi and later) read as negative, so their names, and any other rule
  by area, were wrong.
- **Every overlay of The Broken Seal is brought over.** The last eight
  (Tolbi's houses, Tolbi's games, the three Colosso matches, Venus
  Lighthouse and its aerie, the Battle Arena) compile and their 14 scenes
  load from a test start. None was played. In particular:
  - Colosso's race state sits in a heap slot of The Lost Age's that nothing
    frees; its choice menu before a match is The Broken Seal's, brought into
    the window code (`mnColossoMenuChoose`) and never opened in a test;
  - Tolbi's Lucky Wheels prizes use The Lost Age's own fields for them;
  - the Battle Arena's link exchange and its tallies were not tried, and a
    test start at its first entrance shows The Lost Age's title logo;
  - the Title scene is now The Broken Seal's own: "To Be Continued" shows
    its logo and lettering, and the ending runs credits and then the save of
    the finished game. Seen from test starts in the Title scene, not by
    finishing the game.
- **Lamakan Desert:** brought over with its heat gauge and shimmer. Its four
  scenes load; walking on a sand patch raised the heat count and the gauge
  began to fill. Not played: the party's complaints, the damage at a full
  gauge, the oases and bathing, Reveal's secrets, the Ant Lion pits, the
  sand rivers, Smog and the Manticore.
- **Climbing:** `LEADER_MOVEMENT_CLIMB` and `METATILE_BEHAVIOR_CLIMB` keep
  The Broken Seal's numbers (1 and 253); whether The Lost Age's engine climbs
  on them was not tried.
- **`SE_CART_TURN`** plays The Lost Age's `SE_CART_ROLL`.
- **Ground mask:** on. Book 1's scenes start The Lost Age's fade overlay
  (the same code The Broken Seal calls its ground mask) and set its
  brightening to none, which The Broken Seal's screen transition did for it
  (`book1/prelude.h`). In Mercury Lighthouse the leader's legs were seen
  hidden behind a wall's lower rim. Not seen in Fuchin Falls Cave or the
  later places that use it.
- **Scene slots:** Mercury Lighthouse's lights and the ground mask use two
  heap slots no code of The Lost Age's touches; nothing frees them at a
  scene change as The Broken Seal's engine did.
- **Footprints in snow:** set through The Lost Age's ground-marks byte,
  whose other bits (wading) the scenes' writes clear. Not looked at in play.
- **The leader's bathing pose** (`ANIM_LEADER_BATHE`, 18) keeps The Broken
  Seal's number; what The Lost Age's Isaac draws for it was not checked.
- **Playtest aids** (`book1/playtest.h`, `GS_PLAYTEST`): the Herb chest in
  Sol Sanctum holds overpowered gloves and Isaac learns Grand Gaia after
  the prologue. Set to 0 before any release. The chest's contents were
  checked in memory; Grand Gaia was not seen in a battle.
- **Languages:** the six editions build (`make gs-de`, `gs-es`, `gs-fr`,
  `gs-it`, `gs-ja`; `gs-en` is the one worked on), with The Broken Seal's
  text and its pictures that differ by language (the title picture, the
  logo, "To Be Continued", Colosso's lettering). Each one's Book 1 opening
  was played to the storm outside. Not done or checked:
  - `games/book1` holds one language at a time, so editions build one after
    another, and the last one built is the one left there;
  - the book menu ("Book 1: The Broken Seal") is English in every edition,
    and its window cuts it off in Japanese;
  - nothing past the opening was seen in any language but English: names that
    are pictures (Colosso's lettering, the sprite bank's Italian and Japanese
    variants, the Japanese icon bank) and every layout that differs;
  - Book 1's own portrait bank and the map screen's label were built from the
    English lists.
- **Fixed from the Kolima playtest (28 November), each to be seen again in
  play:**
  - a metatile behavior a scene sets in play (a floating log's jump, a
    pushed pillar's) was The Broken Seal's number, which this engine reads
    as attribute bits: scenes now read and write through translators
    (`scB1SetMetatileBehavior`, `book1/prelude.h`). Hopping the floodgate's
    logs was seen working;
  - an actor's sprite priority follows The Broken Seal's rule in a Book 1
    file (the one metatile under it), not The Lost Age's, which also sends a
    sprite back where the ground in front rises: the Sanctum's healer was
    seen whole. Reported with the same cause and not seen again: Lord McCoy,
    the rug in Vault's inn, the barricade at Bilibin, the trees of Kolima
    Forest;
  - the Fusion Dragon's battle takes the aerie's storm backdrop.
- **Fixed from the Mercury Lighthouse playtest (28 November):**
  - the snowy north of the World Map drew its ground black or as garbage:
    with the snowfield's set six tiles of The Broken Seal's world show
    alternate tiles, which Book 1 now chooses whenever the set is chosen
    (`fdBook1WorldMapChooseSnowfieldTiles`). Seen right on arrival, with the
    menu open and while walking, at Imil and at Bilibin Cave's north mouth;
  - no dungeon had random battles: Book 1 had no scene encounter rules.
    The Broken Seal's are generated (`Book1SceneEncounterRules`) and laid
    out its way. A battle was seen in Kolima Forest; none came in a short
    walk on Mercury Lighthouse's lower floor.
- **From that playtest, changed and not confirmed:** arriving on a vine from
  the room above left the leader standing on it, not climbing: the engine
  looked the metatile up from the leader's layer, where The Broken Seal reads
  the whole grid; a Book 1 file now does as The Broken Seal. The climbing
  mode Book 1's scenes name is The Lost Age's `LEADER_MOVEMENT_KEYS` now
  (it was 1, the World Map's walking).
- **Arriving on a vine above its doorway (reported 1 December, fixed,
  playtest 67):** inside Tret, coming down a vine put the leader above the
  exit region he had come through, and climbing down led back to the floor
  above. An entrance that arrives on a climb has a height (24); The Broken
  Seal uses it only as the sign of a climb and measures the leader down from
  the ground above, where The Lost Age also sets the leader to that height
  first. A Book 1 file now does as The Broken Seal
  (`fdActorResetForLeader`). Seen from a test start at Tret's entrance room
  arriving from the second floor: down the vine to the floor, and back up it
  to the second floor. Not played: Tret's other vines, Altin Peak's ladders,
  other scenes entered on a climb; loading a file saved on raised ground
  (a finished file's save loads).
- **Rows of scrambled tiles across the World Map at Flint's meeting
  (reported 2 December, playtest 79; fixed, playtest 84):** the cause was
  the map on R. The Broken Seal's map screen numbers BG1's map for its
  picture; The Lost Age's World Map keeps that map numbered for its ground
  and never writes it again, so the ground came back scrambled in rows after
  the screen closed, with or without a pack. `scB1MapScreenShow` now keeps
  the cells and puts them back. Reproduced in the emulator (R, B, then walk
  to Flint) and seen clean after the fix, pack on and off. What follows is
  the report as first written. on the player's phone, two
  parallel stepped lines of noise ran across the turned map as Flint spoke,
  after a start with the Prologue Skip pack; the game went on. Not
  reproduced in the headless emulator with that pack alone or with the map
  pack too, walking straight, diagonally, and left and right to turn the
  view. The lines look like single rows of the ground's tile map, 32 rows
  apart, seen under the view's turn. Which packs were on, and whether it
  shows with none, are needed. Later from the player: the map pack was on,
  it happened once, and the map was right again by the end of the scene.
- **A white arc over Isaac in Mercury Lighthouse's waterfall room (reported
  2 December, playtest 67, open):** it appeared as he pushed at a waterfall
  in the first room of waterfalls, and stayed over his head afterwards. Not
  reproduced: arriving in that room through a waterfall, walking its grate
  and pushing at its waterfalls from a test start showed nothing. Two things
  in the scene draw over the leader's head: the lights a pool's heart gives
  (`shared/mercury_lighthouse_column.c`, arcs 24 pixels up, flickering white)
  and the sparks of a passage (`shared/mercury_lighthouse_sparks.c`, 26
  pixels up, which here look like blobs, not arcs). Which waterfall, whether
  a pool's heart had been stood on first, and whether the arc goes away on
  leaving the room are needed. The user tried again on 3 December and could
  not make it happen either.
- **A blended layer solid for a moment after a fade (reported 2 December,
  fixed, playtest 68):** falling into the goddess's room, her glow was a
  dark solid shape for the first second; the same in the room whose water
  rises. A screen fade writes BLDCNT every frame and leaves its value there;
  the map's blend script writes BLDCNT only where it loops. For a Book 1
  file the script now starts again from its top as soon as a fade in has
  ended and BLDCNT is not the map's blend (`fdBlendScriptRun`). Seen: the
  fall into the goddess's room, right from the first frame. Not seen: the
  room whose water rises; other maps with a blend script after a fade. One
  scene sets a brightening blend by hand (`lemurian_ship.c`); if its map has
  a blend script, that would now be cut short.
- **Mercury Lighthouse's glow as solid boxes for a moment on arriving:** a
  scene sets the blend registers as it starts, and the map's blend script,
  already past its first command, did not put its own blend back until it
  came round again. A Book 1 scene's start now restarts the map's script
  (`scInit` in `book1/prelude.h`). Seen right across a room change between
  lit rooms; to be confirmed in play.
- **A Sanctum keeper with no portrait** (Imil's apprentices; only Book 1
  has such keepers): the menu's panels vanished and its text lost its
  colours. The Sanctum menu gives a keeper without a portrait an empty window
  five columns off the left edge, and The Lost Age's window code draws every
  other window wrongly while one stands at a negative column. A Book 1 file
  puts that window off the right edge (`shop_sanctum.c`). Seen right in
  Imil's Sanctum through a service and back out. The window code's fault
  itself was not found; any other window at a negative column would do the
  same.
- **From that playtest, still open:** whether the room that fills with water
  should animate (the player will compare with The Broken Seal).
- **Goma Cave's pillars and stump (reported 28 November):** a tall log
  vanished while it was pushed, a stump did not fall as it should and a
  short log's push glitched. Replayed on 29 November's build from test
  starts beside each: the middle floor's east pillar is pushed east and then
  north into its socket and is drawn all the way; Move on the stump tips it
  over the edge and it drops out of the room with its crash; the tall pillar
  outside the cave is pushed two steps and stays drawn. So the fixes since
  the report (the priority rule, and scenes setting metatile behaviors
  through the translators) are taken to have cured it; the player has not
  been back. Not replayed: the west pillar's Move, the pond room after the
  stump lands, and Kolima Forest's logs.
  **Reported again on 1 December (playtest 64):** the stump "appears on the
  bottom layer" and disappears without falling. Reproduced by casting Move
  on it from a test start: The Lost Age's Move puts the target's map layer
  back when the push ends, and The Broken Seal's leaves it on the overhead
  layer, which is what holds the stump up over the pit until the scene
  drops it. A Book 1 file now leaves the layer alone
  (`script_commands_move.c`). Seen on playtest 65: Move pushes the stump to
  the edge, it rocks, sheds dust and falls. The scene's own test entrance
  set the layer itself and so never showed the fault, which is likely why
  29 November's replay passed. Not replayed: the pond room afterwards, the
  jump across the gap it opens, and any other thing Move pushes in Book 1,
  all of which now keep the overhead layer after a push.
- **Golden rings of script Psynergy:** Book 1's scenes draw them from the
  spark tiles of the engine's swelling arcs
  (`script_commands_field_psynergy_state.c`). Built after the elders at the
  Boulder drew as garbage in play; not yet seen fixed in play. The rings in
  Vale's plaza, the cottage, Sol Sanctum's eruption and the World Map use the
  same slot.
- **Inns:** a Book 1 file pays The Broken Seal's prices by its inn numbers.
  Not tried in play. Xian's keeper still loses his own lines.
- **Shops:** a Book 1 file's shops sell The Broken Seal's stock
  (`games/book1/include/b1_shop_stock.inc`). Vault's armor shop was opened
  and a Travel Vest bought. The artifacts' shared stock counts by The Lost
  Age's item table, and the Game Ticket costs are The Lost Age's; neither
  was compared.
- **Vault:** Vault, its houses, shops and inn (LogRoomsA), the stone rooms,
  Vault Cave, Vale Cave, and Vault after the thieves (VaultRevisit,
  LogRoomsB) compile and each loads from a test start. Nothing of their
  story was played: Ivan and the thieves, the jail, the bell tower, the dog
  and bone, the cave's puddles and pillar, or arriving from the World Map.
  `SPRITE_NO_IMAGE` (an unseen drift in Vault) is the blank sprite here.
- **Scene-specific heap slots:** The Broken Seal's slots 35 and 36 (Mercury
  Lighthouse's lights, the ground mask) are not mapped yet. Slot 33, Sol
  Sanctum's lights, is: The Lost Age's slot of that number
  (`unusedAfterPaletteFade`) is one no code of its own allocates or reads, and
  a scene change clears it with the rest (the prelude's
  `HEAP_SLOT_SOL_SANCTUM_LIGHTS`). Its slot 35 (`unusedAfterLineScroll`) is
  free in the same way; its slot 36 is `fadeOverlay`, which its
  `field/ground_mask.h` calls the ground mask's state, not yet compared with
  The Broken Seal's.
- **Sol Sanctum** (eight overlays: the entrance and reliefs, the corridor,
  the maze, the Psynergy Stone room, the statue hall, the Luna and Sol rooms,
  the Elemental Star room and its eruption) compiles and links; none of it has
  been run. Known before playing:
  - Both Small Jewels, the Herb and the Psynergy Stone come from examine
    triggers that find something (see Treasure below), so the minotaur reliefs
    cannot be opened and the Sanctum cannot be finished until those work.
  - The sparkles after the eruption are The Lost Age's `fdEffectInitSparkles`,
    the same routine with 64 sparkles for The Broken Seal's 32: a burst starts
    about twice as often.
  - A spawned effect (`fdEffectSpawn`: Alex's warp) is made by The Lost Age's
    copy of the spawner (`games/tla/src/book1/scene/shared/field_effect_spawn.c`),
    which fixes the effect's sprite priority at the leader's even when the
    caller gives none; The Broken Seal's leaves it following the map.
  - The exits into a battle (`EXIT_TO_BATTLE(..., 1)` in the statue hall and
    the Luna and Sol rooms) name a formation by The Broken Seal's number;
    nothing has checked which fight that starts here.
  - The statue hall's clouds use The Broken Seal's packed strips
    (`games/tbs/src/graphics/sol_sanctum_statue/rows.list.s`), linked into the
    overlay as its own object.
- **Placed actors:** The Broken Seal's scenes place actors up to id 65; this
  engine's treasure spots start at 64, so a loop over the placed actors stops
  at 63 (the prelude's `ACTOR_LAST_ID`). Not checked whether any scene places
  more than 56 actors at once.
- **Rain:** twice as dense as The Broken Seal's (64 drops for 32).
- **Unported scenes** load the placeholder overlay `B1Stub`: an empty walkable
  map, entered at the map's corner. `tools/gs-book1/scenes.txt` lists what is
  ported.
- **Overlay size:** an overlay may use 32,768 bytes; Vale's is 30,620. The
  largest Broken Seal scenes may not fit as they are.
- **World Map:** The Broken Seal's world runs on The Lost Age's engine
  (`tools/gs-book1/convert_world.py`): the ground, town markers, walking,
  random battles and Flint's meeting and lesson were played from a test start
  outside Vale with the post-prologue party. Not yet done or checked:
  - reaching it by leaving Vale, and entering any town from it;
  - the six snowfield replacement tiles and The Broken Seal's rule of picking
    the snow pictures once on arrival (the engine switches them as the party
    walks, as The Lost Age does);
  - the map screen (the R button) is The Broken Seal's own now, carried by
    the World Map scene and handed to the engine (`BOOK1_MAP_SCREEN_HOOK`):
    its picture, cursor and "Present location" label were seen from a test
    start; the town markers and their names were not checked one by one, and
    its marker table holds 66 actors where this engine has 80;
  - music: The Broken Seal's rules are read now, but not heard on the map;
  - the Djinn fought on the map (Vine, Corona, Hail): the engine reads Book
    1's Djinni battle table now; none has been met in play;
  - the bridge south of Vault, the ship, the storm and the lighthouse scenes;
  - the world's wrap at its edges, set up but not walked.
- **Treasure:** chests, Mimics and Psynergy Stones are The Lost Age's own
  containers, made at run time from a Book 1 scene's examine cues and the
  map's treasure spots; jars, boxes and barrels take The Broken Seal's find
  handling. Played: Sol Sanctum's Psynergy Stone and a jar's Smoke Bomb. The
  Sol Sanctum maze's chest was checked in memory (placed, holding the Small
  Jewel) but not opened. Not done or checked:
  - a chest only some characters may open (`FIND_CHEST_LOCKED`) opens for
    anyone;
  - Mimics: built on The Broken Seal's Mimic zone, never fought; their battle
    music comes from The Lost Age's rule;
  - the leader could walk onto the Psynergy Stone's cell; whether chests block
    as they should was not checked;
  - a container is talked to from right beside it; The Broken Seal examined
    the cell ahead, so the reach may differ by a few pixels;
  - Reveal's markers over hidden treasure (asked 2 December; built, playtest
    69): The Lost Age marks its own container rows, and a Book 1 scene's
    jars, boxes and barrels are not among them, so Reveal marked nothing. A
    Book 1 file now places the markers as The Broken Seal does
    (`fdBook1SpawnRevealMarkers`): a sparkle on each treasure spot with no
    container standing on it, within 8 metatiles across and 5 up or down,
    whose examine cue gives an item, coins, a Psynergy Stone or a Mimic not
    yet taken. Seen from a test start in Vault: the sparkle on the box by the
    house that holds the Nut. Not seen: the sparkle going once the item is
    taken, a spot with coins, a hidden Mimic or Psynergy Stone, and the real
    game beside it;
  - at most 15 containers a scene (The Broken Seal places ten).
  - Fixed, playtest 48: six of The Broken Seal's scenes stand a chest's actor
    on the spot themselves (Gondowan Cave's river room, Lunpa Fortress,
    McCoy's Palace, the log rooms, Crossbone Isle's keys, the prologue). With
    the engine's own chest there too, the scene's stayed in front of it,
    shut, after the chest was opened. The scene's actor on a chest's metatile
    is now let go as the chest is stood there. Seen: Gondowan Cave's Apple
    chest opens and shows open. Not seen: the other five scenes; a scene
    that names such an actor by number afterwards would find none.
- **Exit regions:** the engine patch that lets Book 1 maps trigger exits from
  cell behaviors is untested.

## A playtester's list (NeoRhaek, 2 December)

Which build the list was made on is not known; several items match faults fixed
after playtest 64. Each is marked with what was done.

- **Colosso could not be finished (fixed, playtest 70):** the opponent never
  ran, so the race had no end once Isaac reached the arena. The converter's
  patch that reads his path from the ROM (playtest 45) stopped matching when
  upstream renamed the decompressor, and since the 30 November merge the
  path was unpacked through an unset pointer. Both places are put right by
  hand (`shared/colosso_setup.c`, `colosseum_satrage_match.c`). Seen: Azart's
  marker crossing the gauge to the finish. Not seen: Isaac arriving first and
  the fight starting; the other two matches. The converter's other 84
  patches were checked against the current upstream source for the same
  loss: the ones that match nothing there now are either applied to already
  rewritten text or would have stopped the build, so no other was lost
  silently.
- **A chest shut again after it was opened (changed, playtest 70, not
  seen):** Mercury Lighthouse's Psynergy Armor chest and Crossbone Isle's
  Mint and 1-coin chests outside. Read from the code: a chest searched from
  where its actor is out of reach comes by its examine cue
  (`fdBook1ExamineFind`), which gave the find without opening the chest.
  It now opens the chest on the cue's spot first.
- **Reveal showed no hidden items:** fixed, playtest 69 (see Treasure).
- **Goma Cave's stump:** fixed, playtest 65.
- **Shadows ("the stone after the lizard" in Mercury Lighthouse):** the
  shadow rule was changed at playtest 66; whether that is what was seen is
  not known.
- **Jars, boxes and barrels that hold nothing could not be searched
  (changed, playtest 71, not seen):** The Broken Seal searches a fixed spot
  whose ground is up to 64 pixels above the leader; The Lost Age only up to
  16, and Book 1's maps stand such things higher. A Book 1 file has the 64
  (`fdActorGetCueMetatileAheadOfCurrent`). Ones that hold something have a
  cue and were never tested for height, which fits the report. Three tries
  to stand in front of one from a test start in Vault missed.
- **No raincoats in the prologue (fixed, playtest 71):** the tunic Dora
  hands Isaac is a second layer the engine puts over the child sprites of
  Isaac and Garet whenever they are made while `FLAG_ISAAC_WEARS_TUNIC` is
  set (The Broken Seal's `fdScriptSpawnActorPlacements`); The Lost Age has
  no such layer, so it was lost at the first change of scene. Book 1 adds it
  (`fdScriptSpawnActorTable`). Seen beside the real game outside Isaac's
  house: the same tan tunic. Not seen: Garet's.
- **Encounters of four or more seem more common (looked into 2 December;
  no difference found):** everything that decides a random battle was
  compared with the real game and is the same:
  - the encounter zones: byte for byte The Broken Seal's table in the built
    ROM;
  - the formations: all 380 decoded from both ROMs, with the same layout,
    fewest and most of each enemy, and the same one-slot or two-slot size
    for every member;
  - the code that rolls how many of each enemy appear, and the code that
    draws a formation from a zone by weight: the same in both games;
  - the dungeons' rules (which zone a scene and entrance take): all 198 rows
    the same. No map of The Broken Seal uses its second kind of encounter
    ground (241), so folding both kinds into one bit loses nothing;
  - the World Map's rules: the same but for the snowfield and Fuchin, which
    were renumbered with the map (47 and 8) so that this engine's fold of
    regions into twenty lands on them (7 and 8). A snowfield battle was seen
    (a Mauler's group, snow backdrop).
  So with the same zone underfoot the game should draw the same groups as
  often. What is left is a place where the wrong zone is underfoot, or the
  impression. Needed from the tester: where, and which enemies.
- **Kalay Docks' man walked in place before he spoke (fixed, playtest
  72):** the scene holds him still by `paused` as it starts. The Lost Age
  runs two ticks between making a scene's actors and starting the scene; The
  Broken Seal runs none, so there he is still standing when he is held, and
  here he had begun a wandering step and kept its animation. A Book 1
  scene's wanderers are now put back as they were made, standing at their
  places, before the scene starts (`fdEngineRun`). Seen beside playtest 71 at
  the docks: he stands. Vale and Tolbi walked for a moment after the change.
  The same two ticks are behind the blend script and the tileset animations
  entries above; anything else a Book 1 scene expects untouched at its start
  could show the same.
- **A Mimic's chest could be pushed on Crossbone Isle (changed, playtest
  72; the user played Crossbone Isle on 3 December and could push no
  chest):** the pushing code looks for whatever actor stands on the
  metatile ahead, over every actor slot. In this engine a chest is an actor
  too, which The Broken Seal keeps apart, so a chest standing where a floor's
  pillar is pushed was found. The search stops before the chests now
  (`shared/pushed_actor.c`), and so does the like one the Colosso matches
  and Venus Lighthouse use (`shared/actor_find_at_position.c`).
- Open:
  - the Tolbi-bound ship: small faults in the scenes as the monsters come
    aboard, and in the detour to Crossbone Isle. What was seen is needed.

## Maps

- **Colosso's races ran through walls** (fixed, playtest 45). The Broken
  Seal unpacks each opponent's recorded path into 29 KB of the EWRAM heap
  (0x02036CF0 to 0x0203DE60 at the race). The expanded build keeps the map's
  shape grid at 0x0203C000, just past the heap's 32 KB, so the path wiped the
  grid's first 60 rows and every wall there. The paths are now kept unpacked
  in the ROM (`tools/gs-book1/convert_world.py`) and read in place. Checked
  against the real game (`out/tbs-en/tbs-en.gba`, its new game sent to the
  race with the tester's `poke`): Isaac stops at the same wall. Seen in all
  three races: the walls hold and the opponent's marker moves on the gauge.
  Not seen: a race run to the arena. The same button presses (the
  opponent's recorded run, played as keys) give the same screens in the
  real game and here for the whole 3,900 ticks. The player still reported
  walls and heights broken after playtest 45; not reproduced. The file sent
  as 45 keeps its shape grid in the race and the one sent as 44 does not,
  so which build was running is the first thing to settle: the File
  Screen's Credits, Golden Sun: Expanded, now shows the playtest's number
  (`tools/gs-book1/playtest.txt`).
- **The heap and the shape grid:** the EWRAM heap has no end of its own, so
  anything else that takes more than about 21 KB from it in a field scene
  would run over the shape grid the same way. None is known.
- **Cloak ended as it was cast** (fixed, playtest 47). The Lost Age looks
  for a shadow on the overhead layer; The Broken Seal looks on the layer the
  leader stands on, and Book 1's maps mark their shadows there. A Book 1
  file now reads the leader's layer (`fdMapGridIsCloakMetatile`). Seen at
  Lunpa Fortress's gates: Isaac hides, stays hidden along the shadow and
  shows again on leaving it. Not seen: slipping past the guards, the
  fortress's floors, the guards' lines under Cloak.
- **Doors stood half open in Babi's Palace** (fixed, playtest 48). Its doors
  are tileset animations whose first picture is the door ajar; shut is the
  tileset's own picture, and the scene pauses them as it starts. In The
  Broken Seal no animation has moved by then; here some ticks had passed. A
  Book 1 map's animations are now held from the map's load until its scene's
  start (`MAP_ANIMATION_HELD`). Checked against the real game at the same
  door: shut in both. Vale's water still moves. Not seen: a door opening as
  the party leaves through it, other maps that pause an animation at once.
- **Slopes:** shape kinds 10 and 11 read differently in The Lost Age. Used in
  `colosseum_navampa_match`, `hammet_palace`, `kolima_forest_floodgate`
  (kind 10) and `ship_rooms` (kind 11).
- **Tolbi:** two cells (18,18 and 19,18) use behavior 239, which The Lost Age
  reserves for itself.
- **Debug test maps** (`test_0` to `test_7`) and their scenes are left out.
- **Tilesets shared with The Lost Age:** `tools/gs-book1/convert_maps.py`
  leaves out any Book 1 tile sheet or palette whose picture is the same as
  one The Lost Age places, and the map table names The Lost Age's copy. 27
  parts match (McCoy and Hammet Palace's four sheets are Lobby's, Sol
  Sanctum's entrance is Venus Lighthouse's entrance, two of Mercury
  Lighthouse's sheets are Venus Lighthouse's, Bilibin's third sheet is
  Suhalla Gate's, four palettes, and the empty sheet 11 times), about 77 KB.
  The 27 maps checked draw the same as before.
- **Sprites shared with The Lost Age:** 133 of Book 1's 244 sprite rows draw
  The Lost Age's pictures and keep only their own animations
  (`tools/gs-book1/merge_sprites.py`): the sheet, its size, its packing and
  its picture lists are the same in both games. About 640 KB. Another 28
  identical sheets are packed differently by the two games (the status
  marks, the blank, the floating platform) and stay separate; the other 80
  or so differ in at least one frame.
- **Samples shared with The Lost Age:** 12 of Book 1's 32 instrument samples
  are byte for byte The Lost Age's and are played from its copy
  (`tools/gs-book1/gen_music.py`). About 190 KB. Not listened to.
- **Where Book 1 sits in the ROM:** its maps, world map and voices fill the
  3.7 MB The Lost Age's sprite bank left at 0x08300000 (the combined bank is
  past 16 MB); about 360 KB of that is still free. The ROM ends at 22.0 MB
  of 32.
- **Still duplicated, small:** the title's intro peak picture and "To Be
  Continued" (35 KB) and 23 map files (16 KB) are also in The Lost Age;
  68 KB of map files repeat between Book 1's own maps. Sharing these needs
  changes to how maps are packed.
- **Tilesets that nearly match:** another 40 or so Book 1 sheets hold 95 to
  100% of their tiles in one Lost Age sheet (Vault, Bilibin, Vale and
  Kolima's against Suhalla Gate's road; the caves against Suhalla Gate's
  cave) but in different places, so they cannot be shared as they are.
  Sharing them means renumbering the tiles in each map that uses them. Not
  done; the ROM has about 11 MB free.

## Sprites, sound, names

- **Fixed, and it changes earlier reports:** until the World Map work, the
  engine read every Book 1 sprite's size and placement from Isaac's row (its
  sprite count stopped at The Lost Age's last). Villagers and town markers
  drew wrongly; screenshots from before 27 November's World Map round show
  that.

- **Shadows on a scrolling map (reported 1 December, playtest 66):** a
  tester said the shadows were off and did not say where. The Lost Age draws
  every shadow at one size, unturned, and sorts each among the sprites by its
  screen row. The Broken Seal scales, mirrors and turns a shadow with its
  sprite, and puts every shadow behind every sprite; a sprite sunk 100 pixels
  or more goes behind those. So a Book 1 actor a scene draws small (a
  droplet, a puddle, a spark), large (Mogall Forest's ape, the Boulder) or
  turned (the fallen men, Xian's log) had a full-size level shadow, and a
  shadow could lie over the foot of a tall sprite just above it. A Book 1
  file now follows The Broken Seal (`fdRenderApplyProjectedPlacement`).
  Compared with `tbs-en` in the opening: people standing have the same shadow
  to the pixel, before and after. Compared with playtest 65: nothing changes
  where no one is scaled or mirrored; a mirrored villager's shadow in Xian
  moves by a pixel, which is the sprite's own matrix at work. Not seen: a
  scaled or turned actor beside the real game's, since none comes early
  enough to reach in both; the change there rests on the two sources. Left
  alone and not shadows: The Lost Age also sorts a raised sprite further
  forward by its height, where The Broken Seal sorts by the ground row only.
  Unchanged and the same in both games' code: the World Map's shadows, and
  battle's. If the tester meant something else, where they saw it is needed.

- **Sprites the engine names:** Book 1 has The Broken Seal's sprites as rows
  of its own (243 of them), except the ones The Lost Age's engine itself names
  (party members, battle figures, chests, emotes, effects). Those are The Lost
  Age's for both books, so a Book 1 scene that plays one of their animations
  by number may show the wrong frames. Not yet checked sprite by sprite.
- **Child Isaac's, Garet's and Jenna's portraits:** through the prologue
  (`FLAG_CHILDHOOD`) a Book 1 file's party members speak with their child
  portraits, which The Lost Age's icon bank has. Not seen: no line of theirs
  came up in a test. Isaac's tunic sprite is still not brought over.
- **Portraits:** the 19 speakers' portraits The Lost Age dropped (McCoy and
  his wife, Tret and his wrathful face, Laurel, Nyunpa, Hammet, Layana, Feh,
  Hsu, Donpa, Dodonpa, Babi, Iodem, Hama, Kaja, the man with a white beard in
  green, and the young men with blue and with red hair) are in an icon bank
  of Book 1's own, built from The Broken Seal's pictures
  (`games/book1/src/graphics/ui/icons`), which the portrait loader reads for
  them. Built; none was seen in a test (no test start reached one of these
  speakers).
- **Music:** a Book 1 file plays The Broken Seal's own songs through its
  own voices, drum kit and samples (`tools/gs-book1/gen_music.py`): its 45
  music tracks and 13 jingles, looked up by sound number in `Book1SongMap`
  where The Lost Age's song table has its own version of a tune or an empty
  row. Checked in memory that ten scenes start The Broken Seal's song
  (among them four tunes that were silent before); nothing was listened to.
  Its 203 sound effects come the same way, through its own effect voices
  (the menu's cursor and cancel were seen in the players' state); the cart's
  turning sound, which The Lost Age lacks, has a row of its own.
  Not done or checked:
  - the reverb The Lost Age gives each music number is its own rule;
  - battle music was not checked in a battle (the engine's choice for Isaac,
    `MUS_BATTLE_THE_BROKEN_SEAL`, maps to The Broken Seal's battle theme);
  - a tune's sound number is The Lost Age's for the tune of the same name,
    taken to be the same tune except where its notes say otherwise
    (`MUS_TRIAL_ROAD`).
- **Area names:** a Book 1 file takes The Broken Seal's name rules and its
  name messages, on arriving and on the file list. "Vale" was seen on
  arriving; the file list's name for a Book 1 file was not looked at.
- **Class Psynergy by number:** Book 1's classes teach abilities by The Lost
  Age's ability numbers. The two games number player Psynergy alike; not yet
  checked ability by ability that each does what The Broken Seal's did.
- **Shared message names:** where both games name a message, Book 1's code
  gets The Lost Age's text. Compared run by run (370 shared names, English):
  apart from tables The Lost Age extended and menu labels it shortened for
  its own layouts, the real differences are a few rewordings. A Book 1 file
  now reads The Broken Seal's for the ones whose text codes match
  (`Book1RewordedMessages` in `window_messages.c`): the Kusanagi and Black
  Orb (Masamune and Black Crystal here), the enemy abilities Thunderstorm,
  Deadly Poison and Demon Fire (Thunderhead, Poison Death, Demonfire), and
  the battle lines "goes down...", "goes down!", "'s party goes down!",
  "suffocates!" and "Refrain no longer affects ...". Checked that each
  number points at the intended text; none was seen on screen. Left as The
  Lost Age's: menu labels ("Djinn / Equip" is "Djinn " here, and the like),
  the save and password screens, "It broke!" (other text codes), three
  ability descriptions that differ by an article or a full stop, and the
  other five languages, which were not compared.

## Party and battle

- **Per-book battle rules:** luck immunity, Saturos's and Manticore's move
  order, item-slot AI, the hard-mode flag (never set in Book 1), Mimic rows,
  enemy levels and weaknesses, and a build-time check of enemy stats against
  The Broken Seal's.
- **Items The Lost Age changed:** compared row by row between the two built
  ROMs (The Broken Seal's 324 rows against the rows Book 1 reads, who may
  equip aside). Ten named rows differ: The Broken Seal's Masamune (item 7,
  The Lost Age's Fire Brand), Sol Blade, Kusanagi (item 26, The Lost Age's
  Masamune) and Mysterious Robe, which are leftovers nothing in The Broken
  Seal gives (no chest, shop, drop or scene; one unused Lunpa Fortress
  pickup names the Masamune); the four Elemental Stars and the Mythril Bag
  (type and flags; the Mars and Jupiter Stars are items 222 and 223 there and
  247 and 246 here, and Book 1's scenes name them, so they get the right
  rows); and Corn (one flag). So no item a Book 1 file can come by has other
  stats than in The Broken Seal. Book 1 still has no rows of its own.
- **Summons:** the first 16 rows of The Lost Age's summon table are The
  Broken Seal's 16, in the same order with the same Djinn costs, and their
  abilities compared equal. The Lost Age's 13 others stay out of a Book 1
  file's menu, which lists only summons the party has learned. Not called in
  a test battle.
- **Compared and equal:** every ability The Broken Seal uses (519 rows, by
  name, icons aside) and its 28 Djinn are the same in The Lost Age. The
  classes differed in 91 rows of 203; Book 1 keeps The Broken Seal's.
- **Enemy rows:** a Book 1 file fights The Broken Seal's enemies: its 165
  rows sit at The Lost Age's numbers for the enemies of the same name
  (`tools/gs-book1/gen_battle.py`). The 23 it alone names take spare rows of
  The Lost Age's with the same name and look (its Djinni battles, eight
  Mimics, the World Map's Amaze, Cerberus); two unused ones have numbers past
  the table and must not be fought. Checked: Vermin's row equals The Broken
  Seal's; a Slime and two Amaze drew and fought correctly. Not checked row by
  row against The Broken Seal's ROM. Enemy AI, drops and experience have not
  been compared in play.
- **Formation numbers the battle code tests:** The Lost Age's battle code
  singles out some formations by number (Karst and Agatio's, for one), and
  Book 1's formations use The Broken Seal's numbers. The Lost Age's special
  numbers (74 to 76 and 638, Karst and Agatio; 78 to 80, the Doom Dragon) are
  ordinary groups in The Broken Seal (Creeper and Gnome, Gnome and Troll,
  Ghoul, Drone Bee with Rat Soldier and Troll, Ghoul and Ooze), so those
  fights opened on the Doom Dragon's starry backdrop and ran under those
  bosses' rules. Fixed in `btRun`: a Book 1 file singles none of them out. A
  random battle was played through after the change; the five groups
  themselves were not each fought. The Broken Seal's own battle code tests no
  formation number; its Fusion Dragon (347) is handled by the field code's
  backdrop choice.
- **Jumps onto shaped ground:** The Lost Age refuses a jump whose landing is
  anything but flat ground or a plain slope (`fdMapGridBlocksJump`); The
  Broken Seal has no such rule, and Altin Peak's ice pillars and the ledges
  beside them are stepped and rounded shapes, so Isaac could not hop across
  the first water beast's pillar. A Book 1 file skips the rule. Checked in
  the first water beast's cave: Isaac hops from the east ledge over the
  pillar to the west ledge. The other pillars and Spritz's room were not
  played.
- **Floating Nuts:** the Nuts that Catch takes (Vale, Kolima Forest, Kalay,
  Lunpa, McCoy's garden, Mogall Forest, Crossbone Isle) were not drawn. Their
  code reads the sprite through The Broken Seal's `scene/orbit.h`, whose
  slot and count are at other offsets than in The Lost Age's sprite, so the
  icon went to the wrong place. `book1/compat/scene/orbit.h` gives Book 1's
  scenes the same names over The Lost Age's layout. Seen in Kolima Forest's
  glade: the Nut sways in its tree. Catching one was not played, and Kalay's
  own copy of the code was not seen.
- **Still actors below their ground:** The Lost Age's motion update lifts a
  falling actor that rests below its ground height up onto it; The Broken
  Seal leaves it. Altin Peak counts on that: Frost on the puddle by the west
  ladder raises its metatile 32 pixels and lowers the actor 32, so the pillar
  keeps its foot on the floor, and here it popped up a level. A Book 1 file
  keeps The Broken Seal's rule (`field_actor_motion.c`). Not replayed with
  Frost in the emulator; the opening, a battle and the cave's hop were.
- **Treasure a scene moves:** The Broken Seal's scenes hide and show a chest
  or Psynergy Stone by its treasure spot (100 to 239); The Lost Age's
  `fdTreasureSpotSetActorPos` takes the chest's actor id, so the calls did
  nothing and Lama Temple's chest showed under its mossy rock without Reveal.
  A Book 1 file's spot ids are now looked up to their actors. Seen in Lama
  Temple: the rock stands alone. Reveal itself was not cast, and the other
  users (Lamakan and Suhalla Deserts' stones, Lunpa, Tolbi, Tunnel Ruins,
  Crossbone Isle) were not played.
- **Held by a sandstorm (Suhalla Desert):** while a storm held the party,
  neither the menu nor a shortcut answered, and Douse could not stop it. Two
  causes. The Broken Seal's "carried through the air" control
  (`LEADER_MOVEMENT_AIRBORNE`) had been mapped to The Lost Age's wall
  climbing, which reads no menu or shortcut key; it is now a mode past
  `LEADER_MOVEMENT_NONE`, which runs the key check alone as The Broken Seal
  does (also used for the drop onto the World Map). And The Lost Age's Douse
  reaches 24 pixels up or down where The Broken Seal's reaches 64; the storm
  holds the leader 32 above itself, so a Book 1 file's Douse reaches 64
  (`fdMeasurePsynergyReach`). Seen from a test start with Mia taught Douse:
  caught by the north half's first storm, menu open, Douse from the menu,
  the cloud high over the storm, and the Tornado Lizard's battle starting.
  Not played: Douse from a shortcut key, the win and the storm staying gone,
  the other nine storms, the red and the chasing storms' lizards.
- **Colosso guide and climbing:** `scColossoRestoreWarrior` tested the
  movement mode against The Broken Seal's raw 1 (climbing), which is the
  World Map's in The Lost Age; it tests `LEADER_MOVEMENT_KEYS` now. Not
  played.
- **Hopping onto a floating stump:** The Lost Age's `fdTryJumpForward`
  refuses a jump when a solid actor stands at the landing; The Broken Seal
  looks for no one, and its floating stumps and pillars are solid actors on
  the very metatile the leader hops to. In Gondowan Cave the stump moved into
  the water could not be hopped on. A Book 1 file skips the check. Seen from
  a test start with `FLAG_GONDOWAN_CAVE_STUMP_MOVED`: onto the stump, across
  to the west bank and back. Not played: Move sending the stump in, the
  dropped pillar there, Goma Cave's stumps.
- **Turned sprites:** The Lost Age turns a sprite's anchor with the sprite
  (`fdRenderApplyProjectedPlacement` and its depth twin), so a turned sprite
  swings round its feet; The Broken Seal keeps it centred where it would
  stand unturned. Babi Lighthouse's fallen soldier by the entry steps, laid
  down by a three-quarter turn, landed 14 pixels off and under the logs. A
  Book 1 file leaves the anchor unturned. Seen beside real TBS at the same
  spot: the same picture; the other three fallen men lie in place. Every
  other turned sprite of Book 1 (leaping stumps, effects) now follows The
  Broken Seal too; none of those was compared.
- **Statues over chests (Tunnel Ruins):** the release of a scene's own chest
  standing on a treasure spot (see the chest entry) let go of anything on
  the chest's metatile, and so the two white statues that hide the Oracle's
  Robe and the Asura's Armor until Reveal. It now lets go of chests only.
  Seen: the west statue standing in its room, and Gondowan Cave's Lucky
  Medal chest still opening. Not played: the east statue, Reveal there.
- **Steps on a ladder:** The Lost Age's climbing (`fdActorMoveByKeys`) takes
  a step only between two metatiles with the climbable bit; The Broken Seal
  asks that the two have the same behavior. Its scenes start climbs on
  ladders marked only by a cue's behavior, and there the leader stuck at the
  foot with no key answering: the first ladder on the back wall of Bane's
  room on Crossbone Isle. A Book 1 file steps by The Broken Seal's rule, the
  one `fdClimbUp` and `fdClimbDown` already start by. Seen from a test start:
  up that ladder, off its top, down again and away; the room's west ladder
  still climbs. Not played: the room's puzzle, other scenes' scripted ladders.
- **Standing on a pillar (Crossbone Isle, the seventh floor's side room):**
  the room makes a pillar's top ground to stand on by copying a template
  metatile over the pillar's cell. The Broken Seal keeps a metatile's ground
  shape in the metatile's fourth byte; here that byte is the attribute bits
  and the shape is in the shape grid, so the copy changed the behavior but
  not the height, and a pillar carried onto a ledge could not be stood on.
  A port rule makes the room's copies carry the shape grid's byte too. Seen
  from a test start: both pillars' cells take the template's shape as the
  room starts, and the leader placed on a pillar's cell stands on its top.
  Not played: Move or Carry on a pillar, a pillar on a ledge or on another
  pillar, the crossing itself. Other scenes that copy whole metatiles by hand
  were not searched for.
- **Enemies The Lost Age draws differently (playtest 54):** a battle draws an enemy from The Lost Age's battle sprite table by the enemy's number. Three of Book 1's were wrong there. Deadbeard's row is blank in The Lost Age, which drew Isaac in his place; the row now names The Broken Seal's sprite, and `merge_sprites.py` carries its packed pictures into the resource directory and `SpritePictureCacheSources`, without which the fight crashed. The Lost Age gave the names Lich and Kobold to new enemies and kept The Broken Seal's two as unused rows, so Book 1's Lich and Kobold fought with the new ones' looks; `tables.c` now places them at the unused rows. Seen in the emulator: Deadbeard appears, attacks and is hit; a Lich and a Kobold put into his formation for the test show The Broken Seal's looks. Not checked: Deadbeard's defeat and the chest after it, and the Lich and Kobold in their own formations. The comparison of the two games' tables found no other enemy of Book 1's with a different sprite, apart from the unused Chimera and Toadonpa rows, which no formation holds.
- **Iodem on the roof in Lalivero (playtest 55):** in his farewell after Venus Lighthouse, Iodem was seen standing on the roof of Faran's house, 32 pixels north of where he should be, for the whole scene. The Broken Seal's Japanese and English editions walk him 16 pixels south of wherever a leftover move target puts him; its German, Spanish, French and Italian editions clear the target and walk him to a fixed point (`IODEM_DOOR_WALK_RESET`). Book 1 now takes that fix in every language (`prelude.h`). The fault was not reproduced in the emulator: from a test start the scene played correctly both before and after the change, so what leaves the stale target in a real playthrough is not known, and the fix is unconfirmed until a playthrough reaches the scene again.
- **Ending, Extras and Battle reworked (asked for at playtest 55; built, playtest 56).** This replaces what the entries "Names and credits" and "After the ending, Book 1 becomes Book 2" above say on these points.
  - *Book 1's ending:* after "Save your adventure?" the hand-off follows at once. The Broken Seal's epilogue with Jenna and Kraden on the World Map and its "To Be Continued" are no longer played (a fault was seen in the epilogue; it was not looked into). The hand-off goes to The Lost Age's intro and Jenna's prologue (`TITLE_PROLOGUE`), without the story crawl; a new game started on Book 2 still opens with the crawl. Seen from a test start: the save prompt, "Camelot presents", and the prologue's first scene in Venus Lighthouse. Not seen: the real ending leading here, and Continue on a file saved at the prompt.
  - *Extras:* the File Screen's Credits is Extras (the label is English in every language), with four rows: Book 1's staff credits, "Prologue: The Lost Age" (the story crawl, `TITLE_VIEW_STORY_CRAWL`; Start ends it), Book 2's staff credits and the build's own page (the prologue was moved above Book 2's credits at playtest 58). Seen: the menu, the crawl playing and ended with Start, the File Screen afterwards. The crawl was not watched to its own end from here.
  - *Battle:* the icon shows whenever a file exists, and any file can be chosen; the book is asked next. The other book's arena is still refused with its message, and a file with no Djinni, which both games keep out of Battle, is told so (`MsgGsArenaNeedsDjinni`). Seen with a finished Book 1 file that has no Djinn: both refusals. Not seen again: a file with Djinn entering Book 1's arena, and any Book 2 file. Not done: a file fighting in the other book's arena (see "Battle" above for what it needs).
- **A Book 2 file in Book 1's arena (asked for at playtest 56; built, playtest 57).** In Battle, a Book 2 file that chooses Book 1 enters Book 1's Battle Arena with Isaac, Garet, Ivan and Mia as the file holds them: the party carried over from Book 1, or The Lost Age's default one. The state in memory is made a Book 1 one for the visit (`clear.c`): every flag cleared, the party set, their Djinn flagged as found, their classes worked out by Book 1's tables, and `FLAG_MONSTER_BATTLE_ANY_ENEMY` set so that every monster of Book 1's can be drawn, since the file keeps no record of the ones beaten there. Isaac's party must hold a Djinni. The arena saves only its tallies, and the two books' arenas share them in a file. A Book 1 file choosing Book 2 is still refused: it has no Book 2 party.
  - *The arena's pause menu (fixed here, every file):* Start in Book 1's arena offered Save, Sleep and Change settings, because The Lost Age clears `FLAG_IN_BATTLE_ARENA` on every area change and The Broken Seal sets it only on the File Screen. A save there would have written the arena as the file's place, and from a Book 2 file's visit the made-up Book 1 state. The arena now sets the flag as it starts (`port_scenes.py`); Start answers "The Pause Menu is not available now." The Broken Seal shows Change settings alone there; that difference is left.
  - Seen in the emulator with a finished Book 1 file changed in memory to read as a Book 2 one with a Djinni: the arena's hall with a party of four, the pause menu refused, the Psynergy menu. Not seen: a real Book 2 file, a monster battle or a linked one from such a visit, the classes and Psynergy of a party that holds The Lost Age's Djinn or items, the tallies saved, leaving the arena.
- **Naming Isaac's party in a Book 2 start (asked for at playtest 58; built, playtest 59):** The Lost Age names Jenna, Sheba and Piers with its first button code (Select three times) and Garet, Ivan and Mia only with its second, longer one. With either code a new game of Book 2 now names Felix's party and then all of Isaac's, and the same holds where a code is entered later for a file (`clear.c`). Seen: Select three times, then Felix, Jenna, Sheba, Piers, Isaac, Garet, Ivan and Mia asked in turn. Not seen: the names kept to the reunion; the later code entry.
- **Packs and Debug (started, playtest 73):** the File Screen's row holds up to nine icons, shows seven and slides under the cursor (`mnFileRowScrollToSelection`, `screens_icon_menu.c`); Packs and Debug follow Extras. Seen: the row of nine with one file, stepped right to Debug, wrapped to New Game and back; the row of four with no file; each new icon's note. Debug's first piece is in (playtest 74): it asks the book and starts a test file with that book's preset party (`scDebugMakeBook1Party`, `scDebugMakeBook2Party` in `clear.c`). Seen: Book 1's four in Vale at level 30 as Lords with Djinn set; Book 2's party in Daila at level 54, the menu showing four with more behind. Not checked: that every piece of the kits is worn (each member also still holds the starting gear), the back four of Book 2's party, a battle, saving such a file, the story state such a file is in (no flags are set, so scenes will play as at the start). Playtest 75: a Debug file is marked in its saved state (`MainRoutineStateWork.debugFile`) and each scene's start sets `DebugMode` from it, which turns on the tools the games shipped with (`games/tla/src/debug/README.md`); the scene selector takes Book 1's range and codes in a Book 1 file (`screens_debug.c`). Seen in a Book 1 Debug file: the selector on B and Start showing SPWV00 Vale, DGN01M Sol Sanctum, WORLD and TITLE, a warp to Bilibin's treasury, walking through a wall on L; and in an ordinary file B and Start giving the Pause menu. Not seen: the selector in a Book 2 Debug file (it is the game's own there), the flag editor, the palette editor, the battle keys, a Debug file saved and loaded again, the Pause menu's debug rows. Playtest 76: Select in a Debug file's Pause menu sets and clears `FLAG_DEBUG_STEPS_OFF` with a note (`mnPauseMenuRun`); seen off and on, not seen that battles stop. The Pause menu's three debug rows (Rough menu, Debug menu, Restart quest) are the games' own and do nothing when chosen. Playtest 77: the packs menu (`mnPacksMenuRun`, `mnPacksToggle`, `GsPacks` in `screens_save.c`; a file's packs are two bytes of its saved state). Seen with the playtest builds' four test packs: at a new game, A on, B bringing A on, C turning A and B off, the three colours, then the name screen; on a saved file, C refused (not addable), A turned on, the file written, and A still on after loading the save again, the file still listed as valid. Not seen: a build with no packs (its note), a Book 2 new game, a file with packs continued and played. Rough: it is a plain list, not yet the Djinn screen's look; the file list it opens is headed Copy; the test packs' names are English only. Playtest 78: a trial pack, Book 1 on The Lost Age's World Map (`GS_PACK_WORLD`, `book1/world.h`): a Book 1 file with it on is shown The Lost Age's tiles eight further east and south (`fdWorldMapInit`'s tile ids), with The Broken Seal's 81 place codes laid over the cells as each tile loads (`fdWorldMapWriteLayerMetatileTile`, `world_places.inc`) and Book 1's story tile swaps left out (`fdWorldMapSetWindowMetatileTile`). Seen in a Book 1 Debug file with the pack on, beside the same with it off: the map outside Vale and down to the river, the same picture; a cave entered from the map; Hammet's caravan at Vault, wagons, lines and the walk to the river, the same but for the bridge, which stays whole. Playtest 79: a second pack, Prologue Skip (`GS_PACK_PROLOGUE_SKIP`, `scPackSkipPrologue` in `clear.c`): a new Book 1 file goes from the name screens to Vale Plaza's farewell entrance with the 45 story flags of The Broken Seal's own debug preset up to the return from Mt. Aleph (`prologue_flags.inc`), Isaac and Garet at level 3 and the Mars Star. Seen: the farewell played through, the walk out of the gate onto the World Map, Isaac at level 3 as a Squire with 57 HP, and Flint's meeting starting on the road. Not seen: the inventories (the Mars Star, the Herb and Catch Beads the farewell gives), Vale and Sol Sanctum revisited in that state (whether their people and puzzles stand as after a played prologue), the chests there, anything later that reads a flag a played prologue sets and the preset does not. Of the first pack, not seen: anything else on the map (the other towns, Djinn, the ship, Bunza's wagon, the storms), battles there, the snowfield and Fuchin (their regions are The Lost Age's numbers on this map, and Book 1's rules expect its own renumbering), Crossbone Isle and the land south-east of Venus Lighthouse (not on The Lost Age's map), the map screen, turning the pack on or off for a file standing on the map. the icons' own pictures (they borrow the Artifacts and Repair icons); any pack. Not seen: the rows a full set of three files gives, the other five languages' labels, an icon sliding in from past the row's edge (it appears when its place is reached).
- **The build's own credits (playtest 60):** Extras' "Golden Sun: Expanded" shows the playtest's number, then a page each for "Decompilation: Pascal Pixel", "Design and direction, Playtesting: Tarosie" (reworded at playtest 62) and "Programming: Claude" (roles added at playtest 61; the wording is a first proposal) (`MsgGsExpandedCredits`, `tools/gs-book1/merge_text.py`). Seen. English in every language. On 1 December two pages were added after Tarosie's for the playtesters (NeoRhaek, MrEmptySet, Xeyzov_Qayly, PyroBob, IcyFire90), in all six languages' files; seen in English, the other five not built since. cdubb_2 was added on a third page on 2 December; seen in English.
- **A Djinni joining on the World Map:** as Vine joined, the leader's sprite
  turned into a grid of dots when the motes flew in and into garbage while
  the "found" message showed. Book 1's World Map places a marker actor for
  every town and cave, and the join's sprites found no graphics memory left
  and took the leader's. The Broken Seal releases the placed actors far from
  the view before the effect and places them all again after it; Book 1 does
  the same now (`fdBook1WorldMapReleaseFarActors`,
  `fdBook1WorldMapRespawnActors` in `script_commands_djinni.c`). Seen from a
  test start at the Lamakan Desert cave's way out: Vine's battle, the whole
  effect and the message with the leader intact, and the cave's marker back
  afterwards. Not seen: the Djinni itself hopping beside the leader before
  it shrinks (the test start draws a marker over that spot). Corona's join
  was then played the same way near Vale: the red tint, the fireballs and
  the message with the leader intact, the Djinni seen above the leader as it
  shrinks, and Vale's marker back afterwards. Hail's was not played. The Lost
  Age still plays the effect over the live map where The Broken Seal froze
  it first.
- **Test start at a World Map entrance:** a `Book1TestStart` at entrance 53
  (from the Lamakan Desert's cave) draws a marker over the leader that
  follows him, and the ground turns to garbage as he walks, with or without
  a battle. Play that arrives there from the desert was reported fine, so
  this is taken to be the test start's own fault; not looked into.
- **Someone beside a ladder's top:** The Lost Age's `fdClimbUp` will not
  climb over the top of a ladder, nor `fdClimbDown` start down one, while a
  solid actor stands near where the leader would land; The Broken Seal looks
  for no one. With the warriors in the Tolbi-bound ship's cabin one stands
  beside the ladder's top, and the leader stopped on the top rung. A Book 1
  file skips the check. Seen from a test start in that state
  (`FLAG_KALAY_COLOSSO_TOUR_LEFT` and `FLAG_TOLBI_SHIP_WARRIORS_SEEK_CAPTAIN`):
  up the ladder, over the top, in among the warriors and back down. The talk
  with the captain there was not played.
- **Checked from test starts on 29 November, none of it by the player:**
  - every one of the 200 Book 1 scenes was started at its default entrance,
    walked a few steps and the menu opened: none crashed. A scene whose
    default entrance is off its map shows black there, so this says nothing
    about how each looks from its real doors;
  - the Tolbi-bound ship's voyage: each scripted entrance of the mast (10 to
    14) and the deck (10 to 15, 17, 19) was played with the A button held;
    the scripts run on through the captain's room, the rowing deck, the
    World Map crossing and the Kraken's battle without stopping. Nothing was
    compared with The Broken Seal line by line, and the test party is Isaac
    and Garet only;
  - Tolbi's games: Lucky Dice was played for several throws (400 coins a
    throw at level 40, pairs paid, the coins counted), and Lucky Wheels took
    the tickets, spun, locked wheels and respun. Neither was played to a
    prize and back to the tent. Tolbi Spring was entered through its gate,
    one Lucky Medal tossed and the square walked back to (its gate is
    behavior 239, past The Lost Age's last cue behavior, 230: Book 1 takes
    239 as a cue too, and no other Broken Seal map uses 231 to 239); no
    prize was won, and the rules of the spring and the two games (their
    odds and prizes) were not compared: the machines are The Lost Age's
    code;
  - the Colosso finals: each course's tour, `Lend a Hand`, race and
    after-match entrance loads and runs (Azart's race shows its gauge and
    the opponent moving); no course was run, and no friend's Psynergy cast.
- **Colosso, `Lend a Hand`:** Mia's turn crashed the game. The party's
  sprites are The Lost Age's for both books, and its Mia, who never leads
  there, has for animation 9 (the leader looking around after standing a
  while) a picture her sprite lacks; drawing it ran the decompressor over
  the engine's code in IWRAM. The expanded build's copy of `mia.tsv` now
  plays her standing animation, as The Broken Seal's does
  (`PATCHED` in `tools/gs-book1/merge_sprites.py`). Played from a test start
  with four in the party: Garet's Move, Ivan's and Mia's turns, Mia left
  standing and walking for 800 ticks. Not played: Mia's turn ending into the
  race, the race with the friends' changes, the other two matches' turns.
- **The party's animation numbers differ between the games** past the first
  ten: The Lost Age's Garet has one more at 14 (The Broken Seal's 14 to 19
  are its 15 to 20), its Jenna is renumbered from 5 on, and its Ivan and
  Isaac only add to the end. Book 1's scenes play The Broken Seal's numbers
  on The Lost Age's sprites, so a scene that plays Garet's 14 to 19 or
  Jenna's 5 and later by number shows the wrong pose. Not yet looked for in
  the scenes.
- **Colosso's equipment:** `gmInventorySnapshotSave` and `Restore` were The
  Lost Age's (Felix's party, the Trial Road's flag), so Isaac entered the
  finals with all his gear. Book 1 now has The Broken Seal's: Isaac's to
  Mia's inventories put aside but for Psynergy items, the Short Sword for
  Isaac, `FLAG_COLOSSO_HOLDS_EQUIPMENT` (0x952). Seen at the entrance from a
  test start (Isaac holds only the sword, the others nothing). The return in
  Babi's Palace was not played. A save made inside Colosso by an earlier
  build holds a snapshot of Felix's party: it is not given back (the flag
  tells them apart), so that party keeps its gear through the finals.
- **A climb a scene starts:** arriving at the top of the Tolbi-bound ship's
  mast from the deck, the scene puts the leader on the ladder with
  `fdClimbUp`. The Lost Age's `fdClimbUp` and `fdClimbDown` test the leader's
  own layer for climbable metatiles; The Broken Seal's ask only that the next
  metatile north (or south) has the same behavior, read from the map's first
  rows whatever the layer. The mast's walking layer starts 46 rows down, so
  the climb was refused and the leader stood under the ladder and walked out
  of bounds. Book 1 passes on The Broken Seal's rule now, and on The Lost
  Age's where that fails. Played from test starts: the deck's ladder up to
  the mast, the ladder to the mast's top, back down and out to the deck. Not
  played: the other scenes that start climbs themselves (Babi Lighthouse,
  Crossbone Isle's keys and stepping stones, the Colosseum's Navampa and
  Satrage matches). Altin's first cave was replayed after the change: up its
  ladder, over the top and back down.
- **Test starts are level 40:** a `Book1TestStart` party is raised to level
  40 so it wins the battles a test walks into, and has 20,000 coins, four
  Game Tickets and four Lucky Medals for the games. A test start may also name a
  place in the scene (x and z in pixels, `Book1TestStart[4]` and `[5]`): the
  party stands there as one that kept its place, so no arrival script plays.
- **A battle type only The Broken Seal has:** its scripts mark their battles
  with type 3, which this engine has no meaning for.
## Checked against The Broken Seal

`make tbs-en` builds the real game (`out/tbs-en/tbs-en.gba`), which
`tools/out/gs-shot` runs the same way, for side-by-side screens.

- The storm outside Isaac's house: same colours and rain.
- Dora, Kyle and Isaac standing outside the house: the same shadows, pixel
  for pixel.
- Isaac at the start: level 1, PP 13, no Psynergy, 0 coins, class "?". HP is
  29 or 30 in either game, by the level-up roll.
- Book 1's character table is byte for byte The Broken Seal's; its class
  table has the same stats and requirements (its Psynergy lists are stored in
  The Lost Age's layout).

## Save, handoff, release

- **File screen badge:** shows "B1" / "B2"; the full words do not fit.
- **Book 1 to Book 2:** built; see "After the ending" above for what was
  and was not played.
- **Other languages:** all six build and show their own text, the build's own messages included
  (translated by the build's author, unreviewed). Only English has been played past Book 1's
  opening; nothing checks that a translated line fits its window beyond the File Screen's menus.
- **Patcher:** the patcher is built in `patcher/` and tested with mock ROMs (3 December); the real patch is not made yet, and what a trial patch carried itself has to be looked at first. The user wants one that needs both games' ROMs; see docs/ideas/small-changes.md, "A patch that needs both games".

## The Broken Seal's source tree

Book 1 was frozen on 1 December 2026 (after playtest 64): `games/book1` is source, checked in, and the
build no longer reads `games/tbs` or runs `tools/gs-book1`. The six expanded ROMs were byte for
byte the same before and after.

- **`games/tbs` stays in the repository,** unused by the expanded build, so the six original
  editions of The Broken Seal still build and upstream merges stay simple.
- **`games/book1/tbs/`** holds the files Book 1 still takes as The Broken Seal wrote them: its
  headers, its character, class, formation and encounter tables, and a few pictures and samples.
- **Sprites The Lost Age also has** are symbolic links into `games/tla/src/graphics/sprite`.
- **Upstream's later changes to The Broken Seal** do not reach Book 1. Port the ones that matter
  by hand.
- **Map pack, the bridge south of Vault (fixed, playtest 80):** The Lost Age's map has the bridge whole and none of Book 1's story tiles, so a file with the pack could walk to Kalay at once (the user did). `fdWorldMapWriteLayerMetatileTile` (`field_map_grid.c`) now empties the bridge's upper-layer cell and withholds the four cells of place code 92 beyond it while flag 0x90a (Manticore beaten) is clear. Seen in the emulator: flag clear, no bridge and the party stops at the river; flag set, the bridge is there and is crossed. Not seen: the bridge coming back in play after the Manticore (the tile must be redrawn then; arriving on the map afresh does it). Under the pack the river shows with no bridge at all, where The Broken Seal shows broken planks at each bank. (The check first made for playtest 80 ran with the pack off by mistake; it was made again with the pack on and off for playtest 81, and the gate holds in both.) Still open under the pack: the map screen on R shows The Broken Seal's map; the other story tiles.
- **Flint's lesson, the icon row at the left (fixed, playtest 80):** `mnAnimateSelectionToEntry` centres the row only in Japanese in The Lost Age; The Broken Seal centres it in every language. A Book 1 file now centres it. Seen in the emulator at Flint's meeting: the four icons and the "Djinn" label in the middle of the bottom row. Not compared pixel for pixel with The Broken Seal.
- **Map pack, the Karagol crossing (seen in part, playtest 81):** The Broken Seal does not sail the Karagol in its middle legs: it puts the ship on open sea at (7944, 200), the far north-east of its map, and sails it west until the screen closes, once for each attack. Only the sailing out of Kalay Docks and into Tolbi is on the Karagol itself. With the pack on, seen in the emulator: the sailing out of Kalay Docks, a middle leg, and the arrival on Tolbi's deck all play. In the middle leg The Lost Age's sea has rocks that come into the top left corner of the view near the end, where The Broken Seal has none; fixed in playtest 82 by sailing 320 pixels further south under the pack (`CROSSING_OPEN_SEA_Z`, `world_map.c`), seen clear of rocks for a whole leg. Not seen: the leg that drifts north when the rowing went badly, and the detour to Crossbone Isle, whose land The Lost Age's map does not have.
- **Packs: Playtest and Book 2 Prologue Skip (playtest 83):** seen in the emulator: the four packs listed in order; a Book 1 file with Playtest and Book 1 Prologue Skip reaches the World Map with Isaac and Garet at 1999 HP and PP and 999 Attack, Defense and Agility, the Playtest Ring worn and named in the Item menu; a Book 2 file with Playtest and Book 2 Prologue Skip starts at Felix waking on Idejima with 1999 HP and PP. Not seen: Jenna, Sheba and Kraden woken and the walk to Daila after the skip; a character joining later in either book getting the ring (it goes through `gmPartyAddMember`, as Garet's did); a battle with the ring on; the pack turned on or off on a started file; a full inventory, where no ring is given. The skip sets none of the prologue's flags (Venus Lighthouse's and Suhalla Gate's), and leaves Jenna at her starting level with nothing gained on the way out of the lighthouse.
- **Map pack, the map on R (playtest 84):** under the pack Book 1's map screen draws 30 by 20 tiles of The Lost Age's large map picture from tile (18, 6), where Book 1's land lies, and places the cursor and markers across the screen by The Lost Age's own rule (`MAP_SCREEN_COLUMN`, `b1_map_screen.c`); down the screen the two pictures already agree. Seen in the emulator: the picture, and the cursor on Vale at the file's start. Not seen: the other places' markers, each against its spot on the picture; the picture does not scroll or zoom as The Lost Age's own screen does, and shows a little of that world beyond Book 1's edges to the west and east.
- **Map pack, the broken bridge drawn (fixed, playtest 85):** The Lost Age's metatiles still hold the broken bridge (0xee, the same four tiles as The Broken Seal's 0x10fa), though its map never shows it; the pack puts it in the bridge's cell in place of nothing. Seen in the emulator beside the original with the pack off: the same planks at each bank, and the party stopped at the river.
- **Vault is always entered by its south gate (not a fault; reported 2 December):** the player expected to come in at the top when walking onto Vault from the north. The Broken Seal's World Map has one way into Vault (`scWorldMapEnterVault`, which takes `WORLD_MAP_TO_VAULT_SOUTH`); the exit `WORLD_MAP_TO_VAULT_NORTH` is in its table, but no cue or coded cell of its map leads to it. Seen in the emulator with the pack off and on: from the north, the party arrives at the south gate. Entering by the side walked in from would be a change to the original and is filed as an idea (docs/ideas/small-changes.md).
- **Quality of Life pack, Vault from the north (playtest 86):** seen in the emulator: with the pack on, walking onto Vault from the north arrives in the north of the town; with it off, at the south gate. Not seen: walking in from the south with the pack on (the rule is the leader north of the town's actor or not), the first visit (the caravan scene still ends at the south gate either way), and Vault's later form after Colosso (`vault_revisit.c`), which shares the World Map's entrance.
- **Map pack, the snowy north seen from the green lands (fixed, playtest 87; reported 2 December on playtest 80):** The Broken Seal keeps the six tiles around Imil (columns 10 to 12 of its top two rows) in two forms, one for each graphics set; The Lost Age's map has only the snowfield set's, so from the south the north showed green edged with white. Under the pack, while the green set is shown, those tiles take The Broken Seal's own form in The Lost Age's metatile numbers, with 109 metatiles added after The Lost Age's last for the ones it lacks (`tools/gs-packs/snow_view.py`, `world_snow_view.inc`, `fdWorldMapWriteLayerMetatileTile`). Seen in the emulator beside the original at Bilibin Cave's mouth and north of Bilibin: alike. Not seen: the change of set while walking across a region's edge (the tiles are loaded again there too), and the tiles' western column, where The Lost Age's land differs most from The Broken Seal's and a seam may show.
- **Map pack, one black cell on the snow south-west of Bilibin Cave's northern mouth (fixed, playtest 108):** The Lost Age's map has the six tiles around Imil in a form of its own that it never shows, and some of its cells there use tiles that draw nothing. Under the pack, with the snowfield's set shown, the six tiles now take The Broken Seal's snowfield form, matched to The Lost Age's metatiles of the same layer as the green view is (`Book1SnowfieldTiles`, `tools/gs-packs/snow_view.py`); 71 cells with no match keep The Lost Age's. Seen in the emulator beside the pack off at four spots (the cave's northern mouth, off Mercury Lighthouse, the snow's west, the sea north-east): the black cell gone, the rest alike. Not seen: Imil's and Mercury Lighthouse's doorsteps walked onto, and the 71 kept cells one by one. West of the six tiles a few sand-coloured cells show at the snow's edge where the original has sea; that land is The Lost Age's own.
- **Packs with no saved file (fixed, playtest 88; reported 2 December):** the File Screen's Packs went to the file list, which with no file answered "Failed to load." It now shows `MsgGsPacksNoFile`. Seen in the emulator with no save. Not seen again since playtest 77: Packs with a save, changing a file's packs and writing it back.
- **Playtest pack, Isaac's Hermes' Water (playtest 89):** seen in the emulator: a Book 1 file started with the pack (and the prologue skip) has it in Isaac's items. Not seen: a file from the prologue itself, the pack turned on for a started file, and what the story does with a second one in hand at Mercury Lighthouse and Tret.
- **White marks on the rain while it is held (a playtester's question, 2 December; playtest 90):** in the prologue's frozen lightning (`FLAG_WEATHER_HELD`) a drop held at 16 ticks reads one row past `WeatherRainSplashFrames`, in The Broken Seal as here (its source marks the bug). The row past the end differs between the games, so the stray sprite here came from tiles 48 before the rain's and showed as small white bars like letters. A Book 1 file now reads The Broken Seal's five values there (`fdGroundParticlesUpdate`). What the original shows at that moment was not compared in the emulator, and the tiles before the rain's in video memory need not be the same as on The Broken Seal, so the marks may still differ in shape. Fixing the bug outright would be a change from the original (Quality of Life, if wanted).
- **Pack Notes and the Packs screen (playtest 91):** seen in the emulator: Extras' Pack Notes pages through all five packs; the Packs screen's second line turns between the keys and the pointer every three seconds, uncut in English; the name screen shows Isaac grown and the bedroom scene after it shows him as a child. Not seen: the Packs screen in the other five languages (their lines were counted against the limit, not looked at), and the notes are in English in all six.
- **Playtest 92's three changes:** seen in the emulator: the held rain draws no stray sprite (the rain started with `FLAG_WEATHER_HELD` set); with Quality of Life on, Flint asks his question, "Yes" goes on to the lesson, and "No" plays his joining, says "Isaac found the Venus Djinni Flint!" and leaves him set, with the party free to walk. Not seen: Echo's "No" in Book 2 (no test start reaches him); the new chance of running away in any battle; the frozen lightning in the prologue itself.
- **Map pack, a sand-coloured patch on the mountains by Bilibin Cave (fixed, playtest 93; reported 2 December):** playtest 87 added 109 metatiles for the snowy view that The Lost Age lacks, taking the two games' tile sets for the same; they are not, in the tiles of the metatiles The Lost Age dropped, so some drew the wrong picture. Now a Broken Seal metatile is matched only among The Lost Age's of the same layer, and a cell with no match (263 of the six tiles' 3,072) keeps The Lost Age's own; none is added. Seen in the emulator at six spots beside the original: the patch gone, the snow beyond the mountains still white. A kept cell at the snow's edge can show green where the original shows snow (one seen at Bilibin Cave's mouth).
- **Quality of Life pack, Kolima from the east (playtest 94):** seen in the emulator: with the pack on, walking onto Kolima from the east arrives at its east edge and from the west at its west edge; with the pack off, from the east at its west edge. Not seen: Kolima while its people are trees and after, which use the same entrances.
- **Map pack, Crossbone Isle (playtest 95):** where The Broken Seal has Crossbone Isle, The Lost Age's map has Kalt Island and the snowfield's sea regions. Under the pack six tiles of The Broken Seal's world (columns 8 and 9 of its top three rows) are written over The Lost Age's, whole, in The Lost Age's metatile numbers (`tools/gs-packs/world_tiles.py`, `world_tiles.inc`, `Book1WorldTiles` in `field_map_grid.c`); 133 upper-layer cells with no match are left empty and 6 ground cells show as sea. Seen in the emulator beside the original: the island's east shore walked, and the ship's landing from the detour (entrance 75), alike. Not seen: the rest of the island and its way into Crossbone Isle's cave, walking back aboard, and what the 133 missing upper cells were (rocks or trees that may also have stopped the party). The map on R says the place is not on the map, as decided.
- **Map pack, Idejima (playtest 96):** six tiles of The Broken Seal's world (columns 11 to 13 of its bottom two rows) are written over The Lost Age's, which had Idejima on Indra's coast there; with Crossbone's six, 196 upper-layer cells are left empty and 23 ground cells show as sea. Seen in the emulator beside the original at eight spots: Idejima's sand and the flat land south of it alike. On the map on R, the twelve tiles of the picture that held Idejima and Indra's tip are drawn as open sea. Left as they are: Idejima is not drawn on Gondowan in the picture (a few pixels); the sea drawn there is a plain rectangle a shade darker than the water round it; at the foot of Book 1's area (z 4096) The Lost Age's Indra begins on a straight line, out of the party's reach.
- **The map on R with no pack is tinted purple (left as it is at the user's word, 3 December; noticed 2 December):** The Broken Seal's own map picture shows its mountains and coasts in purples in this build. Not looked into; the original's are browns.
- **Map pack, Crossbone Isle on its own world (playtest 97, replacing playtest 95's):** seen in the emulator with the pack on: the ship's landing (entrance 75) and the isle's shore (entrance 76) show The Broken Seal's Crossbone Isle, R there says the place does not appear on the map, and the same spot by an ordinary entrance shows Kalt Island. Not seen: the whole detour played from the ship's deck to the cave and back aboard, a battle or a save on the isle's shore (the entrance is kept, so the isle's world should be too), and the change of world on leaving for Tolbi.
- **Map pack, Idejima on the map on R (playtest 98, replacing playtest 96's sea patch):** the six columns of the picture that hold Idejima on Indra are drawn one row of tiles (8 pixels) higher in the last three rows shown, which is about where Idejima lay on Gondowan; the last row takes the picture's next row, so Indra's tip shows below it as land running south, much as The Broken Seal's own picture has land there. Seen in the emulator. It is The Lost Age's drawing of the island moved, not a drawing of the joined coast: a strait of shallow water still parts it from Gondowan, and the moved block's left edge shows as a short straight line.
- **Map pack, the map on R shows Idejima on Indra again (playtest 99, open by choice):** both earlier patches to the picture were taken out at the user's word; a redrawn picture is to replace them. Seen in the emulator: the picture as The Lost Age has it.
- **Quality of Life pack, L and R on local maps (playtest 100):** seen in the emulator in Vale with Isaac and Garet: R held shows Isaac's wheel (Reveal, Move, Retreat), Up and Down turn it, letting go casts the one chosen and a tap casts it again; L puts Garet in front, the party walks as Garet, and R then shows Garet's (Move) and casts it. Not seen: a character's picture on ladders, ropes, climbing walls, slides and jumps (the companions may lack some of the leader's pictures); a talk or a scene with a companion in front (the leader should show as himself for it); a battle after turning the order; the kept choice across a save; Book 2; the World Map, where the front member should also show.
- **Quality of Life pack, the party wheel on held L (playtest 101):** seen in the emulator in Vale with Isaac and Garet: held L shows the two names, Down chooses Garet, letting go puts him in front and the party shows as him; a tap puts Isaac back. Not seen with three or four in the party, nor with names changed by the player.
- **Quality of Life pack, the rings (playtest 102):** seen in the emulator in Vale with Isaac and Garet: held R shows three Psynergy icons in a ring round Isaac with the name of the top one in a box below, Left and Right turn it smoothly, and letting go casts it; held L stands Isaac and Garet in a ring on the ground, turns them, and puts the one in front at the head of the party. Not seen: a ring of four characters or of many Psynergy; a ring opened against a wall, at a map's edge or on stairs (the characters stand at the leader's height and may overlap walls); the icons over a bright or busy background; Book 2.
- **Quality of Life pack, the rings' white band (playtest 103):** seen in the emulator in Vale: the band under the three Psynergy icons and on the ground under Isaac and Garet, who stand in front of it; the leader hidden while the party's ring shows and back after. Not seen: a map that blends layers itself (water, fog, lighthouses), where the band's look depends on the map's blend; the band at the screen's edges.
- **The packs' text, whole (playtest 140; asked 4 December):** nothing the hacks reworded is left out now. Seen in the emulator, saving a Book 1 game with the Star pack on: "Fallen Star..." in place of "Saving..." and "Playing Ver 1. 0. 1. s" after it. Not seen: Risen Star's banner in Book 2, any of Reloaded's eight lines of Book 1's dialogue in its scene.
- **Fuchin Temple before Mercury Lighthouse (reported 4 December, not looked into):** the user: with the Playtest pack "it's possible to crash the game because you can move on to Fuchin temple without finishing the Mercury Lighthouse. Please get Mia first before proceeding." The pack's notes say so from playtest 138. Not reproduced or traced: where it crashes, and whether the same can be done without the pack.
- **Packs and Extras menus (changed, playtest 138; asked 4 December):** the scrolling keeps a row in sight past the cursor, and the Packs menu's note points to Extras by the pack's name. Seen in the emulator: the cursor on the third of four rows while packs remain below and on the second while packs remain above, the last pack on the last row, the note following the cursor, Extras scrolling the same way, and the Playtest notes' two new pages. Not seen: the other five languages' line (translated by Claude, unchecked).
- **Fallen & Risen Star pack (playtest 137; asked 4 December):** written for both books in one round, the hacks being tables and text (`docs/packs.md`, `docs/star/`). The generator's counts agree with the reading of the hacks: Fallen Star 170 items, 201 abilities, 156 enemies (four of them new, in spare rows), 36 classes, 26 formations, 35 battle sprites, 80 battle animations, 102 experience entries, 8 summons; Risen Star 260 enemies, 185 classes, 378 abilities, 50 formations. Seen in the emulator: the pack's row and its exclusion of Reloaded both ways, its Extras page; in Book 1 with the pack a Short Sword described as "Light Blade: Rending Edge Chance, 15" and a test party's experience from Fallen Star's table; in Book 2 Felix at 3080 HP (past the game's 1999). Not seen: any battle with the pack, a new boss (its sprite, name, stats), a formation, an animation, Risen Star's level 50 start in a real new game, its class series, the two dungeons of bosses, the other five languages. The game's code bank overflowed on the way; the experience table was moved out of it. The Lost Age's build still matches. Nothing compared with the hacks running.
- **Reloaded pack, playtest 136:** icons and World Map cells (`docs/packs.md`). The generator finds 11 item and 23 Psynergy icons changed in Book 2, as the reading of the hack did. Seen in the emulator: Isaac's Psynergy list in Book 1 drawing its icons whole with the pack on (none of his are the pack's). Not seen: any of the pack's own pictures, in either book; a battle on a changed stretch of the map. The Lost Age's build still matches. The pack is now to be compared with the hacks running, which nothing has been.
- **Reloaded pack, playtest 135:** the rest of Book 2's rules and small tables (listed in `docs/packs.md`). None of it was seen in the emulator beyond the build starting and a Book 1 battle still being won with the pack on: not the 500 coins, Piers's Frost, Poseidon, Dullahan, Mud on the World Map or Chill in the catacombs, a changed chest, the forge, or an animation of a renamed ability. The Lost Age's build still matches.
- **Reloaded pack, playtest 134, Book 2:** The Lost Age half's tables, rules and text are in (`docs/packs.md` lists what is and is not). Seen in the emulator in a Book 2 Debug file at level 54, with the pack and without: Felix a Conqueror with 1007 HP, 231 PP, 633 Attack against a Slayer with 1027, 201, 645; Jenna a Shugenja, Sheba a Zealot, Piers a Waverider; the Psynergy list opening. The Lost Age's build still matches (it failed once on a name used outside the expanded build's block, since fixed). Not seen: any battle in Book 2 with the pack, a shop, the summons held back and the learned ones kept through it, a new Book 2 game, the hand-off from Book 1 with the pack on, the other five languages. Nothing compared with the hack running.
- **Reloaded pack, playtest 133:** the smaller rules, the Djinn (28 rows) and shop stock (20 rows, the generator's check passing), two formations and 218 reworded messages are in for Book 1, and The Lost Age half was read out (`docs/reloaded/tla-*`); the lists of done and not done are in `docs/packs.md`. Seen in the emulator with the pack on: the status screen naming Ivan a Bolt User and Mia a Water User (Reloaded's names for their classes). Not seen: a shop's stock, a Djinni's stats, a renamed item or ability in its menus, the summons held back, any of the smaller rules in a battle, the other five languages (the new names are English in all). The Lost Age's build still matches.
- **Reloaded pack, playtest 132:** the hack's changes to Golden Sun were read out in full (`docs/reloaded/`), and for Book 1 its items, abilities, element presets and enemies are in (`tools/gs-packs/reloaded.py`: 133 items, 292 abilities, 41 presets, 159 enemies; its check finds 160 of The Broken Seal's 165 enemy rows once each in Book 1's and 407 of 519 ability rows the same in both games' own tables), with the rest of its stat rules and its battle rules in `battle_ability.c` and `game_battle_arithmetic.c`; what is and is not done is listed in `docs/packs.md`. Seen in the emulator with the pack on: Potent Cure costing 24 PP where it costs 10 without; a random battle in Kolima Forest (a Drone Bee) fought and won, experience gained, no fault. Not seen: any one rule's numbers checked in play (a status landing or not, Psynergy damage, a summon, revival, Total Defense), a boss, a long playthrough; and nothing was compared with Reloaded itself running. The Lost Age's build still matches.
- **Reloaded pack (started, playtest 130; asked 3 December):** Golden Sun Reloaded (Caledor's, with their permission) as a pack, `GS_PACK_RELOADED`, fixed for a file once it starts; how it is built is in `docs/packs.md`. In so far, for Book 1 only: its class table and character table (`tools/gs-packs/reloaded.py`, whose turning of the clean ROM's tables gives Book 1's own byte for byte), its level-up rule, its class multipliers in twentieths and its element cap of 255, each read from the hack's code beside the clean ROM's. Seen in the emulator, a level 40 test party with the pack off and on: Isaac 370 HP, 104 PP, 187 Attack, 70 Defense, 177 Agility, 3 Luck without it and 423, 124, 189, 78, 179, 14 with it (with the tables alone, before the rules, 833 HP). The Lost Age's build still matches. Not compared with Reloaded itself running, so the numbers are unconfirmed. Not in: the rest of its stat calculation (a new equipment effect kept in a byte of the unit, a call of its own at the luck step, a changed scale there), items, abilities, enemies, Djinn, shops, element presets, formations, its battle and status rules (`btAbilityApplyToTarget`, `gmBattleGetEffectBaseSuccessRate`, `gmBattleRollEffectSuccess`, `mnAbilityApplyToTargets` and smaller ones), text, icons, and all of The Lost Age half. The hack changes 759 separate runs of bytes in Golden Sun, 91 of them of 64 bytes or more, much of it code of its own; its author's sources or change list would save most of the reading.
- **Extras, a row for each pack (changed, playtest 129; asked 3 December):** Extras' four credits rows are followed by a row for each pack by name, five shown at a time and scrolling (`mnExtrasMenuChoose`, `screens_save.c`); a pack's row shows its notes alone, and Extras opens again on that row afterwards (`clear.c`). Seen in the emulator with no save: the nine rows scrolled down and round to the first, Quality of Life's notes from its row, Book 1 Prologue Skip's read to the end and the menu back on its row. Not seen: the other five languages, Extras with saved files on the screen, the credits and prologue rows chosen after scrolling. The pointer line in the Packs menu still reads "Extras: Pack Notes".
- **Reveal's sparkle above its item (fixed, playtest 128; reported 3 December, "a tile or two above where it was supposed to go"):** the marker was put at the terrain height of the treasure spot's own cell, and a jar, box or barrel is a cell raised above its floor: measured in seven towns, by 16 pixels at most spots, 32 at one in Imil and 16 on a ledge in Vault. It now takes the floor beside the spot (`fdBook1RevealMarkerHeight`, `field_engine_item_display.c`): the highest of the four side cells that is lower by no more than 32 pixels, else the cell's own height. Seen in the emulator before and after at Lalivero's obelisk, Imil's jar, Bilibin, Vault's boxes, and after at Tolbi, Kalay, Xian and Lalivero's row of jars: the sparkle on the thing each time. Not compared with The Broken Seal itself running, whose own code starts the marker at height 0 and lets it settle; not seen: a buried spot beside a drop of 32 pixels or less (it would be drawn at the lower ground), dungeons, a thing more than 32 pixels tall.
- **Packs screen, more than five packs (added 3 December, playtest 128):** the menu showed five rows and did not scroll, so a sixth pack could not have been reached. With more than five it now shows four at a time and follows the cursor (`GS_PACK_SCROLL`, `mnPacksMenuRun`); five rows of names and a sixth ran the screen out of letters, a trial name being cut short. Seen in the emulator with two trial packs, since removed: scrolling down and up, round from the last to the first, the trial pair's conflict in red and yellow, full names. Seen after their removal: the five-row menu as before. Not seen: a started file's menu with more than five, the other five languages. How the packs work is in `docs/packs.md`.
- **Packs screen, shivering letters (fixed, playtest 104; reported 2 December):** every move of the cursor cleared both windows and drew all their text again as sprites. Now the names are drawn only when a pack is turned on or off, the cursor is `mnFileListFillHighlight`'s bar over the window as last drawn, and the note is drawn again only when its words change (every three seconds its second line does, by design). Seen in the emulator in stills: the bar on each row, the colours after turning packs on. A still cannot show the shiver gone; the user's eye is the check.
- **Quality of Life pack, the leader a bare shadow in a scene (fixed, playtest 105; reported 3 December at the Kraken's attack with Garet in front):** changing the leader's picture (`fdActorSetFirstSpriteAnimation`) leaves the sprite with no picture shown until an animation starts; walking starts one at the next step, but a scene that begins with the leader standing left him unseen. `fdQolShowLeaderAs` now starts his standing animation after the change. Seen in the emulator: a tap of L while standing still shows the new front member at once, where before the old picture stayed until the next step. Not reproduced at the Kraken itself; the cause is read from the code and this test. **Reported again 3 December on the rowing deck at the island, and fixed properly in playtest 109:** a sprite starts nothing when asked for the animation it remembers as its last (`fdSpriteStartAnimation`, `lastNo`), and a leader standing as a scene begins is asked for the one he has, so playtest 105's call did nothing there. The memory is cleared before the call. Reproduced in the emulator from a test start with Garet in front (the entrance's 0x4000 bit, `Book1TestStart`): the rowing deck at the island showed the shadow before and shows Isaac after; in Vault, Garet leads at the start, L turns the party and walking shows the right picture. Not seen: the Kraken's scene itself, and Book 2 with Felix as leader.
- **Map pack, the view flying to the ship at the start of a leg (fixed, playtest 106; reported 3 December):** playtest 82 moved the ship's open-sea stretch 320 pixels south under the pack, but the World Map's entrance still set the view down at the old place, so the view travelled to the ship as the screen opened. The view now makes that journey before the screen opens (`fdCameraMoveTo` and `fdCameraWaitForMove` in the two sailing scripts). Seen in the emulator for the last leg (entrance 69): black until the ship is in the middle of the view, clear water to the leg's end, then the mast. A first try that set the view there in one jump filled the sea with wrong tiles (the ground's tiles are loaded as the view crosses them) and was dropped. Not seen: the three earlier legs, which run the same script, and the leg that drifts north.
- **The seamless trial, Vale with Kraden's cottage's ground (playtest 156):** `tools/gs-maps/join_maps.py b1_vale_west` builds one map of the two (inputs in `tools/gs-maps/joined/b1_vale_west/`: which map sits where, which scene has which rectangle, the stashes, the seam's hand edits; it writes the map, its tiles, `seam_b1_vale_west.inc`, pictures and `borders.tsv`, the list of border rows that do not continue). The engine hands the scene over as the leader crosses the line (`field_seam.c`): the old scene's events and people let go, the party and view shifted into the new scene's own coordinates, its code loaded, its cues, people and start run, two frames with nothing to see. A scene's map copies go through `scSeam…` routines that find their cells on the joined grid. Found on the way: a map draws ground of height h that many steps north of where it is walked, and each map counts from its own level, so Kraden's map lies 16 steps raised against Vale's. Seen in the emulator (by the agent; the north pass's frames looked over by Claude): both passes walked both ways with no fade; Kraden's people there and one spoken to after two crossings; a door on each side entered and left; the river moving; a save on each side and Continue; the walk south out of the joined part and back with its fade; an ordinary Book 1 file unchanged; the prologue on its own map. Not seen: the bridge's and the waterfall's motion, Psynergy by the seam, arriving from the World Map, Sol Sanctum's steps or the cave mouth, any sound. Known: trees cut at the line; the north pass two cells wide; people appear at the hand-over; the fade south of row 58 comes in open ground; six places that read the whole grid are not yet through the helper (none met in the tests); only the English grids are joined; the field engine's bank has 4,504 bytes left.
- **The editor's checkpoints; the trees put back (playtest 155):** a checkpoint is an entry with column 0xFFFF in the edit list (sector version 2; version 1 still read), and a paste over a cell whose entry is older than the last checkpoint adds a new entry, so cutting the list at the checkpoint brings the old cell back (`map_editor.c`, `map_edits.h`). `free_roam_world.tsv` is the 59 cells of playtests 144 to 151 again. Seen in the emulator (by the agent): a version 1 save's edits read; two checkpoints set between pastes; after a reset, L+R+Start taking off the newer paste, then the older, then everything; the list filled and the checkpoint refused; the tool reading a save with checkpoints. Not seen: by Claude on this build; on a phone. Known: setting a checkpoint clears the one-step undo; a playtest 154 ROM does not show a cartridge the newer build has written.
- **The map editor in the game (playtest 154):** a scene of its own (`games/tla/src/book1/scene/map_editor.c`), opened from the World Map's L zoom with Select in a Free Roam file; the edits (whole cells, 8 bytes, 510 at most) in flash sector 15 (`map_edits.h`; `syMapEditsLoad`, `syMapEditsSave` in `system_bup.c`), applied as a tile loads (`fdMapEditsApply`, `field_map_grid.c`); `tools/gs-maps/save_edits.py` reads a .sav. Seen in the emulator (by the agent, the pictures looked over by Claude): a rock copied and pasted onto grass, shown on the map and stopping the party; the edit there after a reset with no file saved; undo; forget; an ordinary Book 1 file not showing or touching the edits; the list full at 510; the tool listing and merging a save's edits. Not seen: on a phone; opening aboard the ship (refused by code); the write on real hardware or another emulator than mGBA. Known: the places' pictures and the ship are not drawn in the editor; an edit on the cartridge overrides the ROM's cell until forgotten; a big paste on both layers can fill the list with ground cells and leave the upper unpasted; copy and paste hitch for a few frames; the entry needs two fingers.
- **Text of playtest 153:** two new lines for Lunpa's fortress gate guards in a Free Roam file (`MsgGsFreeRoamLunpaLeftGuard`, `MsgGsFreeRoamLunpaRightGuard`, in English in all six languages; `lunpa.c`), a page added to the Quality of Life notes, the Free Roam notes rewritten. Seen in the emulator: the left guard's line. Not seen: the right guard's line, the two notes pages as drawn. The wording is Claude's.
- **Free Roam pack, summons, Prox, Lunpa's gate, trees; Quality of Life's restart places (playtest 152):** see docs/packs.md, "Since playtest 152". Seen in the emulator: by the agent, Prox calm, saved in, its inn entered and left, the road north walked both ways between the villagers, the south gate crossed with no scene; Lunpa's south gate walked through both ways and from the map, the fortress gates passed uncloaked into the fortress; an ordinary Book 1 file's gate still shut. By Claude on this build: a new Free Roam file's flags 16 to 28 (the thirteen summons) set; the map outside Vale drawn. Not seen: a summons used in battle; a Psynergy Stone's or a tablet's place with nothing there (Madra Catacombs' tablet room was loaded but the tablet's end was out of view); the tidied trees in the game (drawn outside it from the same cells; the flight corridor checked outside the game as before); an ordinary Book 1 file with Quality of Life losing a battle; the road man's new line in Prox; the beacon's fire at Mars's top. Known and left: the World Map round Prox still looks and fights as in a blizzard; the fortress gates' guards' lines are unchanged; the Quality of Life pack's notes in the menu do not mention the restart places yet.
- **Free Roam pack, no finds, Book 1's map battles, restart places (playtest 151):** (1) `fdFreeRoamTakeFinds` (`field_engine_treasure_spots.c`, called from `fdEngineRun`) sets the taken flag of every find of The Lost Age's that is not a chest, Mimic, Psynergy Stone or tablet (121 rows), and Book 1's finds answer as emptied (`fdBook1ExamineFind`; 71); Scoop's chance find is off. (2) `fdEncounterRollWorldMap` rolls by Book 1's rules where Book 1's own map gives the cell one of its eight regions (`free_roam_regions.inc`, `tools/gs-packs/free_roam_regions.py`), with the book set to Book 1 for the battle and back after. (3) `Book1SceneRestartRules` (`tables.c`, from The Broken Seal's 18 rules) give Book 1's scenes a restart place in a Free Roam file. Seen in the emulator (by the agent; Vale's battle picture looked over by Claude): a box, a jar and a barrel of Book 1 and a barrel of The Lost Age answering with nothing; 24 of The Lost Age's scenes with ground finds loaded and walked; Book 1's battles by Vale, Bilibin, Kolima, Imil, Kalay, Tolbi, Suhalla and Xian, The Lost Age's by Madra, Daila, Loho and Alhafra and aboard the ship, none in flight; the book back to 2 and the class unchanged after a battle; six of The Lost Age's towns entered and left; the ship flown and landed by Vale; Teleport to Madra; Retreat in Goma Cave and Gaia Rock; a battle lost on the map, waking in Vale's Sanctum. Not seen: Reveal and Scoop on a former find; fleeing; coins won; a battle lost inside a Book 1 place or to The Lost Age's enemies; Altin's spot. Known and left: an ordinary Book 1 file still has no restart place (a loss there goes to the title; to be widened if the user wants); the beach west of Vale is The Lost Age's ground and has its battles; Teleport lists none of Book 1's places; the forging stuff, the Tomegathericon and the ponds' weapons cannot be had in Free Roam; noted by the agent and not looked into: Isaac's Djinn read "0/0" on the status page inside a battle, and HP poked down came back full as a battle opened.
- **Free Roam pack, Book 2 finished and the gates (playtest 150):** `tools/gs-packs/free_roam_book2_flags.tsv` (614 rows, 249 set, with the reason for each) is set by `scFreeRoamSetBook2Flags` (`clear.c`) at the start and once on loading an earlier file (0xaa9 marks it), with the reunion's flag and the four tablets' Psynergy. Scene tests for what no flag opens: Mars Lighthouse's aerie, Lemuria's Senate and landing, Alhafra's manor soldiers, and `fdActorLookup` giving the leader for Felix where Felix has no actor; in Book 1, Kalay's fence and Sol Sanctum's warning man, and 0x879 cleared to unlock Sol Sanctum. Seen in the emulator (by the agent; a new file's start and Madra's and Kalay's pictures looked over by Claude): 128 of The Lost Age's scenes loaded with no scene starting, crash or hang; the party walked into Madra, over its drawbridge, into Alhafra's manor, Lemuria's Senate, Jupiter Lighthouse's gates and to its lit beacon, up to Mars's beacon with nothing happening, through Kalay's fence and into Sol Sanctum; an earlier save given the list. By code only: nearly every other gate. Not walked: Eastern Alhafra with the boat gone, Gaia Rock's lair, the Lemurian Ship's cabins' way out, Jupiter's terraces, Magma Rock. Known: Kraden still stands at Lemuria's dock and Atteka Inlet, and some lines say "Felix"; the warning man's place aside in Sol Sanctum is made up; what is left shut or unsolved is listed in docs/packs.md. The check that a playtest's number is in the ROM was never one: the text is packed, and the three digits were found by chance; the number is checked in the text file now.
- **Free Roam pack, no chests (playtest 149):** in a Free Roam file `fdPlaceTreasureSpots` makes no actor for a chest or a Mimic, and a Book 1 chest's examine cue is passed over for A, the search and Reveal's sparkles (`fdFreeRoamChestCue`; `field_engine_treasure_spots.c`, `field_engine_run.c`, `field_engine_item_display.c`). The rows are kept, since scenes name their other treasure by row. Four of The Lost Age's scenes that used a chest's actor unchecked are guarded (Champa, Madra Catacombs, the Lemurian Ship's hold, Jupiter Lighthouse's upper hall). Seen in the emulator, beside the same spot in an ordinary file: Imil's chest, Gondowan Cave's river room, Lunpa Fortress, Mercury Lighthouse's Mimic, Mikasalla's chest, Kandorean Temple's Mimic, Madra Catacombs' chest, all gone with A opening the menu; a summons' tablet and two Psynergy Stones still there; Reveal by a former chest showing nothing; eight of The Lost Age's scenes that handle chests loaded and walked. Not seen: Tolbi's hidden chest's tile under Reveal walked onto; Lunpa's Grindstone scene in Lemuria, Atteka Inlet's gift, Tremor on Madra's bookshelf, Parch in the ship's hold (read and guarded only); the dungeons gone through for a way a chest used to block. What the chests held that a way needs (for the gates): Book 1's two Small Jewels, the Mystic Draught and the Empty Bottle; Book 2's Ruin Key and Aquarius Stone, and the class items Mysterious Card and Trainer's Whip.
- **Free Roam pack, all 72 Djinn (playtest 148):** `scFreeRoamGiveDjinn` (`clear.c`) at the start, and once on loading an earlier file (flag 0xaa8 marks it done). Seen in the emulator: a new file's Djinn screen with eighteen of each element, the front four holding nine each of their own, set; Isaac a Slayer with 9 Venus Djinn in his status. Not seen: the back four's page, a battle with them, an earlier file loaded and given them. With every Djinni marked found, the ones that were lost from the map in playtest 147 (Flint, Vine, Corona, Hail, Echo) are had anyway, and the Djinn standing in towns and dungeons of both books should not appear; not checked place by place.
- **Free Roam pack, a file of both books (playtest 147):** a Free Roam file's `book` follows the scene (`syFreeRoamFollowScene`, `system_flags.c`), its World Map is The Lost Age's own scene, which answers Book 1's places (`free_roam_world_map.c`, `free_roam_places.py`) and which Book 1's scenes leave to, and its ship is The Lost Age's (docs/packs.md). Seen in the emulator: a new file starting in Vale's plaza; the walk out of the gate onto The Lost Age's map below Vale's picture and back in; Vault, Bilibin, Kolima and Imil entered by their pictures and left again, their people as after their stories; Lamakan Desert entered by its cells and left; Loho and Madra entered (Madra's guards stop the party as at the start of Book 2); the ship at its mooring, boarded, sailed, flown with B, come down on the sea, the pond's line, and left for the sand; the road west of Vale and the snow round Imil; a battle on the map by Vale (The Lost Age's Giant Bat and Wild Wolf) and one in Goma Cave (Book 1's Zombies); Isaac a level 30 Squire with the same figures on the map and in Goma Cave; saving and continuing on the map and in Vale, the File Screen showing "FR" and the area; a file saved by playtest 146 on Book 1's World Map continued, arriving outside Vale with its ship moved; a plain Book 1 file and a Book 2 file started. Not seen: the places with two ways in from their other side, the other eight cell doors, Crossbone Isle (still by Book 1's own World Map, reached only as before), the back four in a battle, a battle aboard, Teleport, Retreat out of a Book 1 dungeon, a defeat, either Battle arena or Code with such a file, a playtest 142 to 145 file, the debug scene menu. Known and left: on the map in Book 1's lands the battles are The Lost Age's, chosen by the region numbers its map still has there (Daila's around Vale and Vault, Osenia's round Bilibin and Kolima, and so on; none round Kalay); Flint, Vine, Corona and Hail, the Turtle Boots and the wreck off Gateway Cave cannot be met, since their cells and Book 1's Djinni battles belong to Book 1's World Map scene; Echo is not met either (his lesson is skipped); The Lost Age's places are as a new Book 2 file has them and their scripts speak to Felix; the map screen on the map is The Lost Age's and marks none of Book 1's places; the party's class names and reworded item and ability names are The Lost Age's inside Book 1's places too; an old file saved on Book 1's World Map loses its exact spot.
- **Free Roam pack, first step (playtest 142):** a new Book 1 file starts in Vale's plaza with the story over (`scPackFreeRoamStart`, `clear.c`; flags in `tools/gs-packs/free_roam_flags.tsv`; docs/packs.md). Seen in the emulator: the row in the Packs menu, with the two rebalance packs' names shown as shut out; the file starting south of the Psynergy Stone's pond; Isaac, Garet, Ivan and Mia at level 30 in the front four; Lash Pebble and Pound Cube among Isaac's and Garet's items; the walk out of the gate onto The Lost Age's map and Flint's meeting starting on the road; the top of Venus Lighthouse with no one there and no scene on arrival; the top of Mercury Lighthouse with no one there. Not seen: the back four (Felix, Jenna, Sheba, Piers) in a Book 1 file at all, in the menus or in battle, and their classes and Psynergy there; any battle; the items of The Lost Age used in Book 1's scenes (Lash, Pound, Scoop, Tremor, Cyclone, Burst, Grind, Hover, Teleport: nothing there answers to them, and Teleport on the map is untried); the step before Venus's beacon walked onto; every town but Vale. The flag list was read out of the scenes' code and has not been played: each place may still start a scene that was thought passed, or lack someone. Known and left: the chests and gifts that hand out the same Psynergy items are still there, so a second of each can be had; the rewards the set flags pass over are not given (McCoy's, Vault's mayor's, the Lure Cap, the farewell Herb); Sol Sanctum is shut; no ship crosses the Karagol; the pack does nothing in a Book 2 file.
- **Free Roam pack, flags by book (playtest 146):** in a Free Roam file in Book 1 the flag functions (`system_flags.c`, `syGameFlagOfBook`) keep Book 1's story flags (0x800 to 0x9ff) at 0xc00, its treasure (0xec0 to 0xfff) at 0xac0, its places visited (0x180 to 0x1ff) at 0xe80 and its shops' rows (0x400 to 0x439) at 0xe07, numbers The Lost Age does not use (surveyed from its code and data, English edition; docs/ideas/free-roam-book2-base.md). The Lost Age's own functions are kept as they were under other names, with the ones the game calls in front of them. A file from before has its flags moved once as it is loaded (`scFreeRoamMoveFlags`, `clear.c`; flag 0xaa6 marks a file done). Seen in the emulator: a new Free Roam file with its flags at the new numbers and none at the old, Vale as it should be, the walk out of the gate to Flint's meeting; a file saved by playtest 145 loaded, its flags moved and marked, Vale and the walk out the same. Not seen: every other place, a chest opened and found open again after saving, a shop's artifacts, the ship in this build. Known: while in Book 1 such a file also reads The Lost Age's own flags of those ranges so many along (the ship's two among them, set and read alike, so they agree); that has to be sorted flag by flag when The Lost Age's scenes come into the file.
- **Free Roam pack, the ship (playtest 145):** The Lost Age's ship glue brought into Book 1's World Map scene for the pack (`games/book1/src/scene/shared/free_roam_ship.c`; `world_map.c`; start in `scPackFreeRoamStart`); the sailing and flying are the engine's own. Moored at world (5104, 1377): only the beach lets a party ashore from open sea there. The ship takes the scene's first actor row, which the engine treats as the ship, and the Venus Djinni of the map moves to a spare row; aboard, the scene's cues are swapped for the ship's four so that Book 1's step cues and exits do not fire. The scene's overlay had outgrown its room (black blocks on the map in flight): the lighthouse pictures moved to ROM, the gauge's buffers to the heap, and the link now fails if a Book 1 overlay passes 0x02010000; 264 bytes are left in this one. Seen in the emulator (by the agent that built it, pictures looked over by Claude; boarding and sailing run again by Claude on this build): the ship at its mooring in a file started through the menus, the start setting its flags and place, boarding, sailing, landing at the beach, taking off with B and by Hover, the flight from the sea along the road to Vale, coming down and stepping off beside Vale, going into Vale and back out with the ship still there, saving ashore and aboard and continuing, a battle ashore, Flint's meeting with the Djinni in his new row, a Book 1 file without the pack unchanged, a lighthouse's lighting. Not seen: a battle aboard, PP running out in flight, Vine's meeting, Crossbone Isle's entrances. Known and left: sea music and sea battles follow Book 1's tables; a seam in the map's ground north of the mooring (about x 5130 to 5200, z 700 to 900) can be seen from the sea; the Djinni's actor is past the 32 a battle keeps, so after a battle near him he is put back by his script; the cabins, the cannon and Atteka Inlet's mooring are left out; `B1ShipRooms`' overlay is exactly full. To be dropped when Free Roam moves to a Book 2 file (docs/ideas/free-roam-book2-base.md).
- **Free Roam pack, the road as a flight corridor (playtest 144):** the flying ship goes over collisions 1 to 8 and 10, not forest (9) (`fdWorldMapIsFlyable`), so the forest beside the road is cleared; 59 cells are changed now, 10 metatiles added. Checked outside the game, from the map's collision data with the changed cells: ground the ship may fly over joins the west sea to Vale's gate with 12 pixels clear each side (the game probes 8). Seen in the emulator: the map drawn so, and Isaac walked the road from the coast side to the ground by Vale, where Flint's meeting began. Not seen: any ship flown there, since a Book 1 file has no ship yet; the rule above also depends on the ground the ship last flew over, which was not modelled.
- **Free Roam pack, the gap west of Vale (playtest 143):** 46 cells of The Lost Age's World Map are changed while the pack is on (`tools/gs-packs/free_roam_world.tsv`, `free_roam_world.py`; `fdWorldMapWriteLayerMetatileTile`, `field_map_grid.c`), 13 metatiles added after the snow view's. Seen in the emulator: the map drawn with the mountain gone, the road and the trees, and Isaac walked along the new road from the coast road's side through the gap to the brown ground by Vale. Not seen: the walk on from there to Vale's gate; the map screen's picture (L/R and the small map), which is a still image and still shows the mountain; a battle on the new ground; the same ground from a file without the pack (it should be as before). The boat is not placed: it waits on the World Map being The Lost Age's own scene in a Free Roam file (docs/ideas/small-changes.md).
- **Playtest pack, the relic worn and the pack turned off (playtest 141):** the relic works only while equipped and is given equipped; the pack turned off on a saved file takes the relics and its Hermes' Water back (`gmPackPlaytestTakeBack`, `clear.c`). Seen in the emulator in a Book 1 file: Isaac at 1999 HP with the relic equipped, 370 with it removed in the Item menu, 1999 equipped again; the file saved, the pack turned off from the File Screen, and on Continue Isaac at 370 HP with no relic and no Hermes' Water. Not seen: the other three members after the pack is turned off, a file from before this build (its relics are unequipped, so its stats are the characters' own until one is equipped), the pack turned off with Imil's bottle held (one bottle should stay), with two bottles, a Book 2 file, the pack turned on again.
- **Playtest pack, the relic (playtest 107):** seen in the emulator: a new Book 1 file with the pack has "Playtest Relic" in Isaac's items, not worn, with Attack, Defense and Agility at 999. Not seen: Colosso with it (the reason for the change), a file from before the change whose rings become relics, handing it to another character, and a shop's or the item menu's handling of an item of this type that teaches nothing ("Nothing Learned" shows beside it).
- **Map pack, a brief slide of the view as a crossing leg opens (fixed, playtest 110; reported 3 December):** playtest 106 sent the view to the ship before the screen opened, but a view that follows the ship rests about 5 pixels from where it was sent, and took some twenty ticks of the opening to get there. The leg now waits 40 ticks after the follow begins (`scWorldMapSailCrossingLeg`, `scWorldMapSailUntilLandSighted`). Measured in the emulator frame by frame, the ship's place on the screen as the second leg and the last open: with the pack off it does not move; with it on it moved 5 pixels before and does not now. The same was measured through the rowing scene into the leg before the fix. Not measured: the third and Kraken legs (the second's code).
- **Map pack, the view panning to the ship as a crossing leg begins (changed, playtest 111; reported 3 December with a screenshot of open sea, rocks at the top right and no ship):** the pan was never seen in the emulator, where the screen stayed dark while the view travelled (playtests 106 and 110), but the player's screenshot shows the sea with the screen open and the ship out of view. The travel is gone: under the pack the four middle legs take entrances of their own at the ship's place (`WorldMapEntrancesCrossingOnPack`, `scGetEntrances`), so the scene is loaded with the view on it. Measured frame by frame, the second, third and land legs from a test start and the second through the rowing scene: the ship does not move on the screen as it opens, and the sea's tiles are right. Not known: why the screen was open during the travel on the player's phone.
- **Quality of Life pack, the leader a shadow as Kaja thanks him after the Kraken (open; reported 3 December "on the latest", with a screenshot):** not reproduced on playtest 111's code. Played in the emulator from the deck's scene before the battle (`TOLBI_SHIP_DECK_FROM_SHIP_ROOMS_KRAKEN`) through the battle into the thanks, with the Playtest, map and Quality of Life packs on: a party of two with Garet in front, and a party of four with Garet, Ivan and Mia in front in turn; Isaac shows each time. The test start can now add Ivan and Mia and turn the party's order (the entrance's 0x2000, 0x4000 and 0x1000 bits). Needed from the player: who was in front, the playtest number in Extras, and whether the scene was reached from an emulator save state made on an earlier build (a state keeps the sprite as it was).
- **The chosen rowers gone after a load during the Kraken's attack (fixed for every file, playtest 112; reported 3 December):** The Broken Seal's own fault, read from its source and not checked on the original ROM; a departure made at the user's word. Seen in the emulator from a test start with its place kept (which is how a loaded file arrives) and three seats' passengers chosen (`Book1TestFlags`): the three sit at their seats, the oars are away. Not seen: a real save made there and loaded; the shaking, which hangs on a flag of the area's that a load may not keep (`FLAG_TOLBI_SHIP_KRAKEN_ON_DECK`), as in the original.
- **Quality of Life pack, the leader turned to Isaac for a hop (changed, playtest 113; reported 3 December):** `fdScriptStart` showed the leader as himself for every script. Now only for one that starts before the player has had the controls in the scene, or from a script's first message (`fdQolScriptStarts`, `fdQolScriptSpeaks`, two spare bytes of the scene's state). Seen in the emulator with Garet in front: a pillar pushed in Goma Cave as Garet throughout; a villager in Vault talked to, Garet until the text opens and Isaac from then; the rowing deck's scene at the island, Isaac from its start. Not seen: a hop itself (the push runs the same way), ladders, ropes and slides, a scene set off by a trigger walked onto, and Book 2.
- **Map pack, green patches among the snow behind the mountains south of Imil (mostly fixed, playtest 114; reported 3 December with three screenshots):** these were the cells of the green view with no match, kept as The Lost Age has them (grass). The Broken Seal draws snow there with tiles 7 and 8 in patterns The Lost Age has no metatile for. A ground cell with no match now takes The Lost Age's metatile that differs only in which of the two snow tiles a quarter has, or failing that one with snow in the same quarters and at most one other quarter different (`tools/gs-packs/snow_view.py`); 263 kept cells became 105 (39 of them the upper layer's). Seen in the emulator beside the pack off along the mountains west of Bilibin Cave's south mouth: the green blocks gone but for a sliver at the top of the first view. Open: the 66 ground cells still kept, snow edges at a mountain's foot or a shore that The Lost Age has no tiles' match for.
- **Quality of Life pack, climbing as a front member with no climbing pictures (changed, playtest 115):** `fdQolLeaderAnimation`, called as any sprite starts an animation, shows the leader as himself for a pose the front member's sheet lacks (`QolLeaderPoses`). Seen in the emulator on Goma Cave's ladder: Mia in front goes up as Isaac and is Mia again at the top; Garet goes up as Garet. Not seen: Ivan after the change, a climb sideways (Garet turns to Isaac on reaching west), vines, ropes, and Book 2's Jenna, Sheba and Piers.
- **Quality of Life pack, the rings covered by the map's upper layers (fixed, playtest 116; reported 3 December in Colosso's rooms and Mercury Lighthouse):** the bands and the party ring's members are given screen priority 0 (`fdQolWheelRun`), above every background but level with the windows'. Seen in the emulator beside Vault's tower and roof, both rings: nothing of them is covered. Not seen: the two places reported; a ring overlapping the name box when the leader stands low on the screen, where its lower members would now be drawn over the box.
- **Quality of Life pack, Mercury Lighthouse's jumps and pushing as the front member (playtest 117; asked 3 December):** read from the code, both already keep the front member since playtest 113: the lighthouse's jumps (`shared/mercury_lighthouse_column.c`, `_waterfall.c`) and a push are scripts with no text. Seen in the emulator: Mia in front pushes Goma Cave's pillar as Mia. Added: the pose of bathing in a pool (`ANIM_LEADER_BATHE`, 18) is one the companions' sheets fill with their collapse, so the leader shows as himself for it. Not seen: any of the lighthouse's jumps or the bathing (no test start reaches a pool's tile).
- **Map pack, the snow north of the mountains made exact (playtest 118; the user asked on 3 December, having zoomed the view out, for every offending cell to be found and The Broken Seal's tiles imported if needed):** the tile pictures of the two games were compared by colour (`same_tiles`, `tools/gs-packs/snow_view.py`): The Lost Age redrew only 16 of the ground's 256 tiles and none of them is used here, so the metatiles it dropped can be added as they are. 112 are added after its last (`Book1SnowViewAdded`, `fdBook1WorldAddSnowViewMetatiles`; the buffer holds some 1,300 more), and every ground cell of the six tiles in the green view is now The Broken Seal's. Playtest 87's sand-coloured patch came of adding the few that use redrawn tiles too; those are left out. Eight cells of the upper layer (mountain pieces whose tiles differ) keep The Lost Age's. Seen in the emulator beside the pack off, west and east of Bilibin Cave's south mouth: alike, no green among the snow. Not seen: the view zoomed out as the user had it; the added metatiles walked on (they carry no attributes of their own); the snowfield's own form, which still keeps 71 cells.
- **Quality of Life pack, the ring drawn over its name box (fixed, playtest 119; reported 3 December after playtest 116):** the ring is in front of every layer, the box's too, and the two cannot be put in the order "walls, ring, box" by priority where a map's own top layer shares the box's. The box is made at the head of the screen when the leader stands so low that the ring would reach the foot (`fdQolWheelRun`). Seen in the emulator: in Vault, mid-screen, the box at the foot and clear of both rings; in Mercury Lighthouse's entrance, low on the screen, the box at the head. Not seen: any other window open with a ring (an area's name as a scene is entered), which the ring would still cover.
- **Quality of Life pack, the party ring's band behind what stands on the map (fixed, playtest 120; reported 3 December with a pillar in the ring):** the band was drawn at the back of the sprites so that the members stood on it, and every other actor was drawn over it too. A sprite's order is its height and its distance down the screen added (`fdSpriteDraw`), so the members are raised and set as far south (`QOL_WHEEL_LIFT`), which leaves them where they were on the screen and puts them in the last slots before the windows'; the band takes a slot just below. Their shadows, which would fall where they "really" stand, are turned off. Seen in the emulator: in Vault and beside Goma Cave's pillar the band is over the ground and its things and the members over the band; the leader walks on normally after the ring closes. Not seen: a map with a low ceiling of camera bounds, or water, where a raised actor might be treated differently.
- **Map pack, the pink tornado to Crossbone Isle led nowhere (fixed, playtest 121; reported 3 December):** the pack stands aside for the World Map's Crossbone entrances and the storm's (`WORLD_MAP_FROM_SUHALLA_DESERT_SANDSTORM`, 77) was not among them, so the party landed at the isle's place on The Lost Age's map, which is sea. Added to `BOOK1_AT_CROSSBONE` (`book1/world.h`). Seen in the emulator from a test start at that entrance: the same beach with the pack on as off. Not seen: the ride from the desert itself, the party still in the air on arrival, the walk into the isle and back, and the World Map's own storm back to the desert.
- **Quality of Life pack, back into Goma Cave on leaving it with a companion in front (fixed, playtest 122; reported 3 December with Mia):** changing the leader's picture (`fdActorSetFirstSpriteAnimation`) sets the sprite's scale back to its sheet's, full size, where the World Map draws the leader at half; at full size he reached the place's actor he had just left. `fdQolShowLeaderAs` keeps the scale he had. Reproduced in the emulator from a test start at the World Map's arrival from Goma Cave with Mia in front: before, the scene was Goma Cave again within a second with no key held; after, she stands on the World Map at the World Map's size. With Isaac in front it never happened. Not seen: the other places' arrivals, and whether anything else read the full-size scale (the leader looked no larger in the earlier World Map views).
- **Crossbone Isle by the pink tornado under the map pack, played by the user (3 December, playtest 121 or later):** "Everything on Crossbone looks good", and no chest there could be pushed.
- **Quality of Life pack, a push as a front member (changed, playtest 123; asked 3 December):** none of the six companions has a pushing pose: their `ANIM_PUSH` is their walk slowed down. `fdQolLeaderAnimation` now counts `ANIM_PUSH` among the poses a sheet may lack, so the leader shows as himself while he pushes a pillar and as the front member again when he next stands or walks. Walking into someone who gives way plays the same animation and is left as the front member's (`fdQolLeaderShoves`, from `fdActorUpdatePlayerControl`). Seen in the emulator: Garet in front pushes Goma Cave's pillar as Isaac, leaning into it, and is Garet again after. Not seen: walking into a townsperson, a push made inside a scene's script, and Book 2.
- **Quality of Life pack, the leader landed as Isaac on the platform to Venus Lighthouse's aerie (fixed, playtest 124; reported 3 December with Garet in front):** a script that started before the player had the controls in a scene showed the leader as himself, and a fall into the next room is such a script. Now every script keeps the front member until its first message (`fdQolScriptStarts`), unless the front member is in the scene as an actor of his own, at the script's start or coming in during it (`fdQolFrontMemberStandsBy`, looked at again from `fdQolLeaderAnimation` as any sprite starts an animation), so that a cutscene with the party standing by does not show two of him. Seen in the emulator with Garet in front: he lands on the platform and rises as Garet; the rowing deck's scene at the island still shows Isaac; Goma Cave's pillar is pushed as before. Not seen: Mercury Lighthouse's like arrivals, the first floor's fall into the dust ring, a cutscene whose party steps out from behind the leader part-way through, a text-less arrival cutscene without the party (the leader would now stay the front member through it), and Book 2.
- **Book 2 Prologue Skip plays the intro first, and holds at Book 1's end (asked 3 December; built, playtest 125):** with the pack on, Book 2 opens with The Lost Age's intro ("Camelot presents", "Golden Sun Book Two", "The Lost Age") and then starts as Felix wakes on Idejima (`title.c`, `TITLE_PROLOGUE`); a new game of Book 2 passes over the story crawl to get there (`clear.c`). Before, a new game went straight to Idejima, and the hand-off from Book 1 played Jenna's prologue whatever the pack said. Found on the way: the hand-off cleared the file's packs with the rest of the state (`gmMainRoutineStateInitDefaults`); they are now kept into Book 2. Seen in the emulator from a test start with the pack on: the save at Book 1's end, the intro, Felix waking on Idejima and his first lines. Not seen: a new game of Book 2 with the pack, the other packs still on in Book 2 after a real hand-off, and the walk on to Daila.
- **Iodem on the roof in Lalivero, seen again (reported 3 December, playtest 124 or 125):** "Iodem comes out on the roof again". Run again in the emulator from a test start, plain and with the map and Quality of Life packs and Garet in front: he comes out at the door each time. The user's own reading: "I suspect the roof bug was due to save state stuff" (an emulator save state, which keeps the memory of the build it was made on). Left open and unexplained; a save file from Lalivero just before the scene would settle it.
- **Iodem on the roof in Lalivero, a cause found (fixed, playtest 126; unconfirmed in play):** a second player saw it on playtest 72 ("Faran appears bugged when he walks out of the house"), so it is not an emulator save state's doing. Iodem waits off the map at (-64, -64) and the scene gives him `ACTOR_FALLS` alone, so he rests at the ground height found for him when he was made, which is read outside the map's grid and is whatever lies there: nothing from a test start, something else after a playthrough. The scene now gives him the leader's ground height, layer and no fall before he walks out (`scLaliveroIodemGivesBlackOrb`). Seen in the emulator: with a height of 32 forced on him he was not at the door, and with the fix he came out at it; the scene unforced plays as before. Not seen: the fault as it happens in play, which no test start has shown, so the cause is inferred. The playtest 55 change (`IODEM_DOOR_WALK_RESET`) stays.
- **A playtester's list from playtest 72 (NeoRhaek, received 3 December), still to do:** Tolbi's fountain: Isaac's coin-throwing animation "is bugged"; a Lucky Medal's picture stays in the lower left corner of the area until a coin is thrown; small faults in the wall around the throwing area while the dragon's face moves. Venus Lighthouse: Sheba walks in place of hanging on after the last battle: her scene asks for The Broken Seal's Sheba animations 5 to 8 (hang by one hand, hang, slip, lie), and The Lost Age's Sheba sheet, which Book 1 shows her with, has none of the hanging pictures (its 6 and 7 are the party's spring and leap, 8 its slowed walk). The Broken Seal's sheet would have to be brought in as a Book 1 sprite, as Felix's was. He also wrote that the move from one game to the other "went smoothly".
- **Sheba hanging from the aerie (fixed, playtest 127; from the playtest 72 list):** The Broken Seal's Sheba sheet is brought in as a Book 1 sprite (`SPRITE_B1_SHEBA`, row 960, `b1_sheba.png` and `.tsv`; the rows' header was edited by hand, the converters being retired), and the two places that stage her hanging by one hand change her to it first (`venus_lighthouse_aerie.c`). Seen in the emulator from the scene's own entrance: she hangs by one hand below Felix, then by both, slips and falls, in her own colours. Not seen: the same staging as the beacon erupts (the second place), and the scene reached by play. Left: the World Map's `SHEBA_ANIMATION_LIE` in the epilogue, which is no longer played.
- **Sprite editor and one save file (editor build, playtest 172), not yet seen:** on Delta itself; battle sprites drawn or viewed in a battle (monsters are not listed); a recoloured townsperson showing a redraw; 64 by 64 frames on the drawing screen; the 170-frame limit; a power cut during a write; a battle or heavy menus with the heap starting 1 KB higher. The sand, Scoop and Grind effects decode their pictures themselves and show the game's own. The editor's rows and boxes are English only. An ordinary ROM saving onto a consolidated save may write over redrawn frames. The Quality of Life idle fix was seen for Sheba facing south, not for Mia or Piers.
- **Isaac's coin toss at Tolbi Spring (fixed, playtest 127; from the playtest 72 list):** the scene asked for `ANIM_LEADER_TOSS`, which is 39 in The Lost Age's list (Felix's sheet) and 29 in The Broken Seal's; Isaac's sheet keeps the toss at 29 in both games and has another pose at 39, so he lay tilted as he threw. The scene now asks for 29 (`B1_ANIM_LEADER_TOSS`). Every animation name Book 1's code uses was compared between the two games' lists: this was the only one with two numbers and no override. Seen in the emulator: the arm swung to throw a coin. Still open from the same list, neither reproduced: a Lucky Medal's picture in the lower left corner on entering the area (not there from the scene's entrance or a test start with four medals), and small faults in the wall round the basin while the dragon's face moves (a medal's prize was not played).
- **Chunk streaming, a basis (playtest 161):** in a Free Roam file the joined place (all of Vale with Kraden's cottage's ground, 2 chunks by 3) is held as a window of 2 by 2 chunks that moves as the party walks (`field_seam.c`, `fdSeamWindowUpdate`); built and tested by an agent, the walk north to south looked over by Claude. Known: no ground exists outside the window (a person there reads other memory); a chunk that comes back is as ROM has it plus the cartridge's edits, a scene's own changes to it lost; Psynergy-changed pictures are forgotten at a move; a script's camera cut beyond the window takes a path not exercised; a scene's `prepareMap` is not run again for a new chunk; the editor's rows are bytes and the place has 96; the plaza's palette does not fit; the per-chunk name, music and encounters are not read. The field engine's bank has 2,056 bytes left.
- **Joined place, the camera jumping back where a camera box ends (changed on playtest 163's code; reported 7 December on playtest 162: "the camera pops back to the middle and some tile artifacts appear because the skip"):** where blank ground beside the party gives way to a map, the point the camera keeps to jumps by up to 110 pixels and the camera went to it at 4 pixels a tick. On a joined place it now goes at 2 (`fdCameraFollowLeaderInBounds`, `CAMERA_FOLLOW_JOINED_SPEED`), and a view that moves 8 pixels or more across in a tick is drawn whole (`fdMapGridUpdateLayerScroll`). Seen in the emulator: the return at Vale's west edge takes about 45 ticks where it took 22, by both a release northward and one across; settled frames after six walks, two through a hand-over, match a fresh load at the same spot; a camera pushed 80 pixels in one tick shows a whole picture. **The tile artifacts were not reproduced** before the change (no walk moved the view more than 4 pixels in a tick, and no stale tile was found), so their cause is not known; if they are seen again, where and what was being done would help. Arrivals, Continue and the hand-over unchanged.
- **Joined place, empty chunks to build on (playtest 163's code):** `tools/gs-maps/grow_place.py` gives a joined place empty chunks on a side; `b1_vale_west` has a row of two north of Vale. Built and tested by an agent (docs/ideas/seamless-maps.md, "Built: ground to grow into"). Not seen: growing west, east or south; a window move east or west; a house door after growing. A cartridge's edits of the place made before it was grown are moved 32 rows with it as the game reads them (the sector's word at 0x0C says which layout they were made under), and by `save_edits.py`.
- **Free Roam pack, the World Map's tune playing on through a battle (fixed, playtest 162's code; reported 7 December: "the music appears to be fixed and incorrect on the overworld and in battles"):** a battle of Book 1's met on The Lost Age's World Map has a tune of Book 1's own songs (`MUS_BATTLE`, 766), which `sySoundPlay` finds in `Book1SongMap` only while the file's book is Book 1. It is first asked for as the screen closes on the map (`fdStartEncounterTransition`), where the book is still The Lost Age's, whose song table has an empty row there: nothing started, the sound engine took 766 for the current tune, and the battle's own request for it was passed over as the same number. Read in the emulator before the fix: `CurrentBgm` 766 through the battle with the music player still on song 43's header. The transition now plays it with the book set to Book 1 for that call. A new Free Roam file was also silent in Vale's plaza until its first door (it starts with its place kept, which resumes `returnMusic`, 0 in a new file); `scPackFreeRoamStart` sets that to -1. Not changed: on foot the map plays `MUS_JOURNEY_TO_SAVE_THE_WORLD` (43) everywhere, which is The Lost Age's rule once `FLAG_REUNION` is set, and a battle in The Lost Age's lands plays `MUS_BATTLE_THE_BROKEN_SEAL` (750) while Isaac is in the front row without Felix, its rule too; if the report meant those, they are a choice to make and not a fault found.
- **Free Roam pack, the tablets' summons not known (fixed, playtest 162's code; reported 7 December: "the party does not have all the summons"):** `scFreeRoamTeachSummons` set the thirteen tablets' flags (16 to 28), which only mark a tablet as read; a summons is known by its bit of the party's summon mask (`gmSummonLearn`), which nothing set (the mask read 0 in a new file). It now learns each as well, at the start and on Continue, so a file of an earlier playtest gets them as it is loaded. No part of the list is by book: `gmSummonListLearned` and the battle's list read the mask alone.
- **Free Roam pack, the Djinn menu scrolling through Isaac's list at Right (open, not reproduced; reported 7 December):** tried in the emulator on a new Free Roam file (nine Djinn of one element each, eight members) in Vale's plaza and on the World Map: Right pressed and held from Isaac's column through all eight members and both pages, from the first row and a lower one, with Djinn on standby, and in the second chooser after A ("What will you do?"); the cursor moved one column a press each time. The battle's Djinn list turns between Isaac's two pages (five and four) at Right and never leaves them, as the original's does for a member with more than five. The steps that show it are wanted.
- **Book 2, the Spirit Gloves with the playtest stats (fixed, playtest 166's code; reported 7 December by a playtester on an earlier build, no packs: "the spirit gloves still have the debug stats"):** the first playtests put "playtest gloves" in Sol Sanctum's Herb chest: every `GS_PLAYTEST` build (all the numbered playtests) rewrote the item row `ITEM_SPIRIT_GLOVES_UNUSED` to 999 Attack, 127 Defense, HP, PP and Defense times 12.7 and 127 Venus power. The row is not unused, whatever upstream's name and comment say: Shaman Village's chest gives it (`scene_items.s`), so it is the Spirit Gloves every Book 2 file finds. The Playtest pack (playtest 83) and its relic (playtest 107) took over the gloves' work but the row and the chest stayed. Now the row is the retail one in every build (`item_table.c`), Sol Sanctum's chest holds its Herb again (`BOOK1_SOL_SANCTUM_HERB_CHEST`, `book1/prelude.h`) and `book1/playtest.h` no longer lists the gloves; the build switch still teaches Isaac Grand Gaia. Checked in the built ROM: the row's 44 bytes equal the retail ROM's in `ItemDefinitionTable` and in the Star pack's table (Reloaded's row is that hack's own: 8300 coins, 34 Defense), and the relic's row (269) is the only one of the 516 that differs from retail. A file that already holds the gloves, from either chest, keeps them as ordinary Spirit Gloves (40 Defense, 20 PP). Not seen: the item's status screen in the game; Sol Sanctum's chest opened.
- **Book 2, Taopo Swamp: the jump off Flower's ledge lands out of sight with no map change (changed, playtest 166's code; reported 7 December: "throwing myself down the correct ledge pushed me off the map instead and failed to trigger the map change (other ledges seemed to work)"):** The Lost Age's own fault, not the expanded build's. In the vents room the tip of Flower's ledge, metatile (25, 20), is a ledge to jump down (`MAP_METATILE_LEDGE`) with no cue and no exit, and Flower standing at (25, 19) is all that keeps the leader from it. Once Flower is blown off, the leader can walk to the tip and push south: the engine's plain ledge jump (`fdRunPushMetatile`) lands them 16 pixels on, on the cliff face, hidden, still in the room; they can walk back up. Seen the same in the retail ROM (a new game taken to the room by writes to memory, Flower's flag set, the leader walked to the tip: the hop, the dust, no change of scene, a walk back north). The ledges that do work are the seven gust columns' (cues 10 to 16, `scTaopoSwampDropToLowerFloor`). Here the jump now falls to the room below like those: the room's vent cycle raises a cue once the leader is in column 25 at z 340 or more, and `scTaopoSwampFallFromFlowerLedge` leaves by the exit beside Flower's place (`TAOPO_SWAMP_VENTS_TO_TAOPO_SWAMP_FLOWER_SOUTHEAST`). Seen in the emulator (a Book 2 Debug file, no packs, the pillar's and Flower's flags set): before, the hop and nothing; after, the hop, the fall and the Flower room at entrance 12; the pillar's own column still drops as before. Not seen: the first visit, with Flower's actor still lying below the ledge after its own fall; the real file's route into the room.
- **Book 2, Trial Road: the chests never offered Use, so no door opened (fixed, playtest 167's code; reported 7 December, thought to be playtest 125 to 140 with no packs: "Trial Road is broken", "the chests weren't displaying the option to use them"):** the expanded build keeps a field map's shape grid at 0x0203C000 (`RamMapShapeGrid`), inside the range the EWRAM heap may grow through (it ends at `EWRAM_END`), the same fault as Colosso's races on playtest 45. On Trial Road the race's state with the rival's recorded path (`TRIAL_ROAD_LINK_STATE`, 14 KB) lifts the heap to 0x0203A714 (0x0203B710 in the test file), and the Item menu then keeps 8 KB of the screen's tiles on the heap while it is open (`MENU_SAVED_TILE_BYTES`; the Psynergy menu does the same): they ran over the grid's first 14 to 46 rows, which hold the door, the switch and the chests (row 9). With tile pixels for ground shapes the leader and the chest dropped to different heights (leader -8, chest 32, read in the emulator), `fdFindNearbyTalkTarget` found no chest, `fdFindItemCue` no cue, and Use stayed grey; the rows stayed wrong after the menu closed. Where both happened to drop to the same height (a new file's lone Jenna warped there: both -8) Use still lit, which is why it did not always show. The retail ROM at the same spot with the same keys: heights stay 64, Use lit, "Jenna put Jenna's Wooden Stick in the chest." Now the two menus take that block from IWRAM when it would reach the grid (`MENU_SAVED_TILES_ALLOCATE`, `menu_internal.h`; `mnItemMenuRun`, `mnPsynergyMenuRun`), before the menu's own state so that it is given back in order. Seen in the emulator, a Book 2 Debug file cut to Felix's four, on the switch by the door of a first stage: the grid's word under the chest unchanged through the Item and Psynergy menus opened twice each, both heap pointers back where they were each time; the chest asked "Place this item in the chest?", Use lit for the Short Sword, "Felix put Felix's Short Sword in the chest.", the chest shut and the door open. Also seen on playtest 167's code: Moapa's explanation with its course shown, the challenge, the left path, the countdown and the arrival in the first stage; the summit after a win. Not seen: a whole race, the second chest when Moapa is first, the other stages' own puzzles, the summit battle, a save and load on the road. Other things that take much of the heap in a field scene can still reach the grid (nothing guards it in the allocator); none is known.
- **A joined place's height (open, playtest 170):** a place can be 63 chunks across but only 8 chunks tall: a layer's start in the grid (`MAP_LAYER.originY`) is 16 bits of rows times 128, read by the window code, the editor and about ninety places in the engine. And a place's baked chunks are linked before the resource directory at 0x08680000, where about 121 KB is free (7 more chunks); the ROM's end has 10.9 MB, so the places' cells are to be linked there. A single jump of the leader by 8 chunks left the screen black for 900 frames (seen once by poking memory; not reachable by walking; not looked into).

