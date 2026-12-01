// Book 1's placeholder scene, which every scene of The Broken Seal not yet brought over loads
// (tools/gs-book1/scenes.txt lists the ones that are): the map alone, which the party can walk,
// with nobody home.

#include "game/game.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "book1/scene_ids.h"

const SCENE_ENTRANCE *scGetEntrances(void)
{
    return SceneEntrances;
}

const SCENE_REGION *scGetExitRegions(void)
{
    return 0;
}

const Uint32 *scGetExits(void)
{
    return SceneExits;
}

const ACTOR_PLACE *scGetActorPlacements(void)
{
    return ActorPlacements;
}

const CUE *scGetCues(void)
{
    return SceneCues;
}

Sint32 scInit(void)
{
    return 0;
}

Sint32 scPrepareMap(void)
{
    return 0;
}

// Wherever the party comes from, it arrives where a new game used to start in Vale, in front of
// Isaac's house; on another map that is only somewhere to stand.
SCENE_ENTRANCE SceneEntrances[] = {
    {ENTRANCE_DEFAULT, CONDITION_ALWAYS, 340, 0, 904, FACING_SOUTH, 0, -1, -1, -1, -1, 0},
    {SCENE_TABLE_END},
};

Uint32 SceneExits[] = {
    SCENE_EXITS(B1Vale),
    SCENE_EXIT_UNLESS(1, B1Vale, 0, EXIT_FLAG_NONE),
    SCENE_EXITS_END,
};

ACTOR_PLACE ActorPlacements[] = {
    {SCENE_TABLE_END},
};

CUE SceneCues[] = {
    {CUE_TABLE_END},
};
