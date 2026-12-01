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
