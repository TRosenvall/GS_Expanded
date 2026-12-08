/// @file
/// Book 1's own game tables: The Broken Seal's, where The Lost Age's differ
/// and a Book 1 file must keep The Broken Seal's balance. They are The Broken
/// Seal's sources, compiled here under names of their own; the expanded build
/// links them past The Lost Age's 16 MB, since the game's own bank has no
/// room for them.
///
/// - The characters: starting levels and equipment, and Jenna's growth
///   (gmCharacterGetDefinition).
/// - The classes: The Lost Age rebalanced 91 of The Broken Seal's 203 and
///   replaced its last three, the childhood classes and Jenna's
///   (gmClassGetDefinition, gmClassDetermine).

#include "ability_ids.h"
#include "item_ids.h"
#include "types.h"
#include "book1/classes.h"
#include "game/character_ids.h"
#include "game/game.h"

#define CharacterDefinitionTable Book1CharacterDefinitionTable
#include "../../../book1/tbs/src/game/character_table.c"
#undef CharacterDefinitionTable

#define ClassDefinitionTable Book1ClassDefinitionTable
#include "../../../book1/tbs/src/game/class_table.c"
#undef ClassDefinitionTable

// The Lost Age's experience table, moved here from the game's full bank (experience_table.c).
#define GS_MOVED_TABLES
#include "../game/experience_table.c"
#undef GS_MOVED_TABLES

// The Reloaded pack's tables (book1/classes.h).
#include "reloaded_tables.inc"
#include "reloaded2_tables.inc"
#include "reloaded_icons.inc"
// The Fallen & Risen Star pack's (tools/gs-packs/reloaded.py --pack star).
#include "star_tables.inc"
#include "star2_tables.inc"
#include "star_icons.inc"

// The enemies: The Lost Age changed many of the rows both games have. The rows are placed by each
// enemy's name (tools/gs-book1/gen_battle.py), so they sit at The Lost Age's numbers.
#include "book1/battle.h"

// The Lost Age gave the names Lich and Kobold to new enemies of its own and kept The Broken Seal's
// two, with their looks, as rows it no longer uses. Book 1's are those.
#define ENEMY_LICH   ENEMY_LICH_UNUSED
#define ENEMY_KOBOLD ENEMY_KOBOLD_UNUSED

// The name field of an enemy's row, left blank: fourteen spaces.
#ifndef BLANK_NAME
#define BLANK_NAME "              "
#endif

const ENEMY_DEFINITION Book1EnemyDefinitions[BOOK1_ENEMY_COUNT] = {
#include "b1_enemies.inc"
};

// The formations and the encounter zones, which name their enemies and so come out in The Lost
// Age's numbers.
#define Formations Book1Formations
// The enemies The Broken Seal's monster battles never draw: its Battle Arena's list, which nothing
// reads yet (docs/book1/GAPS.md).
#define BattleFormationExcludedEnemies Book1BattleFormationExcludedEnemies
#include "../../../book1/tbs/src/battle/formations.c"
#undef Formations
#undef BattleFormationExcludedEnemies

// The two formations Golden Sun Reloaded changes: one Skeleton becomes one or two Bone Fighters,
// and one Magicore two (read from its Formations, rows 126 and 280).
const FORMATION ReloadedBook1Formation126 = {
    .memberIds = {ENEMY_ROW(ENEMY_BONE_FIGHTER)},
    .minCounts = {1},
    .maxCounts = {2},
};
const FORMATION ReloadedBook1Formation280 = {
    .memberIds = {ENEMY_ROW(ENEMY_MAGICORE)},
    .minCounts = {2},
    .maxCounts = {2},
};

#define EncounterZones Book1EncounterZones
#include "../../../book1/tbs/src/field/encounter_zones.c"
#undef EncounterZones

// The World Map: its graphics sets, in the order of The Lost Age's WorldMapGraphicsResources (the
// green lands, the snowfield, then the tropical and blizzard rows, which no region of Book 1's
// world picks and which repeat the first). The Broken Seal's tile animation script is The Lost
// Age's default one, byte for byte.
#include "resource_ids.h"
#include "book1/world.h"

#define BOOK1_WORLD_SET_A                                                                          \
    {                                                                                              \
        RESOURCE_B1_WORLD_MAP_PALETTE_A, RESOURCE_DEFAULT_MAP_ANIMATION,                           \
        RESOURCE_B1_WORLD_COLLISION,     RESOURCE_B1_WORLD_MAP_TILES_A1,                           \
        RESOURCE_B1_WORLD_MAP_TILES_A2,  RESOURCE_B1_WORLD_MAP_TILES_A3,                           \
        RESOURCE_B1_WORLD_MAP_TILES_A4,  RESOURCE_B1_WORLD_MAP_TILES_A5,                           \
        RESOURCE_B1_WORLD_MAP_TILES_A6,                                                            \
    }

const Uint32 Book1WorldMapGraphicsResources[4][9] = {
    BOOK1_WORLD_SET_A,
    {
        RESOURCE_B1_WORLD_MAP_PALETTE_B, RESOURCE_DEFAULT_MAP_ANIMATION,
        RESOURCE_B1_WORLD_COLLISION,     RESOURCE_B1_WORLD_MAP_TILES_B1,
        RESOURCE_B1_WORLD_MAP_TILES_B2,  RESOURCE_B1_WORLD_MAP_TILES_B3,
        RESOURCE_B1_WORLD_MAP_TILES_B4,  RESOURCE_B1_WORLD_MAP_TILES_B5,
        RESOURCE_B1_WORLD_MAP_TILES_B6,
    },
    BOOK1_WORLD_SET_A,
    BOOK1_WORLD_SET_A,
};

// The World Map's random battles: The Broken Seal's rules, its regions numbered as the converter
// leaves them in the ground (the snowfield 47 and Fuchin 8, which the engine reads modulo 20).
#define WORLD_MAP_ENCOUNTER_REGION_VALE_VAULT     1
#define WORLD_MAP_ENCOUNTER_REGION_BILIBIN_KOLIMA 2
#define WORLD_MAP_ENCOUNTER_REGION_XIAN_ALTIN     3
#define WORLD_MAP_ENCOUNTER_REGION_KALAY          4
#define WORLD_MAP_ENCOUNTER_REGION_TOLBI          5
#define WORLD_MAP_ENCOUNTER_REGION_SUHALLA        6
#define WORLD_MAP_ENCOUNTER_REGION_SNOWFIELD      7
#define WORLD_MAP_ENCOUNTER_REGION_FUCHIN         8
// The Lost Age's own declarations first: The Broken Seal's zone numbers replace its names after.
#include "djinn_ids.h"
#include "field/field.h"
#include "field/field_engine.h"
#include "field/map_grid.h"
#include "field/script_commands.h"
#include "b1_encounter_zones.h"

// The same source holds each Djinni battle's zone and slot, which fdEncounterGetDjinnFormation
// reads for a Book 1 file as pairs of halfwords.
typedef Uint16 DJINNI_BATTLE[2]; // a zone, then a slot

#define WorldMapEncounterRules Book1WorldMapEncounterRules
#define EncounterDjinnBattles  Book1EncounterDjinnBattles
#include "../../../book1/tbs/src/field/world_map_encounter_rules.c"
#undef WorldMapEncounterRules
#undef EncounterDjinnBattles

// A test start, unset in the build (book1/scene_ids.h).
#include "book1/scene_ids.h"
const volatile Uint16 Book1TestStart[6] = {BOOK1_TEST_START_NONE, 0, 0, 0, 0, 0};
// More story flags for a test start to set (0 for none; BOOK1_TEST_FLAG_AS_NUMBERED and
// BOOK1_TEST_FLAG_CLEAR, book1/scene_ids.h).
const volatile Uint16 Book1TestFlags[BOOK1_TEST_FLAG_COUNT] = {0};

// The Free Roam pack: Book 1's places as The Lost Age's World Map answers them
// (book1/free_roam.h, tools/gs-packs/free_roam_places.py).
#include "book1/free_roam.h"
#include "macros.h"
#include "static_assert.h"
#include "b1_sprite_rows.h"
#include "field/scene_tables.h"
#include "free_roam_places.inc"

#define X(scene) extern char scene;
FREE_ROAM_SCENES(X)
#undef X

const FREE_ROAM_AREA FreeRoamAreas[] = {
#define X(sprite, x, z, facing, kind, scene, entrance, other)                                      \
    { sprite, x, z, facing, (Uint32)&scene, kind, entrance, other, 0 },
// A picture with no way in has no scene: its row holds the list's own address, never read.
#define FreeRoamNoScene FreeRoamAreas
    FREE_ROAM_AREAS(X)
#undef X
#undef FreeRoamNoScene
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

const FREE_ROAM_DOOR FreeRoamCellDoors[FREE_ROAM_CELL_DOOR_COUNT] = {
#define X(code, scene, entrance) { (Uint32)&scene, code, entrance },
    FREE_ROAM_CELL_DOORS(X)
#undef X
};

const FREE_ROAM_ENTRANCE FreeRoamEntrances[] = {
#define X(x, z, facing) { x, z, facing },
    FREE_ROAM_ENTRANCES(X)
#undef X
};
const Uint8 FreeRoamEntranceCount = ARRAY_COUNT(FreeRoamEntrances);

// The Broken Seal's restart rules (games/tbs/src/field/return_rules.s), row for row.
#define BOOK1_RESTART_RULES(X)                                                                     \
    X(ValePrologue, 15, CottageRoomsB, 16) X(Vale, 16, Sanctum, 2) X(Vault, 1, Sanctum, 12)        \
    X(Vault, 3, Sanctum, 12) X(Bilibin, -1, Sanctum, 35) X(Kolima, -1, Kolima, 12)                 \
    X(Imil, -1, IceRooms, 7) X(FuchinTempleGrounds, -1, FuchinTempleGrounds, 5)                    \
    X(Xian, -1, Sanctum, 32) X(Altin, -1, Sanctum, 29) X(LamaTemple, -1, LamaTemple, 5)            \
    X(VaultRevisit, -1, Sanctum, 11) X(Kalay, -1, KalaySanctum, 2) X(Lunpa, 3, RockRooms, 11)      \
    X(Tolbi, -1, StuccoRoomsB, 30) X(Suhalla, -1, TimberRoomsA, 6)                                 \
    X(Lalivero, -1, TimberRoomsB, 12) X(BattleArena, -1, BattleArena, 1)
#define X(scene, entrance, restart, restartEntrance)                                               \
    extern char SceneIdB1##scene;                                                                  \
    extern char SceneIdB1##restart;
BOOK1_RESTART_RULES(X)
#undef X
const BOOK1_RESTART_RULE Book1SceneRestartRules[] = {
#define X(scene, entrance, restart, restartEntrance)                                               \
    { (Sint32)&SceneIdB1##scene, entrance, (Sint32)&SceneIdB1##restart, restartEntrance },
    BOOK1_RESTART_RULES(X)
#undef X
    { -1, -1, -1, -1 }
};

// Book 1's encounter regions by the cell (tools/gs-packs/free_roam_regions.py).
#include "free_roam_regions.inc"
const Uint16 FreeRoamRegionRows[257] = { FREE_ROAM_REGION_ROWS };
const Uint8  FreeRoamRegionRuns[][2] = { FREE_ROAM_REGION_RUNS };
STATIC_ASSERT(ARRAY_COUNT(FreeRoamAreas) - 1 <= FREE_ROAM_AREA_SLOTS);
STATIC_ASSERT(FREE_ROAM_ENTRANCE_FIRST + ARRAY_COUNT(FreeRoamEntrances) <= 256);

// The joined maps (field/seam.h), written by tools/gs-maps/join_maps.py.
#include "field/seam.h"
#include "seam_b1_vale_west.inc"
const SEAM_MAP SeamMaps[]   = {SEAM_B1_VALE_WEST};
const Uint8    SeamMapCount = sizeof(SeamMaps) / sizeof(SeamMaps[0]);
#if GS_BIGSAVE
// A run-time chunk's cells, by joined map as SeamMaps (field/seam.h, "Run-time chunks").
const Uint32 SeamBlanks[][4] = {SEAM_B1_VALE_WEST_BLANK};
#endif
