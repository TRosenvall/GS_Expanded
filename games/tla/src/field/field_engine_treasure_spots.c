// The map's treasure spots: chests and Psynergy Stones. Part of field_engine.c.

#include "field/script.h"

// Sets an actor's y and groundHeight to the map's height at its x and z.
void fdActorSnapToTerrain(void *actorPtr)
{
    ACTOR *actor = actorPtr;
    Sint32 groundHeight;

    groundHeight        = fdMapGridGetTerrainHeightStub(0, actor->x.fixed, actor->z.fixed);
    actor->y.fixed      = groundHeight;
    actor->groundHeight = groundHeight;
}

// The current scene's rows of the scene item table (SceneItems): those after the first header for
// this scene whose flag is -1 or not yet set, or NULL.
#if GS_EXPANDED
// Book 1's container rows. The Broken Seal keeps a scene's treasure in its cue table: an examine
// cue on a treasure spot (ids 100 to 239) whose value says what the search finds. A Book 1 scene's
// rows are made from those cues each time they are asked for, in the form The Lost Age's treasure
// code reads (CONTAINER_ROW), so the chests, Mimics and Psynergy Stones are The Lost Age's own. The
// rows are written past the map's scene part, which a Book 1 map hardly uses.
#define BOOK1_CONTAINER_ROWS    ((Sint16 *)(RamMapScenePoints + 0x1800))
#define BOOK1_CONTAINER_MAX     15
#define BOOK1_SPOT_FIRST        100
#define BOOK1_SPOT_LAST         239
// An examine cue's kind and what it is on, without its facing.
#define BOOK1_EXAMINE_CUE_MASK  0x1ff
// The Broken Seal's finds that The Lost Age gave up (its scene_tables.h).
#define BOOK1_FIND_PSYNERGY_STONE 0x00300000
#define BOOK1_FIND_MIMIC          0x00500000

static Sint16 *fdBook1SceneItemGetRows(void)
{
    FIELD_STATE *state = RamHeapSlots->fieldState;
    CUE_VIEW    *cue   = state->cues;
    Sint16      *rows  = BOOK1_CONTAINER_ROWS;
    Sint16      *row   = rows;
    Sint32       count = 0;
    Sint32       pos[3];
    Sint32       i;

    if (cue == NULL)
        return NULL;
    for (; cue->flags != -1 && count < BOOK1_CONTAINER_MAX; cue++)
    {
        Sint32 subject = cue->value;
        Uint32 find    = cue->result;
        Sint32 type;
        Sint32 contents;

        if (subject < BOOK1_SPOT_FIRST || subject > BOOK1_SPOT_LAST)
            continue;
        if ((find & FIND_FUNCTION_BITS) != 0)
            continue;
        if ((cue->flags & BOOK1_EXAMINE_CUE_MASK) == EXAMINE_CUE(EXAMINE_CHEST))
        {
            if ((find & FIND_TYPE_MASK) == BOOK1_FIND_MIMIC)
            {
                type     = CONTAINER_MIMIC;
                contents = (Uint16)find;
            }
            else if ((find & FIND_TYPE_MASK) == BOOK1_FIND_PSYNERGY_STONE)
            {
                type     = CONTAINER_PSYNERGY_STONE;
                contents = (Uint16)find;
            }
            else if ((find & FIND_TYPE_MASK) == FIND_COINS(0))
            {
                type     = CONTAINER_CHEST;
                contents = CONTAINER_COINS | (Uint16)find;
            }
            else if ((find & FIND_TYPE_MASK) == FIND_ITEM(0))
            {
                type     = CONTAINER_CHEST;
                contents = find & 0xfff;
            }
            else
            {
                continue;
            }
        }
        else if ((cue->flags & BOOK1_EXAMINE_CUE_MASK) == CUE_EXAMINE
                 && (find & FIND_TYPE_MASK) == BOOK1_FIND_PSYNERGY_STONE)
        {
            type     = CONTAINER_PSYNERGY_STONE;
            contents = (Uint16)find;
        }
        else
        {
            continue;
        }
        // The first cue for a spot is the one that places something there.
        for (i = 0; i < count; i++)
        {
            if (rows[i * 4 + 1] == subject)
                break;
        }
        if (i != count)
            continue;
        // A spot the map does not have places nothing.
        if (fdSceneItemFindPos(subject, pos))
            continue;
        *row++ = type;
        *row++ = subject;
        *row++ = cue->condition;
        *row++ = contents;
        count++;
    }
    *row = 0;
    return count != 0 ? rows : NULL;
}

// A Free Roam file has no treasure chests, in either book (the user, 6 December: "every treasure
// chest should be removed completely"). The rows stay as they are, since a scene names its other
// treasure by its place among them; fdPlaceTreasureSpots makes no actor for a chest or a Mimic, and
// with no actor nothing opens one. That is all of it in The Lost Age's scenes. In a Book 1 scene
// the chest's examine cue is still on its metatile: this is true of such a cue (one that gives an
// item, coins or a Mimic; a scene's own function is the scene's affair), and the search and Reveal
// pass it over.
Bool fdFreeRoamChestCue(const struct CUE_VIEW *cue)
{
    if (!GS_FREE_ROAM || MainRoutineStateWork.book != BOOK_1 || cue == NULL)
        return FALSE;
    return (cue->flags & BOOK1_EXAMINE_CUE_MASK) == EXAMINE_CUE(EXAMINE_CHEST)
        && (cue->result & FIND_FUNCTION_BITS) == 0;
}

// Nor has a Free Roam file anything to find in a jar, a barrel, a box, a pond, a grave or on or
// in the ground (the user, 6 December: "no items in jars, barrels or on the ground. Though
// examine text can remain"). The Lost Age's such finds are rows of SceneItems, each with the flag
// set as it is taken: this sets the flag of every such row of every scene, by its own number
// whatever the book, so that each of The Lost Age's scenes is from its first frame as it is once
// its finds are taken (no actor, no icon, no sparkle under Reveal, the jar's "found nothing"
// line), a state every scene already has. fdEngineRun calls it before the scene's cues and
// placements are asked for. Chests and Mimics have no actor (above) and keep their flags;
// Psynergy Stones and the summons' tablets are as ever. Book 1's finds are examine cues:
// fdBook1ExamineFind and fdBook1SpawnRevealMarkers pass them over.
#include "book1/free_roam.h"
// Nor a Psynergy Stone or a summons' tablet (the user, 6 December: "give the player all summon
// tablets and remove them from the overworld. Same with psynergy stones"): no spot of any kind
// is kept. A tablet's flag is its summons', so setting it teaches the summons; the start teaches
// them all besides (scFreeRoamTeachSummons, clear.c).
#define FREE_ROAM_KEEPS_SPOT(type) (0)
void fdFreeRoamTakeFinds(void)
{
    const Sint16 *row = SceneItems;

    if (!GS_FREE_ROAM)
        return;
    while (row[0] != 0)
    {
        if (row[0] & SCENE_ITEMS_HEADER)
        {
            row += 2;
            continue;
        }
        if (!FREE_ROAM_KEEPS_SPOT(row[0]) && row[0] != CONTAINER_CHEST && row[0] != CONTAINER_MIMIC
            && row[2] != -1)
            GS_FLAG_SET_AS_NUMBERED(row[2]);
        row += 4;
    }
}
#endif

Sint16 *fdSceneItemGetRows(void)
{
    Sint32  scene = MainRoutineStateWork.next;
    // Reloaded's contents for 22 of Book 2's chests and spots, with its pack on.
    Sint16 *p     = GS_TABLE2(Sint16 *, Book2SceneItems, SceneItems);
    Sint16 *found = NULL;
    Sint32  header;
    Sint32  flag;
    Sint16  value;

#if GS_EXPANDED
    if (MainRoutineStateWork.book == BOOK_1)
        return fdBook1SceneItemGetRows();
#endif
    for (;;)
    {
        header = *p++;
        flag   = *p++;
        if (header == 0)
            break;
        if ((header & (SCENE_ITEMS_HEADER - 1)) == scene && (flag == -1 || !syGameFlagGet(flag)))
        {
            found = p;
            break;
        }
        // Skip to the next header or the end.
        while ((value = p[0]) != 0 && !(value & SCENE_ITEMS_HEADER))
            p += 2;
    }
    return found;
}

// Clears out, then fills it with the position of scene point value; returns 0 when the point was
// found, else -1.
Sint32 fdSceneItemFindPos(Sint32 value, Sint32 *out)
{
    SET_VECTOR(out, 0, 0, 0);
    return fdScenePointGetPos(value, out);
}

// Places an actor at each of the map's treasure spots (ids 100 to 239) that the scene has a script
// for, up to sixteen: a chest for a chest script, shown open once its flag is set and gone once its
// mimic was beaten, and a Psynergy Stone for an examine cue giving one, until it is taken.
void fdPlaceTreasureSpots(void)
{
    Sint16      *rows  = fdSceneItemGetRows();
    FIELD_STATE *state = RamHeapSlots->fieldState;
    Sint32       i;
    Sint16       type;
    Sint32       id;
    Sint32       flag;
    Sint32       item;
    Sint32       pos[3];
    Sint32       kind;
    Sint32       buried;
    ACTOR       *actor;

    if (rows == NULL)
        return;
    i    = 0;
    type = *rows++;
    if (type == 0 || (type & SCENE_ITEMS_HEADER))
        return;
    do
    {
        id    = rows[0];
        flag  = rows[1];
        item  = rows[2];
        rows += 3;
        if ((type == CONTAINER_CHEST || flag == -1 || !syGameFlagGet(flag))
            && !fdSceneItemFindPos(id, pos))
        {
            buried = 0;
            if ((Uint16)(type - CONTAINER_CHEST) <= CONTAINER_MIMIC - CONTAINER_CHEST)
                kind = SPRITE_CHEST;
            else if (type == CONTAINER_PSYNERGY_STONE)
                kind = SPRITE_PSYNERGY_STONE;
            else if (type == CONTAINER_STONE_TABLET)
                kind = SPRITE_STONE_TABLET;
            else if (type == CONTAINER_GROUND)
                kind = SPRITE_UNSEEN_MARKER;
            else
            {
                buried = 1;
                kind   = SPRITE_UNSEEN_MARKER;
            }
#if GS_EXPANDED
            // A few of The Broken Seal's scenes stand a chest's actor on the spot themselves
            // (Gondowan Cave's river room, Lunpa Fortress); most leave it to the engine. With
            // this engine's own chest on the spot too, that actor stayed in front of it, shut,
            // once the chest was opened. The scene's chest on a chest's metatile is let go.
            if (MainRoutineStateWork.book == BOOK_1 && kind == SPRITE_CHEST)
            {
                Sint32 placed;

                for (placed = 1; placed < FIELD_TREASURE_ACTOR; placed++)
                {
                    ACTOR *other = state->actors[placed];

                    if (other == NULL || placed == MainRoutineStateWork.leaderActorId)
                        continue;
                    if (FIELD_METATILE(other->x.fixed) != FIELD_METATILE(pos[0])
                        || FIELD_METATILE(other->z.fixed) != FIELD_METATILE(pos[2]))
                        continue;
                    // Only another chest: Tunnel Ruins stands a statue on each of two chests'
                    // metatiles, which Reveal takes away.
                    if (fdActorGetSpriteId(other) != SPRITE_CHEST)
                        continue;
                    fdActorReleaseById(placed);
                }
            }
            // No chest in a Free Roam file (fdFreeRoamChestCue), the scene's own let go above,
            // and no find of any other kind (fdFreeRoamTakeFinds has set their flags; this is
            // for a row without one).
            if (GS_FREE_ROAM && !FREE_ROAM_KEEPS_SPOT(type))
                actor = NULL;
            else
#endif
                actor = fdActorCreateStub(kind, pos[0], pos[1], pos[2]);
            if (actor != NULL)
            {
                if (state->mode == ACTOR_SYSTEM_WORLD_MAP)
                {
                    actor->motionFlags  = ACTOR_FALLS;
                    actor->groundHeight = 0;
                    actor->y.fixed      = 0;
                }
                else
                {
                    actor->groundHeight =
                        fdMapGridGetTerrainHeightStub(0, actor->x.fixed, actor->z.fixed);
                    actor->y.fixed += actor->groundHeight;
                    if (buried)
                    {
                        Uint8        *motionFlags = &actor->motionFlags;
                        MAP_STATE    *map;
                        MAP_METATILE *metatiles;
                        Sint32        x;
                        Sint32        z;

                        *motionFlags         = ACTOR_FALLS;
                        actor->groundHeight -= toFIXED(16);
                        actor->y.fixed       = actor->groundHeight;
                        map                  = RamHeapSlots->mapGrid;
                        x                    = FIELD_METATILE(actor->x.fixed);
                        z                    = FIELD_METATILE(actor->z.fixed);
                        metatiles            = (MAP_METATILE *)MapGridMetatileBuffer;
                        if (map != NULL)
                            metatiles = map->layers[0].metatiles;
                        metatiles += x + z * MAPGRID_SIZE;
                        if ((Uint32)(metatiles->collisionCode - METATILE_BEHAVIOR_JAR)
                            <= METATILE_BEHAVIOR_WELL - METATILE_BEHAVIOR_JAR)
                            metatiles->collisionCode = METATILE_BEHAVIOR_NORMAL;
                    }
                }
                fdActorSelectAnimationStub(actor, ANIM_STAND);
                fdActorSetSpriteFlagsStub(actor, 0);
                if (syGameFlagGet(flag))
                    fdActorSelectAnimationStub(actor, TREASURE_SPOT_CHEST_OPEN);
                fdActorStartIdleStub(actor);
                actor->homeX                            = actor->x.fixed / toFIXED(1);
                actor->homeZ                            = actor->z.fixed / toFIXED(1);
                actor->priorityFlags                    = ACTOR_PRIORITY_AUTOMATIC;
                actor->collisionFlags                   = ACTOR_SOLID;
                state->actors[FIELD_TREASURE_ACTOR + i] = actor;
                if (type == CONTAINER_GROUND)
                    fdActorShowItemIconById(FIELD_TREASURE_ACTOR + i, item);
                if (type == CONTAINER_POND)
                    actor->collisionFlags = 0;
            }
        }
        i++;
        if (i >= TREASURE_SPOT_MAX)
            break;
        type = *rows++;
        if (type == 0)
            break;
    } while (!(type & SCENE_ITEMS_HEADER));
}

// OAM attribute 1's sizes (GBATEK "OBJ Attributes"): an OBJ_SHAPE_HORIZONTAL sprite of size 0 is 16
// by 8 pixels, an OBJ_SHAPE_SQUARE one of size 1 16 by 16.
enum
{
    OAM_SIZE_16X8  = 0, // with OBJ_SHAPE_HORIZONTAL
    OAM_SIZE_16X16 = 1  // with OBJ_SHAPE_SQUARE
};

// TREASURE_SPOT_PUT_AWAY moves the actor to x and z 0 and marks it with sceneWord
// TREASURE_SPOT_ON_METATILE; any other mode draws its sprite wide, 16 by 8 pixels, 4 pixels lower.
void fdActorSetWideSprite(Uint32 actorId, Sint32 mode)
{
    ACTOR *actor;
    SPR   *sprite;

    actor = fdActorLookup(actorId);
    if (actor == 0)
        return;
    if (mode == TREASURE_SPOT_PUT_AWAY)
    {
        actor->x.fixed   = 0;
        actor->z.fixed   = 0;
        actor->sceneWord = TREASURE_SPOT_ON_METATILE;
        return;
    }
    sprite = actor->sprite;
    if (sprite == 0)
        return;
    sprite->offsetY     += 4;
    sprite->image.shape  = OBJ_SHAPE_HORIZONTAL;
    sprite->image.size   = OAM_SIZE_16X8;
}

// Draws the actor's sprite square, 16 by 16 pixels, 8 pixels down.
void fdActorSetSquareSprite(Uint32 actorId)
{
    ACTOR *actor;
    SPR   *sprite;

    actor = fdActorLookup(actorId);
    if (actor == 0)
        return;
    sprite = actor->sprite;
    if (sprite == 0)
        return;
    sprite->offsetY     = 8;
    sprite->image.shape = OBJ_SHAPE_SQUARE;
    sprite->image.size  = OAM_SIZE_16X16;
}

// Returns the OAM shape of the actor's sprite (0 square, 1 wide, 2 tall), or 0 without one.
Sint32 fdActorGetSpriteShape(Uint32 actorId)
{
    ACTOR *actor;
    SPR   *sprite;
    Sint32 shape = OBJ_SHAPE_SQUARE;

    actor        = fdActorLookup(actorId);
    if (actor != 0)
    {
        sprite = actor->sprite;
        if (sprite != 0)
            shape = sprite->image.shape;
    }
    return shape;
}

// RETURN_HOME_CLEAR_Z moves the actor to z 0; RETURN_HOME_DUG_UP sets flag, draws a moved actor
// square again and drops it back home (homeX, homeZ) at Scoop's anchor.
void fdActorReturnHome(Sint32 mode, Uint32 actorId, Sint32 flag)
{
    ACTOR *actor;

    actor = fdActorLookup(actorId);
    if (actor == 0)
        return;
    if (mode == RETURN_HOME_CLEAR_Z)
        actor->z.fixed = 0;
    if (mode == RETURN_HOME_DUG_UP)
    {
        syGameFlagSet(flag);
        if (actor->x.fixed != 0)
            fdActorSetSquareSprite(actorId);
        actor->x.fixed = toFIXED(actor->homeX);
        actor->z.fixed = toFIXED(actor->homeZ);
        fdScoopDropFromHand(actorId);
    }
}

// Shakes the actor's facing at random for 16 ticks, then turns it back.
UNUSED void fdActorShakeAngle(Uint32 actorId)
{
    ACTOR *actor;
    Sint32 angle;
    Sint32 i;

    actor = fdActorLookup(actorId);
    if (actor == 0)
        return;
    angle = actor->facing;
    for (i = 0; i < 16; i++)
    {
        Uint32 a = syRandom();
        Uint32 b = syRandom();
        Uint32 current;

        current         = actor->facing;
        b             >>= 4;
        a             >>= 4;
        actor->facing   = current + (a - b);
        sySynch(1);
    }
    actor->facing = angle;
}

// Closes the chest of the actor again (its item could not be carried), with SE_CHEST_CLOSE, and
// waits 12 ticks.
void fdTreasureSpotCloseChest(Uint32 actorId)
{
    fdActorSelectAnimationStub(fdActorLookup(actorId), TREASURE_SPOT_CHEST_CLOSING);
    sySoundPlayStub(SE_CHEST_CLOSE);
    sySynch(12);
}

// Makes the chest of the actor jump up as a mimic: after 18 ticks it takes
// TREASURE_SPOT_CHEST_MIMIC, plays SE_ENEMY_CRY and gets an upward velocity of 8 pixels a tick, its
// shadow shown.
void fdTreasureSpotLaunchMimic(Uint32 actorId)
{
    ACTOR *actor;

    actor = fdActorLookup(actorId);
    sySynch(18);
    fdActorSelectAnimationStub(actor, TREASURE_SPOT_CHEST_MIMIC);
    sySoundPlayStub(SE_ENEMY_CRY);
    if (actor != 0)
    {
        actor->velocityY = toFIXED(8);
        fdActorSetSpriteFlagsStub(actor, SPRITE_FLAG_SHADOW);
    }
}

// Opens the chest of the actor with SE_CHEST_OPEN, and waits 12 ticks.
void fdTreasureSpotOpenChest(Uint32 actorId)
{
    fdActorSelectAnimationStub(fdActorLookup(actorId), TREASURE_SPOT_CHEST_OPENING);
    sySoundPlayStub(SE_CHEST_OPEN);
    sySynch(12);
}

// Shows the chest of the actor open, with no sound.
void fdTreasureSpotShowOpened(Uint32 actorId)
{
    fdActorSelectAnimationStub(fdActorLookup(actorId), TREASURE_SPOT_CHEST_OPEN);
}

// Opens the empty chest of the actor with SE_CHEST_OPEN, and waits 12 ticks.
void fdTreasureSpotOpenEmptyChest(Uint32 actorId)
{
    fdActorSelectAnimationStub(fdActorLookup(actorId), TREASURE_SPOT_CHEST_OPENING_EMPTY);
    sySoundPlayStub(SE_CHEST_OPEN);
    sySynch(12);
}

// Returns the actor, or NULL.
ACTOR *fdTreasureSpotGetActor(Uint32 actorId)
{
    return fdActorLookup(actorId);
}

// Releases the actor and empties its slot.
void fdTreasureSpotRemove(Uint32 actorId)
{
    fdActorReleaseAtIndex(actorId);
}

// Moves the actor to (x, z) on the ground, 16.16 pixels; -1 keeps its home (homeX, homeZ) on that
// axis.
void fdTreasureSpotSetActorPos(Uint32 actorId, FIXED x, FIXED z)
{
    ACTOR *actor;

#if GS_EXPANDED
    // A Book 1 scene names the treasure by its spot (100 to 239), as The Broken Seal's does: the
    // actor is the one fdPlaceTreasureSpots made for the row with that id.
    if (MainRoutineStateWork.book == BOOK_1 && actorId >= BOOK1_SPOT_FIRST
        && actorId <= BOOK1_SPOT_LAST)
    {
        Sint16 *rows = fdSceneItemGetRows();
        Sint32  i    = 0;
        Sint16  type;

        if (rows == NULL)
            return;
        type = *rows++;
        if (type == 0 || (type & SCENE_ITEMS_HEADER))
            return;
        for (;;)
        {
            if ((Uint32)rows[0] == actorId)
                break;
            rows += 3;
            i++;
            if (i >= TREASURE_SPOT_MAX)
                return;
            type = *rows++;
            if (type == 0 || (type & SCENE_ITEMS_HEADER))
                return;
        }
        actorId = FIELD_TREASURE_ACTOR + i;
    }
#endif
    actor = fdActorLookup(actorId);
    if (actor == 0)
        return;
    if (x == -1)
        x = toFIXED(actor->homeX);
    if (z == -1)
        z = toFIXED(actor->homeZ);
    actor->x.fixed = x;
    actor->z.fixed = z;
    actor->y.fixed = actor->groundHeight = fdMapGridGetTerrainHeightStub(0, x, z);
}
