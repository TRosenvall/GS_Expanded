#ifndef ALCHEMY_BOOK1_WORLD_H
#define ALCHEMY_BOOK1_WORLD_H

// Book 1's World Map: The Broken Seal's ground, tiles and battle rules, which a Book 1 file's
// World Map reads in place of The Lost Age's (tools/gs-book1/convert_world.py).

#include "b1_world.h"
#include "field/world_map_encounter_rules.h"
#include "field/field_engine.h"

// Book 1's graphics sets, in the order of The Lost Age's WorldMapGraphicsResources: the green
// lands, the snowfield, and two rows no region of Book 1's world picks.
extern const Uint32                   Book1WorldMapGraphicsResources[4][9];
// Book 1's encounter rules, by The Broken Seal's regions as the converter numbers them.
extern const WORLD_MAP_ENCOUNTER_RULE Book1WorldMapEncounterRules[];

// Book 1's field music and area name rules (tools/gs-book1/gen_ids.py).
extern const MAP_MUSIC_RULE Book1SceneMusicRules[];
extern const AREA_NAME_RULE Book1AreaNameRules[];
// Book 1's battles with a tune of their own, and its scenes' battle backdrops.
extern const Sint16         Book1EncounterBattleMusic[];
// Book 1's scenes' encounter zones (The Broken Seal's rules): groundZone holds whether the first
// zone is ground 0's too, secondZone the first zone.
// (declared where it is read, in field_mode_encounter.c, after the rule's type)
extern const Sint32         Book1SceneBattleBackgroundRules[];

// Book 1's Djinni battles, a zone and a slot for each Djinni (games/tla/src/book1/tables.c).
extern const Uint16         Book1EncounterDjinnBattles[][2];

// Book 1's map screen: the function its World Map scene leaves here as it starts, which
// fdMapScreenShow calls in place of The Lost Age's map screen.
#define BOOK1_MAP_SCREEN_HOOK (RamHeapSlots->unusedAfterSelectionMenu)

// The tiles across The Broken Seal's world, which repeats past its edges.
#define BOOK1_WORLD_TILES_ACROSS 16

#define BOOK_IS_1                (MainRoutineStateWork.book == BOOK_1)

// The pack that plays Book 1 on The Lost Age's World Map (GS_PACK_WORLD, system/definitions.h). That
// map has The Broken Seal's land at the same scale, BOOK1_WORLD_SHIFT_TILES tiles (4,096 pixels)
// further east and south. A Book 1 file with the pack on is shown The Lost Age's tiles that far
// along, so every place Book 1's scenes name stays where it is; the place codes its World Map
// scene answers are laid over the cells (Book1WorldPlaces).
// Crossbone Isle keeps a World Map of its own. The Lost Age's map has Kalt Island where The Broken
// Seal has Crossbone Isle, and Kalt Island stays (the user's choice, 2 December 2026): while Book
// 1's World Map is entered by one of the three entrances of the visit to Crossbone Isle (the
// ship's landing, back from the isle's cave, back ashore from the deck), the pack stands aside and
// the scene runs on The Broken Seal's own world, as with the pack off.
#define BOOK1_AT_CROSSBONE                                                                         \
    (MainRoutineStateWork.entrance == 74 || MainRoutineStateWork.entrance == 75                    \
     || MainRoutineStateWork.entrance == 76 || MainRoutineStateWork.entrance == 77)
#define BOOK1_PACK_WORLD_SHOWN                                                                     \
    ((MainRoutineStateWork.packs[0] & GS_PACK_WORLD) && !BOOK1_AT_CROSSBONE)
#define BOOK1_ON_BOOK2_WORLD     (BOOK_IS_1 && BOOK1_PACK_WORLD_SHOWN)
#define BOOK1_WORLD_SHIFT_TILES  8
// A Free Roam file on The Lost Age's own World Map scene (book1/free_roam.h): the file's book is
// the scene's, The Lost Age, and the map is neither shifted nor stripped of its own places. What
// Book 1's lands need on it (the cells that are ways in, the snowy north seen from the green
// lands, the pack's own cells west of Vale) is laid over it. Asked only by the World Map's code.
#define FREE_ROAM_ON_BOOK2_WORLD (!BOOK_IS_1 && (MainRoutineStateWork.packs[0] & GS_PACK_FREE_ROAM))
// The pack's snowy north (field_map_grid.c): the metatiles it adds, and whether the World Map is
// drawn with the snowfield's graphics set now (field_world_map.c).
void   fdBook1WorldAddSnowViewMetatiles(void);
Sint32 fdWorldMapShowsSnowfield(void);
// The Free Roam pack's ship (games/book1/src/scene/shared/free_roam_ship.c): where it lies moored
// as the file starts, in Book 1's world pixels, and the way it heads. It is at the east end of the
// beach south-west of the coast road west of Vale, by the river's mouth, its bow to the sand: the
// one stretch of that coast where the map lets a party step ashore from the open sea, so the
// party boards it from the sand and lands on the sand again without moving it.
#define FREE_ROAM_SHIP_X         5104
#define FREE_ROAM_SHIP_Z         1377
#define FREE_ROAM_SHIP_FACING    FACING_SOUTH
// A Book 1 file on The Broken Seal's own world.
#define BOOK1_OWN_WORLD          (BOOK_IS_1 && !BOOK1_PACK_WORLD_SHOWN)

// The file's world: its ground, the metatiles the ground draws, its entrances and its graphics
// sets.
#define BOOK_WORLD_BLOCKS                                                                          \
    (BOOK1_OWN_WORLD ? RESOURCE_B1_WORLD_BLOCKS : RESOURCE_PERSPECTIVE_DATA_A)
#define BOOK_WORLD_METATILES                                                                       \
    (BOOK1_OWN_WORLD ? RESOURCE_B1_WORLD_METATILES : RESOURCE_DEFAULT_MAP_METATILES)
#define BOOK_WORLD_ENTRANCES                                                                       \
    (BOOK1_OWN_WORLD ? RESOURCE_B1_WORLD_ENTRANCES : RESOURCE_DEFAULT_MAP_ENTRANCES)
#define BOOK_WORLD_GRAPHICS                                                                        \
    (BOOK1_OWN_WORLD ? Book1WorldMapGraphicsResources : WorldMapGraphicsResources)

#endif // ALCHEMY_BOOK1_WORLD_H
