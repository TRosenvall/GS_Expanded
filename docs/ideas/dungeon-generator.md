# Dungeon generator

Not started, and not for the faithful release. The generator itself is goal 2 in
[long-term-vision.md](long-term-vision.md). This file collects what generated dungeons should do.

## Generated dungeons change what spawns on the World Map

The user's idea, 1 December 2026: "Another later addition, but I'd like some generated dungeons to
affect overworld spawns. Like maybe one generated dungeon is a necromancer tower or something and
if you kill the boss, zombies and other undead are less likely to spawn."

Notes (Claude's, not decided):

- **The engine already has the handle for it.** Each World Map tile belongs to an encounter
  region, and each region has a table of enemy groups with how often each appears. A cleared
  dungeon lowers the share of some groups in the regions around it. It costs one save flag per
  dungeon, and a tag on each enemy group saying what family it belongs to (undead, beasts,
  bandits and so on).
- **What fills the gap** needs deciding: the region's other enemies appear more often, or battles
  there become rarer overall. The second makes the land feel safer, which is the point of the
  example; the first keeps experience and drops flowing.
- **Something is lost as well as gained.** Undead that no longer spawn can no longer be fought
  for their experience and items. That is a real choice for the player, and worth keeping as one:
  some will leave a tower standing on purpose.
- **Whether it lasts.** Cleared for good is simple. A tower that fills again after a while, with
  the undead creeping back until someone deals with it, gives the generator a reason to make a
  second dungeon in the same place.
- **The other direction.** A dungeon left alone could make things worse nearby over time. That
  gives the World Map a state the player can read, and should be used sparingly so that it never
  feels like a chore list.
- **It ties into camp.** The same change applies to what troubles a camp at night in that region,
  and visitors are how the player hears about it: a pedlar who says the road has been quiet since
  the tower fell.
- **The story's own dungeons should stay out of it,** so that the original games' encounters are
  what the original games had.

## Villains move in and grow

The user's design, 1 December 2026, following on from the idea above:

"How about each camp location have some nearby dungeon location, but leave it untyped. A generic
villain type can move into the dungeon and start to empower with time (maybe we key this to random
battles. If n battles pass, the villain will upgrade leading to a harder dungeon, better rewards,
and stronger ambient enemies in the area. Defeating the villain will lead to a safer area with
weaker enemies and less or no enemies of that time — no necromancer means no zombies, sort of a
thing.

So as time passes, the world will become stronger but also lead to better rewards. I'd probably
cap the enemy level to the player level though so the player is never out leveled.

We can also cap the number of active dungeons at a time, a cartographer can give hints at which
area of the world have an active dungeons growing, and certain active dungeons may facilitate
certain camp visitors in those areas"

Notes (Claude's, not decided):

- **Battles as the clock fits a ruling already made.** The camp design says the World Map is
  timeless. Counting battles gives the world a clock without a calendar, and a player who grinds
  is also the player who makes the world harder and richer, which balances itself.
- **Which battles count** needs deciding: every battle anywhere, or only those in the villain's
  region. Anywhere means the world keeps moving while the player is elsewhere, which seems to be
  the intent. Battles the party runs from probably should not count.
- **The cap on active dungeons also fixes the save cost.** Each active villain needs a place, a
  type, a tier, a seed for its dungeon and a share of the battle count: a few bytes. With a cap of
  N, that is a fixed, small block of the save, and the dungeon's rooms are rebuilt from the seed
  and never stored.
- **Tiers can use the enemy families the games already have.** Most enemies come in three or
  four strengths of the same creature under different colours. A villain's tier can choose which
  member of its family appears nearby, with no formula for scaling an enemy's numbers. That also
  gives the cap a simple form: never a family member above the party's level.
- **Whose level the cap reads** needs deciding: the highest in the party, the average, or the
  lowest. The lowest protects a new member; the highest keeps rewards worth having.
- **A cap, not a match.** If nearby enemies always rise to the party's level, levelling stops
  meaning anything. Villains raise an area towards the cap over many battles, and a defeated
  villain drops it well below, so that the player feels both directions.
- **Villain type, enemy family and visitor go together as one row of a table.** A necromancer
  brings undead and a travelling healer who asks for help; a bandit chief brings thieves and a
  merchant who wants an escort; a beast brings its pack and a hunter. One table drives the
  dungeon's look, the area's spawns, the camp's visitor and the reward.
- **When the cap is full,** either nothing new moves in until a villain falls, or the longest
  ignored villain moves on and another arrives elsewhere. The first makes ignoring a dungeon
  safe; the second keeps the map changing.
- **The cartographer** is already in the camp design, selling maps of a region. A rumour of where
  something is growing is one more thing to sell, and costs nothing to draw.
- **The original games' own dungeons and encounters stay as they are.** A region's table from the
  original game is the base that a villain adds to and a victory subtracts from.

## Decisions and spread

The user, 1 December 2026, answering the open points above: "Yes, any battle, average party
level. And let's let the enemies seep into other areas. Even though the dungeon doesn't. So
overtime the whole world will fill and the player will inevitably be facing one of these villains.
Once a region is sufficiently "infected", then the villain dungeon could appear in either region
making it more likely to be found"

Decided:

- **Any battle, anywhere, advances every active villain.**
- **The cap on enemy level reads the party's average level.**
- **A villain's enemies spread into neighbouring regions** as it grows. The dungeon does not move.
- **Once a neighbouring region is infected enough, the dungeon can be entered from that region
  too,** so a villain left alone becomes easier to find, and in the end unavoidable.

Notes (Claude's, not decided):

- **Spread can be worked out and not stored.** With a list of which regions border which, how
  far a villain has reached into a region is its tier less the distance from its home. Nothing
  more goes in the save, and the player can read it: one tier, one more region.
- **"Appears in either region" reads best as a second way in,** not a second dungeon: the same
  rooms from the same seed, with an entrance in each infected region. Defeating the villain
  through any entrance clears all of them.
- **Where two villains' reach overlaps,** a region carries both families. That is how the world
  "fills", and it is the worst place to camp, which is a reason to deal with one of them.
- **Victory should be felt across the whole reach at once.** Every region the villain had
  reached is cleared together when it falls. Growth is slow and release is sudden.
- **Spread goes only from one area to an adjacent area.** Decided by the user the same day: "Nope,
  I think spread can only go from one area to another adjacent area". So it does not cross the
  sea, and each landmass holds its own villains.
- **Towns and the story's own dungeons are always outside the spread,** and **a battle the party
  runs from does not count.** Decided by the user the same day: "Yes towns and story dungeons are
  always external, and no. If you run from a battle it doesn't count. That gives the player some
  autonomy", then: "Or rather control over the system".
