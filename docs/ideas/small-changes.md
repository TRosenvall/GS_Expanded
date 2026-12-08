# Small changes

Small changes that would depart from the games as they shipped. None is done; each waits for a
decision. Faults in the port belong in [GAPS.md](../book1/GAPS.md), not here.

- **Silence at the top of Venus Lighthouse:** the Aerie is meant to have no music until the battle
  with Saturos and Menardi begins. It picks its music from two area flags
  (`FLAG_AERIE_FIRST_BATTLE_BEGUN`, `FLAG_AERIE_SECOND_BATTLE_BEGUN`), and the lighthouse's
  first-floor and fourth-floor Psynergy Stones keep their taken state in the same two flags. Taking
  the fourth-floor stone on the way up makes the Aerie play Elemental Stars on arrival; taking only
  the first-floor one makes it play Babi's Theme. The original does this too. To get the intended
  silence, clear both flags when the party first enters the Aerie
  (`games/tbs/src/scene/venus_lighthouse_aerie.c`, by a rule in `tools/gs-book1/port_scenes.py`).
  Raised at playtest 54; kept as the original for now.

- **Pictures behind Book 2's staff credits:** The Lost Age has no reel for its credits. Its ending
  shows the six pages on black between the epilogue's scenes, which are story scenes the field
  engine plays from the finished game's state, so Extras can only show the pages on black. The
  Broken Seal's credits scroll over a slide show of battle backdrops. The same slide show could be
  put behind The Lost Age's pages when they are viewed from Extras, using its own backdrops
  (`mnCreditsRun` in `games/tla/src/menu/credits.c` already loads slides for the story crawl).
  Raised at playtest 55.

- **Send, brought back for friend codes:** The Broken Seal's File Screen had a Send option for
  passing a finished file to The Lost Age, which the combined game no longer needs. The Lost Age's
  unused Send icon is Extras here. The idea is to give Send a new use, something like friend codes
  between players. Raised on 29 November 2026 as "much later"; not to start until asked.

- **Higher-resolution graphics:** not possible on a Game Boy Advance, whose screen is 240 by 160,
  and the project stays a true GBA game. It waits for a native port
  ([ds-port-and-multiplayer.md](ds-port-and-multiplayer.md)).

- **A real-world landscape picture:** a photograph of Meteora in Greece by Elia Locardi ("The Valley
  Of Fog") looks like a real Vale and Mt. Aleph, and could suit a title card or the Extras page. It
  is copyrighted and needs the photographer's written permission; a freely licensed photograph of
  the same valley, or original pixel art of such a place, needs none. On the GBA it would be 240 by
  160 in 256 colours. Raised on 30 November 2026.

- **Sideways-scrolling menu rows:** if a translated line is ever too long for the whole screen, the
  selected row of a menu could scroll sideways to show it. Nothing needs it today: the File
  Screen's menu window was widened at playtest 64 and every language's rows fit. Raised on
  1 December 2026.

## A hidden fight with Gord from the code screen

The user's idea, 1 December 2026: "if you go into the password screen, and input a password, there
should be a place at some point in the password enter screen that isn't obvious, like how the
press select multiple times lets you rename characters, where you can input the Konami code and
fight Gord. (Look up the golden sun meme)"

Notes (Claude's):

- **Who Gord is.** The user, the same day: "Gord is literally Gold Password. Some redditor made a
  post talking about how they hated the Gord fight which is just inputting 6 pages of code. The
  joke is turning Gord into an actual boss fight." (Claude's earlier searches had not found it.)
- **What the fight could be** (Claude's suggestions): Gord is the code screen come to life, built
  from its letters. It has six phases, one for each page of a gold code. Its worst attack is the
  one every player knows: one wrong character, and the phase starts again.
- **Where the code goes.** On the entry screen itself the Konami code's buttons already do things:
  the pad moves the cursor, A enters a character and B removes one. The code needs a moment when
  they do nothing, such as while the "that code is wrong" message is showing, or on the prompt
  that asks whether to go on. That also makes it "not obvious", as asked.
- **Starting a battle from there is not new.** The File Screen's Battle option already starts a
  fight with a file's party and comes back afterwards. A hidden fight can go the same way, with
  its own enemy group.
- **Which party fights, and the reward.** The user, the same day: "The GS one party I think should
  be the one to fight BORD, SORD, and GORD. Perhaps for defeating them, there is a small unlock in
  that files battle arena." So there are three bosses, one for each kind of code (bronze, silver
  and gold), fought by the Book 1 party, and beating them unlocks something small in that file's
  battle arena. (Claude's note: "that file" means the fight belongs to a save file, so the Book 1
  party is the one that file holds.)
- **Not for the faithful release.** The user, the same day: "Not for this build of course, this
  needs to be as close to vanilla as possible, but an Easter egg for when we start building the
  other parts".

## The Mercury bug statue

The user, 1 December 2026: "Same with the mercury bug statue. They're statues of a lady holding a
vase pouring water. Someone saw it as a statue of a bug. Now the joke is just that the statue is
an actual statue of a bug and people have talked about it becoming a playable character."

Like the Gord fight, an Easter egg for the later builds and not for the faithful release.

Notes (Claude's, not decided):

- **The smallest version** is one statue in Mercury Lighthouse that really is a bug, for those
  who look, with the others left as they are.
- **As a character,** the camp system gives it a way in without touching the story: a visitor
  who can be taken along as a temporary party member, as the non-Adept guests are. Book 1 has
  four of the eight player-character slots free for that.
- It would be Mercury, and it pours water, so its Psynergy more or less writes itself.

## File Screen: a Modifications option and a Debug option

The user, 1 December 2026: "Is there another menu option we can use for modifications? I'd also
like one for debug"

Notes (Claude's, not decided):

- **The icon row is full.** It holds seven icons (Continue, New Game, Copy, Erase, Battle, Code,
  Extras) and the label box beside them. An eighth needs the label moved or the icons drawn
  closer together.
- **Extras is a list and can take more rows.** Modifications and Debug fit there with no change
  to the row of icons.
- **Modifications** is the packs menu of [long-term-vision.md](long-term-vision.md#packs-on-the-main-menu).
  It belongs to the pack work, not to the faithful release.
- **Debug** would be in playtest builds only (`GS_PLAYTEST=1`), like the other playtest aids. Both
  games already hold test scenes of their own that it could open: the scene chooser, the menu,
  icon, shop and Psynergy tests, and The Broken Seal's item and level room.
- **A scrolling icon row** (the user, 1 December 2026): "Can we make it so the menu scrolls? Like
  unless we're on the first or last option, we at most stay on the second left or second right
  option and each time we go over, all the buttons slide over until the last. Does that make
  sense?" As Claude reads it: the row shows as many icons as fit; the cursor moves freely until it
  reaches the second place from either end of what is shown, and from there the row slides one
  icon at a time under it, until the first or last icon is in view and the cursor can go to the
  end. That lets the row hold any number of options, Modifications and Debug among them, with the
  label where it is. Not built: it shows nothing until there is an eighth icon.

### Decided, 2 December 2026

The user: "I want all of them in this one actually. let's keep them here in this repo for now. We
may come back and put in the other rom hacks, but that's not for now. With the packs option, people
can still just get the standard vanilla experience and I think that's enough for me. The first pack
will actually be one that replaces the GS1 map with the GS2 map, I think. And I think that's
reasonable for this repo, yeah? We can do Extras -> Packs -> Debug. What resolution do you need the
icons?

For packs, I imagine we'd have something like if a pack requires another pack, and you activate it,
it automatically activates all the required packs, and deactivates all the incompatible packs.

For Debug, I want it in permanently for everyone. But I would have a preset test party for all of
them, like the default GS1 party for the GS1 debug. Maybe everyone is level 54 with all djinn and
default end game equipment for the GS2 debug party."

- **Built in this repository,** not a separate one. With every pack off the game is the faithful
  one.
- **The icon row ends Extras, Packs, Debug,** and scrolls as described above.
- **A pack's requirements and conflicts are applied when it is turned on:** every pack it requires
  comes on, every pack it cannot be combined with goes off.
- **The first pack** replaces Book 1's World Map with The Lost Age's. (The user: "I think".)
- **Debug is in every build.** Each book's debug starts from a preset party: Book 1's the default
  party of The Broken Seal; Book 2's everyone at level 54 with every Djinni and default endgame
  equipment.
- **Icons** (Claude's note): the row's icons are 24 by 24 pixels, each in a 32 by 32 cell of
  `games/tla/src/graphics/ui/command_icons.png`, in the game's shared menu palette.

### More decided, 2 December 2026

Asked which party each debug has, what Debug opens into, and when packs are chosen, the user: "1.
You're correct. 2. The former. 3. Yes, exactly. 4. Set per file, and packs should be marked as
removeable or addable. If they arent marked as removeable, then they're fixed for the file. If
they're marked as addable, then they can be activated on a file after the file has been started. We
can probably use a modified djinn menu. Red is not currently compatible based off active packs.
Yellow are currently active packs. White are available packs.

Also, whats the chance we can bump up the number of save files to 5 or 7?"

- **Book 1's debug party** is Isaac, Garet, Ivan and Mia at the end of their journey: endgame
  level, all 28 Djinn, endgame equipment.
- **Book 2's debug party** is all eight at level 54 with all 72 Djinn.
- **Debug opens into a scene chooser** with that party; story flags and a switch for random
  battles come after.
- **Packs are set for each file.** A pack is marked removable or not, and addable or not: one not
  marked removable is fixed for the file once on; one marked addable can be turned on after the
  file has been started.
- **The Packs screen is a changed Djinn menu.** Red: cannot be combined with the packs now on.
  Yellow: on. White: available.
- **More save files** (Claude's note, not decided): the cartridge's 64 KB holds five places of
  12 KB, of which the game uses three for files and keeps the rest free so that a save is written
  beside the old copy before the old one is given up. Four files keep that safety. Five give it
  up. Seven need either the files packed smaller (a finished file measured 923 bytes that are not
  zero out of 12,288, so they pack well, though saving is the riskiest code to change) or a 128 KB
  save chip, which real cartridges have but which changes what every emulator and flash cartridge
  must be told. The File Screen's list of three would also have to scroll.

### The first pack: Book 1 on The Lost Age's World Map (talked through, 2 December 2026)

The user: "How hard would it be to reimplement the GS2 map in Book 1 and get the locations and
triggers implemented with it?" Then: "Like the trigger for when you first enter vault that makes
master hammet appear?" And: "Yeah, I've wondered about that. It also impacts the world map because
it's different between the two games. As in with and around Venus lighthouse"

Notes (Claude's, not decided):

- **What moves with the map** is everything Book 1's World Map scene does (`world_map.c`): about
  80 arrival points, the town and cave entry triggers, Flint and the Djinn met on the map, Hammet's
  caravan at Vault, Mercury Lighthouse lit, Bunza's wagon, the Tolbi-bound ship's crossing and its
  detour to Crossbone Isle, Suhalla's storms, the buried Turtle Boots, and the gates entered from
  two sides. Scenes inside towns and dungeons read story flags, not the map, and are untouched.
- **The Lost Age's map shows the world after Book 1.** Round Venus Lighthouse it differs because
  of what happens there at Book 1's end, so Book 1 on that map as it stands would show the land
  as it is afterwards. The pack needs its own copy of the map in any case (The Lost Age's has no
  entry triggers for Book 1's towns), and that copy can put that coast back as Book 1 has it.
- **Not known yet:** how much of Angara and Gondowan is walkable on The Lost Age's map, and whether
  the Karagol Sea is there in a shape the ship's crossing can use. A picture of each map with land,
  walls and Book 1's places marked comes first.

### The first pack, tried (2 December 2026)

The user: "Can you create a small test pack for it maybe with just vault and master hammet? And
yes, we'll need to figure out the Karagol. I know in the overworld of book 2, it's way smaller in
appearance than in book 1. But that's an exaggeration, I don't think anything there has really
changed. Ultimately though, some of my mod ideas will be dependent on a unified world map."

What was found (Claude's):

- **The Lost Age's World Map holds The Broken Seal's.** The same land is there at the same scale,
  128 cells (4,096 pixels) further east and south. Matched by the two maps' encounter regions,
  which keep the same numbers (1 to 6): nine in ten of Book 1's regioned cells fall on the same
  region there. Land and sea agree over Angara and Gondowan but for Crossbone Isle and the land
  that becomes Idejima (in The Broken Seal only) and The Lost Age's own additions (Kalt Island and
  the like).
- **So a Book 1 file can be shown The Lost Age's map shifted by that much,** and everything Book
  1 names by position (arrival points, the people and wagons of its scenes, the camera) stays
  where it is. Nothing is re-placed.
- **What does not come across by itself:** the place codes a town or cave is entered by (The
  Broken Seal's 81 coded cells are laid over the map, `tools/gs-packs/world_places.py`), and the
  spare tiles Book 1 swaps in as its story goes, such as the broken bridge south of Vault, which
  The Lost Age's data does not have.
- **Built as a trial pack** (`GS_PACK_WORLD`): see docs/book1/GAPS.md for what was seen.
- **Still to look at:** the Karagol Sea and the ship's crossing; the snowfield and Fuchin, whose
  regions were renumbered for Book 1's own map; Crossbone Isle and Idejima's land, missing from
  The Lost Age's map; the alternate tiles; the map screen; whether the ground is walkable the
  same way everywhere (it was between Vale and Vault).

### A second pack: Prologue Skip (2 December 2026)

The user: "Well… how about we put in another pack — Prologue Skip, which starts at the cutscene
where Isaac and Garet are leaving vale at level 3. Make it as if they never opened any chests in Sol
Sanctum."

Built the same day (playtest 79, `GS_PACK_PROLOGUE_SKIP`):

- **A new Book 1 file with it on opens on the farewell at Vale's gate,** after the names are
  asked. Isaac and Garet are grown, together and at level 3.
- **The story flags** are Camelot's own list: the preset The Broken Seal's Vale scene sets for its
  debug entrance, up to the return from Mt. Aleph (45 flags, `prologue_flags.inc`).
- **No chest or find is marked taken,** so everything in the prologue and Sol Sanctum is still
  there.
- **It acts once, when the file starts,** so it can be neither added to nor removed from a
  started file. A Book 2 start ignores it.
- Claude's notes, not decided: whether a file that skips should start with anything a careful
  player would have by then (it has only the starting kit, the Short Swords, the coins the end of
  the childhood gives, and the Mars Star); and whether Jenna's and Kraden's time in the party
  leaves anything behind that a later scene reads.

### Packs put in order (2 December, playtest 81)

The user, as written: "Can you swap the prologue skip to the front of the packs and remove the
test packs. They look great and work properly."

Done: Prologue Skip is the first pack (bit 0 of a file's packs), the map pack the second (bit 1),
and the test packs are removed. From here a pack's bit is not to change again.

### Four packs (2 December, playtest 83)

The user, as written: "can you put a Testing pack in that gives the characters test equipment that
maxes out all stats? For both books too. So every characters starting equipment kits them out
hard. Make it the first pack and call it Playtest. Second pack should be called Book 1 Prologue
Skip. Third pack should be called Book 2 Prologue Skip that starts you out waking up as Felix. The
fourth pack should be called Book 2 Map in Book 1."

Built as (Claude's choices where the request left room, not decided):

- Playtest is one item, a Playtest Ring in a spare row of the items (269), given to and worn by
  every party member as the file starts and as each joins. The stats are set in the stat
  calculation while it is worn and the pack is on, not by the item's own numbers, which cannot
  reach the limits. One ring was chosen over a full set so each character keeps the rest of their
  real equipment.
- A lost ring is given again the next time the file is taken up.
- Book 2 Prologue Skip sets no story flags of the prologue: the only ones it sets belong to Venus
  Lighthouse and Suhalla Gate's road as Jenna leaves them, which the story does not return to.
- The packs' bits follow the list's order again (0 to 3). This overrides the note above that a
  bit was not to change; it should hold from here, since files of testers will carry them.

### Vault entered from the side walked in from (2 December)

The user, as written: "Also, Vault always enters from the bottom now, it should be both a top and
bottom entrance".

(Claude's, not decided.) The Broken Seal always enters Vault at its south gate; its table has a
north entrance that nothing leads to (docs/book1/GAPS.md). Using it when the party walks onto
Vault from the north is a small change: `scWorldMapEnterVault` would compare the leader's place
with the town's and take `WORLD_MAP_TO_VAULT_NORTH`. It departs from the original, so it would go
in a pack, or in the faithful game only on the user's word.

### The Quality of Life pack (2 December, playtest 86)

The user, as written: "Having a major Mandela effect right now, I could have sworn in many of my
play throughs that entering in through the top of Vault lead to the north part of Vault. Let's
make a pack called Quality of Life features. And can we put that in it?"

Done: the fifth pack, "Quality of Life" (bit 4), which can be added and removed on a started file.
Its first feature is Vault's north entrance, above. Small departures from the originals that are
wanted go here from now on, each listed in the pack's comment in `screens_save.c` and in the
changelog.

### Pack Notes under Extras (2 December, playtest 91)

The user, as written: "when you get a moment, we should give a brief description of each pack in
the pack set menu I think", and then: "Let's actually go back to how the packs screen was, but
leave note that says to check extras for a list of changes in the pack. And then under extras, we
can add a more detailed changelog."

Done: Extras' fifth row, "Pack Notes", shows a message a pack (`MsgGsPackNotes` and the four after
it, in the packs' order, in `games/book1/text/*.po`), and the Packs screen's second line turns
between the keys and "Extras: Pack Notes". The notes are English in every language for now. They
are to be kept up as packs change: a pack's feature is not done until its note says so.

Two limits found on the way (Claude's notes): the File Screen's windows draw letters as sprites,
so the Packs screen cannot show more text than it does (a description under the list was cut
short); and one message of all the notes was too long to show, hence one a pack.

### Three more (2 December, playtest 92)

The user, as written: "In QoL, we should add a dialogue to Flint and Echo to ask if the player
wants an explanation, if they say no, skip the tutorial altogether and just give the player flint
or echo. Let's fix the glitch, just make it a part of the normal game. I know it's a slight
departure, but… I think that might work better. In QoL, I'm not sure how we should balance it, but
it'd be nice to tie the probability of successfully running from standard opponents to stats
rather than just level."

Done:

- The rain's stray marks are mended in the faithful game (both books), by the user's choice: the
  one known place where the expanded build mends an original's fault with every pack off.
- Flint: a new question after "Flint ... is now Isaac's ally!"; "No" joins him set and ends the
  scene. The meeting itself and his pleading still play. Echo already asks whether to teach, and
  his "No" went on to his parting words and one more Djinn screen; under the pack it ends there.
- Running away (Claude's numbers, not decided; the user was unsure how to balance it): Agility
  adds or takes up to 40 points of the hundred by the sides' averages, and a level counts half.
  Agility is the stat as it stands in the battle, so a raised or lowered Agility counts. Luck is
  not counted. To tune: the 40 and the half are two constants in `btFleeCheckSuccess`.

### Crossbone Isle off the map; Kolima from either side (2 December, playtest 94)

The user, as written: "I think with Crossbone, let's just have the not found message that's
normally there. I think that actually heightens the mystery of it. Can you also make it so
entering Kolima from the left or right actually enters Kolima from the left side or the right
side?"

- Crossbone Isle (decided): under the map pack it stays off the map on R, with the original's
  "This place doesn't seem to be on the map..." Nothing was changed for it; the map screen
  already answers so there. (Claude's note, not decided: the island's own shore on the World Map,
  where the ship lands and the party walks, is still missing from The Lost Age's map; that is a
  separate matter from the map on R.)
- Kolima: in the Quality of Life pack, with Vault. The Broken Seal's Kolima has an entrance at its
  east edge that its World Map never uses.

### Crossbone Isle and Idejima under the map pack (2 December, playtests 95 and 96)

The user, as written: "Crossbone first, since this goes into book 2 as well, are Felix and crew
going to accident on Crossbone though? And then definitely 3 for Idejima" (3 being: put Idejima
back on Gondowan in the picture and in the walkable map).

Done as whole tiles of The Broken Seal's world written over The Lost Age's for a Book 1 file with
the pack (`tools/gs-packs/world_tiles.py`). Book 2 never sees them: Felix's map is The Lost Age's
own, with Kalt Island where Crossbone Isle is. (Claude's note, not decided: a world shared by both
books would have to settle which of the two islands stands there.)

### Kalt Island stays; Crossbone Isle gets a world of its own (2 December, playtest 97)

The user, as written: "Kalt needs to take precedence of course. It would be better if we could
just shove the map off the side of the world or move it to a new overworld altogether?"

Done as the second: while Book 1's World Map is entered by one of the three entrances of the
Crossbone visit (74, 75, 76), the map pack stands aside and the scene runs on The Broken Seal's
own world (`BOOK1_AT_CROSSBONE`, `book1/world.h`). Nothing of The Broken Seal's Crossbone is lost
that way (playtest 95's copy left out 133 pieces), and The Lost Age's map is as it was there.
(Claude's note, not decided: in a world shared by both books the same rule would serve, Crossbone
Isle being a place the ship is carried to and not one that is sailed to.)

### The map picture, to be redrawn by the user (2 December, playtest 99)

The user, as written: "Hm… let's revert, can you hand me the original r map, I want to give it a
shot myself, but I need the whole map methinks."

Reverted: the pack's map on R shows The Lost Age's picture unaltered. The user was given the
picture's source (`games/tla/src/graphics/title/world_map_picture_large.png`, 512 by 384, 240
colours) to redraw Idejima on Gondowan. When it comes back it goes in as a picture of the pack's
own (The Lost Age's must stay as it is for the original build to match), read by
`scB1MapScreenShow` in place of `RESOURCE_WORLD_MAP_PICTURE_LARGE`.

### L and R on local maps (2 December, playtest 100)

The user, as written: "can you edit the l and r commands on local maps? l should rotate party
members as well as make whatever party member is in front the active player sprite. I want r to
show a scroll wheel of the front players utility psynergies, like mind read or move or frost. The
last used psynergy for that character should remain as the next psynergy to use on tapping r.
Holding it down should display the scroll wheel. This should be apart of the QoL pack."

Built as (Claude's choices where the request left room, not decided):

- L turns the first four of the party (the four who fight), so with eight in Book 2 the reserve
  stays in reserve.
- The leader's actor is still the story's (Isaac's or Felix's); only the picture it shows changes
  (`fdQolShowLeaderAs`, `field_engine_run.c`). A script that starts sees him as himself, and he
  shows as the front member again when it ends. Swapping the actor itself would break every scene
  that moves the leader or a companion by name.
- The wheel is a small window of three names (the one before, the one chosen in yellow, the
  next), not a drawn wheel of icons.
- "Utility" Psynergy is every Psynergy the member knows that has a field effect, the same rule
  the Psynergy menu uses for what can be made a shortcut. Cure and the like are not on it.
- The last choice is kept per character as the kind of field Psynergy, in eight bytes of the
  save no code used.
- Not in a Debug file for L, where L walks through walls.

The user, later the same day, as written: "l can also pop up a scroll wheel for the party members,
that might be easier. Tapping the l button can rotate the party by one member." Done in playtest
101: held L shows the four who fight by name; the order is turned until the one chosen is in
front, so the others keep their order round the ring.

And: "We use the left and right buttons on hold to rotate the icons instead of l and r". Done in
the same playtest: both wheels turn with Left and Right while the button is held (Up and Down
still do too). The wheels show names, not icons (Claude's note: icons would need each Psynergy's
and each character's small picture drawn into the window; not done).

### The wheels as rings (2 December, playtest 102)

The user, as written: "Hm… can we make a "small" change to the UI? In the cave with Babi, you go
rotate 5 rocks and a wheel appears on the wall. Can we use the wheel instead of the menu? But
instead of colors, let's use the icons for the psynergies or the characters. And we can put a
small text box at the bottom with the name of the character or psynergy. Instead of up or down*"

Done (`fdQolWheelRun`, `field_engine_run.c`). Altmiller Cave's wheel is a ring of five things spun
round a centre, with the chosen one at the top; the rings here are built the same way. Claude's
choices, not decided:

- Psynergy: each one's menu icon as a sprite on a ring 30 pixels round the leader on the screen.
- Characters: there is no small icon of a character in the game (portraits are 32 pixels and each
  needs a sprite palette of its own), so the characters themselves stand in the ring, as actors on
  the ground round the leader; the one chosen is the one in front.
- The leader stays where he is in the middle of the party's ring, so the front member is seen
  twice while it shows.

The user, on playtest 102, as written: "I do want it, yes, you're right on track, thank you. And
this should only be active while Quality of Life is active. Can you make the rings a slight
translucent white? Maybe with transparency ~20%?"

Done in playtest 103. The rings' band is a sprite drawn in code (a quarter of it, shown four times
flipped), blended 13 parts to 3 with what is behind it. Claude's notes: the blend is set by the
wheel only where the map blends nothing of its own (most maps); on a map with its own blend the
band takes that map's. While a ring shows, shadows are blended the same and look a little
lighter. L and R were already tied to the pack; with it off they are the Psynergy menu's
shortcuts as before.

### The Playtest Ring becomes a relic (3 December, playtest 107)

The user, as written: "Can you switch the playtest rings to relics like the douse drop? During
Colosso, everything else almost disappears".

Done: item 269 is of the Psynergy items' type, indispensable, with the Douse Drop's icon, and its
effect holds while it is carried, worn or not (Claude's choice: Colosso and other scenes take off
what a character wears, so "worn" would fail there). To play a character as normal with the pack
on, hand the relic to someone else.

### A patch that needs both games (3 December, not started)

The user, as written: "If we cut this into an ips file or whatever and someone uses this on their
copy of TLA, can we make it fail unless they use our own patcher? As in we're adding all of TBS to
TLA, can we make it so they need to use our own patcher that requires a copy of TBS and TLA both to
successfully apply the patch. If they just use TLA and the patch, when they open the game, they get
a not that says to use the official patcher at…"

Claude's, not decided:

- A plain IPS or BPS made against The Lost Age alone would have to carry everything of The Broken
  Seal's that the build uses (maps, pictures, music, text), which is that game's data given away.
  So a patcher of our own that reads both ROMs is needed whatever is decided here: the patch then
  holds only what is in neither game, and everything else is copied out of the player's own two
  ROMs.
- How: the patcher checks each ROM's checksum, treats the two as one source, and applies a delta
  whose copy instructions point into either. Without The Broken Seal the copies have nothing to
  read, so the patch cannot be applied by any ordinary tool.
- The note on the screen: only useful if a plain patch against The Lost Age is also put out on
  purpose, holding our code and none of The Broken Seal's data. At power-on the game would check a
  few of Book 1's data blocks and, finding them empty, show the note and stop. Nothing stops
  someone making an ordinary patch from a finished ROM and passing that round; that one would
  carry the data and pass the check.
- Open: the address the note names; whether the patcher is a web page that runs on the player's
  own machine (nothing uploaded), a program, or both; which revisions and languages of each ROM it
  accepts.

The user, the same day, as written: "We could host the official patcher on a gitlab page".

Claude's, not decided: a static page suits it, since the patching can run in the browser and no ROM
leaves the player's machine. The repository is on GitHub, which has the same kind of page; either
works. A public page is an announcement in itself, so it waits until Pascal has made his.

Started 3 December, at the user's word: "Can you create a patcher directory? I'll get a repo made
for it on Gitlab. In the meantime time, let's get the patcher built. It needs to require both games
and the patch. You can just use mock games and a mock patch for building it out. We'll extract a
patch here when I can give this more attention."

Done: `patcher/` holds the page (`public/`), the tools that make and apply a patch, and tests run
against mock ROMs; see its README. Not done: a real patch. A trial of the maker on playtest 127
(kept nowhere) took 19 seconds and gave a 1.8 MB patch, but 2.1 MB of the build was carried in the
patch itself and only 3.3 MB was copied from The Broken Seal; the runs it carries (the longest
186 KB) have to be looked at, since any of The Broken Seal's data the build stores in another form
would be among them. The note at power-on for a plain patch is not started either.

### The chosen rowers after a load during the Kraken's attack (3 December, not decided)

The user, on playtest 111, as written: "I did notice when I loaded in to go fight the kraken. All
the other npcs below deck just disappeared, at least the ones I chose".

Claude's, not decided: read from the code, this is The Broken Seal's own behaviour, not checked on
the original ROM. The passengers chosen to row are put in their seats by the scene that plays as
the ship starts rocking (`scShipRoomsNoticeShipRocking`, which calls
`scShipRoomsInstallRowingDeckActors`). A file loaded on the rowing deck while the Kraken is on deck
arrives with its place kept (`FLAG_KEEP_PARTY_POSITION`), and that branch only starts the shaking
and the drummer's pose; nobody is seated. `games/tbs/src/scene/ship_rooms.c` has the same lines.
Seating them on a load too would be a small fix of the original's fault, of the kind the rain's
was; one call in that branch.

The user, the same day, as written: "Go ahead and fix it for everyone, not a pack fix".

Done in playtest 112 (`ship_rooms.c`, the kept-place branch of `SHIP_ROOMS_FROM_WORLD_MAP`): the
oars are put away, the crewman stood aside, and the rowers seated and turned as
`scShipRoomsNoticeShipRocking` leaves them.

### The front member hops as himself (3 December, playtest 113)

The user, as written: "Do the other sprites have a jumping animations? When ever I hop with Garet,
Ivan, or Mia, it pops into Isaac's sprite for the jump".

Done. They have the animations; the leader was shown as himself for every script, and a hop is a
script. Claude's rule, not decided: a script that starts as a scene arrives, before the player has
had the controls there, shows the leader as himself from its start; one that starts while the
player walks shows him as himself only from its first message, so a script with no text (a hop, a
push, a ladder) never changes him. A scene set off by walking onto a spot therefore shows the front
member until its first line.

### Climbing as the front member (3 December, playtest 115)

The user, as written: "What about climbing animations as well?" and, told Mia has none: "Let's
default to Isaac for missing frames, I'll see if I can get some climbing frames for Mia for you".

Done. Which poses a member has is read from the sprite sheets' animation tables
(`games/tla/src/graphics/sprite/<name>.animations.tsv`: a pose that shares its script with another
is a stand-in). Of climbing, the swing from a vine and crossing a rope: Garet has the climb, over
the top, cling, down from the top and the reach east; Jenna the first four; Ivan, Mia, Sheba and
Piers none. Nobody but the leaders has the reach west, the swing or the rope. Claude's choices,
not decided: once the leader shows as himself for a pose he stays so until he next stands, walks
or runs, so one climb is not made as two people. When Mia's frames come they go in her sheet and
her row of `QolLeaderPoses` (`field_engine_run.c`).

Pushing (3 December, playtest 123). The user, as written: "pushing I think should also use the
active character sprite if it's available", and after looking at the sprites: "There isn't a push
animation unfortunately, so let's default to Isaac's push. It looks like whatever is there is just
the standard characters walking animations."

Done: a push is made as the leader. Claude's choice, not decided: walking into a townsperson who
gives way plays the same animation and stays the front member's, so the picture does not change
every time someone is in the way.

### Turning the view to show side doors (3 December, a question)

The user, as written: "the battle system is 2d, but it features what looks like a rotating 3d
background. Could we use something like that to get a way to shift buildings slightly so we can
have like side doors and stuff?"

Not started. Claude's, not decided: the battle's turn is a flat backdrop scrolled sideways with the
fighters moved round a ring and scaled, and the World Map's is one flat ground picture turned; neither
has a building's other sides to show. A town is tiles drawn from one angle, so a turned view would
need every building drawn again from each angle. A side door can be had without turning anything:
a door drawn on a side wall in the tile set (both games do this in places) with an exit behind it.

### Missing sprite frames rendered from 3D models (3 December, a question)

The user, as written: "I can pull sketchfab models of all the characters. Including the
antagonists. Credit the artist, drop the resolution, and can we animate them and pull out the
needed animation frames?"

Not started. Claude's, not decided: workable as a pipeline (pose the model, render it small from
the game's camera angle with no smoothing, reduce it to the character's own 15 colours, clean up
by hand), but each model's licence decides whether it may be used (credit alone is enough only for
the attribution licences; "no derivatives" rules it out), a model needs a skeleton to be posed, and
a rendered frame beside the game's own drawn frames of the same character will show unless it is
touched up. A first trial worth making: Mia's climb, a back view of a few frames.

### Book 2 Prologue Skip shows the intro (3 December, playtest 125)

The user, as written: "With book 2 skip prologue on, we should display the book 2 presented by
Camelot thing, and then just cut to Felix waking up on Idejima"

Done, for a new game of Book 2 and for Book 1's end leading into Book 2.

### Rebalance packs from other hacks (3 December, not started)

The user, as written: "Before we release, I have spoken with VanishMantle and Caledor. I'll get you
the patched files for Fallen Star and Risen Star as well as GSReloaded". And: "Keep in mind,
they're paired together. Fallen Star is for TBS, Risen Star is for TLA, Reloaded is already named
for which is which. This implies that as packs they should come as a single unit for each. They're
difficulty hacks. They're rebalancing hacks that change psynergies, items, stats, loot tables and
monster drops, classes and class names, etc. Are you able to parse through them and apply the
changes as separate units?"

So two packs: Fallen Star with Risen Star, and Reloaded (both books). The hacks' files stay out of
the repository.

Claude's, not decided. Each patched ROM was compared with its clean ROM and the changed bytes
named by the decompilation's symbols:

| Hack | Base | Bytes changed |
|---|---|---|
| Fallen Star | The Broken Seal | 215,890 (file is 16 MB, with 87 bytes of data beyond 8 MB) |
| Risen Star | The Lost Age | 268,950 |
| Reloaded, The Broken Seal | The Broken Seal | 44,060 |
| Reloaded, The Lost Age | The Lost Age | 178,419 |

What changes, in the order of how readily it can be carried over:

- Tables of fixed layout: enemies, items, abilities, classes, Djinn, characters, experience,
  summons, shops, formations, encounter rules, element presets. Read out of the hack by the
  layouts the decompilation already has and kept as a second set the pack selects.
- Text: names and descriptions, read out with the game's own text decoder and compared.
- Code: small changes inside functions (Reloaded most: `btAbilityApplyToTarget`,
  `gmUnitCalculate`, `gmUnitLevelUp`, `gmBattleGetEffectBaseSuccessRate`, the AI). Each has to be
  read and written again in C under the pack's test.
- Scenes: many overlays differ throughout, being compressed; they have to be unpacked before it
  can be said how much of each really changed (the Star hacks touch dozens, Reloaded a handful).
- Pictures: Psynergy and item icons and others.

Open: which release of each hack these files are; whether both packs may be on at once (they
change the same tables, so most likely one or the other); Book 1 in this build runs on The Lost
Age's tables with its own beside them, so the Broken Seal halves need their numbers carried
across.

Decided by the user the same day, as written: "We'll need to credit VanishMantle for Fallen Star
and Risen Star, and also, we need to credit Caledor for Reloaded. And also, as patches, these
cannot be added nor removed once the game is started, and they must be mutually exclusive to each
other."

So: each of the two is a row of the Packs menu like the others (the user: "it should be a toggle
item like the other packs, just once the game is started, it can't be toggled off"), marked neither
addable nor removable as the Prologue Skips are, and so fixed for the file once it has started,
through the hand-off into Book 2; each names the other as a conflict; VanishMantle is
credited for Fallen Star and Risen Star and Caledor for Reloaded.

Claude's, not decided: where the credit shows (the pack's notes in Extras, the credits roll, the
patcher's page and the README are the candidates; all four would be the safe reading).

The user, later the same day, as written: "The next big project I think is bringing in the
modifications within GS Reloaded as a pack. We need to state that it's with permission from and
created by Caledor. That can be in the extras. I would make the extras menu scrollable and detail
each pack individually there."

Done (playtest 129): Extras scrolls and has a row for each pack, which shows that pack's notes.
The Reloaded pack's notes are to say it is Caledor's work, included with their permission.

Claude's, not decided: Reloaded first, its Golden Sun half before its Lost Age half. Counted from
the two ROMs (record sizes partly guessed, so the counts are rough): in Golden Sun it changes 133
of 324 items, 292 of 519 abilities, 159 of 165 enemies, 96 of 203 classes, 28 Djinn records, 5 of
8 characters, 20 of 35 shops and 41 of 44 element presets; in The Lost Age 272 of 516 items, 460
abilities, 341 of 380 enemies, 216 of 244 classes, nearly every Djinn record, all 8 characters, 30
of 32 shops, 257 formations, 99 experience entries and 3 summons. Book 1 here runs on The Lost
Age's tables with its own beside them, so the Golden Sun half's records have to be carried across
to this build's numbering.

The user, 4 December, as written: "Perfect, let's get them in then I think."

Started (playtest 130): the Reloaded pack's row, its notes with the credit, and for Book 1 its
classes, characters and the three rules of its stat code that those tables need. Found on the way:
Reloaded's tables are written for its own code (its class multipliers are twentieths), so no table
can come in without the code that reads it, and much of the hack is code. See docs/packs.md, "The
Reloaded pack".

### Free roam: an opened world and larger places (4 December, not started)

The user, after the release, as written: "I think in order to facilitate future ideas, we'll want
to have the next edit be a free roam one. Let's open up the world and expand out the towns and
cities and other locales. How confident are you in creating maps based on images?"

Claude's, not decided: a map here is more than its picture (tiles from a limited set, two layers,
heights and collision, exits, events, actors), so a picture gives the look and the layout and the
rest has to be said or drawn as well. Turning a picture into tiles is work for a program, which
can be checked exactly; judging a layout by eye from a picture is the weaker part. A first trial
on one small place would show what the user's pictures need to carry.

The user, the same day, with a picture of Vale drawn out larger (91 by 138 cells, in Vale's own
tiles and colours), as written: "Here's an example of a map of vale expanded out. There are a
couple flaws in the map that make some parts inaccessible." And: "Free roam will need to require
the book 2 map I book 1 pack and be mutually exclusive with the reloaded and star packs".

Decided, then: Free Roam is a pack that needs Book 2 Map in Book 1 (`GS_PACK_WORLD`) and cannot be
on with Golden Sun: Reloaded or Fallen & Risen Star. In the pack table that is `needs` of the
World pack's bit and `conflicts` of the other two (docs/packs.md); it would be the eighth pack,
the last bit of the first byte.

Claude's, not decided: whether it can be added or removed once a file has started. The World pack
can be turned off on a started file, and turning it off turns off whatever needs it, so if Free
Roam is to be fixed for a file the World pack is in effect fixed with it (the menu refuses a
change that would take a fixed pack off). Measured from the picture: 99.7 percent of its pixels
are exact GBA colours and 98.2 percent Vale's own palette, on the 8-pixel grid from 7 pixels
down; a map is at most 128 cells a side (`MAPGRID_SIZE`), so 138 rows are ten too many for one
scene, and a scene's upper layers share that grid.


The user, on the 138 rows, as written: "Luckily, Vale is already in two areas, north and south 3
if you include Kraden's house". So the larger Vale stays the game's separate scenes (`b1_vale`,
`b1_vale_plaza`, `b1_vale_kradens_cottage`), each within the 128 cells. Not yet said: where in the
picture one scene ends and the next begins.

Measured further: the picture cannot be turned into a map as it stands. Its 12,467 cells of 16
pixels hold 10,312 different ones and 28,825 different 8-pixel tiles, where a scene has at most
4,096 blocks and about 1,500 tiles; about a quarter of it is the game's art exactly, parts sit 1
to 7 pixels off the grid, and about a quarter matches little.

The user, 4 December, as written: "First, let's not change the prologue scene with the rain. And
then what if we take this approach instead. Rather than matching pixel for pixel, can you get an
idea of what each tile is supposed to represent? Grass, tree, stair, wall, house, etc. Then we
match those?"

Decided, then: `b1_vale_prologue` (the night of the storm) is left as it is, with the pack on or
off. The picture is read for what each cell is, and the map is built of Vale's real blocks to
that plan; it will not be the picture pixel for pixel.

Claude's, not decided: a first rough reading by colour alone named 85 percent of the cells (grass
37, trees 20, cliff faces 18, water 5, roofs 3, paths 2) and puts the river, the terraces, the
woods, the ponds and the houses where the picture has them. The 15 percent it could not name are
the parts that matter most for walking: cliff tops and edges, stairs, bridges, fences, waterfalls,
house walls and doors. Proposed: name those by comparing each cell with Vale's own blocks, whose
kinds are known; put houses, bridges, stairs and the like down whole, copied from the real Vale,
at the places the picture has them, not cell by cell; take heights from the terraces (each cliff
face is a step down); then walk the result with a program from the entrances, which finds the
places that cannot be reached, the picture's flaws among them, before anyone plays it. People in
the picture give only where someone stands. A first trial on the smallest part, Kraden's cottage.

The user, 5 December, on what Free Roam is, as written: "The next pack is going to be free roam.
Effectively, I want this mode to start with all 8 characters, all equipable psynergy granting
items, and all story flags finished. It should require the book 2 map in book 1, and the end
battles in the lighthouses should be disabled. Additionally, the boat should be sitting just
outside Vale, the player should start standing in the plaza and a mountain should be missing that
should allow us access to the wider world outside of Angara. All locations should be available,
etc."

And on where it is to go: "Eventually I want to include bigger towns, villages, and cities, like
the vale image we've been working on, and I want to change locale displays such that every map is
only ever the max map size divided by 9. That way we can always just display the map the player
is on and the eight surrounding maps. Loading screens can still happen when going up and down
stairs, but ideally, I want to eliminate loading screens between things like Kraden's house and
the vale map and the vale cave entrance map. So even though each map is smaller, each map also
becomes seamless with the surrounding maps."

Claude's, not decided:

- The start is close to what a Debug file already does (a preset party, kits, a chosen scene), so
  the first Free Roam can be small: a new file with the pack begins in Vale's plaza with the eight,
  the Psynergy items, and a list of flags set.
- "All story flags finished" needs a list made place by place. Finished does not mean every flag:
  some places end worse than they began (Vale itself, at the end of The Lost Age), and a flag set
  can take people or doors away. Proposed: each place in its settled state after its own story,
  the lighthouses' last battles marked as fought.
- "All locations" is the large part. The Book 2 Map in Book 1 pack shows The Lost Age's map with
  The Broken Seal's 81 places on it; The Lost Age's own places are drawn but cannot be entered
  from a Book 1 file. Entering them means one file that runs scenes of both books, which nothing
  does yet (a file is of one book; its flags, its scene numbers and its messages are that book's).
- The boat by Vale and the missing mountain are changes to the map's cells with the pack on; Vale
  is inland, so where the water is to reach it has to be chosen on the map.
- The nine maps: a scene's grid is 128 cells a side, so nine maps of up to 42 by 42 fit it, which
  is the arithmetic of the idea. What it asks of the engine: the nine share one set of tiles and
  colours (about 1,500 tiles, 4,096 blocks, 14 palettes between them); stepping over an edge moves
  the grid by one map and loads three new ones while the game runs; each map's people, events and
  exits come and go with it; the memory for nine maps' people. The World Map is drawn by other
  code, so town to map stays a loading screen. The enlarged Vale (91 by 138) would be twelve such
  maps, three by four, cut on the 42-cell lines, which settles where its seams go. To be proven
  first on the smallest case: Vale, Kraden's cottage and the cave entrance.

Proposed by Claude, 5 December, and agreed: the order is (1) the Free Roam start with the first
game's places only, (2) the boat and the missing mountain from a picture the user approves, (3) a
seamless trial on Vale, Kraden's cottage and the cave entrance, (4) the enlarged Vale cut on the
42-cell lines, (5) The Lost Age's places in the same file. "Finished" is each place in its
settled state after its own story, the lighthouses' last battles marked as fought, from a list
drafted place by place with the doubtful ones put to the user. Free Roam is fixed once a file
starts, which fixes the Book 2 Map pack for that file too.

The user, 6 December, as written: "Yes, you are correct on everything. Eventually, I think free
roam will become the base for expanding or adding additional stories. Like if a town is now 3x4
map areas, a small map edit could make it so only 7 of the twelve are accessible without really
changing much, so the power is there to condense or restrict total playable area as needed
without tossing the whole world or duplicating scenes, just small edits with flags. But you have
the right idea in everything."

Started (playtest 142): the Free Roam pack's first step, the start. Chosen by Claude where the
user had not said, and put to the user: level 30 for all eight; no Djinn, equipment or coins
beyond what each starts with; Sol Sanctum left shut; Lalivero left as before the lighthouse so
its gates stay open; the settled state of each flag as listed in
tools/gs-packs/free_roam_flags.tsv. See docs/packs.md, "The Free Roam pack".

The user, 6 December, as written: "Keep in mind that this free roam should effectively be all of
book 1 rebuilt into book 2"

Claude's reading (Claude's, not decided): the Free Roam world is The Lost Age's world with the
whole of The Broken Seal inside it, so where the two games have a thing each, Free Roam takes The
Lost Age's and Book 1's places are fitted to it, not the other way round. What that changes:

- The boat is The Lost Age's own ship, sailed by The Lost Age's own World Map scene
  (`games/tla/src/scene/world_map.c`: boarding, landing, later flight). A Book 1 file runs Book 1's
  World Map scene, which knows only the Tolbi-bound Ship, so a copy of the ship put into that
  scene would be work thrown away. A Free Roam file's World Map should be The Lost Age's scene,
  with Book 1's 81 places entered from it.
- That is the start of stage 5 (both books' scenes in one file), brought forward: a scene's book
  has to be the scene's, not the file's (the engine asks which book in some 109 places), and the
  file needs both books' flags side by side, since the two number theirs over the same range.
- Packs 142's start (a Book 1 file) stays as the way in until that is built.

Found while looking at the map for stage 2 (6 December; from the map's own collision data, a
point every 4 pixels, not walked in the game):

- With the bridge south of Vault whole, the west coast by Vale can already be walked to: south
  over Vale's bridge, over Vault's, west, then north over the bridge at the river's mouth. It is
  some sixty cells; through the mountain at F5 it would be about twelve.
- A mountain cannot be taken off the map by emptying cells. Each is drawn across both layers,
  the layers' cells are made of 256 small tiles a layer, and the mountains overlap, so the ground
  under one and the hidden side of its neighbour have to be made up from the tiles the map has.
  To be shown to the user as a picture, before and after, before it is built.

The user, 6 December, on the picture of the mountain removed, as written: "Can you fill the gap
with a path to connect the two spots and trees otherwise? It looks great, and that should allow
the boat to go between the two areas. Otherwise yes, it looks great!"

Done in playtest 143: the road runs from the coast road through the gap to the road by Vale, with
trees on both sides (docs/packs.md, "The Free Roam pack", The map). (Claude's, not decided: "the
boat to go between the two areas" is read as the party walking between the boat's coast and Vale;
the gap is land, and no water was added.)

The user, 6 December, as written: "The boat can't fly over trees, so a path is needed"

So "the boat to go between the two areas" meant the flying ship itself: the road through the gap
is its way from the sea to Vale. Done in playtest 144: the forest beside the road is cleared so
that the ship's rule for flight (grass, sand, water; not forest or mountain) is met from the coast
to Vale's gate. (Claude's earlier reading above, the party walking, was wrong.) This also says the
Free Roam ship is to have its wings from the start (Claude's, not decided).

The user, 6 December, as written: "So wait… are you starting in book 1 and porting everything to
it?" and, after Claude set out the two ways (a Free Roam file stays a Book 1 file and takes Book
2's things one at a time; or it becomes a Book 2 file that Book 1's 81 places are added to, with
both books' flags side by side): "That makes sense, let's keep going"

Claude's reading (Claude's, not decided): the ship being added to the Book 1 file goes on, so
there is a boat to try soon, and the Book 2 base is where Free Roam is headed; its groundwork (a
second set of flags in a file, a scene knowing its own book) starts now. To be confirmed with the
user, since "keep going" could also have meant only one of the two.

The user, 6 December, as written: "We want to start with all 72 djinn in the player inventory"

Done in playtest 148. Chosen by Claude where the user had not said: each element's Djinn go to
its own two Adepts, nine each, and are set (not on standby), so each of the eight starts in the
top class of their own element.

The user, 6 December, as written: "There should be no djinni to find the free roam"

So it is since playtest 148, by the code: every Djinni placed in either book's scenes (95 rows)
appears only while its found flag is clear, the one placed always (Cannon, on Dehkan Plateau) is
taken away by its scene when found, and The Lost Age's six met as battles on the map are behind
the same flags. All seventy-two flags are set at the start. Not played place by place. Still to
look at with The Lost Age's finished-story list: scenes that hand a Djinni over in the story
(Piers' two at Kibombo, the reunion) would still play, giving nothing.

The user, 6 December, as written: "Frankly, I think every treasure chest should be removed
completely. Every gate open, even the Kaylay tunnel that's typically guarded."

Taken up (Claude's reading, not decided): for Free Roam only. "Chest" is read as chests and
Mimics; Psynergy Stones and the summons' tablets stay, and the finds in jars, barrels and the
ground stay until the user says. "Every gate open" is read as every guard, gate, locked door and
blocked way in both books that the story opens or that a chest's key opened, since the chests are
gone; it is the same work as the finished-story list for The Lost Age's places.

The user, 6 December, on the gates, as written: "As in, when Hammet goes past the guard he opens
it. It should be in that open state" and "Not just gone entirely"

So a gate is to be as the story leaves it once opened (the guard stood aside, the gate drawn
open), not taken off the map. That is what the story's own flags give: Kalay Tunnel's is
`FLAG_KALAY_TUNNEL_OPEN` (0x915), set in the Free Roam start since playtest 142. Where a gate has
no opened state of its own in the game, it is to be put to the user rather than removed.

Chests done in playtest 149 (docs/packs.md, "No treasure chests"). For the user to decide, the
other finds left in place: The Lost Age has 44 on or in the ground (the story's own among them:
the prongs, the Red Key, the Dancing Idol), 33 jars, 24 barrels, 14 boxes, 5 ponds and a grave;
Book 1 has 26 jars, 30 barrels, 5 boxes, 3 ovens, 2 beds, a grave, a pillar and one on the ground.

Gates done in playtest 150, by the stories' own flags (docs/packs.md). Put to the user: Prox left
in its storm; Alhafra as after Briggs sails; Air's Rock and the lighthouses' rooms unsolved;
Lunpa's south gate, Lalivero's wharf and Sol Sanctum's inner portal shut; the four tablet
Psynergies taught at the start; Sol Sanctum's warning man moved aside to a spot of Claude's
choosing.

The user, 6 December, as written: "Yes, Book 1's lands should have its encounters. Not all of
those are in book 2, so they should be ported if necessary. Yes, no items in jars, barrels or on
the ground. Though examine text can remain. FR is a great substitute for B1 and B2, let's keep
it." and "Would it be better to lower the map size to 32x32 instead of 42x42?"

Decided by that: on the World Map, Book 1's lands have Book 1's battles in a Free Roam file; the
finds in jars, barrels, boxes and the ground give nothing in Free Roam, the line shown on looking
staying; the File Screen's "FR" stays.

On 32 by 32 (Claude's answer, the user's to decide): yes, better. A scene's grid is 128 cells a
side, so 32 divides it exactly (four by four) where 42 leaves two cells over. A background's tile
map on the GBA is 512 pixels a side, which is 32 cells of 16 pixels: a 32-cell map is exactly one
of the screen's own maps, and the World Map's tiles are 512 pixels too. Nine maps of 32 take 96
of the 128 cells, which leaves a spare row and column of maps to load the next ones into before
the old are let go, so crossing an edge need not wait. A crossing loads three maps of 1,024 cells,
not three of 1,764. The cost: more maps for the same place (the enlarged Vale, 91 by 138 cells,
is fifteen maps, three by five, not twelve) and so more edges for people and events to be handed
across. The seams fall on 32-cell lines.

The user, 6 December, on what playtest 150 left for them, as written: "Kill the prox storm,alhafra
is correct, the lighthouses and rocks inner rooms are fine. We should open Lunpa's South Gate.
Agreed on both Lalivero's wharf and Sol Sanctum. Everything looks good, thank you"

Decided by that: Prox is to be without its storm in Free Roam (without the clan barring the road
north or the farewell that leads to the credits, which the lit-beacon flag brings; to be done by
a test in the scene if the flag cannot be split); Lunpa's south gate is to be open, though the
game never opens it, so its opened look has to be made; Alhafra stays as after Briggs sails; Air's
Rock and the lighthouses' inner rooms stay unsolved; Lalivero's wharf and Sol Sanctum's inner
portal stay shut. The 32-cell map size stands unless the user says otherwise.

The user, 6 December, as written: "We'll drop it to 32x32. Think that'll make it so interiors
won't need loading as well? That might be too much to ask."

Decided: maps are 32 by 32 cells. On interiors (Claude's, not decided; nothing measured yet): the
grid holds sixteen maps of 32 and the nine in view use nine, so up to seven more can be held at
once, which is room for the insides of the houses on the map the party stands on. Going through
a door would then be a move within the grid, with no map to load. What decides it is not the
grid but the pictures: a scene has about 1,500 tiles and 14 palettes, and a house's inside (floor
boards, furniture) would have to share them with the town outside, or be swapped in during the
door's short fade. And a house's people and events are another scene's code today, the same thing
the seamless trial has to solve for the neighbouring maps. So: likely for small one-room houses,
unlikely for palaces, inns with floors and dungeons, which keep a loading step (stairs may load,
as the user said at the start). To be measured in the trial on Kraden's cottage, inside as well
as out.

Done in playtest 151: no finds, Book 1's battles in Book 1's lands, and the checks (docs/packs.md).
For the user: an ordinary Book 1 file has no place to wake after a lost battle either (it goes to
the title); the fix was kept to Free Roam, and can be given to every Book 1 file.

The user, 6 December, as written: "Let's add it as a feature to the QoL pack, yes. Also for Free
Roam, let's give the player all summon tablets and remove them from the overworld. Same with
psynergy stones."

Decided by that: Book 1's places to wake after a lost battle are part of the Quality of Life pack
for an ordinary Book 1 file (Free Roam has them regardless); a Free Roam file starts with every
summons the tablets teach, and no tablet stands anywhere; no Psynergy Stone stands anywhere
either. (Claude's reading of "same with psynergy stones": they are removed; there is nothing of
theirs to give.)

### Editing maps by hand (6 December, not started)

The user, as written, on seeing the tidied trees by the removed mountain: "Hm… we need a way for
me to make manual edits to the maps easier :-/"

Claude's answer on editing maps by hand (not decided): Tiled, the free map editor, with a script
to put a map and its tiles out as a Tiled file and one to read the saved file back into the
project's own lists; the tile pictures stay on the user's machine, out of the repo. Or an editor
page of our own, which takes longer. Asked of the user: whether Tiled may be installed, and which
maps first (the World Map round Vale, or Vale itself).

The user, 6 December, as written: "We can keep the are around prox as it is. we can update the
QoL description, and the fortress guards lines can be generically updated to a kind of gruff
bandit sort of welcome. Hm… How big is tiled?"

Done in playtest 153. The guards' lines are Claude's wording, for the user to change: "Hmph.
Visitors. Go on in, then. Just keep your hands to yourselves." and "Welcome to Lunpa Fortress.
Watch your purse in there... Heh. Only joking. Mostly." Tiled is a download of about 37 MB.

The user, 6 and 7 December, as written: "It's not downloaded, but yeah, we can work with tiled."
and "… I don't know if this is possible… but could we make a map editor that saves maps I can
pass back to you?"

Built, 7 December: `tools/gs-maps/world_tiled.py` (export to Tiled, import back), for the World
Map in a Free Roam file; Tiled installed on the user's Mac (99 MB). The saved file is the thing
passed back: it lies in the project's out/tiled folder, and the import reads it. Not built: the
same for the places' own maps (Vale and the rest), and anything for editing on the phone.

### A map editor inside the game (7 December, not started)

The user, as written: "And what I mean is, can we make a way for me to edit maps, then save the
game. And then I send you the save and you read it and use the save to build the map into the
game?"

Claude's answer (not decided): yes. An editing screen in the game (under Debug or as a pack):
the map seen from straight above, a cursor, the layer's tiles to pick from, A to place, and the
edits kept in the save; a tool on the Mac reads them out of the save file the user sends and
writes them into the project's lists, as the Tiled import does. Room for the edits: a save has
an unused part of 12 KB (the fourth of its five places, read by nothing) and an unused sector of
4 KB, enough for well over a thousand changed cells, to be proven before it is relied on. The
edits could also be shown at once in the game, so a change is seen where it will be. Slower to
paint large areas with than Tiled, since it is worked with the buttons; good for touching up
what is seen while playing. The World Map first; a place's own map (bigger sets of tiles) after.

The user, 7 December, as written: "Yes, this is good, thank you. Very unorthodox. But helpful. We
can just tackle small bits one at a time. It does make me wonder a couple things. If we break
maps into 32x32 chunks. And a script in the original map went passed that… will the map break?
And also, is there a chance we can put a button that kills the remaining two save files and
gives all three save files data into one save file so I can pass you much more data? Like there
are three files normally, but if I go into extras or settings, I can squash saves into one file?"

Claude's answers (not decided):

- Scripts and 32-cell maps. A scene's grid is 128 cells a side, which is four maps of 32 by four:
  every one of the games' own maps fits in it whole. So for a place kept at its own size, a
  script that walks someone or pans the view across several 32-cell maps need not break: while a
  script runs, the loading of maps by where the party stands is held, and the maps the script
  reaches are kept in. What does need care: a place made bigger than 128 cells (the enlarged
  Vale is 138 down) cannot be in the grid whole, so its scripts must keep to what is loaded or
  name the maps they need; a script's positions, exits and step regions are numbers in the old
  map's space and must be carried into the new; people belong to a map and come and go with it,
  so one a script calls from far off has to be brought in first. The seamless trial is where this
  is proven, on Vale.
- More room for edits. The cartridge has five places of 12 KB for three files (two are spares the
  saving rotates through) and the unused 4 KB. Keeping one file and one spare would free three
  places: about 40 KB with the 4 KB, some ten thousand edits against one thousand. An Extras
  action could do it: it asks, erases files 2 and 3, and marks the cartridge so that saving
  keeps out of those places. It means changing where the game writes its saves, which is the
  code a mistake costs most in, so: after the first editor is proven, and when the room is in
  fact short (a town's maps will need it; World Map touch-ups sent a bit at a time will not,
  since each sending can be built in and forgotten on the cartridge).

The map editor in the game is built (playtest 154), for the World Map in a Free Roam file; see
docs/packs.md, "The map editor (in the game)". Departures from what Claude first told the user:
an edit is a whole cell and 510 fit (not about a thousand small tiles); the view is steeper, not
from straight above; the entry is hold L, then Select.

The user, 7 December, on the editor, as written: "This is really cool. I'm currently trying to
undo the changes made to the trees around the mountains in vale. I can conceivably just paste in
the correct changes instead of removing the trees entirely. One change I'd like is that when I do
L+R+Start, it kills all changes. I'd like a way to create checkpoints between pastes so that if I
do L+R+Start, I only remove all edits to the last checkpoint. Can you add that feature and re add
the messed up trees around vale?"

So: the map west of Vale goes back to how playtests 144 to 151 had it (the road and its clear
corridor, with the cut-off trees still there), for the user to mend by pasting; and the editor
gets checkpoints.

The user, 7 December, as written: "Very good, this is super helpful, I think next is the 32x32
map sizes now with continuous map generation?" and "I was also thinking about interiors. Since
you can load into memory 16 different maps roughly speaking. Would a calculation to the nearest
interior map be expensive? Then we just always are checking whose closest and we load that map
and some of the surrounding if needed?"

Claude's answer on interiors (not decided): the calculation is cheap, a few doors to compare each
time the party moves a cell. The cost is the loading itself (unpacking the map, and the inside's
pictures and colours if they are not already in memory), which can be spread over several frames
while the party is still walking up to the door. With nine of the sixteen 32-cell places taken by
the outdoors, seven are spare, so the nearest one to three insides could be kept ready. To watch
for: two doors equally near swapping back and forth (keep the loaded one until another is
clearly nearer), and the pictures' budget. A survey of the engine and of Vale's maps is running;
the insides are part of it.

The user, 7 December, as written: "It would be really nice to get this implemented, but keep in
mind that a future project will be swapping out the hardware for the DS's hardware. This will
eventually give us the complete flexibility we need"

How Claude takes it (not decided): the seamless maps are built for the GBA now, but so that they
carry over. What a place is cut into, where its people, doors and events sit, and which maps
neighbour which are kept as data that does not depend on the GBA's limits; the limits themselves
(tiles and colours in memory at once, how many maps are held) are met plainly on the GBA, with a
short fade or a swap where they bind, and not with costly tricks that the DS's hardware would
make needless.

## Free Roam: level 60, and not with the Prologue Skips (2026-12-07, done in playtest 159)

The user: "Under free roam, can you make everyone level 60 and can you make it so the pack is
mutually exclusive with the Skip book 1 prologue and Skip book 2 prologue"

## Map editor: pick a tile and paint (2026-12-07, not started)

The user: "It would also be nice to have a way to select a tile from the current tile set and
paint directly instead of just copy and paste."

(Claude's, not decided.) Two sizes of this:

- A picker of the map's own cell pictures (a town has a couple of thousand; shown as a scrolling
  sheet, as Tiled's is), painted one cell or a filled rectangle at a time on the chosen layer.
  An edit is one 8-byte entry (map, cell, size, layer, picture number), so it fits the present
  list; walls and heights are still set by copying ground or by a small ground brush (wall /
  open / same as a cell pointed at).
- Painting with the 8-pixel tiles themselves, making cell pictures the map does not have. The
  picture table then has to grow from the cartridge's edits, and the Mac tool has to add them
  to the map's table; more work, and wanted for new chunks.

To be built after the chunk streaming basis is in, since both touch the editor and the build.

The user, asked whether the 8-pixel version was meant from the start (2026-12-07): "Yes please,
I think we’ll probably put a sprite editor in next where we can paint the sprites and tiles
themselves by selecting colors and then drawing them on an enlarged image and seeing the actual
size off to the side after."

So: the editor paints with the 8-pixel tiles (the second size above), not only with the map's
existing cell pictures. After it, a pixel editor in the game for sprites and tiles: colours
picked, drawn on an enlarged picture, the actual size shown beside it. Not started.
(Claude's, not decided: new pixels need room on the cartridge, 32 bytes a tile, so the "squash
saves" room comes in with the pixel editor; a palette's colours would be edited there too.)

## Room for the pixel editor's data (2026-12-07, not started)

The user: "What if we do a brief branch, that only I use that allows the pixel editing or we
save data into some of the free space. Say the last 5 MB of space, can you save pixel and image
data to them directly and have it still be apart of the .sav?"

(Claude's answer, not decided.) The ROM's free space cannot be written by the game: on a
cartridge and in an emulator the ROM is read-only, and the .sav is only the cartridge's save
chip. The room has to come from the save chip: (a) the larger chip the GBA also had, 128 KB in
place of 64 KB, which doubles the .sav and keeps the three files; (b) the two files given up
("squash saves"); or both. An editor-only build (a build flag, as GS_PLAYTEST is) can carry
this so that a release keeps its ordinary saves. And since each round's edits are baked into
the ROM on the Mac, the chip only has to hold what was drawn since the last bake.

## Paint mode: hold B to copy several tiles (2026-12-07, not started)

The user: "On the paint tool, you can press B to copy which is great, can you make it so the copy
select starts when B is pressed and it copies until B is let go? So I can press and hold B, move
through several tiles and let go, then go press A somewhere else to copy the whole selection?"

(Claude's, not decided.) A tap of B stays the one-tile pick-up. Held and moved, B marks a
rectangle of 8-pixel tiles on the paint layer; letting go takes it as the pen; A lays the whole
rectangle with its corner at the cursor. Kept on the cartridge as one entry a stamp (mode 7:
source and destination in quarter cells, width and height up to 16, the layer), not one a tile,
so a stamp costs one of the 510.

## Free Roam chosen as a book, not a pack (2026-12-07)

The user: "Excellent, let’s get the new chunk button in and then the pixel editor. Let’s also move
free roam out of the packs and put it in the books. So New Game -> The Broken Seal or The Lost
Age or Free Roam"

So: New Game asks The Broken Seal, The Lost Age or Free Roam; Free Roam leaves the Packs list.
(Claude's, not decided: inside, a Free Roam file stays what it is, the pack's bit and the World
pack's set by the choice; the packs that do not go with it are not offered for such a file.)

## Quality of Life: L shows and turns all eight (2026-12-07)

The user: "With QoL mode on, L displays the party. This should display all 8 characters and rotate
through all of them instead of just the lead four. That will need to be fixed."

## No fixed size for a place (2026-12-07)

The user, on the editor's "8 chunks each way": "I can only grow to 8x8 chunks per area? That
seems… arbitrary? Like I get the bit significance of it, but why is that limiter on? I was
thinking breaking chunks into 32x32 areas would remove limiters like that. In the long term, I
tend to have us build a dungeon generator. Certainly 8x8 is large, but why limit it?"

(Claude's.) The limit is not the streaming's: it comes from the edits' entries, which keep a
cell's column and row in a byte each (and a stamp's in quarter cells). To be lifted by widening
the entries' coordinates. Limits that remain by nature: a scene's own positions reach about 2,000
cells from its corner (the engine's fixed-point pixels), and a place has one tileset (1,536
tiles), one palette (14 rows) and 4,095 cell pictures however many chunks it has; a generator or
a very large place will want those per group of chunks.

## Extras: the editor save made clear, and "consolidate the save files into one" (2026-12-08; built the same day, editor build: docs/bigsave-test.md, "One save file")

The user: "On top of the bigger save files, we should update the extras to make the option more
clear, as well as add a consolidate save files into one. With a note that it will delete all
saved data. Afterwards all saved files should be merged into a single save file we can work
with. That will triple the amount of space we can work with on top of the larger save files
into the emu."

(Claude's, not decided.) The numbers: the first bank's fifteen save sectors are five places of
three sectors (12 KB); three files and two spare places, a save being written to a spare place
before the old copy is let go. One file needs two places, so consolidating frees three places,
36 KB. The editors have 64 KB (second bank) and 4 KB now; with it about 104 KB, half as much
again, not three times. Editor build only.

The user, on playtest 170's "8 chunks tall remains the limit" (2026-12-08): "The size limit needs
to be fixed at some point, we shouldn’t be restricted to 8 or fewer chunks vertically". To be
done: the layer's start in the grid no longer kept as rows times 128 in 16 bits (or the window
re-based so that the number stays small), and the places' cells linked where the ROM has room.
(Claude's, not decided: best done with the planned replacement of the map display code, since
both go through the same ninety places.)

## Sprite editor: how it is browsed (2026-12-08; built the same day, editor build: docs/editing-maps-by-hand.md, "The sprite editor")

The user: "Let’s get the sprite and tile editor in" and: "With respect to the sprite editor. For
characters and objects, we should be able to select the character or object by scrolling left
and right. We should be able to scroll through the animation kinds using up or down, and we
should be able to scroll through the animation frames using l or r. We should also be able to
load a frame into a slot. Like if ive selected Garet pushing, I should be able to select the
Isaac pushing frame and then be able to edit it from there.."

So, a browser: Left/Right the character or object, Up/Down the kind of animation, L/R the frame;
then the frame is drawn in the same pixel screen as a tile. And "load a frame into a slot": with
a frame chosen (Garet pushing), another's frame (Isaac pushing) is picked and copied in, to be
edited from there.
(Claude's, not decided: a frame is far bigger than a tile, about half a kilobyte and more, so
the save's room counts here and the consolidating of the save files comes in with it; where the
two sprites differ in size or colours the copy has to say what it does.)

## Sprite editor: adding animations a sheet lacks (the user, 8 December, after playtest 173; built the same day: docs/editing-maps-by-hand.md, "Giving a character an animation it lacks")

The user's words:

> One of the things I’d like in addition are the option to add additional animations. Like if
> look at Isaac and Felix, they have a comprehensive set of animations, some of which are missing
> from other characters. It would be nice to have a way to do something like adding a push
> animation to Garet, or climbing to Mia, etc.

(Claude's, not decided.) How it could work: on an animation the sheet fills with another pose
(the ones shown with `?` or `=N`), a menu row "Give This Its Own Frames" takes a leader's
animation as the pattern (Isaac's or Felix's: the same number of steps, timings and facings) and
makes new frames for it, each started from the leader's frame with its colours matched to the
character, to be redrawn one by one. The new frames and the animation's new script are kept in
the editor save and shown in the field; the baking tool adds the pictures to the sheet and the
script to its table. Once baked, the Quality of Life pack's list of poses a front member lacks
(`QolLeaderPoses`) drops that pose, so the leader no longer turns into Isaac or Felix for it.
Room: a pose is many frames (Push is 6 steps in 5 facings, 30 frames, about 10 KB), so the
editor save holds four or five new poses at a time before they are baked.

## The editor build as a patch of its own in later releases (the user, 8 December)

The user's words:

> All is well. I imagine future releases, I can distribute the patch for bigsave with a
> description of what it can and can’t do. But when we transition to the nds in the distant
> future, most of these limits will be lifted, let’s continue with the plan for now

(Claude's, not decided.) For that release: a second patch beside the ordinary one, and a page
of what the editor build holds and its limits, drawn from docs/editing-maps-by-hand.md (the
128 KB save chip an emulator must honour, one-way save formats, the room for edits, tiles and
frames, places 8 chunks tall, saves not to be shared between the two ROMs once consolidated).
Nothing to do now.
