#ifndef ALCHEMY_BOOK1_BATTLE_H
#define ALCHEMY_BOOK1_BATTLE_H

// Book 1's battles: The Broken Seal's enemies, formations and encounter zones, which a Book 1 file
// reads in place of The Lost Age's (games/tla/src/book1/tables.c).

#include "enemy_ids.h"
#include "b1_enemy_ids.h"
#include "ability_ids.h"
#include "b1_ability_ids.h"
#include "battle/formations.h"
#include "field/encounter_zone.h"
#include "book1/world.h"
#include "game/game.h"

// The Broken Seal's enemy rows, by The Lost Age's number for each enemy; a row The Broken Seal has
// no enemy for is blank (its name's first byte is 0), and The Lost Age's row stands.
extern const ENEMY_DEFINITION Book1EnemyDefinitions[BOOK1_ENEMY_COUNT];
// The Broken Seal's formations, by its own formation ids.
extern FORMATION              Book1Formations[];
// The Broken Seal's encounter zones, by its own zone numbers.
extern const ENCOUNTER_ZONE   Book1EncounterZones[];

// The Fusion Dragon's battle on the Venus Lighthouse Aerie, the one formation The Broken Seal's
// battle code itself tests for, by its own formation id.
#define FORMATION_FUSION_DRAGON 347

// A formation's row for the file's book.
#define BOOK_FORMATION(id)                                                                         \
    (MainRoutineStateWork.book != BOOK_1                                                           \
         ? (GS_REBALANCED ? &((FORMATION *)GS_PACK12(Book2Formations))[id]                         \
                : &Formations[id])                                                                 \
         : GS_STAR ? &((FORMATION *)StarBook1FormationWords)[id]                                   \
         : !(MainRoutineStateWork.packs[0] & GS_PACK_RELOADED)                                     \
               ? &Book1Formations[id]                                                              \
               : (id) == 126 ? (FORMATION *)&ReloadedBook1Formation126                             \
                             : (id) == 280 ? (FORMATION *)&ReloadedBook1Formation280               \
                                           : &Book1Formations[id])
// The two formations Golden Sun Reloaded changes (tables.c).
extern const FORMATION ReloadedBook1Formation126;
extern const FORMATION ReloadedBook1Formation280;
// An encounter zone's row for the file's book.
#define BOOK_ENCOUNTER_ZONE(zone)                                                                  \
    (MainRoutineStateWork.book == BOOK_1 ? Book1EncounterZones + (zone) : EncounterZones + (zone))

#endif // ALCHEMY_BOOK1_BATTLE_H
