# Camp System

Design document by Tarosie, 1 December 2026. Not started. The sections up to
[Open questions](#open-questions) are the design as written; [Notes against the repo](#notes-against-the-repo)
at the end is commentary added when the document was filed.

## Purpose and design pillars

Camp gives the party a place to sit down and talk, the thing the original games never allow, and
earns its complexity by solving four problems with one mechanic:

- **Character silence.** Outside plot beats, the party never speaks. Camp is embodied banter:
  conversations you walk over to as each character, not a cutscene or a menu.
- **World-map Djinn.** The weakest Djinn implementation in the originals is a battle popping out of
  an invisible tile. Camp gives those encounters place and ritual.
- **Psynergy modification needs a home.** The usage-counter rework needs a diegetic location that
  isn't a menu. The fire is where you reshape your power.
- **Pacing.** Plot only moves in towns and dungeons, so every conversation is load-bearing (the
  Saturos silence, the contrived Tolbi vouching). Camp is a third space where words are optional,
  which is what lets familiarity feel earned.

**Governing pillar:** a mod stays convincing when it obeys the original's grammar and extends its
vocabulary. The overworld remains the atlas; camp is the zoom level. Nothing in this system changes
Golden Sun's scale. It adds resolution only where the player chooses to dwell.

## Core loop

1. **Resupply in town.** Provisions are cheap stock at inns and general stores; each party member's
   pack slot holds one.
2. **Make camp on the overworld.** Camping consumes one provision from any pack (Djinn campsites:
   free). The game generates a small nighttime camp map matching the local biome and geography.
3. **Dwell.** Walk the camp as any character: talk to the others, forage, solve the map's psynergy
   puzzles, cook, modify psynergy at the fire.
4. **Break camp.** Time advances to morning; the party is rested. Return to the overworld.
5. **Repeat** until provisions run out. A party of N camps N times before the next town, more if
   they forage well.

The loop's job is rhythm: towns and dungeons move the plot; camp is where the journey breathes
between them.

## Camp map generation

The camp map is the system's zoom lens: one overworld tile rendered at location scale.

- **Biome matching.** The overworld tile under the camp selects a biome set (plains, forest, desert,
  coast, mountain, snowfield, swamp). The merged cartridge uses one biome table spanning both halves
  of Weyard, with no duplicate content between the GS1 and GS2 regions.
- **Layout variants.** A few hand-built layouts per biome, selected by local geography (river
  adjacency, elevation, coastline) so consecutive camps in one region don't repeat.
- **Nighttime by default.** Night is a camp phenomenon (see [Scope rulings](#scope-rulings-settled)).
  The camp map is where the game's night aesthetic lives.
- **Tent-quality scaling.** Higher tent tiers generate larger maps with more forage and puzzle spots
  and enable visitor arrivals (see [Provision economy and equipment](#provision-economy-and-equipment)).

New geography keeps camp novel even when no new banter is available. The variant pool is the
backstop against camps feeling dead.

## Camp activities

- **Party conversations.** The player can take control of each party member individually and walk
  the camp as them. Conversations are embodied (Ivan's talk with Mia is something you walk over to
  as Ivan) in the spirit of Normandy loops or Fire Emblem supports, but in-engine. The banter pool
  unlocks by story chapter, not by camp count (see [Pacing and tuning](#pacing-and-tuning)).
- **Foraging puzzles.** Each camp map hosts small biome-specific psynergy challenges: Growth on the
  berry vine, Frost on the stream to reach the fishing spot, Move on the boulder over the root
  cache. Clearing one refunds one provision. A player who engages fully can sustain an expedition
  nearly indefinitely; a player who just sleeps burns supplies. Psynergy as domestic tool, not just
  dungeon key.
- **The fire: psynergy modification.** The campfire is the diegetic home of the usage-counter
  rework: spells past their cast thresholds are modified and upgraded here (Garet's volcano), and
  keep/forget decisions under the memorization cap are made here. The one exception stands: a new
  psynergy unlocking at battle's end still gets its immediate forget-and-learn prompt.
  Transmutation at the hearth rhymes with the alchemical framing.
- **Cooking.** Foraged ingredients cook into next-battle buffs over the fire. This absorbs most of
  the originals' consumable-item clutter into one system with a location.

## Psynergy development and memorization

Spells grow from use, and the mind that holds them has limits: the two halves of the psynergy
rework.

- **Invisible usage counters.** Every psynergy tracks casts behind the scenes. The spells a player
  actually uses develop. Gaia opens its upgrade path after about 30 casts. No visible counter:
  growth is discovered, not watched.
- **Upgrade lines.** Developed spells upgrade along lines that trade raw damage for wider targeting:
  quake → earthquake → quake sphere. Upgrading is a choice, never an auto-replace.
- **Memorization is the limiter.** A character holds a limited set of memorized spells; learning a
  new one means forgetting an old one. The keep/learn/capacity tradeoff turns a cast list into a
  build.
- **Modification.** After enough casts of a spell (or adjacent spells), it can be modified into a
  personal variant, such as Garet's volcano. Modification happens at the campfire, the only place
  memorization changes are written.
- **The one exception.** A new psynergy unlocking at battle's end gets an immediate forget-and-learn
  prompt, so the moment of growth is never deferred to the next camp.

Interaction to settle during implementation: how Djinn-driven class changes read against the
memorized list (do class spells bypass memorization, or occupy it?).

## Weapon development

Weapons grow the same way spells do, through use and invested attention, so steel and psynergy sit
on one shared logic.

- **Familiarity.** Dark-Dawn-style: a weapon's familiarity grows as it is used, improving its
  performance (unleash behavior and effects) the longer a character fights with it.
- **Memory points.** Points from the same mental budget that caps spell memorization can be invested
  into a weapon to strengthen it. A fighter who commits mind-space to their blade is choosing it
  over a wider spell list. One resource, two homes.
- **Attunement at elemental rocks.** Weapons can be attuned at the elemental rocks. The originals'
  psynergy-granting landmarks gain a second function, and attunement gives a weapon an elemental
  identity that plays into the familiarity curve.
- **Artifacts vs. relics.** Two distinct equipment classes: artifacts are powerful, never grant
  psynergy, and are unlimited in use; relics grant psynergy and are limited. Raw power and spell
  access never collapse into the same slot, so equipment choices stay legible.

Per-character equipment screens (see the next section) carry all of this. Familiarity, invested
points and attunement are visible on the character, not buried in a shared inventory.

## Provision economy and equipment

The camp economy lives inside the per-character equipment screens. Both systems ship together.

- **Per-character equipment screens** replace the shared inventory crush. Each character's kit gains
  one pack slot holding one provision.
- **The cap emerges naturally:** a party of N camps N times before resupply. No abstract counter;
  the limit is visible on the characters.
- **Resupply is cheap and boring** at any inn or general store. The limiter's job is pacing between
  towns, not gold pressure. A player should never skip camp to save money, because camp is where the
  character writing lives.
- **Foraging refunds** (see [Camp activities](#camp-activities)) are the skill-expression loop
  layered on top.
- **Djinn campsites are free.** The ritual never competes with the economy.

Tent quality is the upgrade axis, purchased once like equipment:

| Tier | Camp map | Forage/puzzle spots | Visitors |
| --- | --- | --- | --- |
| Bedroll | Small | 1 | No |
| Tent | Medium | 2–3 | Yes |
| Pavilion | Large | 3–4 | Yes, more often |

This gives merchants something meaningful to sell late-game and gives camp its own progression
curve, separate from the provision treadmill.

## Djinn integration

World-map Djinn are removed as invisible-tile encounters and become camp encounters.

- The original world-map Djinn locations remain. The player still has to find and travel to them,
  but the Djinni only appears when the party camps there.
- A Djinn campsite consumes no provision: the Djinni's presence sustains the camp. The ritual never
  costs anything, so it never competes with the resource economy.
- Framing: you don't grab the Djinni off a tile; you stay the night where it lives. Better
  mysticism, mechanically free, since the camp system already exists.
- With both games on one cartridge, all 72 Djinn live in a single table, and camp-encounter flags
  replace the per-game overworld encounter scripts.

## Camp visitors and side missions

Recurring characters visit camp from time to time and offer small side missions. This is the
Sean/Ouranos fix: familiarity gets built on-screen instead of asserted at Tolbi.

- **Triggers are region + story progress, never pure random.** A camp must never feel emptier than
  the last one; randomness guarantees that failure eventually.
- **Visitor pools are regional** (characters plausibly travelling that part of Weyard) and their
  missions are small: a delivery, an escort to a nearby camp spot, a forage request, a sparring
  match.
- **Visits require the Tent tier or above** (see the tent table). One more reason the upgrade axis
  matters.
- **Repeat visitors accumulate:** by the time a vouching scene happens in the story, the player has
  hosted that character twice. The contrivance becomes continuity.

## Scope rulings (settled)

These were considered and decided. They are recorded so they don't get relitigated mid-build.

- **The overworld stays.** Its abstraction is load-bearing: the diorama scale is what makes Weyard
  read as vast, and the flat-world thesis (Gaia Falls, the dying edges) only lands when the world is
  visible as an object. Location-scale-everything builds a better world for a different game.
- **No fog of war, no free zoom.** Camp is the zoom level: high resolution exactly where the player
  chooses to dwell, which caps content cost at the places that matter.
- **Maps are purchasable, not systemic.** A cartographer NPC per region sells maps that reveal
  overworld detail and campsite quality. The fog-of-war itch scratched at atlas scale, as content
  rather than a rendering system.
- **Day/night is a camp phenomenon.** The overworld is timeless; night falls when you make camp and
  morning comes when you break it. Time passes when you rest: classic JRPG grammar, costs nothing,
  and gives camping weight in the world.

Principle behind all four: obey the grammar, extend the vocabulary.

## Pacing and tuning

The design's main failure mode is the drying well: players camp constantly early, exhaust the
unique content, and camp starts feeling dead. Two rules prevent it.

- **Banter unlocks by story chapter, not by camp count.** Camping five times in a row never drains
  five chapters of conversation.
- **The one number to protect in playtesting:** provisions naturally available per region sit just
  below the unique-content count for that region. The player who camps at every opportunity runs dry
  one camp before the banter well does. The cap and the drying-well problem cancel each other out.

Playtest knobs, in rough order of sensitivity:

| Knob | Governs |
| --- | --- |
| Provisions per region (price + forage density) | Camp frequency vs. content supply |
| Forage refund rate | How self-sustaining engaged players are |
| Banter per chapter per pair | Depth of the character writing budget |
| Visitor trigger thresholds | How alive camp feels mid-game |
| Cooking buff strength | Whether cooking is ritual or exploit |

## Implementation notes (merged GS1+GS2 repo)

Rough mapping onto the expanded cartridge, to be refined against the actual repo layout.

- **Camp trigger:** overworld camp action reads the current tile's terrain/biome tag, selects a camp
  map from the biome's variant pool, and warps in with a standard map-entrance script. Camp maps are
  ordinary maps; no new map engine needed.
- **Provisions:** one item ID plus a pack-slot field on the character struct (ships with the
  per-character equipment screen work).
- **Banter:** flag-gated dialogue tables keyed on (chapter, character pair, region); visitor
  missions keyed on (region, story flags).
- **Djinn:** world-map encounter scripts removed; the single 72-Djinn table gains a camp-encounter
  flag per world-map Djinni.
- **Psynergy modification:** campfire menu reads the usage counters from the mechanics rework; it is
  the only place (besides the post-battle prompt) that writes memorization changes.
- **Save data:** psynergy usage counters, memorized-spell lists, weapon familiarity and invested
  memory points, attunement state, provision slots, tent tier, banter/visitor flags, map-purchase
  flags. Budget this early. Save bloat is the likeliest hard constraint.

## Open questions

- Do camp puzzles ever gate progression-critical rewards, or strictly provisions/ingredients?
  (Current lean: never critical.)
- Rest rules at camp: full restore, or partial PP so inns stay relevant?
- How does the cap interact with the merged game's larger roster (TLA-era 8 characters): N
  provisions across active party only, or whole roster? **Answered 1 December 2026: the whole
  roster.**
- Are camps strictly safe, or do rare night events (raids, story ambushes) exist?
- Do forced story camps (e.g. scripted nights) reuse this system so it's load-bearing for the
  narrative too? **Answered 1 December 2026: yes, starting with the first camp in each book.**
- Cooking recipes: discovered by experiment, taught by visitors, or both?

Answered by the user on 1 December 2026: "Camp puzzles never gate anything critical. Provisions,
ingredients. Maybe some quests, but never anything story related.

Rest at camp is a full restore.

I do like rare night events, but I think mostly safe.

Recipes are both. I like the idea of certain amounts of craftability being available in camp. But
this is still a group of only a few people and they really can't carry a ton."

(The user's message read "never fare anything critical"; "gate" is taken as meant.)

So, decided:

- **Camp puzzles never gate anything the story needs.** They give provisions and ingredients, and
  may be part of a quest.
- **Rest at camp is a full restore.**
- **Camps are mostly safe, with rare night events.**
- **Recipes are both discovered by experiment and taught by visitors.**
- **Some crafting is possible in camp, kept small.** The party is a few people on foot and cannot
  carry much.

Notes (Claude's, not decided): a full restore at camp leaves inns with their towns, their save
point and their place to buy provisions, which may be enough. The limit on carrying fits the
per-character equipment screens: what can be crafted is bounded by what each pack holds, with no
shared store to fill.

## Additions, 1 December 2026

Tarosie's later thinking, from conversation. Where it differs from the design above, this is the
newer view; the points marked "open" are Claude's questions, not decisions.

### Camps are generated

No fixed pool of campsites. A camp is assembled when the party makes camp, from the World Map tile
underfoot. The game already labels every World Map tile with a region (Book 1 has eight: Vale–Vault,
Bilibin–Kolima, Fuchin, Xian–Altin, Kalay, Tolbi, Suhalla, the snowfield) and a terrain (grassland,
forest, beach, shallows, desert, snowfield and others), which is what the generator reads.

- **The camp itself is small; the land around it can be explored.** A core clearing with the fire,
  and outskirts beyond it that hold the forage spots, puzzles and anything a quest needs.
- Proposed build: assemble each camp from hand-made pieces (clearings, edges that match the
  surroundings, puzzle pieces built whole so they are always solvable, dressing) stamped into a
  blank map, using the engine's existing map-copying. Whether the dice are seeded by the
  tile's position or rolled fresh each night was open, and is decided just below.

**Decided, 1 December 2026:** "The camp should be new every time you visit a spot I think". So a
camp is not tied to the tile it was made on: camping twice in one place gives two different
camps, drawn for that land.

Agreed the same day ("Yes to both, and no, let's randomize all the other djinni camps besides
flint and echo. The djinni can be placed somewhere therein"):

- The scripted camps, such as Garet's halt on the way to Vault, are hand-made and always the same.
- "New" means the next time camp is made. Within one stay, the camp is the same camp when the
  player comes back from its outskirts or its dungeon.
- Every Djinni's campsite other than Flint's and Echo's is generated like any other camp, with
  the Djinni placed somewhere in it.

### Controls

- **R opens a wheel of Psynergy,** in place of one fixed shortcut, to switch between several.
- **L rotates the controlled character.** Of little use elsewhere; in camp it flips rapidly between
  party members, each wherever they are.

### Time passes in camp

Replaces "break camp and it becomes morning". Day, night and possibly weather run while the party
is in camp, at an unhurried pace.

- **Each day in camp costs one more provision.** The party can stay as long as it can feed itself,
  by foraging there or by going back to a town for more.
- What happens at dawn with no provision left, whether the clock stops during conversations and
  menus, and how long a day is were open here. All three are decided under "Visitors arrive
  while you are away, and the camp's clock" below.

### Camps yield quests

Visitors do more than talk. Different camps offer different quests.

- Example: Sean and Ouranos are in camp. Talking to them as Isaac offers a mini adventure: they join
  as temporary party members who are not Adepts, the player picks one more of the party to come,
  and the group goes to solve a dungeon together.
- Finishing it moves that visitor's story forward and gives a reward, such as a new artifact or
  relic.

### Classes follow elemental power, not Djinn directly

A character's class is decided by their statistics, above all their Venus, Mars, Jupiter and Mercury
power, and no longer by which Djinn they have set. Djinn still move those numbers a great deal, so
they still drive most class changes, but a class is not strictly dependent on Djinn: anything that
raises a character's power in an element can contribute.

Decided in the same conversation:

- **The basic classes are the path of least resistance.** A character built the ordinary way lands
  in the classes the original games give. Balancing the rest will take work.
- **Class changes in the middle of a battle are allowed,** as controlled chaos: it can happen, but
  within limits the player can read and plan around.
- **Every statistic can contribute,** not only elemental power. That allows martial builds, where a
  player keeps elemental power and resistance low on purpose in favour of physical statistics.

Limits for "controlled". Claude proposed four; the user decided on them the same day: "yes on
one, no on two, yes on three, yes on four. Possibly yes on two if it's only to the owning player.
If I'm playing against another player, they don't get to know what my classes are."

1. **Decided: yes.** A class is only re-read at the end of a round, never in the middle of an
   action.
2. **Decided: no, or only to the owner.** A change is not announced to everyone. It may be shown
   to the player who owns the character. Against another player, an opponent is never told what
   class a character is or has become.
3. **Decided: yes.** A spell already chosen for the round is still cast.
4. **Decided: yes.** A margin has to be crossed before a class changes back, so a character on a
   threshold does not flicker between two classes.

(Claude's note on the second: against the computer, the owner is the only player, so showing it
there gives nothing away. In a match between two consoles each screen can show only its own
side's changes. The opponent can still infer a class from the spells it sees cast, which seems to
be the intent: hidden, but readable by a player who pays attention.)

Added later the same day:

- **Martial builds belong to the individual, not the element.** It is less about each element
  having a martial branch and more about each character having their own.
- **Unused capacity can pay.** Free memory or memorization slots might give bonuses while they are
  unused, so that going into battle with no weapon equipped and every memorization slot free is
  still a legitimate way to play.

Notes on that (Claude's, not decided): this makes the memory budget a three-way choice between a
wider spell list, a stronger weapon, and leaving it empty for the bonus. The empty bonus has to
beat a few slots of weak filler spells, or nobody leaves them empty, and has to lose to a full,
well-chosen list in the situations a list is good at. A per-character martial line also gives each
of the eight a second identity besides their element, and gives non-Adept guests, who have nothing
to memorize, a natural place on the same scale.

This answers part of the question left open under "Psynergy development and memorization" (how
Djinn-driven class changes read against the memorized list), since a class becomes a consequence
of the build and not only of the Djinn menu.

### Who visits camp

The question as asked, 1 December 2026: "I guess the next question is the kinds of camp visitors
to expect. There's a lot here. TBS is fine, but TLA goes global. And the western continents are
sadly mostly empty."

Everything below is Claude's proposal, not decided. Names and places are from memory and need
checking against the games during the replay.

**Kinds of visitor.** Sorting by kind, not by region, keeps the list from growing with the map:

- **Travellers with their own road.** Named people the story already shows in more than one
  place: Sean and Ouranos, Feizhi, Kalay's merchants, Briggs's crew once pardoned. They get arcs
  across several camps and offer the camp quests.
- **Trades.** The cartographer the design already has, a pedlar, a healer on pilgrimage, a smith's
  apprentice. They need no story and can turn up anywhere, so they are the floor under every
  region's pool.
- **Locals.** One or two people from the nearest settlement, who say what that place believes and
  how it lives. This is where the cultures goal in the long-term vision gets its lines.
- **Rivals.** Saturos and Menardi's party in Book 1, Karst and Agatio or Alex in Book 2, sharing a
  fire under truce or seen camped across a river. Used rarely. It gives the antagonists the
  conversations the originals never let them have.
- **Not people.** Djinn (already in the design), animals a Jupiter Adept can read, Tret's forest,
  Garoh's werewolves. Camp is at night by default, which is when Garoh's people change.
- **The other party.** In Book 2, Isaac's group is following Felix across the same map. Their
  cold campfire found one morning says that without a cutscene.

**Book 1** has enough named travellers to fill its pools from the kinds above.

**Book 2, the Eastern Sea** is dense with settlements (Daila, Madra, Alhafra, Garoh, Kibombo,
Naribwe, Izumo, Champa, Yallam, Apojii), so locals carry it, with Madra's and Champa's quarrel
and Lemuria's exiles as travellers. Camps on islets are reached by ship, so a visitor there
arrives by boat and the pool is sailors.

**Book 2, the western continents.** Hesperia has Shaman Village, Atteka has Contigo, and beyond
them are Loho, Kalt Island and Prox. Three ways to treat the emptiness:

1. **Keep it empty, and make that the content.** Visitors are rare there. Camps hold traces
   instead: a ring of old stones, an Anemos carving, a fire someone left days ago. The story says
   these lands are dying towards the world's edge, and Anemos is gone; a quiet camp says it too.
   Banter between the party fills the space, and it is where the long conversations belong.
2. **People from the few places there are, a long way from home.** Shaman Village hunters on
   their trial, Contigo's descendants of Anemos tending ruins, Loho's dwarves prospecting, Prox
   scouts driven south by the cold. Few pools, but each visitor carries a whole culture.
3. **People who came by sea.** Lemurians who left, Champa's sailors, Kalay's merchants looking
   for a western route. It ties the west to places the player already knows.

Claude's recommendation: the first as the rule and the second as the exception, so that a visitor
in the west is an event. The third fits the coasts only. Filling the west with new towns would be
a different and much larger idea, and belongs with the cultures goal if it is wanted.

This sits against the design's own rule that "a camp must never feel emptier than the last one".
Traces and party banter have to count as content for the first treatment to hold.

### Saturos and Menardi

The user's observation, 1 December 2026: "It occurred to me that despite the lack of conversation
and hardness within the story, I think we've only ever seen Saturos and Menardi save people.
Perhaps they're a bit over reliant on strength, but nobody died because of them until Suhalla."

And on Suhalla, in the next message: "Even then, that might have been self defense in defense of
accomplishing their goals".

And the evidence: "There are guards and scholars scattered across the ground around Venus
lighthouse and seen at Suhalla gate."

Notes on that (Claude's, not decided, and from memory):

- To check in the replay: whether those guards and scholars speak when examined, and what they
  say. Wounded or dead, and who they say struck first, decides how far the self-defence reading
  goes.
- A camp near Suhalla Gate or the lighthouse could have one of them as its visitor: a scholar
  carried out, giving the other side's account at the fire the night before the player meets
  Saturos and Menardi for the last time.
- Read that way, their rule is consistent: they never strike first, they warn, and they do not
  yield. Whoever is hurt was standing between them and a lighthouse, and was usually defending
  something too. Neither side is the aggressor in its own eyes, which is the tragedy of Book 1.
- What the games show supports it. They pull Felix out of the river and keep him and the three
  parents alive; they knock Isaac and Garet down at Sol Sanctum and leave them; their hostages
  are never harmed. The storm that follows their first attempt on Sol Sanctum kills their own
  companions. What happens at Suhalla needs checking in the replay before anything is built on it.
- The Lost Age then gives the reason (Prox is being lost), but only after both are dead. Book 1
  cannot say it early without spending Book 2's turn.
- So in Book 1 camps they should show it and not explain it: a truce at a shared fire that they
  keep, a traveller they have clearly helped, supplies left behind. Curt, proud, short of
  patience, and never cruel. The player notices the gap between how they talk and what they do.
- Book 2 is where it can be said. Felix travelled with them for three years. His camp
  conversations with Jenna, Sheba and Kraden are the natural place for what they were like, and a
  camp with Karst is a camp with Menardi's sister.
- With both books in one ROM, a player meets them at the fire in Book 1 and hears them remembered
  in Book 2. That is something only this build can do.

### Alex keeps the parties apart

The user's idea, 1 December 2026: "I think it also gives room for Alex's motivations to shine
through from the beginning. If perhaps there is an opportunity from time to time from the two
parties to almost meet, and the player can see that Saturos actually puts himself in danger to
save someone. Or they hear word from other visitors at camp of that party's generosity. But
whenever the player almost has an opportunity to catch and discuss with Saturos and Menardi, Alex
appears and intervenes in a way that paints himself as generous or good or helpful, but seems to
always prevent the two parties from meeting."

Notes on that (Claude's, not decided):

- **It needs a kind of camp of its own, the near miss.** The other party's fire is in sight, or
  a visitor has just come from it. These are placed by story progress, a few in each book, so
  that it reads as a pattern and not as teasing.
- **Alex's help should be real.** A provision, a healing, a warning about the road ahead that
  turns out true. The player comes out ahead every time. The only cost is that by morning the
  other fire is cold. Nothing he does is hostile, so nothing in the original story has to change.
- **The player works it out; the party does not say it.** His motive stays unspoken until Book 2
  reveals it, as the originals have it. On a second playthrough every gift reads as a delay.
- **Mia is the one who knows him.** Her camp conversations are where unease can grow without
  anyone naming it: he was never this generous at home.
- **Book 2 gives the payoff.** The originals' whole conflict between Isaac and Felix is a
  conversation that does not happen until Jupiter Lighthouse. If Alex is who kept it from
  happening, at camp after camp in both books, the misunderstanding stops being a contrivance and
  becomes his work. He does the same there with Karst and Agatio.
- **What the visitors report** (Saturos putting himself in danger for someone, the party's
  generosity) belongs to the travellers and locals pools: a line or two from people who have no
  reason to lie.

Agreed in the same conversation: the player gets there first once. One camp where the party
arrives before Alex and has a few guarded lines with Menardi before he turns up, so the other
near misses feel earned. The user: "Be tough to pull off, but yeah."

The user, continuing: "I do think it's interesting that even Karst and Agatio praise Saturos and
Menardi. I just need some way to fit the tone of Mercury lighthouse into things".

Notes on Mercury Lighthouse (Claude's, not decided, and from memory; check the scene in the
replay):

- **It can be the one meeting Alex allows.** Every near miss before it, he prevents. This one he
  lets happen, because of where it is: on top of a Mercury lighthouse, where Saturos is at his
  weakest and Alex at his strongest, with the beacon just lit and no time to talk. Then he stands
  by and lets Saturos lose. The scene is unchanged; the camps before it change what it means.
- **The conversation there is about Alex.** Mia's anger is at him and at what was done to her
  clan's lighthouse. Nobody asks Saturos why. Alex being the subject is itself the interruption.
- **It fits the rule already written for Saturos.** He warned the party at Sol Sanctum. They
  followed. Mercury is him not yielding, and choosing to fight alone on the worst ground he could
  have picked, which is the over-reliance on strength.
- **It turns the arc.** Before Mercury, talking is possible and Alex has to work to prevent it.
  After it, Saturos has been beaten by children and will not talk at all, so Alex has less to do.
  Menardi, who was not there, becomes the one who might, which is where the camp the player
  reaches first belongs.
- **Karst and Agatio's praise in Book 2** then lands on someone the player met. It is no longer
  the first sign that there was more to them.

### Flint and Echo at the first camp

The user's idea, 1 December 2026: "I'm thinking we can remove Flint to the first camp. And Echo
too. GS1 is a little more conducive to this kind of play for now, but I think we can still make
this all work."

Notes (Claude's, not decided, and from memory):

- **They are the natural first camps.** Flint in Book 1 and Echo in Book 2 are each the first
  Djinni met, both on the World Map, both joining without a fight, and Flint's meeting is where
  the game explains Djinn. Moving them into a camp makes one scene teach camping and Djinn
  together.
- **The first camp is free by a rule already written.** A Djinni's campsite consumes no provision,
  so the player can make their first camp before owning one.
- **It is the first camp, wherever it is made,** or it is a camp at the place each Djinni stands
  today. The design's rule for the other World Map Djinn is that the place still has to be found.
  For these two, tying it to the first camp anywhere would mean nobody misses the lesson.
- **Why Book 2 is harder for this kind of play:** Book 1 is one landmass of regions that touch,
  crossed on foot. Book 2 has the ship, islands that touch nothing, and the empty west. Two things
  would help: islets become landings where a camp is made on the shore, and the ship's deck could
  itself be a place to camp at sea.

The user, on the ship's deck as a camp: "That lets looking at the waves fill the role of looking
into the fire". So at sea the water is where Psynergy is reshaped, as the fire is on land.
(Claude's note: the two could feel different without working differently. The fire is the hearth
and Mars; the sea is Mercury and belongs to Piers and Lemuria, which gives him the place at camp
that Garet has on land.)

### The first camp is scripted

The user's design, 1 December 2026: "I think the camps are a natural scripted event for the first
one. Rather than running into flint in the overworld, about half way to Vault, Garet stops and
says you should make camp. This leads into a short scene of him starting the fire. Before you can
leave this camp, after you get the hang of the controls, you have to explore and you'll find flint
and that's where the tutorial begins for djinni."

This settles the point left open above: Flint's camp is at a fixed place, about half way to Vault,
and the game calls it; the player does not have to think of camping first.

Notes (Claude's, not decided):

- **The party is only Isaac and Garet at that point,** which is the smallest case for everything
  the camp teaches: switching character has one other person to switch to, and there is one
  conversation to have.
- **Garet lighting the fire** can be a Mars Adept doing it with Psynergy. It shows Psynergy as a
  household tool in the first minute of the first camp, and gives Garet the fire as his place.
- **Having to explore before leaving** teaches that a camp has outskirts, with Flint as the
  reward for looking.
- **It answers one of the design's open questions.** "Do forced story camps reuse this system so
  it's load-bearing for the narrative too?" For the first camp of Book 1, yes.
- **Book 2 needs its own version for Echo.** Kraden is the obvious one to call the halt: he is
  old, he has been walking since the lighthouse, and the originals already have him complain.

The user, continuing: "That also gives you the opportunity to find your first provision in a camp.
And I like the idea of Kraden calling the halt in book 2. I'm pretty married to this idea, it
doesn't feel super tacked on I hope. I want it to be a natural extension of golden sun with
character and plot development as the reward."

So: the first provision is found in the first camp, Kraden calls the halt for Echo's camp in
Book 2, and the measure for the whole system is that character and plot development are the
reward.

### Reputation

The user's design, 1 December 2026: "I think it makes the most sense to have a town reputation
system. When camping in an area, there's a chance for a visitor and that visitor may come with
some quest or some sort, when your town reputation is full, people in town treat you differently,
maybe the town has a slightly different or new structure in it, but also, it lets the player know
that all the quests in the area are done. Then also a global reputation system. The associated
quests can occur from any campsite. And perhaps one camp gets you a quest that the next one lets
you finish, like finishing a kind of scripted dungeon instead of a random one."

Notes (Claude's, not decided):

- **The originals already do a version of this.** Book 1 remembers optional good deeds (the
  thieves caught at Vault, Hsu freed, Tret healed, Colosso won), and Book 2 has people speak of
  them when the file is carried over. Reputation is that, made regular. It is the strongest
  answer to whether the system is tacked on.
- **Show it in the town, not on a meter.** The games have no bars of this kind. People greeting
  the party differently and a new building going up are the display. A town that has visibly
  changed is also how the player learns that its quests are done, as the design asks.
- **Reputation can be counted, not stored.** A town's reputation is how many of its quests are
  finished, and each quest already needs its own flag. The engine already swaps a town's state on
  story flags, as Kolima and Vault do.
- **"A chance for a visitor" meets a rule in the original design,** that triggers are "region +
  story progress, never pure random", so that no camp feels emptier than the last. Both hold if
  chance only picks among the visitors who are due, and a camp with none due is never followed
  by a second.
- **Two pools.** Town quests come from camps in that town's region; global quests can come from
  any camp. Global reputation is the one that should cross from Book 1 into Book 2, where Felix's
  party would hear what Isaac's has been doing.
- **Quests that span camps.** One camp gives the quest and a later one lets it be finished, with
  a hand-made dungeon as its end. This is where the scripted mini-dungeons from "Camps yield
  quests" belong, and it keeps them apart from the villains' generated ones.

### How often a visitor comes

The user, 1 December 2026, agreeing that chance should pick among visitors who are due, and then:
"I don't want there to be a visitor every camp of course, some visitors are random merchants, some
are quest related, some are story related, etc., and sometimes the gang is just out by themselves.
Would feel weird if there was always someone there. But I think it does need to be
probabilistically growing towards the next visitor. The player might not see this, but something
like, you just saw someone, so next camp has only a 15% chance of seeing someone. Nobody came so
next camp is 50% And then 80%, etc. if the player is driving the story forward, I also don't want
the camps to detract from it."

Decided:

- **Not every camp has a visitor.** Sometimes the party is alone.
- **The chance grows with each camp that has none** and drops after one that has: about 15% just
  after a visitor, then 50%, then 80%. The player never sees the number.
- **Camps must not detract from the story** for a player who is pressing on with it.

Notes (Claude's, not decided):

- With 15%, 50%, 80% and then certain, a visitor comes about every two to three camps, and never
  later than the fourth. It needs one small counter in the save.
- This replaces the earlier suggestion that an empty camp is never followed by a second.
- The roll decides whether someone comes. Who comes is then chosen from those due, with a story
  visitor ahead of a quest and a quest ahead of a merchant, so that story is never held up behind
  a pedlar.
- For the player pressing on: no camp should be needed for the story except the scripted ones
  that the story itself calls; a visitor's quest should wait and never expire; and a story
  visitor who was due stays due until the next camp, whenever that is.

The user then agreed to all four notes above ("Yes, exactly on all of those"), so they are
decided: who comes is chosen after the roll, with story ahead of quest ahead of merchant; quests
wait and never expire; no camp is needed for the story except the scripted ones; a story visitor
who was due stays due.

### Visitors arrive while you are away, and the camp's clock

The user, 1 December 2026: "An addendum to the visitors in camp rule — while the player is
exploring away from camp, visitors may arrive. I'd like camps to be on a real world timer with a
day/night cycle. Each day requires one provision. So if the camp comes with three or four
collectible provisions which is more of an endgame amount, and you have all 8 party members, you
can stay in the camp for close to 12 full days."

Decided:

- **A visitor can arrive while the player is out exploring** around the camp, and is there on
  their return.
- **Camp time runs on a real timer, with day and night.** Each day takes one provision.
- **The length of a stay is what the party carries plus what the camp holds.** Eight members with
  one provision each, and three or four to find in a late-game camp, is close to twelve days.

Notes (Claude's, not decided):

- **This settles one of the design's open questions.** The cap counts the whole roster, all
  eight, and not only the four in the active party.
- **"Real timer" is taken here to mean time spent in the camp,** counted by the game while it
  runs, and not the calendar. A Game Boy Advance has no clock of its own, and the project's rule
  is no emulator-only features. If the calendar was meant (time passing while the game is off),
  it needs saying, because it is a different and harder thing. **Confirmed by the user:** "Yes,
  that's correct, more of a Minecraft day sort of situation." A Minecraft day is twenty minutes
  of play, about ten of daylight and seven of night with dusk and dawn between. At that length
  the twelve-day stay is four hours.
- **How long a day is** sets everything else. Twelve days at ten minutes each is two hours in one
  camp. Whether the clock runs during conversations and menus is decided at the end of this
  list.
- **It changes the original design's "nighttime by default".** A camp is now made at dusk and can
  see several mornings. The World Map stays timeless, so the ruling that day and night belong to
  camp still holds.
- **The visitor roll can be taken once a day,** at dusk, in place of once a camp. The growing
  chance then works across a long stay as it does across several short ones.
- **The clock stops during conversations and menus, and the camp breaks when provisions run
  out.** Decided by the user the same day: "Clock doesn't run during speaking or menus, no. A
  comment is made about needing to stop in town to get more provisions and camp breaks". So at
  dawn with nothing left, someone in the party says they need to buy more in town, and the party
  is back on the World Map. Who says it changes with the party (Garet grumbling that he is
  hungry, Kraden more polite about it); the user agreed: "Yes, exactly".

### Fighting with less: hand to hand and empty slots

The user, 1 December 2026: "Yes, I think hand to hand should be its own learnable skill like any
weapon, and I think the character should get a bonus for every slot they don't have equipped. So
no armor means less defense but also might mean extra speed and greater attack power."

Decided:

- **Hand to hand is a skill of its own, learned like any weapon.** It grows with use as a
  weapon's familiarity does.
- **Every empty equipment slot gives a bonus,** slot by slot and not all or nothing. No armour is
  less defence, and may be more speed and attack.

Notes (Claude's, not decided): the user's answer is about equipment slots. Whether free
memorization slots pay slot by slot in the same way was not said, though it would be consistent.
Each slot can pay in what its equipment would have cost: armour slows, so no armour gives speed;
a shield occupies a hand, so no shield gives attack.

### The west

Decided by the user the same day ("Yes on the west"): in the western continents visitors are rare
and camps hold traces of people instead, with a visitor from one of the few settlements as the
exception. Traces and the party's own conversations count as content there.

### Memorization, free slots and class spells

The user, 1 December 2026: "Class spells take up slots in the list.

Yes free memorization slots pay a bonus slot by slot but only once you've had a chance to camp and
fully unlock them. As in, I don't want you to get a new memorization slot, and a power boost with
it. Go to camp and use the memorization slot and lose the power boost. Leaving a memorization slot
free must be a deliberate camp choice. The exception is when your character levels and learns a
new psynergy, that can be learned immediately, and if a memorization slot was gained with it, it
can be used for that, otherwise you'll have to forget a different spell."

Decided:

- **Class spells take up slots in the memorized list.** This closes the question the original
  design left "to settle during implementation".
- **A free slot pays a bonus, slot by slot, but only once it has been left free at a camp.** A
  slot newly gained gives nothing until the player has been to camp and chosen to leave it empty.
- **The exception is a spell learned on levelling up.** It can be learned at once: into a slot
  gained with that level if there was one, otherwise in place of a spell the player chooses to
  forget.

(Claude asked what happens to memorized spells when a class changes away from camp.) The user's
answer, the same day: "Spells are independent of class. Like they're learned and memorized and
that holds independent of class, but certain classes have spells available to memorize that other
classes don't. So to memorize a new spell, that class would need to be set and then memorized."

Decided:

- **A memorized spell stays memorized and usable whatever class the character is in.**
- **A class decides what can be memorized, not what can be cast.** To memorize a spell, the
  character has to be in a class that offers it, at a camp.

Notes (Claude's, not decided):

- A class change in battle then moves a character's statistics and leaves their spell list
  alone, which is the simplest form "controlled chaos" could take.
- It opens builds across classes: set a class at camp to memorize one of its spells, then go back.
  The number of slots is what keeps that in check.
- A spell's strength can still follow elemental power, so that a borrowed spell is usable but
  weaker in the hands of someone whose element it is not.
- The fire stays the only place a spell is memorized or a free slot's bonus is won or given up,
  apart from the spell learned on levelling.

### Everyone in camp has something to do

The user, the same day, on switching characters with L: "Every character should have a default
task they can be found doing. If you switch characters, the one you had will go back to doing
their task while you assume control over the next one."

Decided: each character has a task of their own in camp. The one the player leaves goes back to
theirs; nobody follows.

Notes (Claude's, not decided): the task is characterisation for free (Garet at the fire, Kraden
with a book), and it tells the player where to find each person. It can change with the land, the
time of day and the story, so that where someone is and what they are doing is itself a line of
dialogue.

## Notes against the repo

Added by Claude when filing the document. These are observations about how the design meets the
code as it stands, not changes to the design.

- **It departs from the originals, by intent.** The project's current rule is that Book 1 plays as
  The Broken Seal did. Camp, the psynergy rework and weapon development change balance and remove
  the World Map Djinn encounters, so this needs its own switch or its own build beside the faithful
  one. That is a decision to take before any of it is written.
- **The save is the hard limit, as the design says.** The character record is a fixed layout that
  the save file, the link transfer and the Golden Sun code all read. A pack slot, usage counters
  and familiarity cannot simply be added to it; they need space found elsewhere in the save, and
  the code format cannot carry them.
- **"Ordinary maps" holds.** A camp map can be a normal map with a normal scene, entered from the
  World Map the way a town is. Choosing a layout from the tile underfoot is new; loading it is not.
- **Walking the camp as each character** is the largest engine change. The field code assumes one
  controlled leader with the others hidden behind them. Colosso already swaps the leader for one
  scene, which is a starting point.
- **Night** on a camp map can be a palette treatment, which the engine already does for some
  scenes. It needs no day/night system.
- **Temporary party members.** The engine has eight player-character slots. Book 1 uses four, so
  guests fit there today; Book 2 uses all eight, so a guest needs slots added or a member left
  behind. Leaving members at camp, as the Sean and Ouranos example does, solves it by design.
- **Non-Adepts in battle** have no Psynergy and no Djinn, so they need something of their own to
  do. The design's artifacts (powerful, unlimited, no Psynergy) are the obvious fit: a guest is who
  artifacts are for.
- **Classes by elemental power** is a small change to how the engine already works. A class's
  requirement is not a count of Djinn: it is a level in each of the four elements, and the lookup
  (`gmClassDetermine`) works those levels out from the character's own element plus one for each
  Djinni set. Feeding that lookup levels derived from elemental power, in place of the Djinn
  count, is the whole change to the rule. What it opens up is everything else that moves power:
  equipment, weapon attunement at the elemental rocks, the boost after a summon, a camp meal. The
  care needed is in the thresholds, so that the original games' Djinn setups still give the
  classes players expect, and in deciding whether a class may change in the middle of a battle
  as power rises and falls (it already drops when a set Djinni is used).
- **L and R today** are the two Psynergy shortcuts. A wheel on R replaces both with something
  better, which frees L.
- **Switching characters in camp** means each member is a controllable actor at their own place.
  The same machinery is what co-operative play needs, with each player holding one member.
- **Scale.** This is several projects: the camp shell (trigger, maps, rest), the Djinn move, the
  banter writing, per-character equipment screens, the psynergy rework and weapon development. The
  camp shell and the Djinn move could ship without the rest.
