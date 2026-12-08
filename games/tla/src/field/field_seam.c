// Joined maps and the hand-over of the scene at a seam (field/seam.h, docs/ideas/seamless-maps.md).
// The expanded build's, for a Free Roam file. Part of field_engine.c.

#include "field/seam.h"
#include "game/main_routine.h"

// As field_engine_run.c has them for a scene's start.
#define SEAM_HAZARD_LIMIT_DEFAULT 16
#define SEAM_NIBBLE_HIGH(value)   (((value) >> 4) & 15)
#define SEAM_NIBBLE_LOW(value)    ((value) & 15)
// A cell's word: its picture, and the rest (what it gives an actor, its behavior, its attribute).
#define SEAM_PICTURE_MASK          0x00000fff
#define SEAM_GROUND_MASK           0xfffff000
// The followed point in the view (field_internal.h's FIELD_VIEW_FOCUS_X and Y).
#define SEAM_VIEW_FOCUS_X          toFIXED(120)
#define SEAM_VIEW_FOCUS_Y          toFIXED(96)

// The joined map that has scene as one of its places, and the place.
static const SEAM_PLACE *fdSeamFindScene(Sint32 scene, const SEAM_MAP **found)
{
    Uint32 m, p;

    for (m = 0; m < SeamMapCount; m++)
    {
        const SEAM_MAP *seam = &SeamMaps[m];

        for (p = 0; p < seam->placeCount; p++)
        {
            // (The editor's scene is a place of every joined map: of the one loaded.)
            if (seam->places[p].scene == scene
                && (scene != SCENE_LOCAL_MAP_EDITOR || seam->map == MainRoutineStateWork.mapId))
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
#if GS_BIGSAVE
    // The editor's place with the run-time chunks in it, once the map loaded has it set.
    if (place->scene == SCENE_LOCAL_MAP_EDITOR && RamHeapSlots->mapGrid != NULL
        && SEAM_GROWN_OF(RamHeapSlots->mapGrid)->magic == SEAM_GROWN_MAGIC)
        return &SEAM_GROWN_OF(RamHeapSlots->mapGrid)->editor;
#endif
    return place;
}

// The place's ends for the window and the view, in its cells: the ROM's, or in the editor build
// those with the run-time chunks (SEAM_GROWN).
#if GS_BIGSAVE
#define SEAM_LEFT(seam, map)   (SEAM_GROWN_OF(map)->left)
#define SEAM_TOP(seam, map)    (SEAM_GROWN_OF(map)->top)
#define SEAM_RIGHT(seam, map)  (SEAM_GROWN_OF(map)->right)
#define SEAM_BOTTOM(seam, map) (SEAM_GROWN_OF(map)->bottom)
// The place's first cell, which the entries count from (the editor's ring is not in it).
#define SEAM_FIRST_X(map)      (SEAM_GROWN_OF(map)->editor.column)
#define SEAM_FIRST_Y(map)      (SEAM_GROWN_OF(map)->editor.row)
// The window's step along the columns or the rows, the place's first chunk not at cell 0.
#define SEAM_STEP_X(seam, low, high, corner)                                                       \
    fdSeamWindowStep((low) - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->left,                           \
                     (high) - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->left,                          \
                     (corner) - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->left,                        \
                     (SEAM_GROWN_OF(RamHeapSlots->mapGrid)->endColumn                              \
                      - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->left) / SEAM_CHUNK)
#define SEAM_STEP_Y(seam, low, high, corner)                                                       \
    fdSeamWindowStep((low) - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->top,                            \
                     (high) - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->top,                           \
                     (corner) - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->top,                         \
                     (SEAM_GROWN_OF(RamHeapSlots->mapGrid)->endRow                                 \
                      - SEAM_GROWN_OF(RamHeapSlots->mapGrid)->top) / SEAM_CHUNK)
// Chunks into the window from the place's cell (column, row).
#define SEAM_CHUNKS_IN(seam, column, row, to, width, height)                                       \
    fdSeamChunksIn(seam, column, row, to, width, height)
#else
#define SEAM_LEFT(seam, map)   0
#define SEAM_TOP(seam, map)    0
#define SEAM_RIGHT(seam, map)  ((seam)->width)
#define SEAM_BOTTOM(seam, map) ((seam)->height)
#define SEAM_STEP_X(seam, low, high, corner) fdSeamWindowStep(low, high, corner, (seam)->chunksX)
#define SEAM_STEP_Y(seam, low, high, corner) fdSeamWindowStep(low, high, corner, (seam)->chunksY)
#define SEAM_CHUNKS_IN(seam, column, row, to, width, height)                                       \
    fdSeamCopyCells(seam, (row) * seam->chunksX * SEAM_CHUNK + column, to, width, height)
#endif

const SEAM_PLACE *fdSeamCurrent(void)
{
    const SEAM_MAP *seam;

    return fdSeamCurrentOf(&seam);
}

// The scene's pixel the party arrives at: where it stood, or the entrance's row, as
// fdPlaceAtEntranceRow finds it (the scene's first with none).
static void fdSeamArrival(FIXED *x, FIXED *z)
{
    const SCENE_ENTRANCE *entrance;
    const SCENE_ENTRANCE *row;

    if (syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
    {
        *x = MainRoutineStateWork.x;
        *z = MainRoutineStateWork.z;
        return;
    }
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
    *x = toFIXED(entrance->x);
    *z = toFIXED(entrance->z);
}

void fdSeamChooseMap(void)
{
    const SEAM_MAP *seam;

    if (MainRoutineStateWork.book != BOOK_1 || !GS_FREE_ROAM)
        return;
    if (fdSeamFindScene(MainRoutineStateWork.next, &seam) != NULL)
        MainRoutineStateWork.mapId = seam->map;
}

// The window.

// Each layer's quarter of the grid, as cells from the grid's first.
static const Uint16 SeamQuarters[3] = {0, SEAM_WINDOW * MAPGRID_SIZE, SEAM_WINDOW};

// The window's corner in the place, in cells: the ground layer's quarter is the grid's first, so
// its start says where the scene's first cell is in the window.
static void fdSeamWindowCorner(const SEAM_PLACE *place, Sint32 *column, Sint32 *row)
{
    MAP_LAYER *layer = ((MAP_STATE *)RamHeapSlots->mapGrid)->layers;

    *column = place->column - (Sint16)layer->originX;
    *row    = place->row - (Sint16)layer->originY / MAPGRID_SIZE;
}

Sint32 fdSeamWholeGridOffset(void)
{
    MAP_LAYER *layer;

    if (fdSeamCurrent() == NULL)
        return 0;
    layer = ((MAP_STATE *)RamHeapSlots->mapGrid)->layers;
    return (Sint16)layer->originX + (Sint16)layer->originY;
}

Sint32 fdSeamIsForeignGround(FIXED x, FIXED z)
{
    const SEAM_PLACE *place = fdSeamCurrent();

    if (place == NULL)
        return 0;
    return x < 0 || z < 0 || FIXEDtoINT(x) / MAPGRID_METATILE_PIXELS >= place->width
        || FIXEDtoINT(z) / MAPGRID_METATILE_PIXELS >= place->height;
}

// Moves the three layers' starts by so many cells: the grid stays, the scene's (0, 0) moves. With
// scrolled set the layers' own scroll moves too (the view stays where it is).
static void fdSeamShiftLayers(Sint32 columns, Sint32 rows, Sint32 scrolled)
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
        if (scrolled)
        {
            layer->x += toFIXED(columns * MAPGRID_METATILE_PIXELS);
            layer->y += toFIXED(rows * MAPGRID_METATILE_PIXELS);
        }
    }
}

// Copies width by height cells of every layer, words and shapes: from ROM (the place's cells from
// its cell number `from`, `stride` cells a row) when cells is not NULL, else within the quarters.
// `to` and, within the quarters, `from` are cells from a quarter's first.
static void fdSeamCopyCells(const SEAM_MAP *seam, Sint32 from, Sint32 to, Sint32 width, Sint32 height)
{
    Sint32 layer, i;
    Sint32 stride = MAPGRID_SIZE;
    Sint32 sheet  = 0;

#if !GS_BIGSAVE
    if (seam != NULL)
    {
        stride = seam->chunksX * SEAM_CHUNK;
        sheet  = stride * seam->chunksY * SEAM_CHUNK;
    }
#endif
    for (layer = 0; layer < 3; layer++)
    {
        Uint32       *dest       = (Uint32 *)RamMapMetatileBuffer + SeamQuarters[layer] + to;
        Uint8        *destShapes = MapShapeGrid + SeamQuarters[layer] + to;
        const Uint32 *cells;
        const Uint8  *shapes;

#if !GS_BIGSAVE
        if (seam != NULL)
        {
            cells  = seam->cells + layer * sheet + from;
            shapes = seam->shapes + layer * sheet + from;
        }
        else
#endif
        {
            cells  = (Uint32 *)RamMapMetatileBuffer + SeamQuarters[layer] + from;
            shapes = MapShapeGrid + SeamQuarters[layer] + from;
        }
        for (i = 0; i < height; i++)
        {
            syWordsCopy(dest, cells, width * sizeof(Uint32));
            syWordsCopy(destShapes, shapes, width);
            dest       += MAPGRID_SIZE;
            destShapes += MAPGRID_SIZE;
            cells      += stride;
            shapes     += stride;
        }
    }
}

// Makes one of the cartridge's copies (book1/map_edits.h; its cells are the place's) in the window,
// whose corner is the place's (column, row): only to the cells of the rectangle clip (a column, a
// row, a width and a height, in the place's cells), and only from cells the window holds.
static void fdSeamEditCells(const LOCAL_EDIT *edit, Sint32 column, Sint32 row, const Sint32 *clip)
{
    Uint32 mode = MAP_EDITS_LOCAL_MODE(edit->map);
    // From the far corner when the copy lies after its source, which may be under it.
    // (By row, then by column: a place may be wider than the grid.)
    Sint32 back = edit->destRow > edit->srcRow
               || (edit->destRow == edit->srcRow && edit->destColumn > edit->srcColumn);
    Sint32 layer, i, j;

    if (mode == LOCAL_EDIT_STAMP)
    {
        // A stamp, in quarter cells: read from the window, written in clip.
        Sint32 window[4];

        layer = ((const LOCAL_STAMP *)edit)->layer;
        if (layer >= 3)
            return;
        window[0] = column;
        window[1] = row;
        window[2] = window[3] = SEAM_WINDOW;
        fdLocalEditStampCells(edit, (Uint32 *)RamMapMetatileBuffer + SeamQuarters[layer]
                                        - (row * MAPGRID_SIZE + column), window, clip);
        return;
    }
    if (mode == LOCAL_EDIT_PAINT)
    {
        // A paint (its cell in the source's place, its layer in the width's): on a cell of clip.
        layer = LOCAL_PAINT_LAYER(edit->width);
        if (layer < 3 && (Uint32)(edit->srcColumn - clip[0]) < (Uint32)clip[2]
            && (Uint32)(edit->srcRow - clip[1]) < (Uint32)clip[3])
            fdLocalEditPaintCell(edit, (Uint32 *)RamMapMetatileBuffer + SeamQuarters[layer]
                                           + (edit->srcRow - row) * MAPGRID_SIZE + edit->srcColumn - column);
        return;
    }
#if GS_BIGSAVE
    fdLocalPicturesShared();
#endif
    for (layer = 0; layer < 3; layer++)
    {
        // A place's cell (c, r) is cells[r * MAPGRID_SIZE + c].
        Sint32  first  = SeamQuarters[layer] - (row * MAPGRID_SIZE + column);
        Uint32 *cells  = (Uint32 *)RamMapMetatileBuffer + first;
        Uint8  *shapes = MapShapeGrid + first;
        Uint32  mask   = SEAM_PICTURE_MASK;

        if (mode >= LOCAL_EDIT_LAYER_0)
        {
            if (layer != (Sint32)(mode - LOCAL_EDIT_LAYER_0))
                continue;
        }
        else if (mode == LOCAL_EDIT_ALL)
            mask = 0xffffffff;
        else if (mode == LOCAL_EDIT_GROUND)
            mask = SEAM_GROUND_MASK;
        for (i = 0; i < edit->height; i++)
        {
            for (j = 0; j < edit->width; j++)
            {
                Sint32 dy   = back ? edit->height - 1 - i : i;
                Sint32 dx   = back ? edit->width - 1 - j : j;
                Sint32 from = (edit->srcRow + dy) * MAPGRID_SIZE + edit->srcColumn + dx;
                Sint32 to   = (edit->destRow + dy) * MAPGRID_SIZE + edit->destColumn + dx;

#if GS_BIGSAVE
                // The editor build: a source cell the window does not hold is taken as the ROM
                // has it (blank in a run-time chunk), so a copy of the map's own ground is the
                // same however far its source and whichever way the window came.
                Uint32 word;
                Uint8  shape;

                if ((Uint32)(edit->destColumn + dx - clip[0]) >= (Uint32)clip[2]
                    || (Uint32)(edit->destRow + dy - clip[1]) >= (Uint32)clip[3])
                    continue;
                if ((Uint32)(edit->srcColumn + dx - column) >= SEAM_WINDOW
                    || (Uint32)(edit->srcRow + dy - row) >= SEAM_WINDOW)
                    word = fdSeamRomCell(layer, edit->srcColumn + dx, edit->srcRow + dy, &shape);
                else
                {
                    word  = cells[from];
                    shape = shapes[from];
                }
                cells[to] = (cells[to] & ~mask) | (word & mask);
                if (mask & SEAM_GROUND_MASK)
                    shapes[to] = shape;
#else
                if ((Uint32)(edit->destColumn + dx - clip[0]) >= (Uint32)clip[2]
                    || (Uint32)(edit->destRow + dy - clip[1]) >= (Uint32)clip[3]
                    || (Uint32)(edit->srcColumn + dx - column) >= SEAM_WINDOW
                    || (Uint32)(edit->srcRow + dy - row) >= SEAM_WINDOW)
                    continue;
                cells[to] = (cells[to] & ~mask) | (cells[from] & mask);
                if (mask & SEAM_GROUND_MASK)
                    shapes[to] = shapes[from];
#endif
            }
        }
    }
}

Sint32 fdSeamEditCopy(const struct LOCAL_EDIT *edit)
{
    const SEAM_PLACE *place = fdSeamCurrent();
    Sint32            clip[4];

    if (place == NULL)
        return 0;
    fdSeamWindowCorner(place, &clip[0], &clip[1]);
#if GS_BIGSAVE
    // (The entries' cells are the place's with its run-time chunks.)
    clip[0] -= SEAM_FIRST_X(RamHeapSlots->mapGrid);
    clip[1] -= SEAM_FIRST_Y(RamHeapSlots->mapGrid);
#endif
    clip[2] = clip[3] = SEAM_WINDOW;
    fdSeamEditCells(edit, clip[0], clip[1], clip);
    return 1;
}

// Lays the cartridge's edits of the place over the cells of the window that are in the rectangle
// clip: the chunks just copied in.
static void fdSeamEditsApply(const SEAM_MAP *seam, Sint32 column, Sint32 row, Sint32 clipX,
                             Sint32 clipY, Sint32 clipWidth, Sint32 clipHeight)
{
    MAP_STATE   *map = RamHeapSlots->mapGrid;
    WORLD_EDITS *edits;
    Uint32       e;
    Sint32       found = 0;
    Sint32       clip[4];

    if (map->seamEdits == SEAM_EDITS_NONE)
        return;
#if GS_BIGSAVE
    // (The entries' cells are the place's with its run-time chunks.)
    column -= SEAM_FIRST_X(map);
    clipX  -= SEAM_FIRST_X(map);
    row    -= SEAM_FIRST_Y(map);
    clipY  -= SEAM_FIRST_Y(map);
#endif
    edits = syHeapAllocate(sizeof(WORLD_EDITS));
    if (edits == NULL)
        return;
    clip[0] = clipX;
    clip[1] = clipY;
    clip[2] = clipWidth;
    clip[3] = clipHeight;
#if GS_BIGSAVE
    // The editor build: the store's sectors that have something for this place, one at a time.
    {
        Uint32 sector;
        Sint32 count;

        Uint32 chunks[2];
        Sint32 c, r;

        // (The chunks the rectangle lies in: a sector with nothing to put in them is not read.)
        chunks[0] = chunks[1] = 0;
        for (r = clipY >> 5; r <= (clipY + clipHeight - 1) >> 5; r++)
        {
            for (c = clipX >> 5; c <= (clipX + clipWidth - 1) >> 5; c++)
                chunks[r >> 2 & 1] |= 1 << ((r & 3) * 8 + (c & 7));
        }
        // (The pictures of the cells that left the window make room first.)
        fdLocalPicturesCollect();
        for (sector = 0;
             (count = syMapStoreSector(sector, seam->map, chunks, (LOCAL_EDIT *)edits)) != MAP_STORE_END;
             sector++)
        {
            if (count == MAP_STORE_ELSEWHERE)
                found = 1;
            for (e = 0; (Sint32)e < count; e++)
            {
                const LOCAL_EDIT *edit = (const LOCAL_EDIT *)edits + e;

                if (MAP_EDITS_IS_LOCAL(edit->map)
                    && (edit->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)seam->map)
                {
                    found = 1;
                    fdSeamEditCells(edit, column, row, clip);
                }
            }
        }
    }
#else
    syMapEditsRead(edits);
    for (e = 0; e < edits->count; e++)
    {
        const LOCAL_EDIT *edit = (const LOCAL_EDIT *)&edits->edits[e];

        if (MAP_EDITS_IS_LOCAL(edit->map)
            && (edit->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)seam->map)
        {
            found = 1;
            fdSeamEditCells(edit, column, row, clip);
        }
    }
#endif
    syHeapRelease(edits);
    // A place with none is not read for again until the map is next loaded.
    map->seamEdits = found ? SEAM_EDITS_SOME : SEAM_EDITS_NONE;
}

// Puts the window's corner at the place's cell (column, row), a chunk's corner: all four chunks are
// copied in from ROM.
static void fdSeamWindowSet(const SEAM_MAP *seam, const SEAM_PLACE *place, Sint32 column, Sint32 row)
{
    Sint32 wasColumn, wasRow, i;

    fdSeamWindowCorner(place, &wasColumn, &wasRow);
    fdSeamShiftLayers(wasColumn - column, wasRow - row, 1);
    for (i = 0; i < 4; i++)
    {
        Sint32 c = (i & 1) * SEAM_CHUNK;
        Sint32 r = (i >> 1) * SEAM_CHUNK;

        SEAM_CHUNKS_IN(seam, column + c, row + r, r * MAPGRID_SIZE + c, SEAM_CHUNK, SEAM_CHUNK);
    }
    fdSeamEditsApply(seam, column, row, column, row, SEAM_WINDOW, SEAM_WINDOW);
}

// Moves the window a chunk east or west (columns 1 or -1) or south or north (rows): the two chunks
// kept are moved to the window's other half, the two new ones copied in where they were.
static void fdSeamWindowMove(const SEAM_MAP *seam, const SEAM_PLACE *place, Sint32 columns, Sint32 rows)
{
    Sint32 column, row;
    Sint32 width  = SEAM_WINDOW;
    Sint32 height = SEAM_WINDOW;
    Sint32 far    = 0; // the half the new chunks go to, as a column and a row of the window
    Sint32 farRow = 0;

    // The pictures Psynergy changed are kept by their cells of the grid, which are now other cells:
    // they are let go (the chunks kept still show them).
    TouchCopiesWork.count = 0;
    fdSeamWindowCorner(place, &column, &row);
    if (rows != 0)
    {
        height = SEAM_CHUNK;
        if (rows > 0)
            farRow = SEAM_CHUNK;
    }
    else
    {
        width = SEAM_CHUNK;
        if (columns > 0)
            far = SEAM_CHUNK;
    }
    fdSeamCopyCells(NULL, farRow * MAPGRID_SIZE + far,
                    (rows != 0 ? SEAM_CHUNK - farRow : 0) * MAPGRID_SIZE
                        + (rows != 0 ? 0 : SEAM_CHUNK - far),
                    width, height);
    column += columns * SEAM_CHUNK;
    row    += rows * SEAM_CHUNK;
    fdSeamShiftLayers(-columns * SEAM_CHUNK, -rows * SEAM_CHUNK, 1);
    SEAM_CHUNKS_IN(seam, column + far, row + farRow, farRow * MAPGRID_SIZE + far, width, height);
    fdSeamEditsApply(seam, column, row, column + far, row + farRow, width, height);
}

// Which way the window, its corner at `corner` of a place `chunks` long, should move to hold the
// cells low to high: 1, -1 or 0. The two limits are 62 cells apart and a move is 32, so a span of
// up to 28 cells does not send the window back the way it came.
static Sint32 fdSeamWindowStep(Sint32 low, Sint32 high, Sint32 corner, Sint32 chunks)
{
    if (high >= corner + SEAM_WINDOW - 2 && corner < (chunks - 2) * SEAM_CHUNK)
        return 1;
    if (low <= corner && corner > 0)
        return -1;
    return 0;
}

// The corner the window should have to hold span's columns ([0] to [1]) and rows ([2] to [3]),
// from the corner given.
static void fdSeamWindowFit(const SEAM_MAP *seam, const Sint32 *span, Sint32 *column, Sint32 *row)
{
    Sint32 step;

    while ((step = SEAM_STEP_X(seam, span[0], span[1], *column)) != 0)
        *column += step * SEAM_CHUNK;
    while ((step = SEAM_STEP_Y(seam, span[2], span[3], *row)) != 0)
        *row += step * SEAM_CHUNK;
}

void fdSeamWindowUpdate(void)
{
    const SEAM_MAP   *seam;
    const SEAM_PLACE *place = fdSeamCurrentOf(&seam);
    MAP_STATE        *map   = RamHeapSlots->mapGrid;
    Sint32            span[4];
    Sint32            column, row, columns, rows;

    if (place == NULL)
        return;
    // What has to be in the window, in the place's cells: the view and a cell round it, which the
    // layers draw as they scroll; and the ground under the point the view follows, which is south
    // of where it is drawn by half its height.
    span[0] = (FIXEDtoINT(map->view[0]) >> 4) + place->column - 1;
    span[1] = span[0] + DISPLAY_WIDTH / MAPGRID_METATILE_PIXELS + 2;
    span[2] = (FIXEDtoINT(map->view[1]) >> 4) + place->row - 1;
    span[3] = span[2] + DISPLAY_HEIGHT / MAPGRID_METATILE_PIXELS + 2;
    if (map->origin != NULL)
    {
        Sint32 ground = (FIXEDtoINT(map->origin[2]) >> 4) + place->row + 1;

        // (No further than the window can hold with the view, as the leader's below: the editor's
        // camera cuts to its cursor a tick before the view does, which may be chunks away, and a
        // span of more than 28 rows sends fdSeamWindowFit back and forth without end.)
        if (ground > span[2] + 28)
            ground = span[2] + 28;
        if (ground > span[3])
            span[3] = ground;
    }
    // And the ground under the leader, whom a camera box may hold the view away from; no further
    // than the window can hold with the view.
    {
        ACTOR *leader = fdGetPartyActor();

        if (leader != NULL)
        {
            Sint32 ground = (FIXEDtoINT(leader->z.fixed) >> 4) + place->row + 1;

            if (ground > span[2] + 28)
                ground = span[2] + 28;
            if (ground > span[3])
                span[3] = ground;
        }
    }
    fdSeamWindowCorner(place, &column, &row);
    columns = SEAM_STEP_X(seam, span[0], span[1], column);
    rows    = SEAM_STEP_Y(seam, span[2], span[3], row);
    if (columns == 0 && rows == 0)
        return;
    if (span[0] >= column && span[1] < column + SEAM_WINDOW && span[2] >= row
        && span[3] < row + SEAM_WINDOW)
    {
        // The view is still inside: one chunk's move, with nothing to see of it. A move the other
        // way too waits for the next tick.
        if (rows != 0)
            columns = 0;
        fdSeamWindowMove(seam, place, columns, rows);
        return;
    }
#if GS_BIGSAVE
    // The view has left the window but the window one chunk on holds it (the editor's cursor goes
    // eight cells a step): the window is moved as above and the screen drawn again. The chunks
    // kept keep what they hold, which a window set anew would not: the editor's pastes that are
    // not on the cartridge yet, and copies of what other edits made.
    {
        Sint32 toColumn, toRow;

        if (rows != 0)
            columns = 0;
        toColumn = column + columns * SEAM_CHUNK;
        toRow    = row + rows * SEAM_CHUNK;
        if (span[0] >= toColumn && span[1] < toColumn + SEAM_WINDOW && span[2] >= toRow
            && span[3] < toRow + SEAM_WINDOW)
        {
            fdSeamWindowMove(seam, place, columns, rows);
            fdMapGridSetCameraCenter(map->view[0] + SEAM_VIEW_FOCUS_X, map->view[1] + SEAM_VIEW_FOCUS_Y);
            return;
        }
    }
#endif
    // The view has jumped out of the window (a script's camera): the window that holds it, and the
    // screen drawn again.
    fdSeamWindowFit(seam, span, &column, &row);
    fdSeamWindowSet(seam, place, column, row);
    fdMapGridSetCameraCenter(map->view[0] + SEAM_VIEW_FOCUS_X, map->view[1] + SEAM_VIEW_FOCUS_Y);
}

void fdSeamSetCamera(void)
{
    const SEAM_MAP   *seam;
    const SEAM_PLACE *place = fdSeamCurrentOf(&seam);
    MAP_STATE        *map   = RamHeapSlots->mapGrid;

    if (place == NULL)
        return;
#if GS_BIGSAVE
    map->minX        = toFIXED((SEAM_LEFT(seam, map) - place->column) * MAPGRID_METATILE_PIXELS);
    map->minZ        = toFIXED((SEAM_TOP(seam, map) - place->row) * MAPGRID_METATILE_PIXELS);
#else
    map->minX        = toFIXED(-place->column * MAPGRID_METATILE_PIXELS);
    map->minZ        = toFIXED(-place->row * MAPGRID_METATILE_PIXELS);
#endif
    map->maxX        = toFIXED((SEAM_RIGHT(seam, map) - place->column) * MAPGRID_METATILE_PIXELS);
    map->maxZ        = toFIXED((SEAM_BOTTOM(seam, map) - place->row) * MAPGRID_METATILE_PIXELS);
    map->cameraBoxes = place->cameraBoxes;
}

void fdSeamMapLoaded(void)
{
    const SEAM_MAP   *seam;
    const SEAM_PLACE *place = fdSeamCurrentOf(&seam);
    MAP_STATE        *map   = RamHeapSlots->mapGrid;
    Sint32            span[4];
    Sint32            column = 0;
    Sint32            row    = 0;
    FIXED             x, z;
    Sint32            i;

    if (place == NULL)
        return;
#if GS_BIGSAVE
    // The run-time chunks, and with them the editor's place.
    fdSeamGrownLoad(seam);
    place = fdSeamCurrentOf(&seam);
#endif
    // The window round where the party arrives: its ground, and the view, which is north of it by
    // half the ground's height at most. The first scroll corrects it if the view is elsewhere.
    fdSeamArrival(&x, &z);
    span[0] = span[1] = (FIXEDtoINT(x) >> 4) + place->column;
    span[3] = (FIXEDtoINT(z) >> 4) + place->row + 1;
    span[2] = span[3] - 28;
    fdSeamWindowFit(seam, span, &column, &row);
    // The layers' starts as the map's header has them are the quarters': the scene's first cell is
    // then the window's first.
    fdSeamShiftLayers(place->column, place->row, 0);
    map->seamEdits = SEAM_EDITS_UNKNOWN;
    fdSeamWindowSet(seam, place, column, row);
    for (i = 0; i < 3; i++)
    {
        map->layers[i].x = map->layers[i].offsetX;
        map->layers[i].y = map->layers[i].offsetY;
    }
    fdMapGridLoadSceneBlock(place->map);
    fdSeamSetCamera();
}

// The rectangle copies.

// Finds the scene's own cell (x, y) in the grid, its picture's cell or its ground's, and the
// corner of the 64 by 64 cells of the grid it may be among (the window's quarter of its layer, or
// the stashes'). The cell found may be outside them: a place's cell the window does not hold.
// Returns 0 when found, 1 on any other map (the cell is its own), -1 when it is no cell of the
// place.
static Sint32 fdSeamCell(Sint32 *cell, Sint32 ground, Sint32 *corner)
{
    const SEAM_PLACE *place = fdSeamCurrent();
    const SEAM_RECT  *rect;
    Sint32            column, row;

    if (place == NULL)
        return 1;
    for (rect = place->rects; rect->width != 0; rect++)
    {
        if ((Uint32)(cell[0] - rect->x) < rect->width && (Uint32)(cell[1] - rect->y) < rect->height)
        {
            cell[0] = rect->joinedX + (cell[0] - rect->x);
            cell[1] = (ground ? rect->groundY : rect->pictureY) + (cell[1] - rect->y);
            corner[0] = corner[1] = SEAM_WINDOW;
            if (rect->layer != SEAM_LAYER_STASH)
            {
                fdSeamWindowCorner(place, &column, &row);
                corner[0]  = SeamQuarters[rect->layer] & (MAPGRID_SIZE - 1);
                corner[1]  = SeamQuarters[rect->layer] / MAPGRID_SIZE;
                cell[0]   += corner[0] - column;
                cell[1]   += corner[1] - row;
            }
            return 0;
        }
    }
    return -1;
}

// Finds a copy's two rectangles of the scene's own grid in the grid, cut down to the cells the
// grid holds of both: src and dest are a column and a row each, size a width and a height. Returns
// 0 when there is something to copy.
static Sint32 fdSeamRects(Sint32 *src, Sint32 *dest, Sint32 *size, Sint32 ground)
{
    Sint32 from[2], to[2];
    Sint32 found = fdSeamCell(src, ground, from);
    Sint32 i;

    if (found > 0)
        return 0;
    if (found < 0 || fdSeamCell(dest, ground, to) < 0)
        return -1;
    for (i = 0; i < 2; i++)
    {
        Sint32 low  = 0;
        Sint32 high = size[i];

        if (low < from[i] - src[i])
            low = from[i] - src[i];
        if (low < to[i] - dest[i])
            low = to[i] - dest[i];
        if (high > from[i] + SEAM_WINDOW - src[i])
            high = from[i] + SEAM_WINDOW - src[i];
        if (high > to[i] + SEAM_WINDOW - dest[i])
            high = to[i] + SEAM_WINDOW - dest[i];
        if (high <= low)
            return -1;
        src[i]  += low;
        dest[i] += low;
        size[i]  = high - low;
    }
    return 0;
}

void fdSeamCopyTilesIndicesRect(
    Sint32 srcX, Sint32 srcY, Uint32 destX, Uint32 destY, Uint32 width, Uint32 height)
{
    Sint32 src[2]  = {srcX, srcY};
    Sint32 dest[2] = {destX, destY};
    Sint32 size[2] = {width, height};

    if (fdSeamRects(src, dest, size, 0) == 0)
        fdMapGridCopyMetatileTilesIndicesRect(src[0], src[1], dest[0], dest[1], size[0], size[1]);
}

void fdSeamCopyAttributeRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    Sint32 src[2]  = {srcX, srcY};
    Sint32 dest[2] = {destX, destY};
    Sint32 size[2] = {width, height};

    if (fdSeamRects(src, dest, size, 1) == 0)
        fdMapCopyMetatileAttributeRect(src[0], src[1], size[0], size[1], dest[0], dest[1]);
}

void fdSeamCopyDrawnPicturesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    Sint32 src[2]  = {srcX, srcY};
    Sint32 dest[2] = {destX, destY};
    Sint32 size[2] = {width, height};

    if (fdSeamRects(src, dest, size, 0) == 0)
        fdMapGridCopyDrawnPicturesRect(src[0], src[1], size[0], size[1], dest[0], dest[1]);
}

// Whole cells, picture and ground together: on a raised map the two are rows apart, and the
// ground's row is taken (neither of the joined scenes calls it).
void fdSeamCopyRawMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    Sint32 src[2]  = {srcX, srcY};
    Sint32 dest[2] = {destX, destY};
    Sint32 size[2] = {width, height};

    if (fdSeamRects(src, dest, size, 1) == 0)
        fdMapCopyRawMetatilesRect(src[0], src[1], size[0], size[1], dest[0], dest[1]);
}

void fdSeamCopyMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    fdSeamCopyTilesIndicesRect(srcX, srcY, destX, destY, width, height);
    fdSeamCopyAttributeRect(srcX, srcY, width, height, destX, destY);
}

// As fdMapGridPlayMapEdit: a step whose cells are not in the grid still takes its ticks.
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
        // (Not the camera's: an actor's home shares its place with the parameter its script
        // reads, which for the camera is "put on the leader at once". Moved by a hand-over it was
        // no longer 0, and from then on the camera jumped to the point it keeps to every tick
        // and did not glide to it: where a camera box ends, half a screen at once.)
        if (i < ACTOR_FIRST_PLACED)
        {
            actor->homeX += columns * MAPGRID_METATILE_PIXELS;
            actor->homeZ += rows * MAPGRID_METATILE_PIXELS;
        }
        if (actor->targetX != ACTOR_NO_TARGET)
            actor->targetX += dx;
        if (actor->targetZ != ACTOR_NO_TARGET)
            actor->targetZ += dz;
    }
    map->view[0] += dx;
    map->view[1] += dz;
    fdSeamShiftLayers(-columns, -rows, 0);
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

Sint32 fdSeamUpdate(void)
{
    FIELD_STATE          *state = FieldStateWork;
    const SEAM_MAP       *seam;
    const SEAM_PLACE     *place = fdSeamCurrentOf(&seam);
    const SEAM_CHUNK_ROW *chunk;
    ACTOR                *leader;
    Sint32                x, z;
    Sint32                target = -1;
    Uint32                c;

    if (place == NULL || state->mode != ACTOR_SYSTEM_MAP)
        return 0;
    // Only while the player walks: nothing asked for, no Psynergy lasting, on foot.
    leader = fdGetPartyActor();
    if (leader == NULL || fdCountRequests() != 0 || state->busy != 0
        || MainRoutineStateWork.movementMode != LEADER_MOVEMENT_WALK
        || MainRoutineStateWork.sandActive != 0 || MainRoutineStateWork.cloaked != 0
        || MainRoutineStateWork.ownerOverride != 0)
        return 0;
    // The place's pixel the leader stands on, and the place in charge there: the chunk's own, or
    // by the rectangles.
    x = FIXEDtoINT(leader->x.fixed) + place->column * MAPGRID_METATILE_PIXELS;
    z = FIXEDtoINT(leader->z.fixed) + place->row * MAPGRID_METATILE_PIXELS;
    if (x < 0 || z < 0 || x >= seam->chunksX * SEAM_CHUNK * MAPGRID_METATILE_PIXELS
        || z >= seam->chunksY * SEAM_CHUNK * MAPGRID_METATILE_PIXELS)
        return 0;
    chunk = &seam->chunks[z / (SEAM_CHUNK * MAPGRID_METATILE_PIXELS) * seam->chunksX
                          + x / (SEAM_CHUNK * MAPGRID_METATILE_PIXELS)];
    if (chunk->place >= 0)
    {
        Sint32 inX = x & (SEAM_CHUNK * MAPGRID_METATILE_PIXELS - 1);
        Sint32 inZ = z & (SEAM_CHUNK * MAPGRID_METATILE_PIXELS - 1);

        if (inX >= SEAM_MARGIN && inX < SEAM_CHUNK * MAPGRID_METATILE_PIXELS - SEAM_MARGIN
            && inZ >= SEAM_MARGIN && inZ < SEAM_CHUNK * MAPGRID_METATILE_PIXELS - SEAM_MARGIN)
            target = chunk->place;
    }
    else
    {
        for (c = 0; c < seam->chargeCount; c++)
        {
            const SEAM_CHARGE *charge = &seam->charge[c];

            if (x >= charge->column * MAPGRID_METATILE_PIXELS + SEAM_MARGIN
                && x < (charge->column + charge->width) * MAPGRID_METATILE_PIXELS - SEAM_MARGIN
                && z >= charge->row * MAPGRID_METATILE_PIXELS + SEAM_MARGIN
                && z < (charge->row + charge->height) * MAPGRID_METATILE_PIXELS - SEAM_MARGIN)
            {
                target = charge->place;
                break;
            }
        }
    }
    if (target < 0 || &seam->places[target] == place)
        return 0;
    fdSeamHandOver(place, &seam->places[target]);
    return 1;
}
