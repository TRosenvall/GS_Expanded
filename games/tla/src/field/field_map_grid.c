// Layered maps: decoding their tilemaps and palette, loading, drawing and scrolling, copying
// metatiles, and the edits flags apply. Part of field.c.

// A metatile word: its metatile tiles number in the low 12 bits, the rest its attributes.

// The metatile tiles number.
#if GS_EXPANDED
#include "field/seam.h"
#include "book1/map_edits.h"
#endif
#define MAPGRID_METATILE_TILES_ID_MASK 0x00000fff
// The metatile's attributes.
#define MAPGRID_ATTRIBUTE_MASK         0xfffff000
// The metatile tiles number the renderer draws, the low 11 bits: the copies that use
// MAPGRID_METATILE_TILES_ID_MASK carry the bit above it as well.
#if GS_EXPANDED
// A Book 1 map draws all 12 bits: The Broken Seal's maps have up to 4,096 metatile pictures (its
// doors' opening pictures in Vale are past 2,048), and its renderer draws them all.
#    define MAPGRID_DRAWN_PICTURE_MASK (MainRoutineStateWork.book == BOOK_1 ? 0xfff : 0x7ff)
#else
#define MAPGRID_DRAWN_PICTURE_MASK     0x7ff
#endif
// The shift that leaves a metatile word's drawn picture number on top, the bits above it shifted
// out. Shifted back down by one less it is the number times 2, the picture's offset in words in
// RamMapBlocks (a word for each of its two rows of 2 tiles); by two less, times 4, its offset in
// halfwords.
#if GS_EXPANDED
#    define MAPGRID_DRAWN_PICTURE_SHIFT (MainRoutineStateWork.book == BOOK_1 ? 20 : 21)
#else
#define MAPGRID_DRAWN_PICTURE_SHIFT    21
#endif
// The map's 128 by 128 metatile words.
#define MAPGRID_METATILES              ((Uint32 *)RamMapGridMetatileBuffer)
// A layer's visible area in metatiles: the screen's 15 by 10, and the row and column partly
// scrolled in.
#define MAPGRID_VISIBLE_WIDTH          16
#define MAPGRID_VISIBLE_HEIGHT         12
// A layer's BG map in metatiles, 16 by 16 (32 by 32 tiles), and the bytes of one row of its tiles.
#define MAPGRID_SCREEN_METATILES       16
#define MAPGRID_SCREEN_ROW_BYTES       64
// A metatile's top tile row or left tile column in a layer's BG map, even, wrapping at the map's
// 32; its row as tile entries from the map's start.
#define MAPGRID_SCREEN_TILE_MASK       (BG_SCREEN_WIDTH - 2)
#define MAPGRID_SCREEN_ROW_MASK        (MAPGRID_SCREEN_TILE_MASK * BG_SCREEN_WIDTH)
// The three layers' BG maps, one after another MAPGRID_LAYER_SCREEN_BYTES apart from screen
// block 5.
#define MAPGRID_SCREEN_MAPS            BG_SCREEN_BLOCK(5)
// The 8-pixel tile a 16.16 layer coordinate lies in, as FIELD_METATILE the 16-pixel metatile, and a
// map's width and height in those tiles.
#define MAPGRID_TILE(coordinate)       ((Uint32)(coordinate) >> 19)
#define MAPGRID_TILES                  (MAPGRID_SIZE * MAPGRID_METATILE_PIXELS / 8)
// A map's palette: the first 14 of the 16 BG palettes, 224 colours.
#define MAP_PALETTE_BYTES              (14 * 16 * sizeof(Uint16))
// The metatile shapes' buffer, four bytes a shape, cleared to -1 before a map's shapes are decoded
// into it; the map's script is decoded after it.
#define MAPGRID_SHAPE_TABLE_BYTES      8192
// A world map tile's 16 by 16 blocks, as fdWorldMapWriteLayerMetatileTile decodes one.
#define WORLD_MAP_TILE_METATILES       16

// The world map's two tile maps, of 64 by 64 one-byte tiles: BG3's, the lower layer, and BG2's, the
// upper, right after it (fdWorldMapEndStillImage).
#define WORLD_MAP_LOWER_TILE_MAP       BG_SCREEN_BLOCK(8)
#define WORLD_MAP_UPPER_TILE_MAP       BG_SCREEN_BLOCK(10)
#define WORLD_MAP_TILE_MAP_WIDTH       64
// The world map metatiles in view (RamMapBlocks): WORLD_MAP_VIEW_METATILES square for the lower
// layer, then as many for the upper, each metatile 2 by 2 tiles of its tile map.
#define WORLD_MAP_VIEW_LAYER_BYTES                                                                 \
    (WORLD_MAP_VIEW_METATILES * WORLD_MAP_VIEW_METATILES * sizeof(WORLD_MAP_METATILE))

// Remaps byteCount bytes in place through SpriteColorGreyTable.
void fdSpriteColorRemapPixels(Uint8 *bytes, Sint32 byteCount)
{
    Uint8 *remapTable = (Uint8 *)SpriteColorGreyTable;

    while (byteCount-- != 0)
    {
        *bytes = remapTable[*bytes];
        bytes++;
    }
}

// Unpacks a map's metatile tiles, decoded into the map metatile buffer from its second byte, into
// MetatileTiles. The buffer's second byte is how they are packed (METATILE_TILES_PACKING) and the
// halfwords follow it; size counts from that byte, and an even size leaves nothing to unpack.
void fdTileMapDecodeStagedBuffer(Sint32 size)
{
    Uint16 *dest;
    Uint16 *src;
    Sint32  n;
    Sint32  i;

    src  = (Uint16 *)(RamMapMetatileBuffer + 2);
    dest = (Uint16 *)MetatileTiles;
    n    = (size - 1) / 2;
    if (size & 1)
    {
        switch (((Uint8 *)MapGridMetatileBuffer)[1])
        {
            case METATILE_TILES_PACKING_RAW:
                for (i = 0; i < n; i++)
                    *dest++ = *src++;
                break;
            case METATILE_TILES_PACKING_SPLIT_DELTA:
            {
                Uint32 prev = 0;
                Uint8 *hi   = RamMapMetatileBuffer + 2;
                Uint8 *lo   = hi + n;

                for (i = 0; i < n; i++)
                {
                    Uint32 v = ((*hi++ << 8) | *lo++) ^ prev;
                    *dest++  = v;
                    prev     = v;
                }
                break;
            }
            case METATILE_TILES_PACKING_DELTA:
            {
                Sint32 prev = 0;

                for (i = 0; i < n; i++)
                {
                    Sint32 v = *src++ ^ prev;
                    *dest++  = v;
                    prev     = v;
                }
                break;
            }
        }
    }
}

// A map's metatiles as they are decoded: two planes of a byte a metatile, the metatiles' attribute
// bytes, then a plane of their metatile tiles numbers, a halfword a metatile.
#define MAPGRID_BYTE_PLANES_BYTES (2 * MAPGRID_SIZE * MAPGRID_SIZE)

// Joins a decoded map's planes in place into its metatile words, with the ARM function copied to
// RAM, which reads the byte planes from a copy.
void fdTileMapConvertBuffer(void)
{
    Uint8              *saved;
    CONVERT_MAP_ROUTINE routine;
    Uint32              size;

    size  = MAPGRID_BYTE_PLANES_BYTES;
    saved = syHeapAllocateEWRAM(size);
    syWordsCopy(saved, RamMapMetatileBuffer, size);
    RAM_CODE_LOAD(routine, fdRenderConvertMapCode, fdRenderConvertMapCodeSize);
    routine(
        ((Uint8 *)MapGridMetatileBuffer + MAPGRID_BYTE_PLANES_BYTES), RamMapMetatileBuffer, saved);
    syHeapRelease(routine);
    syHeapRelease(saved);
}

// A layout's resource, counted in MapsWork from the empty map.
#define MAPGRID_RESOURCE(offset) syResourceGetTableEntry((offset) + RESOURCE_EMPTY_MAP)

// Decodes the palette resource of a map's header row (its second halfword) and copies its 224
// colors to destination, keeping the current backdrop color in the first entry.
void fdMapCopyPalette(Sint32 map, void *dest)
{
    const MAP_RESOURCES *entry;
    Uint16              *buf;
    Sint16               backdrop;

    entry    = &MapsWork[map];
    buf      = syHeapAllocate(BG_PLTT_SIZE);
    backdrop = *(Sint16 *)BG_PLTT;
    syDecompressTaggedLZ(MAPGRID_RESOURCE(entry->palette), buf);
    buf[0] = backdrop;
    syDMAXCopy(buf, dest, DMA_COPY_WORDS(MAP_PALETTE_BYTES / 4), REG_DMA3);
    syHeapRelease(buf);
}

// Loads layout index from MapsWork: its metatile tiles, collision (cleared to -1 first), metatiles,
// shapes, tileset animations, blend script and script; sets up the three background layers'
// origins, parallax and wrap from the layout header; loads the palette and tile graphics unless
// FLAG_KEEP_LAYER_GRAPHICS says they are loaded; and starts the layer scrolling
// (fdMapGridUpdateLayerScroll). Returns 2, as The Broken Seal's does; no caller reads it.
Sint32 fdMapGridLoadMap(Sint32 index)
{
    MAP_RESOURCES    *sceneResources;
    MAP_STATE        *map;
    MAP_HEADER       *sceneHeader;
    MAP_LAYER        *layer;
    MAP_HEADER_LAYER *layerSrc;
    Sint32           *viewX;
    Sint32           *viewY;
    Sint32            layerIndex;
    Uint8            *graphicsBuf;
    Sint32            backdrop;
    Uint8            *encodedData;
    Sint32            displayFlags;

    REG_DISPCNT &=
        ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
    syScreenFadeFromBlack(0);
    sceneResources = (MAP_RESOURCES *)&MapsWork[index];
    // A field map's state ends after its three layers; the world map's goes on.
    map            = syHeapSlotAllocateEWRAM(HEAP_SLOT_MAP_GRID, MAPGRID_FIELD_STATE_SIZE);
    syWordsClearEntry(map, MAPGRID_FIELD_STATE_SIZE);
    sceneHeader = (MAP_HEADER *)MAPGRID_RESOURCE(sceneResources->header);
    encodedData = (Uint8 *)sceneHeader + sceneHeader->metatileTiles;
#if GS_EXPANDED
    // A Free Roam file's Book 1 map: the table's room after the map's own pictures holds none
    // (book1/map_edits.h, a paint), all but the last picture's, the editor's pen.
    if (MainRoutineStateWork.book == BOOK_1 && GS_FREE_ROAM)
        DMA_FILL32(-1, RamMapBlocks, LOCAL_PAINT_PICTURES * 8);
#endif
    fdTileMapDecodeStagedBuffer(syDecompressTaggedLZ(encodedData, RamMapMetatileBuffer + 1));
    DMA_FILL32(-1, RamMapCollision, MAPGRID_SHAPE_TABLE_BYTES);
    encodedData = (Uint8 *)sceneHeader + sceneHeader->collision;
    syDecompressTaggedLZ(encodedData, RamMapCollision);
    encodedData = (Uint8 *)sceneHeader + sceneHeader->metatiles;
    syDecompressTaggedLZ(encodedData, RamMapMetatileBuffer);
    fdTileMapConvertBuffer();
    encodedData = (Uint8 *)sceneHeader + sceneHeader->shapes;
    syDecompressTaggedLZ(encodedData, MapShapeGrid);
    if (sceneHeader->animation != 0)
    {
        encodedData = (Uint8 *)sceneHeader + sceneHeader->animation;
        syDecompressTaggedLZ(encodedData, MAPGRID_ANIMATION_SCRIPT);
        fdTilesetAnimationStartAll((const Uint16 *)MAPGRID_ANIMATION_SCRIPT);
#if GS_EXPANDED
        // In The Broken Seal a scene starts before its map's tileset animations have moved, and
        // one it pauses as it starts keeps the tileset's own picture (Babi's Palace's doors,
        // shut). Here some ticks pass first. A Book 1 map's animations are held
        // (MAP_ANIMATION_HELD) until its scene's start lets them go (scInit, book1/prelude.h).
        if (MainRoutineStateWork.book == BOOK_1)
        {
            MAP_STATE *held = RamHeapSlots->mapGrid;
            Uint32     channel;

            for (channel = 0; channel < ARRAY_COUNT(held->animation); channel++)
            {
                if (held->animation[channel].start != NULL && held->animation[channel].paused == 0)
                    held->animation[channel].paused = MAP_ANIMATION_HELD;
            }
        }
#endif
    }
    if (sceneHeader->blend != 0)
    {
        encodedData = (Uint8 *)sceneHeader + sceneHeader->blend;
        syDecompressTaggedLZ(encodedData, MAPGRID_BLEND_SCRIPT);
        fdBlendScriptStart((Uint16 *)MAPGRID_BLEND_SCRIPT);
    }
    encodedData = (Uint8 *)sceneHeader + sceneHeader->script;
    syDecompressTaggedLZ(encodedData, RamMapCollision + MAPGRID_SHAPE_TABLE_BYTES);
    map->minX         = toFIXED(sceneHeader->cameraBounds[0] * 8);
    map->minZ         = toFIXED(sceneHeader->cameraBounds[1] * 8);
    map->maxX         = toFIXED(sceneHeader->cameraBounds[2] * 8);
    map->maxZ         = toFIXED(sceneHeader->cameraBounds[3] * 8);
    viewX             = &map->view[0];
    *viewX            = 0;
    viewY             = &map->view[1];
    *viewY            = 0;
    map->enabled[0]   = sceneHeader->priority[0];
    map->enabled[1]   = sceneHeader->priority[1];
    map->enabled[2]   = sceneHeader->priority[2];
    map->basePriority = 2;
    if (map->maxX == 0)
        map->maxX = toFIXED(MAPGRID_SIZE * MAPGRID_METATILE_PIXELS);
    if (map->maxZ == 0)
        map->maxZ = toFIXED(MAPGRID_SIZE * MAPGRID_METATILE_PIXELS);
    layer    = map->layers;
    layerSrc = sceneHeader->layers;
    for (layerIndex = 0; layerIndex < 3; layerIndex++)
    {
        Uint32 x = layerSrc->x;
        Uint32 y = layerSrc->y;
        Sint32 scaleX;
        Sint32 metatile;
        Uint8 *shapeGrid;
        Uint32 maskY;

        layer->offsetX      = toFIXED(x * 8);
        layer->offsetY      = toFIXED(y * 8);
        // Parallax and drift are signed sixteenths, made 16.16.
        layer->scaleY       = layerSrc->scrollY * (toFIXED(1) / 16);
        layer->speedX       = layerSrc->speedX * (toFIXED(1) / 16);
        layer->speedY       = layerSrc->speedY * (toFIXED(1) / 16);
        layer->maskX        = layerSrc->periodX & (MAPGRID_SIZE - 1);
        maskY               = layerSrc->periodY & (MAPGRID_SIZE - 1);
        layer->phaseX       = 0;
        layer->phaseY       = 0;
        layer->maskY        = maskY * MAPGRID_SIZE;
        x                 >>= 1;
        y                   = (y >> 1) * MAPGRID_SIZE;
        layer->originY      = y;
        scaleX              = layerSrc->scrollX * (toFIXED(1) / 16);
        metatile            = y + x;
        shapeGrid           = MapShapeGrid;
        layer->metatiles    = (MAP_METATILE *)RamMapMetatileBuffer + metatile;
        layer->scaleX       = scaleX;
        layer->originX      = x;
        layer->terrainIds   = shapeGrid + metatile;
        layer->x            = syMulFX(*viewX, scaleX) + layer->offsetX;
        layer->y            = syMulFX(*viewY, layer->scaleY) + layer->offsetY;
        layerSrc++;
        layer++;
    }
    map->dispcnt = DISPCNT_OBJ_ON;
    if (map->enabled[0] != 0)
        map->dispcnt = DISPCNT_OBJ_ON | DISPCNT_BG3_ON;
    if (map->enabled[1] != 0)
        map->dispcnt |= DISPCNT_BG2_ON;
    if (map->enabled[2] != 0)
        map->dispcnt |= DISPCNT_BG1_ON;
    IO_WRITE16(map->enabled[0] | BGCNT_CHAR_BASE(sceneHeader->charBase[0]) | BGCNT_SCREEN_BASE(5),
               &REG_BG3CNT);
    IO_WRITE16(map->enabled[1] | BGCNT_CHAR_BASE(sceneHeader->charBase[1]) | BGCNT_SCREEN_BASE(6),
               &REG_BG2CNT);
    IO_WRITE16(map->enabled[2] | BGCNT_CHAR_BASE(sceneHeader->charBase[2]) | BGCNT_SCREEN_BASE(7),
               &REG_BG1CNT);
    if (syGameFlagGet(FLAG_KEEP_LAYER_GRAPHICS) != 0)
    {
        syGameFlagClear(FLAG_KEEP_LAYER_GRAPHICS);
    }
    else
    {
        graphicsBuf = syHeapAllocate(BG_CHAR_SIZE);
        if (graphicsBuf != NULL)
        {
            backdrop = *(Sint16 *)BG_PLTT;
            syDecompressTaggedLZ(MAPGRID_RESOURCE(sceneResources->palette), graphicsBuf);
            *(Sint16 *)graphicsBuf = backdrop;
            syWordsCopyEntry((void *)BG_PLTT, graphicsBuf, MAP_PALETTE_BYTES);
            syDecompressMoveToFrontLZ(MAPGRID_RESOURCE(sceneResources->tiles[0]), graphicsBuf);
            syWordsCopyEntry(BG_CHAR_BLOCK(1), graphicsBuf, BG_CHAR_SIZE);
            syDecompressMoveToFrontLZ(MAPGRID_RESOURCE(sceneResources->tiles[1]), graphicsBuf);
            syWordsCopyEntry(BG_CHAR_BLOCK(2), graphicsBuf, BG_CHAR_SIZE);
            syDecompressMoveToFrontLZ(MAPGRID_RESOURCE(sceneResources->tiles[2]), graphicsBuf);
            syWordsCopyEntry(BG_CHAR_BLOCK(3), graphicsBuf, BG_CHAR_SIZE);
            syDecompressMoveToFrontLZ(MAPGRID_RESOURCE(sceneResources->animationTiles),
                                      MapGridAnimationTiles);
            syHeapRelease(graphicsBuf);
#if GS_EXPANDED && GS_BIGSAVE
            // The editor build: the tiles drawn in the game over the ROM's (book1/map_edits.h).
            if (MainRoutineStateWork.book == BOOK_1 && GS_FREE_ROAM)
                fdMapTilesApply(index);
#endif
        }
    }
    displayFlags = 0;
    REG_MOSAIC   = displayFlags;
    REG_BLDCNT   = displayFlags;
    displayFlags = DISPCNT_BG0_ON | DISPCNT_OBJ_1D_MAP;
    IO_WRITE16(displayFlags, &REG_DISPCNT);
    sySetEvent(fdMapGridUpdateLayerScroll, EVENT_PASS_TICK + 5);
    return 2;
}

#if GS_EXPANDED && GS_BIGSAVE
// The drawn tiles (book1/map_edits.h, "The drawn tiles").

void fdMapTilesApply(Sint32 index)
{
    const MAP_RESOURCES *resources = &MapsWork[index];
    MAP_TILE            *records   = syHeapAllocate(BUP_SECTOR_SIZE);
    Sint32               sector, count, i;
    Uint32               sheet;

    if (records == NULL)
        return;
    for (sector = 0; (count = syMapTilesSector(sector, records)) != MAP_STORE_END; sector++)
    {
        Sint32 dropped = 0;

        for (i = 0; i < count; i++)
        {
            MAP_TILE *tile = &records[i];
            Uint32    resource;

            if (tile->sheet == MAP_TILE_NONE)
                continue;
            resource = MapsWork[tile->sheet & MAP_TILE_MAP_MASK].tiles[tile->sheet >> MAP_TILE_SHEET_SHIFT];
            for (sheet = 0; sheet < MAP_TILE_SHEETS; sheet++)
            {
                Uint32 *at = (Uint32 *)(BG_CHAR_BLOCK(1 + sheet) + tile->slot * TILE_SIZE_4BPP);
                Uint32  word;

                if (resources->tiles[sheet] != resource || tile->sheet == MAP_TILE_NONE)
                    continue;
                if (syMapTileHash(at) != tile->rom)
                {
                    // The ROM's tile is another now: the drawn one was made over the old.
                    tile->sheet = MAP_TILE_NONE;
                    dropped     = 1;
                    continue;
                }
                for (word = 0; word < 8; word++)
                    at[word] = tile->pixels[word];
            }
        }
        // (The sectors keep their numbers: only the lowest ones, once empty, go back to the
        // list, and the loop then ends at them.)
        if (dropped)
            syMapTilesWrite(sector, records, count);
    }
    syHeapRelease(records);
}

// The map's sheet a tile of char blocks 1 to 3 is in, decoded into the heap; NULL without room.
static Uint32 *fdMapTileSheet(Uint32 tile)
{
    Uint8 *sheet = syHeapAllocate(BG_CHAR_SIZE);

    if (sheet != NULL)
        syDecompressMoveToFrontLZ(
            MAPGRID_RESOURCE(MapsWork[MainRoutineStateWork.mapId].tiles[tile / MAP_TILE_SHEET_SLOTS]), sheet);
    return (Uint32 *)sheet;
}

Sint32 fdMapTileRom(Uint32 tile, Uint32 *out)
{
    Uint32 *sheet = fdMapTileSheet(tile);
    Uint32  word;

    if (sheet == NULL)
        return 0;
    for (word = 0; word < 8; word++)
        out[word] = sheet[tile % MAP_TILE_SHEET_SLOTS * 8 + word];
    syHeapRelease(sheet);
    return 1;
}

Sint32 fdMapTileStore(Uint32 tile, const Uint32 *pixels)
{
    MAP_TILE record;
    Uint32   word;
    Sint32   same = 1;

    if (!fdMapTileRom(tile, record.pixels))
        return 1;
    record.rom   = syMapTileHash(record.pixels);
    record.sheet = MainRoutineStateWork.mapId | tile / MAP_TILE_SHEET_SLOTS << MAP_TILE_SHEET_SHIFT;
    record.slot  = tile % MAP_TILE_SHEET_SLOTS;
    record.check = 0;
    for (word = 0; word < 8; word++)
    {
        if (record.pixels[word] != pixels[word])
            same = 0;
        record.pixels[word] = pixels[word];
    }
    return syMapTilePut(&record, same);
}
#endif

#if GS_EXPANDED
// Loads map's own scene block (its points) over the loaded one: a joined map's scenes each read
// their own map's (field/seam.h).
void fdMapGridLoadSceneBlock(Sint32 index)
{
    MAP_HEADER *header = (MAP_HEADER *)MAPGRID_RESOURCE(MapsWork[index].header);

    syDecompressTaggedLZ((Uint8 *)header + header->script, RamMapCollision + MAPGRID_SHAPE_TABLE_BYTES);
}
#endif

// Centres the camera on the point the map follows (origin: x, height, z), or on (0, 0) when there
// is none, and scrolls the layers there. A followed point whose view would overlap one of the map's
// camera boxes is first moved to the box's nearest edge, so the view starts outside it.
void fdMapGridCenterOnFollowedPoint(void)
{
    MAP_STATE *map         = RamHeapSlots->mapGrid;
    Sint32     x           = 0;
    Sint32     height      = 0;
    Sint32     z           = 0;
    Sint32    *followedPos = map->origin;

    if (followedPos != NULL)
    {
        const Sint16 *rectList;
        const Sint16 *rect;

        x        = *followedPos++;
        height   = *followedPos++;
        z        = *followedPos++;
        rectList = map->cameraBoxes;
        if (rectList != NULL)
        {
            for (rect = rectList; rect[0] != -1; rect += 4)
            {
                // The box widened by the view about the followed point.
                FIXED left   = toFIXED(rect[0]) - FIELD_VIEW_FOCUS_X;
                FIXED top    = toFIXED(rect[1]) + height - (FIELD_VIEW_HEIGHT - FIELD_VIEW_FOCUS_Y);
                FIXED right  = toFIXED(rect[2]) + (FIELD_VIEW_WIDTH - FIELD_VIEW_FOCUS_X);
                FIXED bottom = toFIXED(rect[3]) + height + FIELD_VIEW_FOCUS_Y;

                if (x >= left && z >= top && x <= right && z <= bottom)
                {
                    FIXED nearX = left;
                    FIXED nearZ;

                    if (ABS(nearX - x) > ABS(right - x))
                        nearX = right;
                    nearZ = top;
                    if (ABS(nearZ - z) > ABS(bottom - z))
                        nearZ = bottom;
                    if (ABS(nearX - x) <= ABS(nearZ - z))
                        x = nearX;
                    else
                        z = nearZ;
                    break;
                }
            }
            followedPos[-3] = x;
            followedPos[-1] = z;
        }
    }
    fdMapGridSetCameraCenter(x, z - height);
    fdMapGridUpdateLayerScroll();
}

// Draws the metatile tiles of a row of 16 of a layer's metatiles (32 tiles) into its BG map (screen
// block 5 + layer), starting at tile (tileX, tileY); the BG map wraps every 32 tiles and the
// metatiles wrap at the layer's window, which The Broken Seal's function does not have. Called by
// fdMapGridUpdateLayerScroll when a layer scrolls onto a new row of metatile pictures.
void fdMapGridRenderMetatileTilesRow(Uint32 layer, Sint32 tileX, Sint32 tileY)
{
    Uint32    *metatiles       = (Uint32 *)RamMapMetatileBuffer;
    MAP_STATE *map             = RamHeapSlots->mapGrid;
    MAP_LAYER *window          = &map->layers[layer];
    Uint32     originY         = window->originY;
    Uint8     *screenMap       = (Uint8 *)MAPGRID_SCREEN_MAPS + layer * MAPGRID_LAYER_SCREEN_BYTES;
    Uint32     maskY           = window->maskY;
    Uint32     sourceRow       = ((tileY / 2) & (MAPGRID_SIZE - 1)) * MAPGRID_SIZE;
    Uint32     screenRowOffset = (tileY & MAPGRID_SCREEN_TILE_MASK) * BG_SCREEN_WIDTH;
    Uint32     srcColumn;
    Uint32     screenColumnOffset;
    Uint32     maskX;
    Uint32     originX;
    Uint32     i;

    // A window narrower than the 128 by 128 metatiles starts at its origin.
    if (maskY != MAPGRID_ROW_MASK)
    {
        sourceRow  = (sourceRow - originY) & maskY;
        metatiles += originY;
    }
    maskX               = window->maskX;
    srcColumn           = (tileX / 2) & (MAPGRID_SIZE - 1);
    originX             = window->originX;
    screenColumnOffset  = tileX & MAPGRID_SCREEN_TILE_MASK;
    srcColumn          &= maskX;
    if (maskX != MAPGRID_SIZE - 1)
    {
        srcColumn  = (srcColumn - originX) & maskX;
        metatiles += originX;
    }
    for (i = 0; i < MAPGRID_SCREEN_METATILES; i++)
    {
        Uint32 *srcMetatile;
        Uint32 *metatileTilesRows;
        Uint8  *screenTile;
        Uint32  metatileTilesWordOffset;

        srcMetatile = metatiles + sourceRow + srcColumn;
        metatileTilesWordOffset =
            (*srcMetatile << MAPGRID_DRAWN_PICTURE_SHIFT) >> (MAPGRID_DRAWN_PICTURE_SHIFT - 1);
        metatileTilesRows      = (Uint32 *)RamMapBlocks;
        metatileTilesRows     += metatileTilesWordOffset;
        screenTile             = screenMap + (screenRowOffset + screenColumnOffset) * 2;
        *(Uint32 *)screenTile  = *metatileTilesRows;
        metatileTilesRows      = (Uint32 *)(RamMapBlocks + 4);
        metatileTilesRows     += metatileTilesWordOffset;
        srcColumn++;
        *(Uint32 *)(screenTile + MAPGRID_SCREEN_ROW_BYTES)  = *metatileTilesRows;
        srcColumn                                          &= maskX;
        screenColumnOffset = (screenColumnOffset + 2) & MAPGRID_SCREEN_TILE_MASK;
    }
}

// Copies one column (tileHalf 0 or 1) of a metatile's 2 by 2 picture tiles into the screen map at
// the row and column offsets.
static __inline__ void fdMapGridCopyMetatileTilesHalfColumn(Uint32 *metatile,
                                                            Uint8  *screenMap,
                                                            Uint32  screenRowOffset,
                                                            Uint32  screenColumnOffset,
                                                            Uint32  tileHalf)
{
    Uint16 *metatileTilesEntry;
    Uint8  *screenTile;
    Uint32 index = ((*metatile << MAPGRID_DRAWN_PICTURE_SHIFT) >> (MAPGRID_DRAWN_PICTURE_SHIFT - 2))
                 + tileHalf;

    metatileTilesEntry     = (Uint16 *)RamMapBlocks;
    metatileTilesEntry    += index;
    screenTile             = screenMap + (screenRowOffset + screenColumnOffset + tileHalf) * 2;
    *(Uint16 *)screenTile  = *metatileTilesEntry;
    metatileTilesEntry     = (Uint16 *)(RamMapBlocks + 4);
    metatileTilesEntry    += index;
    *(Uint16 *)(screenTile + MAPGRID_SCREEN_ROW_BYTES) = *metatileTilesEntry;
}

// Draws the metatile tiles of a column of 11 of a layer's metatiles, one tile wide, into its BG map
// from tile (tileX, tileY), as The Broken Seal's function of the same name; tileX's low bit picks
// the metatile tiles' left or right half.
void fdMapGridRenderMetatileTilesColumn(Uint32 layer, Sint32 tileX, Sint32 tileY)
{
    Uint32    *metatiles       = (Uint32 *)RamMapMetatileBuffer;
    MAP_STATE *map             = RamHeapSlots->mapGrid;
    MAP_LAYER *window          = &map->layers[layer];
    Uint8     *screenMap       = (Uint8 *)MAPGRID_SCREEN_MAPS + layer * MAPGRID_LAYER_SCREEN_BYTES;
    Uint32     maskY           = window->maskY;
    Uint32     originY         = window->originY;
    Uint32     sourceRow       = ((tileY / 2) & (MAPGRID_SIZE - 1)) * MAPGRID_SIZE;
    Uint32     screenRowOffset = (tileY & MAPGRID_SCREEN_TILE_MASK) * BG_SCREEN_WIDTH;
    Uint32     srcColumn;
    Uint32     screenColumnOffset;
    Uint32     maskX;
    Uint32     originX;
    Uint32     tileHalf;
    Uint32     i;

    if (maskY != MAPGRID_ROW_MASK)
    {
        sourceRow = (sourceRow - originY) & maskY;
        metatiles = (Uint32 *)RamMapMetatileBuffer + originY;
    }
    maskX               = window->maskX;
    originX             = window->originX;
    srcColumn           = (tileX / 2) & (MAPGRID_SIZE - 1);
    screenColumnOffset  = tileX & MAPGRID_SCREEN_TILE_MASK;
    srcColumn          &= maskX;
    if (maskX != MAPGRID_SIZE - 1)
    {
        srcColumn  = (srcColumn - originX) & maskX;
        metatiles += originX;
    }
    tileHalf = tileX & 1;
    for (i = 0; i <= DISPLAY_HEIGHT / MAPGRID_METATILE_PIXELS; i++)
    {
        fdMapGridCopyMetatileTilesHalfColumn(metatiles + sourceRow + srcColumn,
                                             screenMap,
                                             screenRowOffset,
                                             screenColumnOffset,
                                             tileHalf);
        sourceRow       = (sourceRow + MAPGRID_SIZE) & maskY;
        screenRowOffset = (screenRowOffset + 2 * BG_SCREEN_WIDTH) & MAPGRID_SCREEN_ROW_MASK;
    }
}

// Each tick on a layered map: centres the view on the point the map follows (origin), clamped to
// the map's bounds and shaken by any decaying screen shake; then scrolls each of the three layers
// by its parallax scale and automatic scroll (wrapping at its period), draws the metatile tiles
// column or row that scrolls into view, and sets its BG scroll.
void fdMapGridUpdateLayerScroll(void)
{
    MAP_STATE *map;
    MAP_LAYER *layer;
    Sint32    *origin;
    Sint32     x, y;
    Sint32     minX, minY, maxX, maxY;
    Sint32     baseX, baseY;
    Uint32     layerIndex;

#if GS_EXPANDED
    // A joined place in a Free Roam file: its window moves before the layers scroll (field/seam.h).
    fdSeamWindowUpdate();
#endif
    map    = RamHeapSlots->mapGrid;
    origin = map->origin;
    layer  = map->layers;
    if (origin == 0)
        return;
    baseX = *origin++ - FIELD_VIEW_FOCUS_X;
    {
        Sint32 height = *origin++;

        baseY         = *origin - height - FIELD_VIEW_FOCUS_Y;
    }
    minX = map->minX + map->shakeX;
    maxX = map->maxX - map->shakeX - FIELD_VIEW_WIDTH;
    minY = map->minZ + map->shakeY;
    maxY = map->maxZ - map->shakeY - FIELD_VIEW_HEIGHT;
    if (minX > maxX)
        maxX = minX;
    if (minY > maxY)
        maxY = minY;
    if (baseX < minX)
        baseX = minX;
    if (baseX > maxX)
        baseX = maxX;
    if (baseY < minY)
        baseY = minY;
    if (baseY > maxY)
        baseY = maxY;
    if (map->shakeX != 0)
    {
        Sint32 shakeRoll  = syRandom();

        shakeRoll        -= syRandom();
        baseX            += syMulFX(map->shakeX, shakeRoll);
        map->shakeX       = syMulFX(map->shakeX, map->shakeDecay);
    }
    if (map->shakeY != 0)
    {
        Sint32 shakeRoll  = syRandom();

        shakeRoll        -= syRandom();
        baseY            += syMulFX(map->shakeY, shakeRoll);
        map->shakeY       = syMulFX(map->shakeY, map->shakeDecay);
    }
    // The view scrolls up or down at most 16 pixels a tick.
    {
        Sint32 step = map->view[1] - baseY;

        if (step > toFIXED(16))
        {
            baseY = map->view[1] - toFIXED(16);
            step  = map->view[1] - baseY;
        }
        if (step < -toFIXED(16))
            baseY = map->view[1] + toFIXED(16);
    }
#if GS_EXPANDED
    // A joined place: the scroll below draws one new column of tiles and one new row of cells a
    // tick, so a view that has moved further across than a tile (a script's camera, a camera box
    // that ended) would leave columns undrawn. The screen is drawn whole there instead.
    if ((Uint32)(baseX - map->view[0] + toFIXED(8) - 1) >= (Uint32)toFIXED(16) - 1 && fdSeamCurrent() != NULL)
        fdMapGridSetCameraCenter(baseX + FIELD_VIEW_FOCUS_X, baseY + FIELD_VIEW_FOCUS_Y);
#endif
    map->view[0] = baseX;
    map->view[1] = baseY;
    for (layerIndex = 0; layerIndex <= 2; layerIndex++, layer++)
    {
        baseX = syMulFX(map->view[0], layer->scaleX);
        baseY = syMulFX(map->view[1], layer->scaleY);
        if (layer->speedX != 0)
        {
            layer->phaseX += layer->speedX;
            baseX         += layer->phaseX;
        }
        if (layer->speedY != 0)
        {
            layer->phaseY += layer->speedY;
            baseY         += layer->phaseY;
        }
        baseX += layer->offsetX;
        baseY += layer->offsetY;
        x      = MAPGRID_TILE(baseX);
        y      = MAPGRID_TILE(baseY);
        if ((layer->x ^ baseX) & toFIXED(8))
        {
            if (layer->x < baseX)
                fdMapGridRenderMetatileTilesColumn(layerIndex, x + DISPLAY_WIDTH / 8, y);
            else
                fdMapGridRenderMetatileTilesColumn(layerIndex, x, y);
        }
        if ((layer->y ^ baseY) & toFIXED(16))
        {
            if (layer->y < baseY)
                fdMapGridRenderMetatileTilesRow(layerIndex, x, y + DISPLAY_HEIGHT / 8);
            else
                fdMapGridRenderMetatileTilesRow(layerIndex, x, y);
        }
        layer->x                       = baseX;
        layer->y                       = baseY;
        // Layer 0 is BG3, layer 2 BG1.
        BgScrollWork[3 - layerIndex].x = FIXEDtoINT(baseX);
        BgScrollWork[3 - layerIndex].y = FIXEDtoINT(baseY);
    }
}

// Copies a metatile's 2 by 2 picture tiles into the screen map at the row and column offsets.
static __inline__ void fdMapGridCopyMetatileTilesToScreen(Uint32 *metatile,
                                                          Uint8  *screenMap,
                                                          Uint32  screenRowOffset,
                                                          Uint32  screenColumnOffset)
{
    Uint32 *metatileTilesRows;
    Uint8  *screenTile;
    Uint32  index = (*metatile << MAPGRID_DRAWN_PICTURE_SHIFT) >> (MAPGRID_DRAWN_PICTURE_SHIFT - 1);

    metatileTilesRows      = (Uint32 *)RamMapBlocks;
    metatileTilesRows     += index;
    screenTile             = screenMap + screenRowOffset * 2 + screenColumnOffset * 2;
    *(Uint32 *)screenTile  = *metatileTilesRows;
    metatileTilesRows      = (Uint32 *)(RamMapBlocks + 4);
    metatileTilesRows     += index;
    *(Uint32 *)(screenTile + MAPGRID_SCREEN_ROW_BYTES) = *metatileTilesRows;
}

// Centres the view on (x, y) in 16.16 pixels, clamped to the map's bounds, and redraws every
// enabled layer's BG map around it.
void fdMapGridSetCameraCenter(FIXED x, FIXED y)
{
    Uint32     layerIndex;
    Uint8     *screenMap;
    Uint32    *metatiles;
    MAP_STATE *map   = RamHeapSlots->mapGrid;
    MAP_LAYER *layer = map->layers;
    Uint32     originX;

    x -= FIELD_VIEW_FOCUS_X;
    y -= FIELD_VIEW_FOCUS_Y;
    if (x < map->minX)
        x = map->minX;
    if (x > map->maxX - FIELD_VIEW_WIDTH)
        x = map->maxX - FIELD_VIEW_WIDTH;
    if (y < map->minZ)
        y = map->minZ;
    if (y > map->maxZ - FIELD_VIEW_HEIGHT)
        y = map->maxZ - FIELD_VIEW_HEIGHT;
    map->view[0] = x;
    map->view[1] = y;
    for (layerIndex = 0; layerIndex <= 2; layerIndex++)
    {
        if (map->enabled[layerIndex] != 0)
        {
            Uint32 maskX, maskY, originY;
            Uint32 srcRow, srcColumn, screenRowOffset, screenColumnOffset, metatileTilesRow,
                metatileTilesColumn;

            x = syMulFX(map->view[0], layer->scaleX);
            y = syMulFX(map->view[1], layer->scaleY);
            if (layer->speedX)
            {
                layer->phaseX += layer->speedX;
                x             += layer->phaseX;
            }
            if (layer->speedY)
            {
                layer->phaseY += layer->speedY;
                y             += layer->phaseY;
            }
            x         += layer->offsetX;
            y         += layer->offsetY;
            x         /= toFIXED(8);
            y         /= toFIXED(8);
            screenMap  = (Uint8 *)MAPGRID_SCREEN_MAPS + layerIndex * MAPGRID_LAYER_SCREEN_BYTES;
            maskY      = layer->maskY;
            maskX      = layer->maskX;
            originY    = layer->originY;
            originX    = layer->originX;
            metatiles  = (Uint32 *)RamMapMetatileBuffer;
            if (maskX != MAPGRID_SIZE - 1)
                metatiles = (Uint32 *)RamMapMetatileBuffer + originX;
            if (maskY != MAPGRID_ROW_MASK)
                metatiles += originY;
            srcRow          = ((y / 2) & (MAPGRID_SIZE - 1)) * MAPGRID_SIZE;
            screenRowOffset = (y & MAPGRID_SCREEN_TILE_MASK) * BG_SCREEN_WIDTH;
            if (maskY != MAPGRID_ROW_MASK)
                srcRow = (srcRow - originY) & maskY;
            for (metatileTilesRow = 0; metatileTilesRow <= DISPLAY_HEIGHT / MAPGRID_METATILE_PIXELS;
                 metatileTilesRow++)
            {
                srcColumn          = (x / 2) & (MAPGRID_SIZE - 1);
                screenColumnOffset = x & MAPGRID_SCREEN_TILE_MASK;
                if (maskX != MAPGRID_SIZE - 1)
                    srcColumn = (srcColumn - originX) & maskX;
                for (metatileTilesColumn = 0; metatileTilesColumn < MAPGRID_SCREEN_METATILES;
                     metatileTilesColumn++)
                {
                    fdMapGridCopyMetatileTilesToScreen(metatiles + srcRow + srcColumn,
                                                       screenMap,
                                                       screenRowOffset,
                                                       screenColumnOffset);
                    srcColumn          = (srcColumn + 1) & maskX;
                    screenColumnOffset = (screenColumnOffset + 2) & MAPGRID_SCREEN_TILE_MASK;
                }
                srcRow          = (srcRow + MAPGRID_SIZE) & maskY;
                screenRowOffset = (screenRowOffset + 2 * BG_SCREEN_WIDTH) & MAPGRID_SCREEN_ROW_MASK;
            }
            layer++;
        }
    }
}

// Copies the metatile tiles numbers of a rectangle of metatiles from (srcX, srcY) to (destX,
// destY), width by height metatiles, keeping each destination's attributes, and redraws the copied
// metatiles that are on screen.
void fdMapGridCopyMetatileTilesIndicesRect(
    Sint32 srcX, Sint32 srcY, Uint32 destX, Uint32 destY, Uint32 width, Uint32 height)
{
    Uint32            *src   = (Uint32 *)RamMapMetatileBuffer + (srcY * MAPGRID_SIZE + srcX);
    Uint32            *dest  = (Uint32 *)RamMapMetatileBuffer + (destY * MAPGRID_SIZE + destX);
    MAP_LAYER         *layer = ((MAP_STATE *)RamHeapSlots->mapGrid)->layers;
    MAP_GRID_TILE_POS  tile[3];
    Sint32             i;
    MAP_GRID_TILE_POS *pos = tile;
    Uint32             y;
    Uint32             x;

    // The three layers' visible areas: their scroll positions in metatiles.
    for (i = 0; i < 3; i++)
    {
        pos->x = FIELD_METATILE(layer->x);
        pos->y = FIELD_METATILE(layer->y);
        pos++;
        layer++;
    }
    for (y = destY; y < destY + height; y++)
    {
        for (x = destX; x < destX + width; x++)
        {
            Uint32 value    = *src++;
            Uint32 metatile = value & MAPGRID_METATILE_TILES_ID_MASK;
            Uint32 column, row, mapMetatile, offset, bytes;

            *dest  = (*dest & MAPGRID_ATTRIBUTE_MASK) | metatile;
            column = x & (MAPGRID_SCREEN_METATILES - 1);
            dest++;
            i            = 0;
            row          = y & (MAPGRID_SCREEN_METATILES - 1);
            pos          = tile;
            // offset is the metatile's place in a 32x32 BG map: 128 bytes a metatile row, 4 a
            // metatile.
            mapMetatile  = row << 5;
            mapMetatile += column;
            offset       = mapMetatile * 4;
            // The first layer whose visible area (16x12 metatiles) holds the metatile has the
            // metatile tiles written to its BG map too, and only that one (a map lays its layers
            // out in different parts of the grid); the layers' BG maps follow each other, 2,048
            // bytes apart, from screen block 5.
            for (; i < 3; i++)
            {
                if (pos->x <= (Sint32)x && pos->x + MAPGRID_VISIBLE_WIDTH > (Sint32)x
                    && pos->y <= (Sint32)y && pos->y + MAPGRID_VISIBLE_HEIGHT > (Sint32)y)
                {
                    Uint32 screenAddr, metatileTilesAddr;
                    Uint8 *screenTile, *metatileTilesRows;

                    // The metatile's tiles (8 bytes): its top two, and its bottom two 64 bytes
                    // further on.
                    screenAddr             = (Uint32)MAPGRID_SCREEN_MAPS;
                    screenTile             = (Uint8 *)screenAddr;
                    screenTile            += offset;
                    bytes                  = metatile * 8;
                    metatileTilesAddr      = (Uint32)RamMapBlocks;
                    metatileTilesRows      = (Uint8 *)metatileTilesAddr;
                    metatileTilesRows     += bytes;
                    *(Uint32 *)screenTile  = *(Uint32 *)metatileTilesRows;

                    metatileTilesAddr      = (Uint32)RamMapBlocks + 4;
                    metatileTilesRows      = (Uint8 *)metatileTilesAddr;
                    metatileTilesRows     += bytes;
                    screenAddr             = (Uint32)MAPGRID_SCREEN_MAPS + MAPGRID_SCREEN_ROW_BYTES;
                    screenTile             = (Uint8 *)screenAddr;
                    screenTile            += offset;
                    *(Uint32 *)screenTile  = *(Uint32 *)metatileTilesRows;
                    break;
                }
                // bytes, reused for the step to the next layer's BG map.
                bytes   = MAPGRID_LAYER_SCREEN_BYTES;
                offset += bytes;
                pos++;
            }
        }
        src  += MAPGRID_SIZE - width;
        dest += MAPGRID_SIZE - width;
    }
}

// Plays a map edit, a list of MAP_EDIT_STEP ended by MAP_EDIT_STEPS_END: copies each step's
// rectangle of metatile tiles numbers to (destX, destY) and waits its delay in ticks.
void fdMapGridPlayMapEdit(const Uint16 *steps, Sint32 destX, Uint32 destY)
{
    while (*steps != MAP_EDIT_STEPS_END)
    {
        Uint16 srcX   = *steps++;
        Sint32 srcY   = (Sint16)*steps++;
        Sint32 width  = (Sint16)*steps++;
        Sint32 height = (Sint16)*steps++;
        Sint32 delay  = (Sint16)*steps++;

        fdMapGridCopyMetatileTilesIndicesRect(
            srcX, (Uint16)srcY, destX, destY, (Uint16)width, (Uint16)height);
        sySynch((Uint16)delay);
    }
}

// Copying rectangles of metatiles from one place of the map to another.

// Copies a rectangle of width by height metatiles from (srcX, srcY) to (destX, destY), their
// pictures and their attributes both.
void fdMapCopyMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    fdMapGridCopyMetatileTilesIndicesRect(srcX, srcY, destX, destY, width, height);
    fdMapCopyMetatileAttributeRect(srcX, srcY, width, height, destX, destY);
}

// Copies the attributes and shapes of a rectangle of metatiles from (srcX, srcY) to (destX, destY),
// width by height metatiles, keeping each destination's picture.
void fdMapCopyMetatileAttributeRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    Uint32 *metatiles     = (Uint32 *)RamMapMetatileBuffer;
    Sint32  dest          = destY * MAPGRID_SIZE + destX;
    Uint8  *destShapes    = MapShapeGrid + dest;
    Sint32  src           = srcY * MAPGRID_SIZE + srcX;
    Uint8  *srcShapes     = MapShapeGrid + src;
    Uint32 *destMetatiles = metatiles + dest;
    Uint16  row;
    Uint16  column;

    metatiles += src;
    for (row = 0; row < height; row++)
    {
        Uint32 *destMetatile = destMetatiles + row * MAPGRID_SIZE;
        Uint32 *srcMetatile  = metatiles + row * MAPGRID_SIZE;
        Uint8  *destShape    = destShapes + row * MAPGRID_SIZE;
        Uint8  *srcShape     = srcShapes + row * MAPGRID_SIZE;

        for (column = 0; column < width; column++)
        {
            *destMetatile = (*destMetatile & MAPGRID_METATILE_TILES_ID_MASK)
                          | (*srcMetatile++ & MAPGRID_ATTRIBUTE_MASK);
            destMetatile++;
            *destShape = *srcShape;
            destShape++;
            srcShape++;
        }
    }
}

// Copies the drawn metatile tiles numbers (MAPGRID_DRAWN_PICTURE_MASK) of a rectangle of metatiles
// from (srcX, srcY) to (destX, destY), width by height metatiles, keeping each destination's bits
// above them, and redraws the copied metatiles that are on screen.
// The loop of fdMapGridCopyMetatileTilesIndicesRect with the narrower mask, and the size before the
// destination; the game keeps both routines.
void fdMapGridCopyDrawnPicturesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    Sint32             y;
    Uint32            *src   = (Uint32 *)MapGridMetatileBuffer + (srcY * MAPGRID_SIZE + srcX);
    Uint32            *dest  = &((Uint32 *)MapGridMetatileBuffer)[destY * MAPGRID_SIZE + destX];
    MAP_LAYER         *layer = ((MAP_STATE *)RamHeapSlots->mapGrid)->layers;
    MAP_GRID_TILE_POS  views[3];
    Sint32             i;
    MAP_GRID_TILE_POS *view = views;
    Sint32             x;

    for (i = 0; i < 3; i++)
    {
        view->x = FIELD_METATILE(layer->x);
        view->y = FIELD_METATILE(layer->y);
        view++;
        layer++;
    }
    for (y = destY; y < destY + height; y++)
    {
        {
            for (x = destX; x < destX + width; x++)
            {
                Uint32 metatile = *src++;
                Uint32 metatileTilesId;
                Uint32 offset;
                Uint32 row;
                Uint32 mapMetatile;
                Uint32 column;
                Uint32 bytes;
                Uint32 merged;

                metatileTilesId  = metatile & MAPGRID_METATILE_TILES_ID_MASK;
                // The metatile takes the source's drawn metatile tiles number and keeps its own
                // bits above.
                merged           = metatile & MAPGRID_DRAWN_PICTURE_MASK;
                merged          |= *dest & ~MAPGRID_DRAWN_PICTURE_MASK;
                *dest            = merged;
                dest++;
                view         = views;
                column       = x & (MAPGRID_SCREEN_METATILES - 1);
                i            = 0;
                row          = y & (MAPGRID_SCREEN_METATILES - 1);
                mapMetatile  = row << 5;
                mapMetatile += column;
                offset       = mapMetatile * 4;
                for (; i < 3; i += 1)
                {
                    if (view->x <= x && view->x + MAPGRID_VISIBLE_WIDTH > x && view->y <= y
                        && view->y + MAPGRID_VISIBLE_HEIGHT > y)
                    {
                        Uint32 screenAddr, metatileTilesAddr;
                        Uint8 *screenTile, *metatileTilesRows;

                        screenAddr             = (Uint32)MAPGRID_SCREEN_MAPS;
                        screenTile             = (Uint8 *)screenAddr;
                        screenTile            += offset;
                        bytes                  = metatileTilesId * 8;
                        metatileTilesAddr      = (Uint32)RamMapBlocks;
                        metatileTilesRows      = (Uint8 *)metatileTilesAddr;
                        metatileTilesRows     += bytes;
                        *(Uint32 *)screenTile  = *(Uint32 *)metatileTilesRows;

                        metatileTilesAddr      = (Uint32)RamMapBlocks + 4;
                        metatileTilesRows      = (Uint8 *)metatileTilesAddr;
                        metatileTilesRows     += bytes;
                        screenAddr  = (Uint32)MAPGRID_SCREEN_MAPS + MAPGRID_SCREEN_ROW_BYTES;
                        screenTile  = (Uint8 *)screenAddr;
                        screenTile += offset;
                        *(Uint32 *)screenTile = *(Uint32 *)metatileTilesRows;
                        break;
                    }
                    // bytes, reused for the step to the next layer's BG map.
                    bytes   = MAPGRID_LAYER_SCREEN_BYTES;
                    offset += bytes;
                    view++;
                }
            }
            src  += MAPGRID_SIZE - width;
            dest += MAPGRID_SIZE - width;
        }
    }
}

// Copies a rectangle of map metatiles as they are, with their shape grid bytes, from (srcX, srcY)
// to (destX, destY), width by height metatiles.
void fdMapCopyRawMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY)
{
    Uint32 *metatiles     = (Uint32 *)RamMapMetatileBuffer;
    Sint32  dest          = (destY * MAPGRID_SIZE) + destX;
    Uint8  *destShapes    = MapShapeGrid + dest;
    Sint32  src           = (srcY * MAPGRID_SIZE) + srcX;
    Uint8  *srcShapes     = MapShapeGrid + src;
    Uint32 *destMetatiles = metatiles + dest;
    Uint16  row;
    Uint16  column;

    metatiles += src;
    for (row = 0; row < height; row++)
    {
        Uint32 *destMetatile = destMetatiles + row * MAPGRID_SIZE;
        Uint32 *srcMetatile  = metatiles + row * MAPGRID_SIZE;
        Uint8  *destShape    = destShapes + row * MAPGRID_SIZE;
        Uint8  *srcShape     = srcShapes + row * MAPGRID_SIZE;

        for (column = 0; column < width; column++)
        {
            *destMetatile++ = *srcMetatile++;
            *destShape++    = *srcShape++;
        }
    }
}

// Sets which of BG1-BG3 the map shows (bits 9-11 of its display flags, as in REG_DISPCNT) from
// layerFlags, keeping its other flags.
void fdMapGridSetShownLayers(Uint32 layerFlags)
{
    MAP_STATE *state   = RamHeapSlots->mapGrid;
    Uint32     shown   = layerFlags & (DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
    Uint32     dispcnt = state->dispcnt;

    dispcnt = (dispcnt & (Uint16)~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON)) | shown;
    state->dispcnt = dispcnt;
}

// A map edit's flag word: the flag in its low 12 bits, and a bit that makes it copy the metatiles'
// attributes rather than their pictures.
#define MAP_EDIT_FLAG_MASK  0xfff
#define MAP_EDIT_ATTRIBUTES 0x1000
// The flag word of all ones that ends a map's edits, the one that one more wraps to 0.
#define MAP_EDITS_END       0xffff
// The bytes after an edit's flag word: source x and y, destination x and y, width and height.
#define MAP_EDIT_RECT_BYTES 6

// Plays every edit of the map whose flag is set, as fdMapApplyFlagEdits does, MAP_EDIT_ATTRIBUTES
// in an edit's flag word choosing attributes over pictures: the map as the story has left it, as
// the player enters.
void fdMapApplySetFlagEdits(void)
{
    Uint8 *cursor = MapSceneEditsOffset;
    Uint32 entry;
    Sint32 srcX, srcY, destX, destY, width, height;

    cursor = MapScene + (Uint16)fdMapReadEditU16(&cursor);
    for (;;)
    {
        entry = (Uint16)fdMapReadEditU16(&cursor);
        if (((entry + 1) & MAP_EDITS_END) == 0)
            return;
        if (syGameFlagGet(entry & MAP_EDIT_FLAG_MASK) != 0)
        {
            srcX   = *cursor++;
            srcY   = *cursor++;
            destX  = *cursor++;
            destY  = *cursor++;
            width  = *cursor++;
            height = *cursor++;
            if (entry & MAP_EDIT_ATTRIBUTES)
                fdMapCopyMetatileAttributeRect(srcX, srcY, width, height, destX, destY);
            else
                fdMapGridCopyMetatileTilesIndicesRect(srcX, srcY, destX, destY, width, height);
        }
        else
        {
            cursor += MAP_EDIT_RECT_BYTES;
        }
    }
}

// Reads the little-endian halfword at *cursor, which may be unaligned, and moves the cursor past
// it.
Uint32 fdMapReadEditU16(Uint8 **cursor)
{
    Uint32 low  = *(*cursor)++;
    Uint32 high = *(*cursor)++;

    return low | (high << 8);
}

// Sets flag (its low 12 bits) and plays its map edits on the metatiles' pictures.
void fdMapSetFlagAndApplyEdits(Sint32 flag)
{
    flag &= MAP_EDIT_FLAG_MASK;
    syGameFlagSet(flag);
    fdMapApplyFlagEdits(flag, 0);
}

// Sets flag (its low 12 bits) and plays its map edits on the metatiles' attributes.
void fdMapSetFlagAndApplyAttributeEdits(Sint32 flag)
{
    flag &= MAP_EDIT_FLAG_MASK;
    syGameFlagSet(flag);
    fdMapApplyFlagEdits(flag, 1);
}

// Plays the map's edits for flag: each copies a rectangle of metatiles (their pictures, or with
// attributes their attributes and shapes) from one place of the map to another. The map's extra
// data lists the edits, each a flag then source x and y, destination x and y, width and height in
// bytes, ended by a flag halfword of all ones.
void fdMapApplyFlagEdits(Sint32 flag, Sint32 attributes)
{
    Uint8 *cursor = MapSceneEditsOffset;
    Uint32 entry;
    Sint32 srcX, srcY, destX, destY, width, height;

    cursor = MapScene + (Uint16)fdMapReadEditU16(&cursor);
    for (;;)
    {
        entry = (Uint16)fdMapReadEditU16(&cursor);
        if (((entry + 1) & MAP_EDITS_END) == 0)
            return;
        if ((entry & MAP_EDIT_FLAG_MASK) == flag)
        {
            srcX   = *cursor++;
            srcY   = *cursor++;
            destX  = *cursor++;
            destY  = *cursor++;
            width  = *cursor++;
            height = *cursor++;
            if (attributes != 0)
                fdMapCopyMetatileAttributeRect(srcX, srcY, width, height, destX, destY);
            else
                fdMapGridCopyMetatileTilesIndicesRect(srcX, srcY, destX, destY, width, height);
        }
        else
        {
            cursor += MAP_EDIT_RECT_BYTES;
        }
    }
}

// Reads map's camera bounds from its header, in 8-pixel tiles: bounds[0] its left, bounds[1] its
// right, bounds[2] its top and bounds[3] its bottom, a right or bottom of 0 standing for the map's
// whole MAPGRID_TILES.
void fdMapGetCameraBounds(Sint32 map, Sint32 *bounds)
{
    MAP_HEADER *header;

    header    = MAPGRID_RESOURCE((MapsWork + map)->header);
    bounds[0] = header->cameraBounds[0];
    if (header->cameraBounds[2] == 0)
        bounds[1] = MAPGRID_TILES;
    else
        bounds[1] = header->cameraBounds[2];
    bounds[2] = header->cameraBounds[1];
    if (header->cameraBounds[3] == 0)
        bounds[3] = MAPGRID_TILES;
    else
        bounds[3] = header->cameraBounds[3];
}

// Decodes the current map's metatiles into the map metatile buffer and converts them, then decodes
// its metatile shapes into MapShapeGrid.
void fdMapLoadMetatilesAndShapes(void)
{
    Uint8      *src;
    MAP_HEADER *header =
        MAPGRID_RESOURCE(((const MAP_RESOURCES *)MapsWork)[MainRoutineStateWork.mapId].header);

    src = (Uint8 *)header + header->metatiles;
    syDecompressTaggedLZ(src, RamMapMetatileBuffer);
    fdTileMapConvertBuffer();
    src = (Uint8 *)header + header->shapes;
    syDecompressTaggedLZ(src, MapShapeGrid);
}

#if GS_EXPANDED
#include "book1/world.h"
#include "book1/free_roam.h"
#include "book1/map_edits.h"
// A cell of The Broken Seal's World Map that carries a place code (tools/gs-packs/world_places.py).
typedef struct BOOK1_WORLD_PLACE
{
    Uint8 column;
    Uint8 row;
    Uint8 code;
} BOOK1_WORLD_PLACE;

// The bridge south of Vault: its cell of the upper layer, and The Broken Seal's flag for the
// Manticore beaten, after which it is whole again (FLAG_LAMAKAN_MANTICORE_BEATEN).
#define BOOK1_VAULT_BRIDGE_COLUMN  176
#define BOOK1_VAULT_BRIDGE_ROW     56
// The broken bridge among The Lost Age's metatiles: the one with the four tiles of The Broken
// Seal's (its 0x10fa), which The Lost Age's own map never shows.
#define BOOK1_VAULT_BRIDGE_BROKEN  0xee
#define BOOK1_VAULT_BRIDGE_IS_DOWN (!syGameFlagGet(0x90a))

// The six tiles around Imil as the green lands see them, snow drawn white (tools/gs-packs/
// snow_view.py): The Lost Age's map has them only as the snowfield's graphics set shows them.
#include "../book1/world_snow_view.inc"

// Whole tiles of The Broken Seal's world that the pack shows in place of The Lost Age's
// (tools/gs-packs/world_tiles.py): Crossbone Isle and the sea round it, where The Lost Age has
// Kalt Island and an icy sea of the snowfield's regions.
typedef struct BOOK1_WORLD_TILE
{
    Uint8  column;
    Uint8  row;
    Uint32 cells[2][256]; // by layer
} BOOK1_WORLD_TILE;

static const BOOK1_WORLD_TILE Book1WorldTiles[] = {
#include "../book1/world_tiles.inc"
};

// The Free Roam pack's cells west of Vale: the mountain gone, a road through the gap and trees
// (tools/gs-packs/free_roam_world.py).
#include "../book1/free_roam_world.inc"

// Adds the metatiles those tiles need after The Lost Age's last, in the metatile buffer just
// filled (it has room for some 1,300 more).
void fdBook1WorldAddSnowViewMetatiles(void)
{
    Uint32 i;

    if (!BOOK1_ON_BOOK2_WORLD && !FREE_ROAM_ON_BOOK2_WORLD)
        return;
    for (i = 0; i < sizeof(Book1SnowViewAdded); i++)
        RamMapMetatileBuffer[BOOK1_SNOW_VIEW_FIRST_ADDED * 4 + i] =
            ((const Uint8 *)Book1SnowViewAdded)[i];
    for (i = 0; i < sizeof(FreeRoamWorldAdded); i++)
        RamMapMetatileBuffer[FREE_ROAM_WORLD_FIRST_ADDED * 4 + i] =
            ((const Uint8 *)FreeRoamWorldAdded)[i];
    fdMapEditsInstall();
}

// The map's edits made in the game (book1/map_edits.h). Each has a metatile of its own after the
// last of those above, as many as the metatile buffer still has room for: it ends at the decode
// buffer, 12,288 metatiles in, and an edit past its end is not shown.
#define MAP_EDITS_FIRST_METATILE (FREE_ROAM_WORLD_FIRST_ADDED + ARRAY_COUNT(FreeRoamWorldAdded))
#define MAP_EDITS_METATILE_ROOM  ((0x0201c000 - 0x02010000) / 4 - MAP_EDITS_FIRST_METATILE)

Sint32 fdMapEditsFirstMetatile(void)
{
    return MAP_EDITS_FIRST_METATILE;
}

// How many of the edits are shown: none but in a Free Roam file on The Lost Age's World Map.
static Uint32 fdMapEditsShown(void)
{
    Uint32 count;

    if (!FREE_ROAM_ON_BOOK2_WORLD)
        return 0;
    count = FreeRoamMapEdits.count;
    if (count > MAP_EDITS_METATILE_ROOM)
        count = MAP_EDITS_METATILE_ROOM;
    return count;
}

// Writes each edit's four small tiles into its metatile, in the metatile buffer just filled.
void fdMapEditsInstall(void)
{
    Uint32 count = fdMapEditsShown();
    Uint32 i;

    for (i = 0; i < count; i++)
        *(Uint32 *)(RamMapMetatileBuffer + (MAP_EDITS_FIRST_METATILE + i) * 4) =
            *(const Uint32 *)FreeRoamMapEdits.edits[i].tiles;
}

// Lays the edits of one tile of one layer over its cells, just decoded: each edited cell takes
// its edit's metatile and keeps the rest of its word. The tile is The Lost Age's own column and
// row. The list is gone through in order, so of two edits of a cell the later shows; a
// checkpoint's entry (column 0xFFFF) is in no tile.
static void fdMapEditsApply(Uint16 *cells, Uint32 layer, Uint32 column, Uint32 row)
{
    const WORLD_EDIT *edit  = FreeRoamMapEdits.edits;
    Uint32          count = fdMapEditsShown();
    Uint32          i;

    row |= layer << 11;
    for (i = 0; i < count; i++, edit++)
    {
        if ((Uint32)(edit->column >> 4) == column && (Uint32)(edit->row >> 4) == row)
            cells[((edit->row & 15) * 16 + (edit->column & 15)) * 2] = MAP_EDITS_FIRST_METATILE + i;
    }
}

// The local maps' edits (book1/map_edits.h). One is a rectangle of the map's cells copied to
// another place of the same map, in every layer its mode names: a cell's column and row are
// counted from each layer's own start in the grid, as the map's header gives it. A rectangle may
// lie over its own copy; the copy is then made as if from a spare one. A layer that starts where
// an earlier one does is the same cells, and is copied once. tools/gs-maps/save_edits.py copies
// the same way.
#if GS_BIGSAVE
// The editor build (book1/map_edits.h, LOCAL_PICTURES): a cell takes a picture without the whole
// table being gone through. A cell whose picture was made for it since the loader or the editor
// last began has that picture changed where it is; any other takes one of the last few pictures
// made, if one is the same, or a new one after the table's last. With no room, or on a map whose
// table has no room for the notes, the cell is left.
static void fdLocalPictureSet(Uint32 *cell, Uint32 top, Uint32 bottom)
{
    LOCAL_PICTURES *notes = LOCAL_PICTURES_AT;
    Uint32         *table = (Uint32 *)RamMapBlocks;
    Uint32          index = *cell & MAPGRID_METATILE_TILES_ID_MASK;
    Uint32          i;

    if (!LOCAL_PICTURES_KNOWN(RamHeapSlots->mapGrid) || (top & bottom) == 0xffffffff
        || (table[index * 2] == top && table[index * 2 + 1] == bottom))
        return;
    if (index >= notes->fresh && index < notes->next)
    {
        table[index * 2]     = top;
        table[index * 2 + 1] = bottom;
        return;
    }
    {
        const Uint32 *look = table + notes->next * 2;
        const Uint32 *end  = table + notes->own * 2;

        if (notes->next - notes->own > LOCAL_PICTURES_LOOK)
            end = look - LOCAL_PICTURES_LOOK * 2;
        while (look != end)
        {
            look -= 2;
            if (look[0] == top && look[1] == bottom)
            {
                i = (look - table) / 2;
                // (Two cells' now: it is changed where it is no more.)
                if (notes->fresh <= i)
                    notes->fresh = i + 1;
                *cell = (*cell & MAPGRID_ATTRIBUTE_MASK) | i;
                return;
            }
        }
    }
    if (notes->next >= LOCAL_PAINT_PICTURES)
        return;
    i                = notes->next++;
    table[i * 2]     = top;
    table[i * 2 + 1] = bottom;
    *cell            = (*cell & MAPGRID_ATTRIBUTE_MASK) | i;
}

// Every picture made so far may be more than one cell's from here on: called before cells are
// copied, and as the loader or the editor begins.
void fdLocalPicturesShared(void)
{
    if (LOCAL_PICTURES_KNOWN(RamHeapSlots->mapGrid))
        LOCAL_PICTURES_AT->fresh = LOCAL_PICTURES_AT->next;
}

// (book1/map_edits.h.) The pictures made that a cell of the grid still has are moved down to
// follow the map's own, in the order they were made, and the cells that have them renumbered;
// the rest of the table is made empty again.
void fdLocalPicturesCollect(void)
{
    LOCAL_PICTURES *notes = LOCAL_PICTURES_AT;
    Uint32         *table = (Uint32 *)RamMapBlocks;
    Uint32         *cells = (Uint32 *)RamMapMetatileBuffer;
    Uint32          own, made, i, next;
    Uint16         *moved;

    if (!LOCAL_PICTURES_KNOWN(RamHeapSlots->mapGrid))
        return;
    own  = notes->own;
    made = notes->next - own;
    if (made == 0)
        return;
    moved = syHeapAllocate(made * sizeof(Uint16));
    if (moved == NULL)
        return;
    for (i = 0; i < made; i++)
        moved[i] = 0;
    for (i = 0; i < MAPGRID_SIZE * MAPGRID_SIZE; i++)
    {
        Uint32 picture = (cells[i] & MAPGRID_METATILE_TILES_ID_MASK) - own;

        if (picture < made)
            moved[picture] = 1;
    }
    for (i = 0, next = own; i < made; i++)
    {
        if (moved[i] != 0)
        {
            table[next * 2]     = table[(own + i) * 2];
            table[next * 2 + 1] = table[(own + i) * 2 + 1];
            moved[i]            = next++;
        }
    }
    if (next != notes->next)
    {
        for (i = 0; i < MAPGRID_SIZE * MAPGRID_SIZE; i++)
        {
            Uint32 picture = (cells[i] & MAPGRID_METATILE_TILES_ID_MASK) - own;

            if (picture < made)
                cells[i] = (cells[i] & MAPGRID_ATTRIBUTE_MASK) | moved[picture];
        }
        for (i = next; i < notes->next; i++)
            table[i * 2] = table[i * 2 + 1] = 0xffffffff;
        notes->next = next;
    }
    notes->fresh = next;
    syHeapRelease(moved);
}

// A joined place's run-time chunks (field/seam.h, "Run-time chunks"). They are here, not with the
// rest of field_seam.c, for the room: the field engine's code has little left.
STATIC_ASSERT(sizeof(SEAM_GROWN) == 40);
STATIC_ASSERT(MAPGRID_FIELD_STATE_SIZE == offsetof(MAP_STATE, layers[3]) + sizeof(SEAM_GROWN));

void fdSeamGrownLoad(const SEAM_MAP *seam)
{
    SEAM_GROWN *grown = SEAM_GROWN_OF(RamHeapSlots->mapGrid);
    Uint8       sides[4];
    Sint32      store = syMapStoreGrown(seam->map, sides);

    grown->left      = -sides[SEAM_SIDE_WEST] * SEAM_CHUNK;
    grown->top       = -sides[SEAM_SIDE_NORTH] * SEAM_CHUNK;
    grown->endColumn = (seam->chunksX + sides[SEAM_SIDE_EAST]) * SEAM_CHUNK;
    grown->endRow    = (seam->chunksY + sides[SEAM_SIDE_SOUTH]) * SEAM_CHUNK;
    grown->right     = sides[SEAM_SIDE_EAST] != 0 ? grown->endColumn : seam->width;
    grown->bottom    = sides[SEAM_SIDE_SOUTH] != 0 ? grown->endRow : seam->height;
    // The editor's place, a joined map's last: the whole place.
    grown->editor        = seam->places[seam->placeCount - 1];
    grown->editor.column = grown->left;
    grown->editor.row    = grown->top;
    grown->editor.width  = grown->right - grown->left;
    grown->editor.height = grown->bottom - grown->top;
    grown->index         = seam - SeamMaps;
    grown->magic         = SEAM_GROWN_MAGIC;
    // The editor's ring (field/seam.h): a row or a column of chunks more on every side the place
    // could still be grown on (syMapStoreGrow's limits), for the window and the camera only.
    if (store && MainRoutineStateWork.next == SCENE_LOCAL_MAP_EDITOR)
    {
        if (seam->chunksY + sides[SEAM_SIDE_NORTH] + sides[SEAM_SIDE_SOUTH] < MAP_STORE_CHUNKS_HIGH)
        {
            if (SeamMapCount == 1)
                grown->top -= SEAM_CHUNK;
            grown->endRow += SEAM_CHUNK;
            grown->bottom  = grown->endRow;
        }
        if (seam->chunksX + sides[SEAM_SIDE_WEST] + sides[SEAM_SIDE_EAST] < MAP_STORE_CHUNKS_WIDE)
        {
            if (SeamMapCount == 1)
                grown->left -= SEAM_CHUNK;
            grown->endColumn += SEAM_CHUNK;
            grown->right      = grown->endColumn;
        }
    }
}

Uint32 fdSeamRomCell(Sint32 layer, Sint32 column, Sint32 row, Uint8 *shape)
{
    const SEAM_GROWN *grown = SEAM_GROWN_OF(RamHeapSlots->mapGrid);
    const SEAM_MAP   *seam  = &SeamMaps[grown->index];
    const Uint32     *blank = SeamBlanks[grown->index];
    Sint32            stride, index;

    column += grown->editor.column;
    row    += grown->editor.row;
    stride  = seam->chunksX * SEAM_CHUNK;
    if ((Uint32)column >= (Uint32)stride || (Uint32)row >= (Uint32)(seam->chunksY * SEAM_CHUNK))
    {
        *shape = blank[3];
        return blank[layer];
    }
    index  = (layer * seam->chunksY * SEAM_CHUNK + row) * stride + column;
    *shape = seam->shapes[index];
    return seam->cells[index];
}

void fdSeamChunksIn(const SEAM_MAP *seam, Sint32 column, Sint32 row, Sint32 to, Sint32 width, Sint32 height)
{
    // Each layer's quarter of the grid (field_seam.c, SeamQuarters).
    static const Uint16 quarters[3] = {0, SEAM_WINDOW * MAPGRID_SIZE, SEAM_WINDOW};
    const Uint32       *blank       = SeamBlanks[seam - SeamMaps];
    Sint32              stride      = seam->chunksX * SEAM_CHUNK;
    Sint32              sheet       = stride * seam->chunksY * SEAM_CHUNK;
    Sint32              c, r, layer, i, j;

    for (r = 0; r < height; r += SEAM_CHUNK)
    {
        for (c = 0; c < width; c += SEAM_CHUNK)
        {
            Sint32 from = (row + r) * stride + column + c;
            Sint32 inRom = (Uint32)(column + c) < (Uint32)stride
                        && (Uint32)(row + r) < (Uint32)(seam->chunksY * SEAM_CHUNK);

            for (layer = 0; layer < 3; layer++)
            {
                Uint32 *dest       = (Uint32 *)RamMapMetatileBuffer + quarters[layer] + to + r * MAPGRID_SIZE + c;
                Uint8  *destShapes = MapShapeGrid + quarters[layer] + to + r * MAPGRID_SIZE + c;

                for (i = 0; i < SEAM_CHUNK; i++)
                {
                    if (inRom)
                    {
                        syWordsCopy(dest, seam->cells + layer * sheet + from + i * stride,
                                    SEAM_CHUNK * sizeof(Uint32));
                        syWordsCopy(destShapes, seam->shapes + layer * sheet + from + i * stride, SEAM_CHUNK);
                    }
                    else
                    {
                        for (j = 0; j < SEAM_CHUNK; j++)
                        {
                            dest[j]       = blank[layer];
                            destShapes[j] = blank[3];
                        }
                    }
                    dest       += MAPGRID_SIZE;
                    destShapes += MAPGRID_SIZE;
                }
            }
        }
    }
}

// As a map is loaded: counts its own pictures and writes the notes, if the table has their room.
static void fdLocalPicturesStart(void)
{
    MAP_STATE    *map   = RamHeapSlots->mapGrid;
    const Uint32 *table = (const Uint32 *)RamMapBlocks;
    Uint32        count;

    for (count = 0; count < LOCAL_PAINT_PICTURES; count++, table += 2)
    {
        if ((table[0] & table[1]) == 0xffffffff)
            break;
    }
    // (The notes lie where picture LOCAL_PAINT_PICTURES would: a table that full keeps it.)
    LOCAL_PICTURES_KNOWN(map) = 0;
    table                     = (const Uint32 *)RamMapBlocks + LOCAL_PAINT_PICTURES * 2;
    if (count < LOCAL_PAINT_PICTURES || (table[0] & table[1]) == 0xffffffff)
    {
        LOCAL_PICTURES_AT->own    = count;
        LOCAL_PICTURES_AT->next   = count;
        LOCAL_PICTURES_AT->fresh  = count;
        LOCAL_PICTURES_AT->unused = 0;
        LOCAL_PICTURES_KNOWN(map) = 1;
    }
}
#endif

// A paint: the cell takes the picture that is its own with one quarter changed, found in the
// map's table or added after its last.
void fdLocalEditPaintCell(const LOCAL_EDIT *edit, Uint32 *cell)
{
    const LOCAL_PAINT *paint = (const LOCAL_PAINT *)edit;
    Uint32            *table = (Uint32 *)RamMapBlocks;
    union
    {
        Uint16 tiles[4];
        Uint32 rows[2];
    } picture;
    Uint32 top, bottom;
    Uint32 i;

    picture.rows[0] = table[(*cell & MAPGRID_METATILE_TILES_ID_MASK) * 2];
    picture.rows[1] = table[(*cell & MAPGRID_METATILE_TILES_ID_MASK) * 2 + 1];
    picture.tiles[LOCAL_PAINT_QUARTER(paint->where)] = paint->tile;
    top                                              = picture.rows[0];
    bottom                                           = picture.rows[1];
#if GS_BIGSAVE
    fdLocalPictureSet(cell, top, bottom);
#else
    for (i = 0; i < LOCAL_PAINT_PICTURES; i++, table += 2)
    {
        if ((table[0] & table[1]) == 0xffffffff)
        {
            table[0] = top;
            table[1] = bottom;
        }
        if (table[0] == top && table[1] == bottom)
        {
            *cell = (*cell & MAPGRID_ATTRIBUTE_MASK) | i;
            return;
        }
    }
#endif
}

// A stamp (book1/map_edits.h): the tiles of a rectangle of quarter cells of one layer, laid on
// another place of the layer. `cells` is the layer's cell (0, 0); sources are read from the cells
// of the rectangle window, all before any is written, and only cells of the rectangle clip are
// written, each taking once the picture that is its own with the stamp's quarters changed.
void fdLocalEditStampCells(const LOCAL_EDIT *edit, Uint32 *cells, const Sint32 *window, const Sint32 *clip)
{
    const LOCAL_STAMP *stamp  = (const LOCAL_STAMP *)edit;
    Sint32             width  = LOCAL_STAMP_WIDTH(stamp->size);
    Sint32             height = LOCAL_STAMP_HEIGHT(stamp->size);
    Sint32             x, z, q;
    Uint16            *taken;

    // Nothing of it in clip: no work.
    if (((stamp->destColumn + width - 1) >> 1) < clip[0] || (stamp->destColumn >> 1) >= clip[0] + clip[2]
        || ((stamp->destRow + height - 1) >> 1) < clip[1] || (stamp->destRow >> 1) >= clip[1] + clip[3])
        return;
    taken = syHeapAllocate(LOCAL_STAMP_SIDE * LOCAL_STAMP_SIDE * sizeof(Uint16));
    if (taken == NULL)
        return;
    for (z = 0; z < height; z++)
    {
        for (x = 0; x < width; x++)
        {
            Sint32 column = stamp->srcColumn + x;
            Sint32 row    = stamp->srcRow + z;
            Uint32 tile   = LOCAL_PAINT_NO_TILE;

            if ((Uint32)((column >> 1) - window[0]) < (Uint32)window[2]
                && (Uint32)((row >> 1) - window[1]) < (Uint32)window[3])
                tile = ((const Uint16 *)RamMapBlocks)[(cells[(row >> 1) * MAPGRID_SIZE + (column >> 1)]
                                                      & MAPGRID_METATILE_TILES_ID_MASK) * 4
                                                     + (row & 1) * 2 + (column & 1)];
            taken[z * LOCAL_STAMP_SIDE + x] = tile;
        }
    }
    for (z = stamp->destRow >> 1; z <= (stamp->destRow + height - 1) >> 1; z++)
    {
        for (x = stamp->destColumn >> 1; x <= (stamp->destColumn + width - 1) >> 1; x++)
        {
            Uint32 *cell  = cells + z * MAPGRID_SIZE + x;
            Uint32 *table = (Uint32 *)RamMapBlocks;
            union
            {
                Uint16 tiles[4];
                Uint32 rows[2];
            } picture;
            Uint32 i;

            if ((Uint32)(x - clip[0]) >= (Uint32)clip[2] || (Uint32)(z - clip[1]) >= (Uint32)clip[3])
                continue;
            picture.rows[0] = table[(*cell & MAPGRID_METATILE_TILES_ID_MASK) * 2];
            picture.rows[1] = table[(*cell & MAPGRID_METATILE_TILES_ID_MASK) * 2 + 1];
            for (q = 0; q < 4; q++)
            {
                Uint32 column = x * 2 + (q & 1) - stamp->destColumn;
                Uint32 row    = z * 2 + (q >> 1) - stamp->destRow;

                if (column < (Uint32)width && row < (Uint32)height
                    && taken[row * LOCAL_STAMP_SIDE + column] != LOCAL_PAINT_NO_TILE)
                    picture.tiles[q] = taken[row * LOCAL_STAMP_SIDE + column];
            }
#if GS_BIGSAVE
            fdLocalPictureSet(cell, picture.rows[0], picture.rows[1]);
#else
            // The picture in the table, or added after its last (with no room, the cell is left).
            for (i = 0; i < LOCAL_PAINT_PICTURES; i++, table += 2)
            {
                if ((table[0] & table[1]) == 0xffffffff)
                {
                    table[0] = picture.rows[0];
                    table[1] = picture.rows[1];
                }
                if (table[0] == picture.rows[0] && table[1] == picture.rows[1])
                {
                    *cell = (*cell & MAPGRID_ATTRIBUTE_MASK) | i;
                    break;
                }
            }
#endif
        }
    }
    syHeapRelease(taken);
}

// A stamp on an ordinary map: the layer's cells from its own start in the grid, to the grid's edge.
void fdLocalEditStamp(const LOCAL_EDIT *edit)
{
    MAP_STATE *map   = RamHeapSlots->mapGrid;
    Uint32     layer = ((const LOCAL_STAMP *)edit)->layer;
    Sint32     window[4];

    if (layer >= 3)
        return;
    window[0] = window[1] = 0;
    window[2] = MAPGRID_SIZE - map->layers[layer].originX;
    window[3] = MAPGRID_SIZE - map->layers[layer].originY / MAPGRID_SIZE;
    fdLocalEditStampCells(edit, (Uint32 *)map->layers[layer].metatiles, window, window);
}

void fdLocalEditCopy(const LOCAL_EDIT *edit)
{
    MAP_STATE *map    = RamHeapSlots->mapGrid;
    Uint32     mode   = MAP_EDITS_LOCAL_MODE(edit->map);
    Sint32     from   = edit->srcRow * MAPGRID_SIZE + edit->srcColumn;
    Sint32     to     = edit->destRow * MAPGRID_SIZE + edit->destColumn;
    Sint32     width  = edit->width;
    Sint32     height = edit->height;
    Sint32     right  = (edit->srcColumn > edit->destColumn ? edit->srcColumn : edit->destColumn) + width;
    Sint32     bottom = (edit->srcRow > edit->destRow ? edit->srcRow : edit->destRow) + height;
    Sint32     layer, i, j;

    // (A joined place's cells are the place's, and only its window is in the grid: field/seam.h.)
    if (fdSeamEditCopy(edit))
        return;
    if (mode == LOCAL_EDIT_STAMP)
    {
        fdLocalEditStamp(edit);
        return;
    }
    if (mode == LOCAL_EDIT_PAINT)
    {
        // (The source's column and row are the cell's; the width's byte says which layer.)
        layer = LOCAL_PAINT_LAYER(width);
        if (layer < 3 && map->layers[layer].originX + edit->srcColumn < MAPGRID_SIZE
            && map->layers[layer].originY + from < MAPGRID_SIZE * MAPGRID_SIZE)
            fdLocalEditPaintCell(edit, (Uint32 *)map->layers[layer].metatiles + from);
        return;
    }
#if GS_BIGSAVE
    fdLocalPicturesShared();
#endif
    for (layer = 0; layer < 3; layer++)
    {
        MAP_LAYER *own    = &map->layers[layer];
        Uint32    *cells  = (Uint32 *)own->metatiles;
        Uint8     *shapes = own->terrainIds;
        Uint32     mask   = MAPGRID_METATILE_TILES_ID_MASK;

        if (mode >= LOCAL_EDIT_LAYER_0)
        {
            if (layer != (Sint32)(mode - LOCAL_EDIT_LAYER_0))
                continue;
        }
        else
        {
            if ((layer > 0 && own->metatiles == map->layers[0].metatiles)
                || (layer > 1 && own->metatiles == map->layers[1].metatiles))
                continue;
            if (mode == LOCAL_EDIT_ALL)
                mask = 0xffffffff;
            else if (mode == LOCAL_EDIT_GROUND)
                mask = MAPGRID_ATTRIBUTE_MASK;
        }
        // Both rectangles lie inside the grid, or the layer is left as it is.
        if (own->originX + right > MAPGRID_SIZE || own->originY / MAPGRID_SIZE + bottom > MAPGRID_SIZE)
            continue;
        for (i = 0; i < height; i++)
        {
            for (j = 0; j < width; j++)
            {
                // From the far corner when the copy lies after its source, which may be under it.
                Sint32 cell = to > from ? (height - 1 - i) * MAPGRID_SIZE + (width - 1 - j)
                                        : i * MAPGRID_SIZE + j;

                cells[to + cell] = (cells[to + cell] & ~mask) | (cells[from + cell] & mask);
                if (mask & MAPGRID_ATTRIBUTE_MASK)
                    shapes[to + cell] = shapes[from + cell];
            }
        }
    }
}

// The editor's paste: the copy, and the view drawn again where it is.
void fdLocalEditPaste(const LOCAL_EDIT *edit)
{
    MAP_STATE *map = RamHeapSlots->mapGrid;

    fdLocalEditCopy(edit);
    fdMapGridSetCameraCenter(map->view[0] + FIELD_VIEW_FOCUS_X, map->view[1] + FIELD_VIEW_FOCUS_Y);
}

// Lays the cartridge's edits of the map just loaded over its grid, in the order they were made:
// in a Free Roam file on one of Book 1's maps, before the scene has its own view of a joined map
// (fdSeamMapLoaded) and before anything of the scene's runs, so that what a scene copies into its
// map as it starts (a door, a bridge) lands on top.
void fdLocalEditsApply(void)
{
    WORLD_EDITS *edits;
    Uint32       i;

#if GS_BIGSAVE
    if (MainRoutineStateWork.book != BOOK_1 || !GS_FREE_ROAM)
        return;
    fdLocalPicturesStart();
    if (fdSeamCurrent() != NULL)
        return;
#else
    // (A joined place's are laid over its window as its chunks are copied in: field_seam.c.)
    if (MainRoutineStateWork.book != BOOK_1 || !GS_FREE_ROAM || fdSeamCurrent() != NULL)
        return;
#endif
    edits = syHeapAllocate(sizeof(WORLD_EDITS));
    if (edits == NULL)
        return;
#if GS_BIGSAVE
    // The editor build: the store's sectors that have something for this map, one at a time.
    {
        Uint32 sector;
        Sint32 count;

        for (sector = 0;
             (count = syMapStoreSector(sector, MainRoutineStateWork.mapId, NULL, (LOCAL_EDIT *)edits))
             != MAP_STORE_END;
             sector++)
        {
            for (i = 0; (Sint32)i < count; i++)
            {
                const LOCAL_EDIT *edit = (const LOCAL_EDIT *)edits + i;

                if (MAP_EDITS_IS_LOCAL(edit->map)
                    && (edit->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)MainRoutineStateWork.mapId)
                    fdLocalEditCopy(edit);
            }
        }
    }
#else
    syMapEditsRead(edits);
    for (i = 0; i < edits->count; i++)
    {
        const LOCAL_EDIT *edit = (const LOCAL_EDIT *)&edits->edits[i];

        if (MAP_EDITS_IS_LOCAL(edit->map)
            && (edit->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)MainRoutineStateWork.mapId)
            fdLocalEditCopy(edit);
    }
#endif
    syHeapRelease(edits);
}

static const BOOK1_WORLD_PLACE Book1WorldPlaces[] = {
#include "../book1/world_places.inc"
    { 0, 0, 0 } // the end
};
#endif

// Loads world map tile `tile` into quarter (x & 1, y & 1) of a layer's metatiles in view,
// decompressing it from the area's graphics, and with update set also draws it into the layer's
// tile map. Returns 0, doing nothing, when the quarter already holds the tile and update is clear;
// otherwise 1.
Sint32
fdWorldMapWriteLayerMetatileTile(Sint32 layer, Sint32 x, Sint32 y, Sint32 tile, Sint32 update)
{
    WORLD_MAP_VIEW *perspective = (WORLD_MAP_VIEW *)RamHeapSlots->mapGrid;
    Uint32         *tileOffsets = perspective->tiles;
    Uint16         *shownQuarter;
    Uint16         *decodedTile;
    Uint16         *srcTiles;
    Uint8          *quarterMetatiles;
    Uint16         *screenTiles;
    Uint32          rowIndex;
    Uint32          columnIndex;
    Uint32          metatileTilesId;

#if GS_EXPANDED
    Sint32          worldTileX = x;
    Sint32          worldTileY = y;
#endif

    x            &= 1;
    y            &= 1;
    shownQuarter  = &perspective->quarterTiles[(layer * 2 + y) * 2 + x];
    if (update == 0 && tile == *shownQuarter)
        return 0;
    *shownQuarter = tile;
    decodedTile   = syHeapSlotAllocate(HEAP_SLOT_TILE_SCRATCH,
                                     WORLD_MAP_TILE_METATILES * WORLD_MAP_TILE_METATILES
                                         * sizeof(WORLD_MAP_METATILE));
    if (tileOffsets[tile] != 0)
        syDecompressByteLZ((Uint8 *)tileOffsets + tileOffsets[tile], decodedTile);
    else
        syWordsClearEntry(decodedTile,
                          WORLD_MAP_TILE_METATILES * WORLD_MAP_TILE_METATILES
                              * sizeof(WORLD_MAP_METATILE));

#if GS_EXPANDED
    // A Free Roam file on The Lost Age's own World Map scene: that map's own tiles and cells, with
    // what Book 1's lands need laid over them below. The lists are by Book 1's tiles, which that
    // map has BOOK1_WORLD_SHIFT_TILES further east and south.
    if (FREE_ROAM_ON_BOOK2_WORLD)
    {
        worldTileX -= BOOK1_WORLD_SHIFT_TILES;
        worldTileY -= BOOK1_WORLD_SHIFT_TILES;
        // Book 1's cells that are ways in carry codes of the pack's own, which that scene answers
        // (FreeRoamCellDoors). Its other coded cells (the Djinn's grounds, the storm's, the
        // wreck's, the Turtle Boots', Crossbone Isle's) carry none: The Lost Age's map still has
        // The Broken Seal's numbers on most of them, which its own scene would take for its own
        // Djinn's grounds and exits.
        if (layer == 0)
        {
            Uint8                   *cells = (Uint8 *)decodedTile;
            const BOOK1_WORLD_PLACE *place;

            for (place = Book1WorldPlaces; place->code != 0; place++)
            {
                if ((place->column >> 4) == (worldTileX & 31)
                    && (place->row >> 4) == (worldTileY & 31))
                {
                    Uint32 door;
                    Uint32 code = 0;

                    for (door = 0; door < FREE_ROAM_CELL_DOOR_COUNT; door++)
                    {
                        if (FreeRoamCellDoors[door].code == place->code)
                            code = FREE_ROAM_CELL_CODE_FIRST + door;
                    }
                    cells[((place->row & 15) * WORLD_MAP_TILE_METATILES + (place->column & 15))
                              * sizeof(WORLD_MAP_METATILE)
                          + 2] = code;
                }
            }
        }
    }
    // Book 1 on The Lost Age's map: a tile Book 1 needs as The Broken Seal has it is written over
    // The Lost Age's, whole.
    if (BOOK1_ON_BOOK2_WORLD)
    {
        Uint32 i;

        for (i = 0; i < ARRAY_COUNT(Book1WorldTiles); i++)
        {
            if (Book1WorldTiles[i].column == (worldTileX & 31)
                && Book1WorldTiles[i].row == (worldTileY & 31))
            {
                Uint32 cell;

                for (cell = 0; cell < WORLD_MAP_TILE_METATILES * WORLD_MAP_TILE_METATILES; cell++)
                    ((Uint32 *)decodedTile)[cell] = Book1WorldTiles[i].cells[layer][cell];
                break;
            }
        }
    }
    // Book 1 on The Lost Age's map: the ground's cells lose that map's place codes (the byte the
    // World Map's scene answers as a metatile behavior) and take The Broken Seal's for the same
    // spot, so that Book 1's towns and caves are entered and The Lost Age's are not.
    if (layer == 0 && BOOK1_ON_BOOK2_WORLD)
    {
        Uint8                  *cells = (Uint8 *)decodedTile;
        const BOOK1_WORLD_PLACE *place;
        Uint32                   cell;

        for (cell = 0; cell < WORLD_MAP_TILE_METATILES * WORLD_MAP_TILE_METATILES; cell++)
            cells[cell * sizeof(WORLD_MAP_METATILE) + 2] = 0;
        for (place = Book1WorldPlaces; place->code != 0; place++)
        {
            // Until the bridge south of Vault is mended, the ground beyond it where Vine is met
            // has no code, as in the tile The Broken Seal shows meanwhile.
            if (BOOK1_VAULT_BRIDGE_IS_DOWN && place->column >= 184 && place->column <= 186
                && place->row >= 56 && place->row <= 57)
                continue;
            if ((place->column >> 4) == (worldTileX & 31) && (place->row >> 4) == (worldTileY & 31))
                cells[((place->row & 15) * WORLD_MAP_TILE_METATILES + (place->column & 15))
                          * sizeof(WORLD_MAP_METATILE)
                      + 2] = place->code;
        }
    }
    // The six tiles around Imil show The Broken Seal's own form of them: seen from the green
    // lands, the one with the snow drawn white; each cell keeps the rest of its word (the region,
    // the place code, what may be walked on).
    if ((BOOK1_ON_BOOK2_WORLD || FREE_ROAM_ON_BOOK2_WORLD) && (worldTileY & 31) <= 1
        && (worldTileX & 31) >= 10 && (worldTileX & 31) <= 12)
    {
        // With the snowfield's set shown they take The Broken Seal's form for that set too: The
        // Lost Age never shows this ground, and some of its cells there draw nothing.
        const Uint16 *view =
            (fdWorldMapShowsSnowfield() ? Book1SnowfieldTiles : Book1SnowViewTiles)
                [(worldTileY & 31) * 3 + (worldTileX & 31) - 10][layer];
        Uint32        cell;

        for (cell = 0; cell < WORLD_MAP_TILE_METATILES * WORLD_MAP_TILE_METATILES; cell++)
        {
            if (view[cell] != BOOK1_SNOW_VIEW_KEEP)
                decodedTile[cell * (sizeof(WORLD_MAP_METATILE) / 2)] = view[cell];
        }
    }
    // The Free Roam pack's cells: each takes its metatile and keeps the rest of its word.
    if ((BOOK1_ON_BOOK2_WORLD && (MainRoutineStateWork.packs[0] & GS_PACK_FREE_ROAM))
        || FREE_ROAM_ON_BOOK2_WORLD)
    {
        Uint32 i;

        for (i = 0; i < ARRAY_COUNT(FreeRoamWorldCells); i++)
        {
            const Uint16 *cell = FreeRoamWorldCells[i];

            if (cell[2] == layer && (cell[0] >> 4) == (worldTileX & 31)
                && (cell[1] >> 4) == (worldTileY & 31))
                decodedTile[((cell[1] & 15) * WORLD_MAP_TILE_METATILES + (cell[0] & 15))
                            * (sizeof(WORLD_MAP_METATILE) / 2)] = cell[3];
        }
    }
    // The edits made in the game, over everything else. The lists above go by Book 1's tiles; the
    // edits by The Lost Age's.
    if (FREE_ROAM_ON_BOOK2_WORLD)
        fdMapEditsApply(decodedTile, layer, (worldTileX + BOOK1_WORLD_SHIFT_TILES) & 31,
                        (worldTileY + BOOK1_WORLD_SHIFT_TILES) & 31);
    // The bridge south of Vault is one cell of the upper layer. The quake breaks it as Hammet's
    // caravan leaves, and The Broken Seal shows a tile with the broken bridge there until the
    // Lamakan Desert's Manticore is beaten; The Lost Age's map has only the whole one. Under the
    // pack the cell is emptied meanwhile, which leaves the river: no bridge, and no way across.
    if (layer == 1 && BOOK1_ON_BOOK2_WORLD && BOOK1_VAULT_BRIDGE_IS_DOWN
        && (worldTileX & 31) == BOOK1_VAULT_BRIDGE_COLUMN >> 4
        && (worldTileY & 31) == BOOK1_VAULT_BRIDGE_ROW >> 4)
    {
        decodedTile[((BOOK1_VAULT_BRIDGE_ROW & 15) * WORLD_MAP_TILE_METATILES
                     + (BOOK1_VAULT_BRIDGE_COLUMN & 15))
                    * (sizeof(WORLD_MAP_METATILE) / 2)] = BOOK1_VAULT_BRIDGE_BROKEN;
    }
#endif
    // The layer's metatiles in view are 2 by 2 world map tiles of 16 by 16 metatiles; the quarter
    // starts 16 metatiles in for x and 16 rows down for y.
    srcTiles         = decodedTile;
    quarterMetatiles = RamMapBlocks
                     + ((layer * 2 + y) * WORLD_MAP_VIEW_METATILES + x)
                           * (WORLD_MAP_TILE_METATILES * sizeof(WORLD_MAP_METATILE));
    for (rowIndex = 0; rowIndex < WORLD_MAP_TILE_METATILES; rowIndex++)
    {
        syDMAXCopy(srcTiles, quarterMetatiles, DMA_COPY_WORDS(WORLD_MAP_TILE_METATILES), REG_DMA3);
        srcTiles         += WORLD_MAP_TILE_METATILES * sizeof(WORLD_MAP_METATILE) / 2;
        quarterMetatiles += WORLD_MAP_VIEW_METATILES * sizeof(WORLD_MAP_METATILE);
    }

    if (update != 0)
    {
        // The same quarter of the layer's tile map, where a metatile is 2 by 2 one-byte tiles and
        // the upper layer's map follows the lower's; each metatile writes a halfword, its two top
        // tiles, and the halfword a tile row below, its two bottom ones (the metatile buffer holds
        // the four tiles of each world map metatile picture, top pair first).
        screenTiles = (Uint16 *)((Uint32)WORLD_MAP_LOWER_TILE_MAP
                                 + ((layer * 2 + y) * WORLD_MAP_TILE_MAP_WIDTH + x)
                                       * (WORLD_MAP_TILE_METATILES * 2));
        srcTiles    = decodedTile;
        for (rowIndex = 0; rowIndex < WORLD_MAP_TILE_METATILES; rowIndex++)
        {
            for (columnIndex = 0; columnIndex < WORLD_MAP_TILE_METATILES; columnIndex++)
            {
                Uint16 *bottomTiles;

                metatileTilesId = *srcTiles;
                screenTiles[0]  = *(Uint16 *)(RamMapMetatileBuffer + metatileTilesId * 4);
                bottomTiles     = (Uint16 *)(RamMapMetatileBuffer + 2);
                bottomTiles     = (Uint16 *)((Uint8 *)bottomTiles + metatileTilesId * 4);
                screenTiles[WORLD_MAP_TILE_MAP_WIDTH / 2] = *bottomTiles;
                screenTiles++;
                srcTiles += sizeof(WORLD_MAP_METATILE) / 2;
            }
            // Down two rows of the tile map, of WORLD_MAP_TILE_MAP_WIDTH / 2 halfwords each, less
            // the halfwords just written.
            screenTiles += 2 * (WORLD_MAP_TILE_MAP_WIDTH / 2) - WORLD_MAP_TILE_METATILES;
        }
    }
    syHeapSlotRelease(HEAP_SLOT_TILE_SCRATCH);
    return 1;
}

#undef WORLD_MAP_TILE_METATILES
