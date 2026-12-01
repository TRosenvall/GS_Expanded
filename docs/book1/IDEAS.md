# Book 1 ideas

Changes that would depart from The Broken Seal as it shipped. None is done; each waits for a
decision. Faults in the port belong in [GAPS.md](GAPS.md), not here.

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
