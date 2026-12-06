// The Free Roam pack on The Lost Age's World Map (docs/packs.md, "The Free Roam pack"): Book 1's
// places, entered from this scene and left to it. Included by games/tla/src/scene/world_map.c,
// the expanded build only.
//
// A Free Roam file is a file of both books, and this scene is its one World Map: Book 1's own
// World Map scene is not loaded (but for the visit to Crossbone Isle). What that scene knew is in
// three lists in the ROM (book1/free_roam.h): the pictures of Book 1's towns and caves and where
// touching each leads, the cells that are ways in, and where each of its entrances puts the party.
// The Lost Age's own places are untouched, and nothing here answers in any other file.
//
// The overlay must end before the world's metatiles (0x02010000) and had some 3,500 bytes left
// before this: the lists are in the ROM for that reason, and what is here is kept short.

#include "book1/free_roam.h"
#include "b1_sprite_rows.h"

// Book 1's flag for Kolima Bridge's drawbridge let down, and the picture's animation then (Book
// 1's WORLD_MAP_BRIDGE_ANIMATION_LOWERED).
#define BOOK1_FLAG_KOLIMA_BRIDGE_LOWERED   0x847
#define WORLD_MAP_BRIDGE_ANIMATION_LOWERED 2

// The pictures' actors while each is in view, by its row of FreeRoamAreas, and the row of the one
// the leader touched last.
ACTOR *FreeRoamAreaActors[FREE_ROAM_AREA_SLOTS] BSS_DATA;
Sint32 FreeRoamAreaTouched                      BSS_DATA;

// The Lost Age's map has pictures of its own on six of Book 1's places, which lead nowhere (Vale,
// Imil, Mt. Aleph and three lighthouses, rows of its places numbered 120). A Free Roam file shows
// its own picture there and not that one (scWorldMapUpdatePlacedActors asks).
Sint32 scFreeRoamHasPicture(Sint32 x, Sint32 z)
{
    const FREE_ROAM_AREA *area;

    for (area = FreeRoamAreas; area->sprite != 0; area++)
    {
        if (area->x + FREE_ROAM_WORLD_SHIFT == x && area->z + FREE_ROAM_WORLD_SHIFT == z)
            return 1;
    }
    return 0;
}

// Each tick, as scWorldMapUpdatePlacedActors does for The Lost Age's places: a picture's actor is
// made as it comes within reach of the camera and released as it leaves, and the leader touching
// one on foot raises FREE_ROAM_STEP_CUE_AREA.
void scFreeRoamUpdateAreas(void)
{
    const FREE_ROAM_AREA *area        = FreeRoamAreas;
    ACTOR                *leader      = fdActorGetById(fdPartyGetLeaderActor());
    Sint32                leaderReach = leader->sprite->scale * leader->radius;
    FIELD_STATE          *state       = RamHeapSlots->fieldState;
    MAP_STATE            *map         = RamHeapSlots->mapGrid;
    ACTOR                *actor       = state->camera;
    ACTOR               **slot        = FreeRoamAreaActors;
    Sint32                wide        = map->zoom <= toFIXED(1) ? 2 : 3;
    FIXED                 left        = actor->x.fixed - toFIXED(80) * wide;
    FIXED                 right       = actor->x.fixed + toFIXED(80) * wide;
    FIXED                 top         = actor->z.fixed - toFIXED(150) * wide;
    FIXED                 bottom      = actor->z.fixed + toFIXED(100) * wide;
    Sint32                i;

    for (i = 0; area->sprite != 0; i++, slot++, area++)
    {
        FIXED px = toFIXED(area->x + FREE_ROAM_WORLD_SHIFT);
        FIXED pz = toFIXED(area->z + FREE_ROAM_WORLD_SHIFT);

        actor = *slot;
        if (px > left && px < right && pz > top && pz < bottom)
        {
            if (actor == NULL)
            {
                SPR *sprite;

                actor = syImportActorCreate(area->sprite, px, 0, pz);
                if (actor == NULL)
                    continue;
                fdActorStartScript(actor, WorldMapPlacedActorScript);
                actor->motionFlags    = 0;
                actor->collisionFlags = ACTOR_SOLID;
                actor->facing         = area->facing;
                if (area->sprite == SPRITE_B1_WORLD_MAP_BRIDGE
                    && syGameFlagGet(FREE_ROAM_BOOK1_STORY_FLAG(BOOK1_FLAG_KOLIMA_BRIDGE_LOWERED)))
                    fdActorSelectAnimation(actor, WORLD_MAP_BRIDGE_ANIMATION_LOWERED);
                sprite        = actor->sprite;
                sprite->scale = syMulFX(sprite->scale, toFIXED(3) / 4);
                *slot         = actor;
            }
            if (area->kind != FREE_ROAM_AREA_PICTURE && MainRoutineStateWork.ownerOverride == 0)
            {
                FIXED dx = ABS(actor->x.fixed - leader->x.fixed);

                if (dx + ABS(actor->z.fixed - leader->z.fixed)
                        < leaderReach + actor->radius * actor->sprite->scale
                    && syGameFlagGet(FLAG_FIELD_HANDLING_REQUESTS) == 0)
                {
                    if (MainRoutineStateWork.movementMode == LEADER_MOVEMENT_WORLD_SAND)
                    {
                        state->psynergy = ACT_PACKED | ABILITY_SAND;
                    }
                    else
                    {
                        FreeRoamAreaTouched = i;
                        state->stepCue      = FREE_ROAM_STEP_CUE_AREA;
                    }
                }
            }
            continue;
        }
        if (actor != NULL)
        {
            fdActorRelease(actor);
            *slot = NULL;
        }
    }
}

// Clears the pictures' actors and starts scFreeRoamUpdateAreas (scInit calls it for a Free Roam
// file).
void scFreeRoamStartAreas(void)
{
    syWordsClear(FreeRoamAreaActors, sizeof(FreeRoamAreaActors));
    sySetTickEvent(scFreeRoamUpdateAreas, EVENT_PASS_TICK);
}

// The leader touched a picture: into its place, by the entrance Book 1's World Map scene takes.
// A place with two ways in is entered by the other one from that side of its picture.
void scFreeRoamEnterArea(Sint32 cue)
{
    const FREE_ROAM_AREA *area     = &FreeRoamAreas[FreeRoamAreaTouched];
    ACTOR                *picture  = FreeRoamAreaActors[FreeRoamAreaTouched];
    ACTOR                *leader   = fdActorGet(MainRoutineStateWork.leaderActorId);
    Sint32                entrance = area->entrance;
    Sint32                way      = area->kind & FREE_ROAM_AREA_WAY_MASK;

    if (picture == NULL)
        return;
    if (!(area->kind & FREE_ROAM_AREA_OTHER_IS_QUALITY_OF_LIFE)
        || (MainRoutineStateWork.packs[0] & GS_PACK_QUALITY_OF_LIFE))
    {
        if ((way == FREE_ROAM_AREA_OTHER_FROM_EAST && leader->x.fixed >= picture->x.fixed)
            || (way == FREE_ROAM_AREA_OTHER_FROM_NORTH && leader->z.fixed < picture->z.fixed))
            entrance = area->otherEntrance;
    }
    fdScriptPlaySound(SE_MAP_EXIT);
    fdScriptSetDestination(area->scene, entrance);
}

// The leader stepped on a cell of Book 1's that is a way in. The ship passes over.
void scFreeRoamEnterCell(Sint32 cue)
{
    const FREE_ROAM_DOOR *door = &FreeRoamCellDoors[cue - FREE_ROAM_CELL_CODE_FIRST];

    if (MainRoutineStateWork.ownerOverride != 0)
        return;
    fdScriptPlaySound(SE_MAP_EXIT);
    fdScriptSetDestination(door->scene, door->entrance);
}

// The row scFreeRoamGetEntrances fills, and the table's end.
SCENE_ENTRANCE FreeRoamEntranceRows[2] = {
    { 0, CONDITION_ALWAYS, 0, 0, 0, 0, 0, -1, -1, -1, -1, 0 },
    { SCENE_TABLE_END },
};

// A Book 1 scene's way out to Book 1's World Map arrives here, by that scene's entrance
// FREE_ROAM_ENTRANCE_FIRST further on (syFreeRoamFollowScene): the party stands where Book 1's
// entrance puts it, FREE_ROAM_WORLD_SHIFT further east and south. An entrance Book 1's scene has
// no row for is taken as its arrival from Vale.
const SCENE_ENTRANCE *scFreeRoamGetEntrances(void)
{
    Sint32                    number = MainRoutineStateWork.entrance - FREE_ROAM_ENTRANCE_FIRST;
    const FREE_ROAM_ENTRANCE *from;

    if (number >= FreeRoamEntranceCount || FreeRoamEntrances[number].x == 0)
        number = 1;
    from                            = &FreeRoamEntrances[number];
    FreeRoamEntranceRows[0].entrance = MainRoutineStateWork.entrance;
    FreeRoamEntranceRows[0].x        = from->x + FREE_ROAM_WORLD_SHIFT;
    FreeRoamEntranceRows[0].z        = from->z + FREE_ROAM_WORLD_SHIFT;
    FreeRoamEntranceRows[0].facing   = from->facing;
    return FreeRoamEntranceRows;
}

// The rows of the scene's cue table for the above.
#define FREE_ROAM_CELL_CUE(door)                                                                   \
    {CUE_STEP, FREE_ROAM_CELL_CODE_FIRST + (door), CONDITION_ALWAYS, SCRIPT_REF(scFreeRoamEnterCell)}
#define FREE_ROAM_CUES                                                                             \
    {CUE_STEP, FREE_ROAM_STEP_CUE_AREA, CONDITION_ALWAYS, SCRIPT_REF(scFreeRoamEnterArea)},       \
    FREE_ROAM_CELL_CUE(0), FREE_ROAM_CELL_CUE(1), FREE_ROAM_CELL_CUE(2), FREE_ROAM_CELL_CUE(3),   \
    FREE_ROAM_CELL_CUE(4), FREE_ROAM_CELL_CUE(5), FREE_ROAM_CELL_CUE(6), FREE_ROAM_CELL_CUE(7),   \
    FREE_ROAM_CELL_CUE(8), FREE_ROAM_CELL_CUE(9), FREE_ROAM_CELL_CUE(10), FREE_ROAM_CELL_CUE(11),
