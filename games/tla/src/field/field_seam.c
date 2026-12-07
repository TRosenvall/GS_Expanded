// Joined maps and the hand-over of the scene at a seam (field/seam.h, docs/ideas/seamless-maps.md).
// The expanded build's, for a Free Roam file. Part of field_engine.c.

#include "field/seam.h"
#include "game/main_routine.h"

// As field_engine_run.c has them for a scene's start.
#define SEAM_HAZARD_LIMIT_DEFAULT 16
#define SEAM_NIBBLE_HIGH(value)   (((value) >> 4) & 15)
#define SEAM_NIBBLE_LOW(value)    ((value) & 15)

// The joined map that has scene as one of its places, and the place.
static const SEAM_PLACE *fdSeamFindScene(Sint32 scene, const SEAM_MAP **found)
{
    Uint32 m, p;

    for (m = 0; m < SeamMapCount; m++)
    {
        const SEAM_MAP *seam = &SeamMaps[m];

        for (p = 0; p < seam->placeCount; p++)
        {
            if (seam->places[p].scene == scene)
            {
                *found = seam;
                return &seam->places[p];
            }
        }
    }
    return NULL;
}

static const SEAM_PLACE *fdSeamCurrentOf(const SEAM_MAP **found)
{
    const SEAM_PLACE *place;

    if (MainRoutineStateWork.book != BOOK_1 || !GS_FREE_ROAM)
        return NULL;
    place = fdSeamFindScene(MainRoutineStateWork.next, found);
    if (place == NULL || (*found)->map != MainRoutineStateWork.mapId)
        return NULL;
    return place;
}

const SEAM_PLACE *fdSeamCurrent(void)
{
    const SEAM_MAP *seam;

    return fdSeamCurrentOf(&seam);
}

// 1 when the scene's pixel (x, z) is on the part of the joined ground the joined map is used for.
static Sint32 fdSeamHolds(const SEAM_MAP *seam, const SEAM_PLACE *place, FIXED x, FIXED z, Sint32 spare)
{
    Sint32 column = FIXEDtoINT(x) / MAPGRID_METATILE_PIXELS + place->column;
    Sint32 row    = FIXEDtoINT(z) / MAPGRID_METATILE_PIXELS + place->row;

    return x >= 0 && z >= 0 && column < seam->width && row < seam->height - SEAM_SOUTH_ROWS - spare;
}

void fdSeamChooseMap(void)
{
    const SEAM_MAP       *seam;
    const SEAM_PLACE     *place;
    const SCENE_ENTRANCE *entrance;
    const SCENE_ENTRANCE *row;
    FIXED                 x, z;

    if (MainRoutineStateWork.book != BOOK_1 || !GS_FREE_ROAM)
        return;
    place = fdSeamFindScene(MainRoutineStateWork.next, &seam);
    if (place == NULL)
        return;
    if (syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
    {
        x = MainRoutineStateWork.x;
        z = MainRoutineStateWork.z;
    }
    else
    {
        // The entrance's row, as fdPlaceAtEntranceRow finds it; the scene's first with none.
        entrance = SCENE_ENTRIES->entrances();
        for (row = entrance; row->entrance != -1; row++)
        {
            if (row->entrance == MainRoutineStateWork.entrance
                && (row->requiredFlag == -1 || syGameFlagGet(row->requiredFlag)))
            {
                entrance = row;
                break;
            }
        }
        x = toFIXED(entrance->x);
        z = toFIXED(entrance->z);
    }
    if (fdSeamHolds(seam, place, x, z, 1))
        MainRoutineStateWork.mapId = seam->map;
}

Sint32 fdSeamWholeGridOffset(void)
{
    const SEAM_PLACE *place = fdSeamCurrent();

    return place != NULL ? place->column + place->row * MAPGRID_SIZE : 0;
}

Sint32 fdSeamIsForeignGround(FIXED x, FIXED z)
{
    const SEAM_PLACE *place = fdSeamCurrent();

    if (place == NULL)
        return 0;
    return x < 0 || z < 0 || FIXEDtoINT(x) / MAPGRID_METATILE_PIXELS >= place->width
        || FIXEDtoINT(z) / MAPGRID_METATILE_PIXELS >= place->height;
}

// Moves the three layers' starts by so many cells: the grid stays, the scene's (0, 0) moves.
static void fdSeamShiftLayers(Sint32 columns, Sint32 rows)
{
    MAP_STATE *map   = RamHeapSlots->mapGrid;
    MAP_LAYER *layer = map->layers;
    Sint32     cells = columns + rows * MAPGRID_SIZE;
    Sint32     i;

    for (i = 0; i < 3; i++, layer++)
    {
        layer->originX    += columns;
        layer->originY    += rows * MAPGRID_SIZE;
        layer->offsetX    += toFIXED(columns * MAPGRID_METATILE_PIXELS);
        layer->offsetY    += toFIXED(rows * MAPGRID_METATILE_PIXELS);
        layer->metatiles  += cells;
        layer->terrainIds += cells;
    }
}

void fdSeamSetCamera(void)
{
    const SEAM_MAP   *seam;
    const SEAM_PLACE *place = fdSeamCurrentOf(&seam);
    MAP_STATE        *map   = RamHeapSlots->mapGrid;

    if (place == NULL)
        return;
    map->minX        = toFIXED(-place->column * MAPGRID_METATILE_PIXELS);
    map->minZ        = toFIXED(-place->row * MAPGRID_METATILE_PIXELS);
    map->maxX        = toFIXED((seam->width - place->column) * MAPGRID_METATILE_PIXELS);
    map->maxZ        = toFIXED((seam->height - place->row) * MAPGRID_METATILE_PIXELS);
    map->cameraBoxes = place->cameraBoxes;
}

void fdSeamMapLoaded(void)
{
    const SEAM_PLACE *place = fdSeamCurrent();
    MAP_STATE        *map   = RamHeapSlots->mapGrid;
    Sint32            i;

    if (place == NULL)
        return;
    fdSeamShiftLayers(place->column, place->row);
    for (i = 0; i < 3; i++)
    {
        map->layers[i].x = map->layers[i].offsetX;
        map->layers[i].y = map->layers[i].offsetY;
    }
    fdMapGridLoadSceneBlock(place->map);
    fdSeamSetCamera();
}

// The rectangle copies.

// Finds the scene's own cell (x, y) in the joined grid: its picture's cell, or its ground's.
// Returns 0 when it is there (and on any other map, where the cell is its own), -1 when not.
static Sint32 fdSeamCell(Sint32 *x, Sint32 *y, Sint32 ground)
{
    const SEAM_PLACE *place = fdSeamCurrent();
    const SEAM_RECT  *rect;

    if (place == NULL)
        return 0;
    for (rect = place->rects; rect->width != 0; rect++)
    {
        if ((Uint32)(*x - rect->x) < rect->width && (Uint32)(*y - rect->y) < rect->height)
        {
            *y = (ground ? rect->groundY : rect->pictureY) + (*y - rect->y);
            *x = rect->joinedX + (*x - rect->x);
            return 0;
        }
    }
    return -1;
}

void fdSeamCopyTilesIndicesRect(
    Sint32 srcX, Sint32 srcY, Uint32 destX, Uint32 destY, Uint32 width, Uint32 height)
{
    Sint32 x = destX, y = destY;

    if (fdSeamCell(&srcX, &srcY, 0) == 0 && fdSeamCell(&x, &y, 0) == 0)
        fdMapGridCopyMetatileTilesIndicesRect(srcX, srcY, x, y, width, height);
}

void fdSeamCopyAttributeRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    if (fdSeamCell(&srcX, &srcY, 1) == 0 && fdSeamCell(&destX, &destY, 1) == 0)
        fdMapCopyMetatileAttributeRect(srcX, srcY, width, height, destX, destY);
}

void fdSeamCopyDrawnPicturesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    if (fdSeamCell(&srcX, &srcY, 0) == 0 && fdSeamCell(&destX, &destY, 0) == 0)
        fdMapGridCopyDrawnPicturesRect(srcX, srcY, width, height, destX, destY);
}

// Whole cells, picture and ground together: on a raised map the two are rows apart, and the
// ground's row is taken (neither of the joined scenes calls it).
void fdSeamCopyRawMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    if (fdSeamCell(&srcX, &srcY, 1) == 0 && fdSeamCell(&destX, &destY, 1) == 0)
        fdMapCopyRawMetatilesRect(srcX, srcY, width, height, destX, destY);
}

void fdSeamCopyMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    fdSeamCopyTilesIndicesRect(srcX, srcY, destX, destY, width, height);
    fdSeamCopyAttributeRect(srcX, srcY, width, height, destX, destY);
}

// As fdMapGridPlayMapEdit: a step whose cells are not in the joined grid still takes its ticks.
void fdSeamPlayMapEdit(const Uint16 *steps, Sint32 destX, Uint32 destY)
{
    while (*steps != MAP_EDIT_STEPS_END)
    {
        fdSeamCopyTilesIndicesRect(steps[0], steps[1], destX, destY, steps[2], steps[3]);
        sySynch(steps[4]);
        steps += 5;
    }
}

// The hand-over.

// The entrance of the scene now loaded that is nearest the scene's pixel (x, z).
static Sint32 fdSeamNearestEntrance(FIXED x, FIXED z)
{
    const SCENE_ENTRANCE *row;
    Sint32                best     = 0;
    Uint32                nearest  = 0xffffffff;
    Sint32                px       = FIXEDtoINT(x);
    Sint32                pz       = FIXEDtoINT(z);

    for (row = SCENE_ENTRIES->entrances(); row->entrance != -1; row++)
    {
        Sint32 dx       = row->x - px;
        Sint32 dz       = row->z - pz;
        Uint32 distance = dx * dx + dz * dz;

        if ((row->requiredFlag == -1 || syGameFlagGet(row->requiredFlag)) && distance < nearest)
        {
            nearest = distance;
            best    = row->entrance;
        }
    }
    return best;
}

// Changes the scene in charge of the joined map from one place to another, the leader standing
// where he stands: the map, the leader and the camera stay; the old scene's events, people and
// treasure go, and the new scene's code, tables, people and start take their place, as on an
// ordinary arrival but for the fade, the camera's jump, the music and the area's name.
static void fdSeamHandOver(const SEAM_PLACE *from, const SEAM_PLACE *to)
{
    FIELD_STATE *state   = FieldStateWork;
    MAP_STATE   *map     = RamHeapSlots->mapGrid;
    Sint32       columns = from->column - to->column;
    Sint32       rows    = from->row - to->row;
    FIXED        dx      = toFIXED(columns * MAPGRID_METATILE_PIXELS);
    FIXED        dz      = toFIXED(rows * MAPGRID_METATILE_PIXELS);
    EVENT       *event;
    ACTOR       *actor;
    ACTOR       *leader;
    Sint32       i;
    Uint32       value;

    // The old scene's tick events: their code is about to be written over.
    for (i = 0, event = EventBuf; i < EVENT_COUNT; i++, event++)
    {
        if (EVENT_IN_OVERLAY(event))
            syCloseEvent((EVENT_FUNC)event->callback);
    }
    // Its people and its treasure; and any other actor running a script of its own.
    for (i = ACTOR_FIRST_PLACED; i < FIELD_ACTOR_COUNT; i++)
        fdActorReleaseAtIndex(i);
    leader = fdGetPartyActor();
    for (i = 0, actor = RamHeapSlots->actors; i < ACTOR_COUNT; i++, actor++)
    {
        if (actor->script != NULL && actor != leader && actor != state->camera
            && (((Uint32)actor->script >> 24) == EWRAM_START >> 24
                || ((Uint32)actor->update >> 24) == EWRAM_START >> 24))
            fdActorReleaseStub(actor);
    }
    for (i = 0; i < 4; i++)
        state->tables[i] = NULL;
    // The party and the camera, in the new scene's pixels.
    for (i = 0; i < ACTOR_FIRST_PLACED + 1; i++)
    {
        actor = i < ACTOR_FIRST_PLACED ? state->actors[i] : state->camera;
        if (actor == NULL)
            continue;
        actor->x.fixed += dx;
        actor->z.fixed += dz;
        actor->homeX   += columns * MAPGRID_METATILE_PIXELS;
        actor->homeZ   += rows * MAPGRID_METATILE_PIXELS;
        if (actor->targetX != ACTOR_NO_TARGET)
            actor->targetX += dx;
        if (actor->targetZ != ACTOR_NO_TARGET)
            actor->targetZ += dz;
    }
    map->view[0] += dx;
    map->view[1] += dz;
    fdSeamShiftLayers(-columns, -rows);
    SET_POSITION(&MainRoutineStateWork, leader->x.fixed, 0, leader->z.fixed);
    // The scene, as the main routine enters one.
    sySoundPlayStub(SE_STOP_ACTION_SE);
    MainRoutineStateWork.next = to->scene;
    gmLoadOverlay(0);
    MainRoutineStateWork.entrance       = fdSeamNearestEntrance(leader->x.fixed, leader->z.fixed);
    MainRoutineStateWork.returnScene    = MainRoutineStateWork.next;
    MainRoutineStateWork.returnEntrance = MainRoutineStateWork.entrance;
    syGameFlagClear(FLAG_KEEP_PARTY_POSITION);
    gmArrive(MainRoutineStateWork.next, 0);
    syGameFlagClear(FLAG_SHOW_AREA_NAME);
    fdChooseMusic();
    // And as the field engine starts one.
    fdMapGridLoadSceneBlock(to->map);
    fdSeamSetCamera();
    fdFreeRoamTakeFinds();
    state->cues        = (const void *)SCENE_ENTRIES->cues();
    state->queuedSound = -1;
    fdScriptSpawnActorTable((ACTOR_PLACE *)SCENE_ENTRIES->placements(), ACTOR_FIRST_PLACED);
    fdPlaceTreasureSpots();
    SCENE_ENTRIES->prepareMap();
    fdSetRestartPoint();
    MainRoutineStateWork.hazardLimit  = SEAM_HAZARD_LIMIT_DEFAULT;
    MainRoutineStateWork.hazardMode   = HAZARD_COUNT_ON_METATILES;
    MainRoutineStateWork.hazardDamage = 1;
    MainRoutineStateWork.haltedActor  = -1;
    value                     = gmFieldGetSceneAttributes(MainRoutineStateWork.next);
    state->sceneAttributeHigh = SEAM_NIBBLE_HIGH(value);
    state->sceneAttributeLow  = SEAM_NIBBLE_LOW(value);
    SCENE_ENTRIES->initialize();
    fdPlayQueuedMusic();
}

// Leaves the scene for itself, to come back at the same spot on its other map (the joined one, or
// its own), as a battle's return does.
static void fdSeamLoadOtherMap(void)
{
    FIELD_STATE *state = FieldStateWork;

    fdLeaderStopMoving();
    fdActorTableSnapshot();
    // The pictures Psynergy changed are kept by their cells, which are other cells on the other map.
    TouchCopiesWork.count           = 0;
    MainRoutineStateWork.returnMusic = -1;
    syGameFlagSet(FLAG_KEEP_PARTY_POSITION);
    state->exit = EXIT_KEEP_DESTINATION;
}

Sint32 fdSeamUpdate(void)
{
    FIELD_STATE      *state = FieldStateWork;
    const SEAM_MAP   *seam;
    const SEAM_PLACE *place;
    ACTOR            *leader;
    Sint32            x, z;
    Uint32            c;

    if (MainRoutineStateWork.book != BOOK_1 || !GS_FREE_ROAM || state->mode != ACTOR_SYSTEM_MAP)
        return 0;
    place = fdSeamFindScene(MainRoutineStateWork.next, &seam);
    if (place == NULL)
        return 0;
    // Only while the player walks: nothing asked for, no Psynergy lasting, on foot.
    leader = fdGetPartyActor();
    if (leader == NULL || fdCountRequests() != 0 || state->busy != 0
        || MainRoutineStateWork.movementMode != LEADER_MOVEMENT_WALK
        || MainRoutineStateWork.sandActive != 0 || MainRoutineStateWork.cloaked != 0
        || MainRoutineStateWork.ownerOverride != 0)
        return 0;
    if (seam->map != MainRoutineStateWork.mapId)
    {
        // On the place's own map: back onto the joined one, two rows inside it.
        if (fdSeamHolds(seam, place, leader->x.fixed, leader->z.fixed, 2))
        {
            fdSeamLoadOtherMap();
            return 1;
        }
        return 0;
    }
    if (!fdSeamHolds(seam, place, leader->x.fixed, leader->z.fixed, 0) && leader->x.fixed >= 0
        && leader->z.fixed >= 0)
    {
        // Past the joined ground's south rows.
        if (FIXEDtoINT(leader->z.fixed) / MAPGRID_METATILE_PIXELS + place->row
            >= seam->height - SEAM_SOUTH_ROWS)
        {
            fdSeamLoadOtherMap();
            return 1;
        }
    }
    // The joined ground's pixel the leader stands on, and the place in charge there.
    x = FIXEDtoINT(leader->x.fixed) + place->column * MAPGRID_METATILE_PIXELS;
    z = FIXEDtoINT(leader->z.fixed) + place->row * MAPGRID_METATILE_PIXELS;
    for (c = 0; c < seam->chargeCount; c++)
    {
        const SEAM_CHARGE *charge = &seam->charge[c];

        if (&seam->places[charge->place] != place
            && x >= charge->column * MAPGRID_METATILE_PIXELS + SEAM_MARGIN
            && x < (charge->column + charge->width) * MAPGRID_METATILE_PIXELS - SEAM_MARGIN
            && z >= charge->row * MAPGRID_METATILE_PIXELS + SEAM_MARGIN
            && z < (charge->row + charge->height) * MAPGRID_METATILE_PIXELS - SEAM_MARGIN)
        {
            fdSeamHandOver(place, &seam->places[charge->place]);
            return 1;
        }
    }
    return 0;
}
