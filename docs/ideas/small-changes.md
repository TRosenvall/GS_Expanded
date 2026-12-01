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
