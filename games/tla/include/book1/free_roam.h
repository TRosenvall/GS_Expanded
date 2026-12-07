#ifndef ALCHEMY_BOOK1_FREE_ROAM_H
#define ALCHEMY_BOOK1_FREE_ROAM_H

// The Free Roam pack's file of both books (docs/packs.md, "The Free Roam pack"). Its World Map is
// The Lost Age's own scene, which answers Book 1's places as well as its own; Book 1's World Map
// scene is not loaded (but for the visit to Crossbone Isle, book1/world.h). What that scene knows
// of Book 1's places is kept in the lists below (tools/gs-packs/free_roam_places.py,
// games/tla/src/book1/tables.c), in Book 1's own pixels: The Lost Age's map has the same land
// FREE_ROAM_WORLD_SHIFT further east and south.

#include "types.h"

#define FREE_ROAM_WORLD_SHIFT 4096

// How a picture of FreeRoamAreas is entered (FREE_ROAM_AREA.kind).
enum
{
    FREE_ROAM_AREA_PICTURE          = 0, // not at all: Mt. Aleph, Venus Lighthouse, the wreck
    FREE_ROAM_AREA_ONE_WAY          = 1, // by its entrance
    // By its other entrance when the leader comes from that side of the picture, as Book 1's scene
    // chooses (scWorldMapSelectExitByX and ByZ there).
    FREE_ROAM_AREA_OTHER_FROM_EAST  = 2,
    FREE_ROAM_AREA_OTHER_FROM_NORTH = 3,
    FREE_ROAM_AREA_WAY_MASK         = 3,
    // The other entrance is the Quality of Life pack's (Vault's north gate, Kolima's east edge).
    FREE_ROAM_AREA_OTHER_IS_QUALITY_OF_LIFE = 4
};

// A picture of one of Book 1's places on the map, and where touching it leads.
typedef struct FREE_ROAM_AREA
{
    Sint16 sprite; // 0 ends the list
    Sint16 x;
    Sint16 z;
    Uint16 facing;
    Uint32 scene;
    Uint8  kind;
    Uint8  entrance;
    Uint8  otherEntrance;
    Uint8  unused;
} FREE_ROAM_AREA;

// A place code of Book 1's cells that is a way in, and where it leads. The cell carries
// FREE_ROAM_CELL_CODE_FIRST plus the row's number in a Free Roam file: The Lost Age's cells and
// its places' pictures (STEP_CUE_AREA_BASE and the 82 after it) use none of those numbers.
typedef struct FREE_ROAM_DOOR
{
    Uint32 scene;
    Uint8  code; // Book 1's own
    Uint8  entrance;
} FREE_ROAM_DOOR;

#define FREE_ROAM_CELL_CODE_FIRST 192
#define FREE_ROAM_CELL_DOOR_COUNT 12
// The step cue raised by touching one of FreeRoamAreas' pictures.
#define FREE_ROAM_STEP_CUE_AREA   (FREE_ROAM_CELL_CODE_FIRST + FREE_ROAM_CELL_DOOR_COUNT)

// Where an entrance of Book 1's World Map puts the party; x is 0 for a number it has none for.
typedef struct FREE_ROAM_ENTRANCE
{
    Sint16 x;
    Sint16 z;
    Uint16 facing;
} FREE_ROAM_ENTRANCE;

// The Lost Age's World Map takes an entrance of Book 1's as this much plus its number: its own
// entrances end at 99.
#define FREE_ROAM_ENTRANCE_FIRST 128

// The most pictures FreeRoamAreas may list: the scene keeps an actor's slot for each.
#define FREE_ROAM_AREA_SLOTS 48

extern const FREE_ROAM_AREA     FreeRoamAreas[];
extern const FREE_ROAM_DOOR     FreeRoamCellDoors[FREE_ROAM_CELL_DOOR_COUNT];
extern const FREE_ROAM_ENTRANCE FreeRoamEntrances[];
extern const Uint8              FreeRoamEntranceCount;

// A game flag by its own number, whatever book the scene is of (syGameFlagOfBook, system_flags.c):
// for The Lost Age's flags named while a Book 1 scene may be the one running.
#define GS_FLAG_SET_AS_NUMBERED(flag) (GameFlagBytes[(flag) >> 3] |= 1 << ((flag) & 7))
#define GS_FLAG_GET_AS_NUMBERED(flag) ((GameFlagBytes[(flag) >> 3] >> ((flag) & 7)) & 1)
// A story flag of Book 1 (0x800 to 0x9ff) by the number a Free Roam file keeps it at, for code
// that reads it while a scene of The Lost Age runs.
#define FREE_ROAM_BOOK1_STORY_FLAG(flag) ((flag) + 0x400)
// Set in a Free Roam file once it is a file of both books (scene/clear.c): its ship has The Lost
// Age's flags and positions. One of the numbers neither book uses, after
// FLAG_FREE_ROAM_FLAGS_BY_BOOK.
#define FLAG_FREE_ROAM_BOTH_BOOKS 0xaa7

// Book 1's encounter regions by the cell of its own World Map, 256 cells a side
// (tools/gs-packs/free_roam_regions.py): FreeRoamRegionRows[row] is where the row's runs start in
// FreeRoamRegionRuns, and a run is the column it ends before (256 as 0) and its region as
// Book1WorldMapEncounterRules numbers it (0 for none). On The Lost Age's World Map a Free Roam
// party on foot meets Book 1's battles on the cells that have one (fdEncounterRollWorldMap).
extern const Uint16 FreeRoamRegionRows[257];
extern const Uint8  FreeRoamRegionRuns[][2];
#define FREE_ROAM_REGION_SNOWFIELD 7
// Set in the formation such a battle is asked for by (FIELD_STATE.encounter, then the main
// routine's entrance): the battle is Book 1's, and syFreeRoamFollowScene makes the file's book
// Book 1 as the battle loads. The scene loaded after it sets the book again.
#define FREE_ROAM_BOOK1_BATTLE 0x4000

// Where a defeat sends the party from Book 1's places: The Broken Seal's own restart rules
// (its field/return_rules.s), which this engine did not have: a Book 1 scene never set the restart
// point, and a defeat with none led to scene 0, the title. fdSetRestartPoint reads them in a Free
// Roam file while the scene is Book 1's; scene -1 ends them, entrance -1 is any.
typedef struct BOOK1_RESTART_RULE
{
    Sint32 scene;
    Sint32 entrance;
    Sint32 restartScene;
    Sint32 restartEntrance;
} BOOK1_RESTART_RULE;
extern const BOOK1_RESTART_RULE Book1SceneRestartRules[];
// Vale's Sanctum by The Broken Seal's rule for Vale: a Free Roam file's restart point from its
// start, which is in Vale's plaza by no entrance.
#define FREE_ROAM_RESTART_ENTRANCE 2

// As each scene loads in a Free Roam file: the file's book becomes the scene's, and Book 1's way
// out to its World Map leads to The Lost Age's (system_flags.c; gmMainRoutineRun calls it).
void syFreeRoamFollowScene(void);

#endif // ALCHEMY_BOOK1_FREE_ROAM_H
