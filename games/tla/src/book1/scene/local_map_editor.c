// The local maps' editor of a Free Roam file (book1/map_edits.h; docs/packs.md, "The map
// editor"): the map of the scene it was opened in, loaded afresh with its edits and nobody on it,
// a cursor the view follows, and a rectangle copied. A paste copies the rectangle's cells to the
// cursor in the layers the mode names, and adds an entry that says so to the list, which is
// written to the cartridge as the editor is left; the map's loader plays the entries again
// (fdLocalEditsApply). The field engine sends the party here (fdLocalMapEditorOpen) as it would
// to a battle, and it goes back the same way, to where it stood. Taking an edit back shortens
// the list and opens the scene again, which loads the map with what is left. The whole editor
// runs in the scene's initialization, before the field engine's own loop.
//
// Its paint mode puts one 8-pixel tile of the map's tileset (the pen: a tile of the layer's 1,024,
// its flips and its palette row) on a quarter of a cell of one picture layer, an entry a quarter
// (a LOCAL_PAINT). The pen is picked up from the map or chosen on the sheet of the layer's tiles
// (edPicker), which is drawn on the layer's own background in place of the map.
// B held while the cursor moves marks a rectangle of quarters instead, which becomes the pen as
// B is let go (a stamp, 16 by 16 quarters at most): A then lays the rectangle's tiles, as the
// layer painted has them at that moment, with their top left at the cursor, one entry a stamp
// (a LOCAL_STAMP).
//
// The ring (the editor build, a joined place; field/seam.h, "The ring"). The cursor and the view go
// one chunk past the place on every side it could still be grown on, onto blank ground that is
// kept nowhere (the panel says `New ground`). The first paste, paint or stamp that writes a cell
// there grows the place by a row or a column of chunks on that side, or on two at a corner,
// exactly as the hand-made adding does (edGrowDo), takes its entry in the cells as they then
// count, and the editor opens again on the grown place with a new ring beyond (edRing). As the
// editor is left for the scene, every outermost row or column of run-time chunks that no entry
// reads from or writes to is taken back, one after another (edGiveBack): an edit undone or
// forgotten leaves nothing stored for the ground it was on.

#include "game/game.h"
#include "field/field.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "field/map_grid.h"
#include "window/screens.h"
#include "window/window.h"
#include "book1/map_edits.h"
#include "field/seam.h"

void   scMapEditsRead(LOCAL_EDITS *edits);
Sint32 scMapEditsWrite(LOCAL_EDITS *edits);
void   scLocalEditPaste(const LOCAL_EDIT *edit);

#define CELL            MAPGRID_METATILE_PIXELS
// The cursor's step with R held.
#define FAST_STEP       8
// The panel's rows of the screen, at the top or, with the cursor in the screen's upper half, at
// the bottom.
#define PANEL_TILE_ROWS 7
#define PANEL_BOTTOM    (DISPLAY_HEIGHT / 8 - PANEL_TILE_ROWS)
// How far the two rectangles shown are lightened and darkened in turn.
#define MARK_SHADE      7
// MainRoutineStateWork.editorMode: the copies' modes, then painting on each picture layer.
#define MODE_COUNT      (LOCAL_EDIT_MODES + 3)
#define PAINTING        (MainRoutineStateWork.editorMode >= LOCAL_EDIT_MODES)
#define PAINT_LAYER     (MainRoutineStateWork.editorMode - LOCAL_EDIT_MODES)
// A tile as a cell picture holds one.
#define TILE_NUMBER     0x03ff
#define TILE_FLIP_H     0x0400
#define TILE_FLIP_V     0x0800
#define TILE_ROW_SHIFT  12
#define TILE_ROWS       14 // a map's palette rows
// The sheet of a layer's tiles: 32 by 32, of which the screen shows so many whole ones beside the
// panel, wherever the layer's scroll stands.
#define SHEET_SIDE      32
#define SHEET_COLUMNS   29
#define SHEET_ROWS      12
#define Pen             LOCAL_PEN_AT
// The corner of the rectangle copied and the stamp's source (in quarter cells), whole: the editor
// build keeps their high bytes apart (book1/map_edits.h, EDITOR_WIDE).
#define CLIP_X          EDITOR_WIDE(MainRoutineStateWork.editorClip[0], EDITOR_HIGH_CLIP_COLUMN)
#define CLIP_Z          EDITOR_WIDE(MainRoutineStateWork.editorClip[1], EDITOR_HIGH_CLIP_ROW)
#define STAMP_X         EDITOR_WIDE(Pen->stampColumn, EDITOR_HIGH_STAMP_COLUMN)
#define STAMP_Z         EDITOR_WIDE(Pen->stampRow, EDITOR_HIGH_STAMP_ROW)

// What the editor says as it opens again (MainRoutineStateWork.editorNote).
enum
{
    NOTE_NONE,
    NOTE_UNDONE,
    NOTE_FORGOTTEN,
    NOTE_BACK,
    NOTE_GROWN,
    NOTE_SHRUNK,
    // (The editor build: grown under an edit in the ring; with the sides, a bit each.)
    NOTE_RING = 16
};

Sint32      CursorX;
Sint32      CursorZ;
Sint32      MinX, MinZ, MaxX, MaxZ; // the map's cells, the last ones included
Sint32      AnchorX;                // -1: no corner marked
Sint32      AnchorZ;
Sint32      QuarterX, QuarterZ; // paint mode: the cursor's quarter of its cell, 0 or 1 each
Sint32      SelX, SelZ;         // paint mode: where B went down, in quarters; SelX -1 when it is up
Uint16     *PreviewAt;          // the screen tile that shows the pen for now, or 0
Uint16      PreviewWas;
Sint32      Dirty;
Sint32      PanelRow;
Sint32      HelpShown;
WINDOW     *Panel;
const char *Notice;
char        Line[64];
char        NoticeLine[40];
LOCAL_EDITS List;
#if GS_BIGSAVE
// The editor build (book1/map_edits.h): List is the store's last entries, TOTAL the store's count
// with them; the store's last checkpoint and how many it has are kept here, found as the editor
// opens (scInit) and kept right by edCheckpoint.
Sint32      CheckLast;
Sint32      CheckCount;
Sint32 scMapStoreCheckpoint(Sint32 *count);
void   scLocalPicturesShared(void);
Sint32 scMapStoreGrow(Uint32 map, Uint32 side, Sint32 change);
Sint32 scMapTileRom(Uint32 tile, Uint32 *out);
Sint32 scMapTileStore(Uint32 tile, const Uint32 *pixels);
void   scMapStoreRoom(Uint32 *room);
static Sint32 edRoom(void);
// The store's room (syMapStoreRoom): the list's limit beside the tiles drawn, the tiles drawn and
// their limit. Found as the editor opens and after a tile is kept.
Uint32 StoreRoom[3];
// The pixel editor (edPixels) and what the sheet says of a tile. A tile is counted from char
// block 1's first, 0 to 1,535, as a drawn tile's record has it; a bit each: a picture of the
// map's table shows it; the map's tileset animation writes to it.
#define SHEET_TILES   (MAP_TILE_SHEETS * MAP_TILE_SHEET_SLOTS)
#define PIXEL_SCRATCH 18 // 16 colours' tiles, the mark under the colour chosen, an empty tile
#define TILE_BIT(bits, tile) ((bits)[(tile) >> 3] >> ((tile) & 7) & 1)
Uint8  TileUsed[SHEET_TILES / 8];
Uint8  TileAnimated[SHEET_TILES / 8];
Uint32 PixelSaved[PIXEL_SCRATCH * 8];
Uint32 PixelWork[8];
Uint32 PixelOpened[8];
Uint32 KeysLast;
Uint32 KeysChord;
// The place's own cells, the last ones included: all the cursor reaches on any map but a joined
// place, whose ring lies beyond them. And 1 once the place was grown under an edit: the editor
// is to open again.
Sint32 GroundMinX, GroundMinZ, GroundMaxX, GroundMaxZ;
Sint32 Again;
#define RING_AGAIN Again
#define JOINED    (SEAM_GROWN_OF(RamHeapSlots->mapGrid)->magic == SEAM_GROWN_MAGIC)
#define TOTAL     (MAP_STORE_BASE(&List) + List.count)
#define LIST_FULL (!edRoom())
#else
#define TOTAL     List.count
#define LIST_FULL (List.count >= MAP_EDITS_MAX)
#define RING_AGAIN 0
#endif

extern SCENE_ENTRANCE SceneEntrances[];
extern Uint32         SceneExits[];
extern ACTOR_PLACE    ActorPlacements[];
extern CUE            SceneCues[];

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

Sint32 scPrepareMap(void)
{
    return 0;
}

static char *edPutString(char *out, const char *text)
{
    while (*text)
        *out++ = *text++;
    return out;
}

static char *edPutNumber(char *out, Uint32 value)
{
    char   digits[6];
    Sint32 count = 0;

    do
    {
        digits[count++] = '0' + value % 10;
        value          /= 10;
    } while (value != 0);
    while (count > 0)
        *out++ = digits[--count];
    return out;
}

#if GS_BIGSAVE
// The sides of the ring that a rectangle of cells lies in, a bit each by SEAM_SIDE_...: 0 for
// cells that are all the place's own.
static Uint32 edRingSides(Sint32 x0, Sint32 z0, Sint32 x1, Sint32 z1)
{
    return (z0 < GroundMinZ) << SEAM_SIDE_NORTH | (z1 > GroundMaxZ) << SEAM_SIDE_SOUTH
         | (x0 < GroundMinX) << SEAM_SIDE_WEST | (x1 > GroundMaxX) << SEAM_SIDE_EAST;
}

#define IN_RING edRingSides(CursorX, CursorZ, CursorX, CursorZ)

// A column or a row, which is negative in the ring's west and north.
static char *edPutCell(char *out, Sint32 value)
{
    if (value < 0)
    {
        *out++ = '-';
        value  = -value;
    }
    return edPutNumber(out, value);
}
#else
#define edPutCell edPutNumber
#endif

static const char *const Modes[MODE_COUNT] = {"All",  "Pict", "Grnd", "Lay0", "Lay1",
                                              "Lay2", "Pnt0", "Pnt1", "Pnt2"};
static const char *const Quarters[4]       = {"TL", "TR", "BL", "BR"};

// The keys, shown in turn while there is no notice: the copies', then paint mode's. A line of the
// panel holds 28 characters.
#if GS_BIGSAVE
// (The editor build has a fifth line each: the copies' is the run-time chunks', edGrow.)
#define HELP_LINES 5
#else
#define HELP_LINES 4
#endif
static const char *const Help[HELP_LINES * 2] = {
    "B,B copy  A paste  L+B undo",
    "SEL mode  R fast  START end",
    "L+A checkpoint  L+SEL paint",
    "L+R+START back to checkpoint",
#if GS_BIGSAVE
    "L+R+pad at an edge: chunks",
#endif
    "A paint B pick up R+B sheet",
    "Hold B, move: copy a stamp",
    "SEL layer L+SEL copy R fast",
    "L+B undo L+A check START end",
#if GS_BIGSAVE
    "L+SEL copy mode: add chunks",
#endif
};

// A tile as the panel says it: its number, its palette row, and h and v for its flips.
static char *edPutTile(char *out, Uint32 tile)
{
    out    = edPutNumber(out, tile & TILE_NUMBER);
    *out++ = '/';
    out    = edPutNumber(out, tile >> TILE_ROW_SHIFT);
    if (tile & TILE_FLIP_H)
        *out++ = 'h';
    if (tile & TILE_FLIP_V)
        *out++ = 'v';
    return out;
}

// The layer the cursor is on: the one painted, or the ground's.
static MAP_LAYER *edLayer(void)
{
    MAP_STATE *map = RamHeapSlots->mapGrid;

    return &map->layers[PAINTING ? PAINT_LAYER : 0];
}

// Paint mode: the tile the map has in the cursor's quarter.
static Uint32 edTileHere(void)
{
    Uint32 word = ((Uint32 *)edLayer()->metatiles)[CursorZ * MAPGRID_SIZE + CursorX];

    return ((Uint16 *)RamMapBlocks)[(word & 0xfff) * 4 + QuarterZ * 2 + QuarterX];
}

// Paint mode: what to say of a paint or a stamp just made, `done`, or that it lies under another
// layer's picture where the cursor is. A tree may be drawn on either upper layer, and where two
// maps of a joined place meet, on one layer on one side and the other on the other: a tile
// painted on the ground there, or on the layer the tree is not on, changes nothing that shows.
static const char *edDoneNotice(const char *done)
{
    static const char *const under[2] = {"Done, but under layer 1 here", "Done, but under layer 2 here"};
    MAP_STATE *map = RamHeapSlots->mapGrid;
    Sint32     layer;

    for (layer = 2; layer > (Sint32)PAINT_LAYER; layer--)
    {
        Uint32 word = ((Uint32 *)map->layers[layer].metatiles)[CursorZ * MAPGRID_SIZE + CursorX];

        if (map->layers[layer].metatiles != map->layers[PAINT_LAYER].metatiles
            && (((Uint16 *)RamMapBlocks)[(word & 0xfff) * 4 + QuarterZ * 2 + QuarterX] & TILE_NUMBER) != 0)
            return under[layer - 1];
    }
    return done;
}

// The entry of the last checkpoint, or -1 with none; *count takes how many there are.
static Sint32 edLastCheckpoint(Sint32 *count)
{
#if GS_BIGSAVE
    // (The editor build: an entry of the store, not of List.)
    *count = CheckCount;
    return CheckLast;
#else
    Sint32 last = -1;
    Sint32 i;

    *count = 0;
    for (i = 0; i < List.count; i++)
    {
        if (((const LOCAL_EDIT *)&List.edits[i])->map == MAP_EDITS_CHECKPOINT)
        {
            last = i;
            (*count)++;
        }
    }
    return last;
#endif
}

#define STAMP_ON (Pen->quarter & LOCAL_PEN_STAMP)

// Paint mode, B held: the rectangle of quarters from where B went down to the cursor (a column, a
// row, a width and a height), 16 a side at most from where B went down. Returns 1 if it was cut.
static Sint32 edSelection(Sint32 *rect)
{
    Sint32 to[2];
    Sint32 cut = 0;
    Sint32 i;

    to[0]   = CursorX * 2 + QuarterX;
    to[1]   = CursorZ * 2 + QuarterZ;
    rect[0] = SelX;
    rect[1] = SelZ;
    for (i = 0; i < 2; i++)
    {
        Sint32 from = rect[i];

        if (to[i] > from + LOCAL_STAMP_SIDE - 1)
        {
            to[i] = from + LOCAL_STAMP_SIDE - 1;
            cut   = 1;
        }
        if (to[i] < from - (LOCAL_STAMP_SIDE - 1))
        {
            to[i] = from - (LOCAL_STAMP_SIDE - 1);
            cut   = 1;
        }
        rect[i]     = to[i] < from ? to[i] : from;
        rect[i + 2] = to[i] + from - 2 * rect[i] + 1;
    }
    return cut;
}

// One window register's two edges of a span of the screen, cut to it.
static Uint32 edSpan(Sint32 from, Sint32 to, Sint32 screen)
{
    if (from < 0)
        from = 0;
    if (to > screen)
        to = screen;
    if (to <= from)
        return 0;
    return from << 8 | to;
}

// Lightens or darkens the map's layers inside the screen's two windows: window 0 is the rectangle
// given, in the screen's pixels.
static void edMark(Sint32 x, Sint32 z, Sint32 width, Sint32 height, Sint32 dark)
{
    REG_WIN0H  = edSpan(x, x + width, DISPLAY_WIDTH);
    REG_WIN0V  = edSpan(z, z + height, DISPLAY_HEIGHT);
    REG_WININ  = (WININ_WIN0_ALL | WININ_WIN1_ALL);
    REG_WINOUT = WINOUT_WIN01_ALL & ~WINOUT_WIN01_CLR;
    REG_BLDCNT = BLDCNT_TGT1_BG1 | BLDCNT_TGT1_BG1 << 1 | BLDCNT_TGT1_BG1 << 2 | BLDCNT_TGT1_BD
               | (dark ? BLDCNT_EFFECT_DARKEN : BLDCNT_EFFECT_LIGHTEN);
    REG_BLDY     = MARK_SHADE;
    REG_DISPCNT |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
}

// Shows two rectangles of cells through the windows: the cells a paste would write, or with a
// corner marked those between it and the cursor; and the cells copied. In paint mode the one
// quarter under the cursor.
static void edShowMarks(Sint32 dark)
{
    MAP_LAYER *layer = edLayer();
    Uint8     *clip  = MainRoutineStateWork.editorClip;
    // (A joined place's window starts where the layer's start says, which may be before the grid's
    // first cell: field/seam.h.)
    Sint32     left  = FIXEDtoINT(layer->x) - (Sint16)layer->originX * CELL;
    Sint32     top   = FIXEDtoINT(layer->y) - (Sint16)layer->originY / MAPGRID_SIZE * CELL;
    Sint32     x     = CursorX;
    Sint32     z     = CursorZ;
    Sint32     width = 1;
    Sint32     height = 1;

    if (PAINTING)
    {
        Sint32 rect[4];

        // The quarters marked while B is held; or where the stamp would land, and the quarters it
        // is taken from; or the cursor's one quarter.
        REG_WIN1H = 0;
        rect[0]   = x * 2 + QuarterX;
        rect[1]   = z * 2 + QuarterZ;
        rect[2] = rect[3] = 1;
        if (SelX >= 0)
            edSelection(rect);
        else if (STAMP_ON)
        {
            width   = LOCAL_STAMP_WIDTH(Pen->stampSize);
            height  = LOCAL_STAMP_HEIGHT(Pen->stampSize);
            rect[2] = rect[0] + width > MaxX * 2 + 2 ? MaxX * 2 + 2 - rect[0] : width;
            rect[3] = rect[1] + height > MaxZ * 2 + 2 ? MaxZ * 2 + 2 - rect[1] : height;
            REG_WIN1H = edSpan(STAMP_X * 8 - left, (STAMP_X + width) * 8 - left, DISPLAY_WIDTH);
            REG_WIN1V = edSpan(STAMP_Z * 8 - top, (STAMP_Z + height) * 8 - top, DISPLAY_HEIGHT);
        }
        edMark(rect[0] * 8 - left, rect[1] * 8 - top, rect[2] * 8, rect[3] * 8, dark);
        return;
    }
    if (AnchorX >= 0)
    {
        if (AnchorX < x)
            x = AnchorX;
        if (AnchorZ < z)
            z = AnchorZ;
        width  = CursorX + AnchorX - 2 * x + 1;
        height = CursorZ + AnchorZ - 2 * z + 1;
    }
    else if (clip[2] != 0)
    {
        width  = clip[2];
        height = clip[3];
        if (x + width > MaxX + 1)
            width = MaxX + 1 - x;
        if (z + height > MaxZ + 1)
            height = MaxZ + 1 - z;
    }
    REG_WIN1H = edSpan(CLIP_X * CELL - left, (CLIP_X + clip[2]) * CELL - left, DISPLAY_WIDTH);
    REG_WIN1V = edSpan(CLIP_Z * CELL - top, (CLIP_Z + clip[3]) * CELL - top, DISPLAY_HEIGHT);
    edMark(x * CELL - left, z * CELL - top, width * CELL, height * CELL, dark);
}

// The panel, three lines: what a paste writes, the entries used of 510 (edits and checkpoints),
// the size of the rectangle copied and the cursor's cell; that cell's ground on the ground layer
// (its behavior, 255 a wall; after `a` its attribute; after `s` its shape); and the notice of what was just done, or
// the keys. It is kept off the half of the screen the cursor is in.
static void edDrawPanel(void)
{
    MAP_STATE *map   = RamHeapSlots->mapGrid;
    MAP_LAYER *layer = &map->layers[0];
    Sint32     cell  = CursorZ * MAPGRID_SIZE + CursorX;
    Sint32     row   = ((Sint16)layer->originY / MAPGRID_SIZE + CursorZ) * CELL - FIXEDtoINT(layer->y) < DISPLAY_HEIGHT / 2
                           ? PANEL_BOTTOM
                           : 0;
    char      *out   = Line;

    if (Panel != 0 && row != PanelRow)
    {
        mnWindowClose(Panel, 1);
        sySynch(1);
        Panel = 0;
    }
    if (Panel == 0)
    {
        Panel    = mnWindowCreate(0, row, 30, PANEL_TILE_ROWS, WINDOW_FLAG_INSTANT);
        PanelRow = row;
        sySynch(1);
    }
    mnWindowSpriteRedrawSavedRect(Panel);
    out = edPutString(out, Modes[MainRoutineStateWork.editorMode]);
    out = edPutString(out, " ");
#if GS_BIGSAVE
    out    = edPutNumber(out, TOTAL);
    *out++ = '/';
    out    = edPutNumber(out, StoreRoom[0]);
    *out++ = ' ';
#else
    out = edPutNumber(out, List.count);
    out = edPutString(out, "/510 ");
#endif
    if (!PAINTING)
    {
        out = edPutNumber(out, MainRoutineStateWork.editorClip[2]);
        out = edPutString(out, "x");
        out = edPutNumber(out, MainRoutineStateWork.editorClip[3]);
        out = edPutString(out, " ");
    }
    out = edPutCell(out, CursorX);
    out = edPutString(out, ",");
    out = edPutCell(out, CursorZ);
    if (PAINTING)
    {
        out = edPutString(out, " ");
        out = edPutString(out, Quarters[QuarterZ * 2 + QuarterX]);
    }
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
    if (PAINTING)
    {
        // The pen, and what the map has in the cursor's quarter.
        // (Or the size, in quarters, of the rectangle being marked or of the stamp.)
        if (SelX >= 0 || STAMP_ON)
        {
            Sint32 rect[4];

            rect[2] = LOCAL_STAMP_WIDTH(Pen->stampSize);
            rect[3] = LOCAL_STAMP_HEIGHT(Pen->stampSize);
            if (SelX >= 0)
                edSelection(rect);
            out = edPutString(Line, SelX >= 0 ? "Select " : "Stamp ");
            out = edPutNumber(out, rect[2]);
            out = edPutString(out, "x");
            out = edPutNumber(out, rect[3]);
        }
        else
        {
            out = edPutString(Line, "Pen ");
            out = edPutTile(out, Pen->tile);
        }
        out = edPutString(out, "  map ");
        out = edPutTile(out, edTileHere());
    }
    else
    {
        out = edPutString(Line, "Ground ");
        out = edPutNumber(out, layer->metatiles[cell].collisionCode);
        if (layer->metatiles[cell].collisionCode == 255)
            out = edPutString(out, " wall");
        out = edPutString(out, "  a");
        out = edPutNumber(out, layer->metatiles[cell].attributeB);
        out = edPutString(out, "  s");
        out = edPutNumber(out, layer->terrainIds[cell]);
    }
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 16);
#if GS_BIGSAVE
    // (In the ring, in place of the keys.)
    if (Notice == 0 && IN_RING)
    {
        mnTextDrawStringInWindow((Uint8 *)"New ground: an edit adds it", (Sint32)Panel, 0, 32);
        return;
    }
#endif
    mnTextDrawStringInWindow((Uint8 *)(Notice != 0 ? Notice : Help[HelpShown + (PAINTING ? HELP_LINES : 0)]),
                             (Sint32)Panel, 0, 32);
}

// Moves the cursor, and the camera with it: it cuts there and a tick passes. The camera is kept
// at height 0, where a cell of the grid is drawn at its own place whatever its ground's height.
// In paint mode a step is a quarter of a cell, 8 pixels.
static void edMove(Sint32 dx, Sint32 dz)
{
    Sint32 fine = PAINTING;
    Sint32 x    = fine ? CursorX * 2 + QuarterX + dx : (CursorX + dx) * 2;
    Sint32 z    = fine ? CursorZ * 2 + QuarterZ + dz : (CursorZ + dz) * 2;

    if (x < MinX * 2)
        x = MinX * 2;
    if (x > MaxX * 2 + fine)
        x = MaxX * 2 + fine;
    if (z < MinZ * 2)
        z = MinZ * 2;
    if (z > MaxZ * 2 + fine)
        z = MaxZ * 2 + fine;
    CursorX  = x >> 1;
    CursorZ  = z >> 1;
    QuarterX = x & 1;
    QuarterZ = z & 1;
    fdCameraMoveWithinMapBounds(toFIXED(x * 8 + (fine ? 4 : 8)), 0, toFIXED(z * 8 + (fine ? 4 : 8)), 0);
    edDrawPanel();
}

// Paint mode: shows the pen in the cursor's quarter, on the screen only, or puts back what the
// screen had there.
static void edPreview(Sint32 show)
{
    if (PreviewAt != 0)
    {
        *PreviewAt = PreviewWas;
        PreviewAt  = 0;
    }
    if (show)
    {
        MAP_LAYER *layer = edLayer();
        // A layer's screen map is 32 by 32 tiles, the grid's tiles wrapped round.
        Sint32     x     = (((Sint16)layer->originX + CursorX) * 2 + QuarterX) & 31;
        Sint32     z     = (((Sint16)layer->originY / MAPGRID_SIZE + CursorZ) * 2 + QuarterZ) & 31;

        PreviewAt  = (Uint16 *)BG_SCREEN_BLOCK(5 + PAINT_LAYER) + z * 32 + x;
        PreviewWas = *PreviewAt;
        *PreviewAt = Pen->tile;
    }
}

// Draws the view again as the grid has it.
static void edRedraw(void)
{
    LOCAL_EDIT nothing;

    nothing.map   = MAP_EDITS_LOCAL_ENTRY(LOCAL_EDIT_ALL, 0);
    nothing.width = nothing.height = 0;
    nothing.srcColumn = nothing.srcRow = nothing.destColumn = nothing.destRow = 0;
    scLocalEditPaste(&nothing);
}

#if GS_BIGSAVE
static Sint32 edRing(Uint32 sides);
#endif

// Paints the cursor's quarter with the pen: the list takes an entry, or the quarter's own entry
// is rewritten if it has one since the last checkpoint and the map's last copy (before either,
// the order of the entries matters).
static void edPaint(void)
{
    Uint32       where = QuarterZ * 2 + QuarterX + PAINT_LAYER * 4;
    Uint32       map   = MAP_EDITS_LOCAL_ENTRY(LOCAL_EDIT_PAINT, MainRoutineStateWork.mapId);
    LOCAL_PAINT  paint;
    LOCAL_PAINT *entry;
    Sint32       i;

    if (edTileHere() == Pen->tile)
        return;
#if GS_BIGSAVE
    // In the ring: the place is grown first, and the entry is laid as the editor opens again.
    i = edRing(IN_RING);
    if (i != 0)
    {
        if (i > 0)
        {
            entry         = (LOCAL_PAINT *)&List.edits[List.count++];
            entry->map    = map;
            entry->column = CursorX;
            entry->row    = CursorZ;
            entry->tile   = Pen->tile;
            entry->zero   = 0;
            entry->where  = where;
            entry->zero2  = 0;
            Dirty         = 1;
        }
        return;
    }
#else
    // (The ordinary build's entries count columns and rows in bytes.)
    if (CursorX > LOCAL_COORDINATE_MAX || CursorZ > LOCAL_COORDINATE_MAX)
    {
        Notice = "Past cell 255: editor build";
        return;
    }
#endif
    for (i = List.count - 1; i >= 0; i--)
    {
        entry = (LOCAL_PAINT *)&List.edits[i];
        if (entry->map == MAP_EDITS_CHECKPOINT)
            i = 0;
        else if (entry->map == map)
        {
            if (entry->column == CursorX && entry->row == CursorZ && entry->where == where)
                break;
        }
        else if (MAP_EDITS_IS_LOCAL(entry->map)
                 && (entry->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)MainRoutineStateWork.mapId)
            i = 0;
    }
    if (i < 0 && LIST_FULL)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
    paint.map    = map;
    paint.column = CursorX;
    paint.row    = CursorZ;
    paint.tile   = Pen->tile;
    paint.where  = where;
    paint.zero   = 0;
#if GS_BIGSAVE
    paint.zero2  = 0;
#endif
    scLocalEditPaste((const LOCAL_EDIT *)&paint);
    if (edTileHere() != Pen->tile)
    {
        // The map's table of cell pictures has no room for the picture this would make.
        Notice = "No room: 4095 cell pictures";
        return;
    }
    if (i < 0)
        i = List.count++;
    *(LOCAL_PAINT *)&List.edits[i] = paint;
    Dirty                          = 1;
    Notice                         = edDoneNotice(0);
}

// Paint mode, B let go: the rectangle marked becomes the pen, a stamp; one quarter is that
// quarter's tile picked up, as a tap of B always was.
static void edSelected(void)
{
    Sint32 rect[4];
    Sint32 cut = edSelection(rect);

    SelX = -1;
    if (rect[2] == 1 && rect[3] == 1)
    {
        Pen->tile     = edTileHere();
        Pen->quarter &= ~LOCAL_PEN_STAMP;
        Notice        = "Picked up";
        return;
    }
#if GS_BIGSAVE
    if (edRingSides(rect[0] >> 1, rect[1] >> 1, (rect[0] + rect[2] - 1) >> 1, (rect[1] + rect[3] - 1) >> 1))
    {
        Notice = "New ground: nothing to copy";
        return;
    }
#endif
    // (The ordinary build's entry counts quarters in a byte: the first 128 cells each way, which
    // is every map and all but a joined place larger than that. The editor build's counts them
    // in a halfword.)
    if (rect[0] + rect[2] > LOCAL_COORDINATE_MAX + 1 || rect[1] + rect[3] > LOCAL_COORDINATE_MAX + 1)
    {
        Notice = "Stamps: cells 0-127 only";
        return;
    }
    EDITOR_WIDE_SET(Pen->stampColumn, EDITOR_HIGH_STAMP_COLUMN, rect[0]);
    EDITOR_WIDE_SET(Pen->stampRow, EDITOR_HIGH_STAMP_ROW, rect[1]);
    Pen->stampSize   = (rect[2] - 1) | (rect[3] - 1) << 4;
    Pen->quarter    |= LOCAL_PEN_STAMP;
    Notice           = cut ? "Stamp taken: 16x16 at most" : "Stamp taken: A lays it";
}

// Lays the stamp with its top left at the cursor's quarter, cut at the map's edge: the tiles are
// copied on the layer painted and the list takes an entry.
static void edStamp(void)
{
    Sint32       x      = CursorX * 2 + QuarterX;
    Sint32       z      = CursorZ * 2 + QuarterZ;
    Sint32       width  = LOCAL_STAMP_WIDTH(Pen->stampSize);
    Sint32       height = LOCAL_STAMP_HEIGHT(Pen->stampSize);
    Uint32      *table  = (Uint32 *)RamMapBlocks;
    LOCAL_STAMP *entry;
    Sint32       room;

    if (x == STAMP_X && z == STAMP_Z)
    {
        Notice = "That is where it was copied";
        return;
    }
    if (LIST_FULL)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
    if (x + width > MaxX * 2 + 2)
        width = MaxX * 2 + 2 - x;
    if (z + height > MaxZ * 2 + 2)
        height = MaxZ * 2 + 2 - z;
    if (x + width > LOCAL_COORDINATE_MAX + 1 || z + height > LOCAL_COORDINATE_MAX + 1)
    {
        // (The ordinary build's entries count a stamp's quarter cells in bytes.)
        Notice = "Stamps: cells 0-127 only";
        return;
    }
    // Each cell it touches may need a new picture in the map's table.
    for (room = LOCAL_PAINT_PICTURES; room > 0; room--, table += 2)
    {
        if ((table[0] & table[1]) == 0xffffffff)
            break;
    }
    if (room < ((width + 2) >> 1) * ((height + 2) >> 1))
    {
        Notice = "No room: 4095 cell pictures";
        return;
    }
#if GS_BIGSAVE
    // Into the ring: the place is grown first, and the cells count anew.
    room = edRing(edRingSides(x >> 1, z >> 1, (x + width - 1) >> 1, (z + height - 1) >> 1));
    if (room < 0)
        return;
    x = CursorX * 2 + QuarterX;
    z = CursorZ * 2 + QuarterZ;
#endif
    entry             = (LOCAL_STAMP *)&List.edits[List.count++];
    entry->map        = MAP_EDITS_LOCAL_ENTRY(LOCAL_EDIT_STAMP, MainRoutineStateWork.mapId);
    entry->srcColumn  = STAMP_X;
    entry->srcRow     = STAMP_Z;
    entry->destColumn = x;
    entry->destRow    = z;
    entry->size       = (width - 1) | (height - 1) << 4;
    entry->layer      = PAINT_LAYER;
#if GS_BIGSAVE
    // (Laid as the editor opens again on the grown place.)
    Dirty = 1;
    if (room > 0)
        return;
#endif
    scLocalEditPaste((const LOCAL_EDIT *)entry);
    Dirty  = 1;
    Notice = edDoneNotice("Stamped");
}

#if GS_BIGSAVE
// The editor build's sheet and pixel editor read L and R as they are let go, so that they can
// also be held for another button: the ones let go this tick, or none if A, B, SELECT or START
// went down while one was held.
static Uint32 edLift(Uint32 keys, Uint32 push)
{
    Uint32 lift = KeysLast & ~keys & (KEY_L | KEY_R);

    KeysLast = keys;
    if ((push & (KEY_A | KEY_B | KEY_SELECT | KEY_START)) && (keys & (KEY_L | KEY_R)))
        KeysChord = 1;
    if (KeysChord)
        lift = 0;
    if (!(keys & (KEY_L | KEY_R)))
        KeysChord = 0;
    return lift;
}

// The char block a layer's tile 0 is in.
static Sint32 edCharBase(Sint32 layer)
{
    Uint32 control = layer == 0 ? REG_BG3CNT : layer == 1 ? REG_BG2CNT : REG_BG1CNT;

    return (control >> 2) & 3;
}

// The painted layer's tile `slot` (of its 1,024) counted from char block 1's first, or -1 for one
// outside the map's three sheets.
static Sint32 edSheetTile(Uint32 slot)
{
    Sint32 tile = (edCharBase(PAINT_LAYER) - 1) * MAP_TILE_SHEET_SLOTS + (Sint32)(slot & TILE_NUMBER);

    return tile < 0 || tile >= SHEET_TILES ? -1 : tile;
}

static Uint32 *edTilePixels(Sint32 tile)
{
    return (Uint32 *)((Uint8 *)BG_CHAR_BLOCK(1) + tile * 32);
}

// Finds which tiles the map's pictures show (the table in RAM, with the pictures paints have
// added; a picture's tile is counted in every char block a shown layer starts at) and which the
// tileset animations write to (each animation's script from its start to the stream's end).
static void edTileSurvey(void)
{
    MAP_STATE    *map      = RamHeapSlots->mapGrid;
    const Uint16 *pictures = (const Uint16 *)RamMapBlocks;
    Uint32        bases    = 0;
    Uint32        i, base;

    for (i = 0; i < sizeof(TileUsed); i++)
        TileUsed[i] = TileAnimated[i] = 0;
    for (i = 0; i < 3; i++)
    {
        if (map->enabled[i] != 0)
            bases |= 1 << edCharBase(i);
    }
    for (i = 0; i < LOCAL_PAINT_PICTURES * 4; i++)
    {
        Uint32 tile = pictures[i];

        if (tile == 0xffff)
            continue;
        tile &= TILE_NUMBER;
        // (A layer may start in the screen's own tiles, char block 0: its second 512 are sheet A.)
        for (base = 0; base <= 3; base++)
        {
            Uint32 at = (base - 1) * MAP_TILE_SHEET_SLOTS + tile;

            if ((bases & (1 << base)) && at < SHEET_TILES)
                TileUsed[at >> 3] |= 1 << (at & 7);
        }
    }
    for (i = 0; i < sizeof(map->animation) / sizeof(map->animation[0]); i++)
    {
        const Uint16 *script = map->animation[i].start;
        Sint32        guard;

        if (script == NULL)
            continue;
        for (guard = 0; guard < 512 && *script != 0xffff; guard++)
        {
            if (*script >= 0xfd00)
                script++; // a jump, or the next animation's marker
            else
            {
                Uint32 at;

                for (at = script[2]; at < (Uint32)script[2] + script[1] && at < SHEET_TILES; at++)
                    TileAnimated[at >> 3] |= 1 << (at & 7);
                script += 4;
            }
        }
    }
}

// The pixel editor: the sheet's tile `pen` (its slot and the palette row it is seen with) drawn
// eight times its size on the painted layer's screen map, a pixel a tile of one colour; under it
// the row's 16 colours with a mark under the one chosen; beside it the tile itself, alone and
// three by three. The tiles of one colour, the mark and an empty tile are made in 18 slots of the
// layer's tiles for the while (not the tile's own, nor any the animations write) and put back
// after. The pad moves over the pixels, A (held, too) sets the pixel to the colour chosen, B
// chooses the pixel's colour, L and R the colour before and after, SELECT the next palette row
// to see it with, L+B the tile as it was when opened, L+SELECT the ROM's own, START leaves.
// Every change is written to VRAM as it is made, so the tile itself shows it, here and on the map;
// as the editor is left a changed tile goes to the store (fdMapTileStore). Colour 0 is clear: its
// tile has a dot of the row's lightest colour in its middle. Returns what to say, or 0.
static const char *edPixels(Uint32 pen)
{
    MAP_LAYER  *layer   = edLayer();
    Uint16     *screen  = (Uint16 *)BG_SCREEN_BLOCK(5 + PAINT_LAYER);
    Uint32      slot    = pen & TILE_NUMBER;
    Sint32      tile    = edSheetTile(slot);
    Uint32      row     = pen >> TILE_ROW_SHIFT;
    Sint32      first   = tile - (Sint32)slot; // the layer's tile 0
    const char *note    = 0;
    Sint32      x       = 0;
    Sint32      z       = 0;
    Uint32      colour  = 1;
    Sint32      held    = 0;
    Sint32      tick    = 0;
    Sint32      changed = 0;
    Uint32     *pixels, *scratch;
    Sint32      at, i;

    if (tile < 0)
        return "Not a tile of the sheets";
    if (TILE_BIT(TileAnimated, tile))
        return "Animated tile: not drawn";
    // (A layer that starts in the screen's own tiles, or ends in the sprites', has part of its
    // 1,024 outside the sheets.)
    for (at = TILE_NUMBER + 1 - PIXEL_SCRATCH; at >= 0; at--)
    {
        for (i = 0; i < PIXEL_SCRATCH; i++)
        {
            if (at + i == (Sint32)slot || first + at + i < 0 || first + at + i >= SHEET_TILES
                || TILE_BIT(TileAnimated, first + at + i))
                break;
        }
        if (i == PIXEL_SCRATCH)
            break;
    }
    if (at < 0)
        return "No room to show it";
    pixels  = edTilePixels(tile);
    scratch = edTilePixels(first + at);
    for (i = 0; i < PIXEL_SCRATCH * 8; i++)
        PixelSaved[i] = scratch[i];
    for (i = 0; i < 8; i++)
        PixelWork[i] = PixelOpened[i] = pixels[i];
    for (;;)
    {
        Sint32        baseX   = (FIXEDtoINT(layer->x) + 7) >> 3;
        Sint32        baseZ   = ((FIXEDtoINT(layer->y) + 7) >> 3) + (PanelRow == 0 ? PANEL_TILE_ROWS : 0);
        const Uint16 *colours = (const Uint16 *)BG_PLTT + row * 16;
        Uint32        light   = 1;
        Uint32        most    = 0;
        Uint32        keys, push, lift;
        Sint32        j;
        char         *out;

        // The row's lightest colour, for the dot of the clear tile and the mark.
        for (i = 1; i < 16; i++)
        {
            Uint32 sum = (colours[i] & 31) + (colours[i] >> 5 & 31) + (colours[i] >> 10 & 31);

            if (sum > most)
            {
                most  = sum;
                light = i;
            }
        }
        for (i = 0; i < PIXEL_SCRATCH * 8; i++)
            scratch[i] = i < 16 * 8 ? (i >> 3) * 0x11111111 : 0;
        scratch[3] = scratch[4] = light * 0x00011000;
        scratch[16 * 8 + 0]     = light * 0x00011000;
        scratch[16 * 8 + 1]     = light * 0x00111100;
        scratch[16 * 8 + 2]     = light * 0x01111110;
        scratch[16 * 8 + 3]     = light * 0x11111111;
#define AT(column, line) screen[((baseZ + (line)) & 31) * 32 + ((baseX + (column)) & 31)]
        for (i = 0; i < 32 * 32; i++)
            screen[i] = at + 17;
        for (i = 0; i < 8; i++)
        {
            for (j = 0; j < 8; j++)
                AT(1 + j, 1 + i) = row << TILE_ROW_SHIFT | (at + (PixelWork[i] >> (j * 4) & 15));
        }
        for (i = 0; i < 16; i++)
            AT(1 + i, 10) = row << TILE_ROW_SHIFT | (at + i);
        AT(1 + colour, 11) = row << TILE_ROW_SHIFT | (at + 16);
        AT(12, 2)          = row << TILE_ROW_SHIFT | slot;
        for (i = 0; i < 9; i++)
            AT(15 + i % 3, 1 + i / 3) = row << TILE_ROW_SHIFT | slot;
        mnWindowSpriteRedrawSavedRect(Panel);
        out    = edPutString(Line, "Tile ");
        out    = edPutNumber(out, slot);
        *out++ = '/';
        out    = edPutNumber(out, row);
        out    = edPutString(out, "  ");
        out    = edPutNumber(out, x);
        *out++ = ',';
        out    = edPutNumber(out, z);
        if (colour == 0)
            out = edPutString(out, "  clear");
        else
        {
            out = edPutString(out, "  colour ");
            out = edPutNumber(out, colour);
        }
        *out = 0;
        mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
        mnTextDrawStringInWindow((Uint8 *)"A draw B pick up L,R colour", (Sint32)Panel, 0, 16);
        mnTextDrawStringInWindow((Uint8 *)(note != 0             ? note
                                           : ((tick >> 7) & 1) ? "L+B undo  L+SEL ROM's tile"
                                                                : "SEL palette row  START done"),
                                 (Sint32)Panel, 0, 32);
        do
        {
            REG_WIN1H = 0;
            edMark((baseX + 1 + x) * 8 - FIXEDtoINT(layer->x), (baseZ + 1 + z) * 8 - FIXEDtoINT(layer->y), 8, 8,
                   (tick >> 4) & 1);
            sySynch(1);
            tick++;
            keys = PerWork.data;
            push = PerWork.push;
            lift = edLift(keys, push);
            if (keys & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
                held++;
            else
                held = 0;
        } while (!(push & (KEY_A | KEY_B | KEY_SELECT | KEY_START)) && lift == 0
                 && !(held == 1 || (held > 20 && (held & 3) == 0)) && (tick & 127) != 0);
#undef AT

        if (push & KEY_START)
            break;
        if (push & (KEY_A | KEY_B | KEY_SELECT))
            note = 0;
        if (push & KEY_SELECT)
        {
            if (!(keys & KEY_L))
                row = (row + 1) % TILE_ROWS;
            else if (scMapTileRom(tile, PixelWork))
                note = "The ROM's own tile";
        }
        if (push & KEY_B)
        {
            if (keys & KEY_L)
            {
                for (i = 0; i < 8; i++)
                    PixelWork[i] = PixelOpened[i];
                note = "As it was";
            }
            else
                colour = PixelWork[z] >> (x * 4) & 15;
        }
        if (lift & KEY_R)
            colour = (colour + 1) & 15;
        if (lift & KEY_L)
            colour = (colour + 15) & 15;
        if (held == 1 || (held > 20 && (held & 3) == 0))
        {
            if ((keys & KEY_LEFT) && x > 0)
                x--;
            if ((keys & KEY_RIGHT) && x < 7)
                x++;
            if ((keys & KEY_UP) && z > 0)
                z--;
            if ((keys & KEY_DOWN) && z < 7)
                z++;
        }
        if ((keys & (KEY_A | KEY_L | KEY_R)) == KEY_A)
            PixelWork[z] = (PixelWork[z] & ~(15 << (x * 4))) | colour << (x * 4);
        for (i = 0; i < 8; i++)
            pixels[i] = PixelWork[i];
    }
    for (i = 0; i < PIXEL_SCRATCH * 8; i++)
        scratch[i] = PixelSaved[i];
    for (i = 0; i < 8; i++)
    {
        if (PixelWork[i] != PixelOpened[i])
            changed = 1;
    }
    note = 0;
    if (changed)
    {
        // (The layer is hidden while the cartridge is written: its screen map still names the
        // slots the colour squares were in.)
        Uint16 shown = REG_DISPCNT;
        Sint32 result;

        REG_DISPCNT = shown & ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        mnWindowSpriteRedrawSavedRect(Panel);
        mnTextDrawStringInWindow((Uint8 *)"Keeping the tile...", (Sint32)Panel, 0, 16);
        sySynch(2);
        result      = scMapTileStore(tile, PixelWork);
        REG_DISPCNT = shown;

        note = "Tile kept";
        if (result != 0)
        {
            // Not kept: the tile as it was, so that what shows is what the store has.
            for (i = 0; i < 8; i++)
                pixels[i] = PixelOpened[i];
            note = result == 2 ? "No room: tile not kept" : "Save failed: tile not kept";
        }
        scMapStoreRoom(StoreRoom);
    }
    return note;
}
#endif

// The sheet: the 1,024 tiles the painted layer can show, drawn on that layer's own screen map
// with the pen's palette row and flips, the other layers hidden. The pad moves over it (the sheet
// scrolls under the panel's 12 free rows), L and R change the palette row, SELECT and START flip,
// A takes the tile for the pen and B leaves the pen as it was.
// The editor build's sheet says of the tile whether a picture of the map shows it (`used`, `free`)
// or the animations write it (`anim`), and has more keys: L+A draws the tile (edPixels); R+A names
// the tile as a source and, on another, copies the source's pixels into that one, which goes to
// the store as a drawn tile does; R+SELECT moves to the next free tile. So that L and R can be
// held, they change the palette row as they are let go.
static void edPicker(void)
{
    MAP_LAYER *layer  = edLayer();
    Uint16    *screen = (Uint16 *)BG_SCREEN_BLOCK(5 + PAINT_LAYER);
    Uint16     shown  = REG_DISPCNT;
    Uint32     pen    = Pen->tile;
    Uint32     drawn  = 0xffffffff;
    Sint32     viewX  = 0;
    Sint32     viewZ  = 0;
    Sint32     held   = 0;
    Sint32     tick   = 0;
#if GS_BIGSAVE
    const char *note   = 0;
    Sint32      source = -1;
    Uint32      lift;

    edTileSurvey();
    KeysLast  = PerWork.data;
    KeysChord = 1;
#endif

    REG_DISPCNT = (shown & ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON))
                | DISPCNT_BG3_ON >> PAINT_LAYER;
    for (;;)
    {
        Sint32 x = pen & (SHEET_SIDE - 1);
        Sint32 z = (pen & TILE_NUMBER) / SHEET_SIDE;
        // The first whole tile of the screen map the screen shows, and of the rows beside the panel.
        Sint32 baseX = (FIXEDtoINT(layer->x) + 7) >> 3;
        Sint32 baseZ = ((FIXEDtoINT(layer->y) + 7) >> 3) + (PanelRow == 0 ? PANEL_TILE_ROWS : 0);
        Uint32 state;
        Uint32 keys, push;
        char  *out;

        if (x < viewX)
            viewX = x;
        if (x >= viewX + SHEET_COLUMNS)
            viewX = x - SHEET_COLUMNS + 1;
        if (z < viewZ)
            viewZ = z;
        if (z >= viewZ + SHEET_ROWS)
            viewZ = z - SHEET_ROWS + 1;
        state = (pen & ~TILE_NUMBER) | viewX | viewZ << 5 | (baseX & 31) << 16 | (baseZ & 31) << 21;
        if (state != drawn)
        {
            Sint32 i, j;

            for (i = 0; i < SHEET_SIDE; i++)
            {
                for (j = 0; j < SHEET_SIDE; j++)
                    screen[((baseZ + i) & 31) * 32 + ((baseX + j) & 31)] =
                        (pen & ~TILE_NUMBER)
                        | (((viewZ + i) & 31) * SHEET_SIDE + ((viewX + j) & 31));
            }
            drawn = state;
        }
        mnWindowSpriteRedrawSavedRect(Panel);
        out = edPutString(Line, "Tile ");
        out = edPutNumber(out, pen & TILE_NUMBER);
#if GS_BIGSAVE
        out = edPutString(out, " pal ");
        out = edPutNumber(out, pen >> TILE_ROW_SHIFT);
        if (pen & (TILE_FLIP_H | TILE_FLIP_V))
            out = edPutString(out, " flip ");
        if (pen & TILE_FLIP_H)
            *out++ = 'h';
        if (pen & TILE_FLIP_V)
            *out++ = 'v';
        {
            Sint32 here = edSheetTile(pen);

            out = edPutString(out, here < 0                         ? "  -"
                                   : TILE_BIT(TileAnimated, here) ? "  anim"
                                   : TILE_BIT(TileUsed, here)     ? "  used"
                                                                  : "  free");
        }
        *out = 0;
        mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
        mnTextDrawStringInWindow((Uint8 *)"L,R palette  SEL,START flip", (Sint32)Panel, 0, 16);
        mnTextDrawStringInWindow((Uint8 *)(note != 0             ? note
                                           : ((tick >> 7) & 1) ? "R+A copy  R+SEL next free"
                                                                : "A take B cancel L+A draw"),
                                 (Sint32)Panel, 0, 32);
#else
        out = edPutString(out, "  palette ");
        out = edPutNumber(out, pen >> TILE_ROW_SHIFT);
        if (pen & TILE_FLIP_H)
            out = edPutString(out, "  flip h");
        if (pen & TILE_FLIP_V)
            out = edPutString(out, (pen & TILE_FLIP_H) ? "v" : "  flip v");
        *out = 0;
        mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
        mnTextDrawStringInWindow((Uint8 *)"L,R palette  SEL,START flip", (Sint32)Panel, 0, 16);
        mnTextDrawStringInWindow((Uint8 *)"A take  B cancel", (Sint32)Panel, 0, 32);
#endif
        do
        {
            REG_WIN1H = 0;
            edMark((baseX + x - viewX) * 8 - FIXEDtoINT(layer->x),
                   (baseZ + z - viewZ) * 8 - FIXEDtoINT(layer->y), 8, 8, (tick >> 4) & 1);
            sySynch(1);
            tick++;
            keys = PerWork.data;
            push = PerWork.push;
            if (keys & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
                held++;
            else
                held = 0;
#if GS_BIGSAVE
            lift = edLift(keys, push);
        } while ((push & ~(KEY_L | KEY_R)) == 0 && lift == 0 && !(held > 20 && (held & 3) == 0)
                 && (tick & 127) != 0);

        if (push & (KEY_A | KEY_B | KEY_SELECT | KEY_START))
            note = 0;
        if ((push & KEY_A) && (keys & KEY_L))
        {
            note  = edPixels(pen);
            drawn = 0xffffffff;
            continue;
        }
        if ((push & KEY_A) && (keys & KEY_R))
        {
            Sint32 here = edSheetTile(pen);

            if (here < 0)
                note = "Not a tile of the sheets";
            else if (source < 0 || source == here)
            {
                source = source == here ? -1 : here;
                note   = source < 0 ? "No source now" : "Source: R+A on a slot to fill";
            }
            else if (TILE_BIT(TileAnimated, here))
                note = "Animated tile: not drawn";
            else
            {
                Uint32 *to = edTilePixels(here);
                Uint32  was[8];
                Sint32  i, result;

                for (i = 0; i < 8; i++)
                {
                    was[i]       = to[i];
                    PixelWork[i] = to[i] = edTilePixels(source)[i];
                }
                result = scMapTileStore(here, PixelWork);
                note   = TILE_BIT(TileUsed, here) ? "Copied over a tile in use" : "Copied to the free slot";
                if (result != 0)
                {
                    for (i = 0; i < 8; i++)
                        to[i] = was[i];
                    note = result == 2 ? "No room: tile not kept" : "Save failed: tile not kept";
                }
                scMapStoreRoom(StoreRoom);
                source = -1;
            }
            continue;
        }
        if ((push & KEY_SELECT) && (keys & KEY_R))
        {
            Uint32 i;

            note = "No free tile";
            for (i = 1; i < TILE_NUMBER + 1; i++)
            {
                Sint32 other = edSheetTile(pen + i);

                if (other >= 0 && !TILE_BIT(TileUsed, other) && !TILE_BIT(TileAnimated, other))
                {
                    pen  = (pen & ~TILE_NUMBER) | ((pen + i) & TILE_NUMBER);
                    note = 0;
                    break;
                }
            }
            continue;
        }
        // (L and R: as they are let go.)
        push = (push & ~(KEY_L | KEY_R)) | lift;
#else
        } while (push == 0 && !(held > 20 && (held & 3) == 0));
#endif

        if (push & KEY_A)
        {
            Pen->tile     = pen;
            Pen->quarter &= ~LOCAL_PEN_STAMP;
            break;
        }
        if (push & KEY_B)
            break;
        if (push & KEY_SELECT)
            pen ^= TILE_FLIP_H;
        if (push & KEY_START)
            pen ^= TILE_FLIP_V;
        if (push & (KEY_L | KEY_R))
        {
            Sint32 row = (pen >> TILE_ROW_SHIFT) + ((push & KEY_R) ? 1 : TILE_ROWS - 1);

            pen = (pen & ~(15 << TILE_ROW_SHIFT)) | (row % TILE_ROWS) << TILE_ROW_SHIFT;
        }
        if ((keys & KEY_LEFT) && x > 0)
            pen--;
        if ((keys & KEY_RIGHT) && x < SHEET_SIDE - 1)
            pen++;
        if ((keys & KEY_UP) && z > 0)
            pen -= SHEET_SIDE;
        if ((keys & KEY_DOWN) && z < SHEET_SIDE - 1)
            pen += SHEET_SIDE;
    }
    REG_DISPCNT = (REG_DISPCNT & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON)) | shown;
    edRedraw();
}

// A notice with a checkpoint's number in it.
static void edNoticeCheckpoint(const char *before, Sint32 number, const char *after)
{
    char *out = NoticeLine;

    out    = edPutString(out, before);
    out    = edPutNumber(out, number);
    out    = edPutString(out, after);
    *out   = 0;
    Notice = NoticeLine;
}

// Sets a checkpoint: an entry that marks the list as it stands, for edForget to go back to.
static void edCheckpoint(void)
{
    Sint32      count;
    Sint32      last = edLastCheckpoint(&count);

    if (last == (Sint32)TOTAL - 1)
    {
        Notice = last < 0 ? "No edits to checkpoint" : "No edits since the last one";
        return;
    }
    if (LIST_FULL)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
#if GS_BIGSAVE
    {
        static const LOCAL_EDIT mark = {MAP_EDITS_CHECKPOINT, 0, 0, 0, 0, 0, 0};

        List.edits[List.count++] = mark;
    }
#else
    {
        WORLD_EDIT *entry = &List.edits[List.count++];

        entry->column           = MAP_EDITS_CHECKPOINT;
        entry->row              = MAP_EDITS_CHECKPOINT;
        *(Uint32 *)entry->tiles = 0;
    }
#endif
    Dirty                   = 1;
#if GS_BIGSAVE
    CheckLast = TOTAL - 1;
    CheckCount++;
#endif
    edNoticeCheckpoint("Checkpoint ", count + 1, " set");
}

// The second corner: the rectangle between the corners is the one copied. Nothing is read yet; a
// paste copies the cells as they then are.
static void edCopy(void)
{
    Uint8 *clip = MainRoutineStateWork.editorClip;

    Sint32 x    = AnchorX < CursorX ? AnchorX : CursorX;
    Sint32 z    = AnchorZ < CursorZ ? AnchorZ : CursorZ;

    AnchorX += CursorX - 2 * x + 1; // the width
    AnchorZ += CursorZ - 2 * z + 1;
#if GS_BIGSAVE
    if (edRingSides(x, z, x + AnchorX - 1, z + AnchorZ - 1))
    {
        AnchorX = -1;
        Notice  = "New ground: nothing to copy";
        return;
    }
#endif
    // (An entry's width and height are bytes; and the ordinary build's columns and rows.)
    if (AnchorX > 255 || AnchorZ > 255 || x > LOCAL_COORDINATE_MAX || z > LOCAL_COORDINATE_MAX)
    {
        AnchorX = -1;
        Notice  = "Copies: 255 cells at most";
        return;
    }
    EDITOR_WIDE_SET(clip[0], EDITOR_HIGH_CLIP_COLUMN, x);
    EDITOR_WIDE_SET(clip[1], EDITOR_HIGH_CLIP_ROW, z);
    clip[2] = AnchorX;
    clip[3] = AnchorZ;
    AnchorX = -1;
    Notice  = "Copied";
}

// Pastes the rectangle copied with its top left at the cursor, cut at the map's edge: the cells
// are copied in the mode's layers and the list takes an entry.
static void edPaste(void)
{
    Uint8      *clip   = MainRoutineStateWork.editorClip;
    Sint32      width  = clip[2];
    Sint32      height = clip[3];
    LOCAL_EDIT *entry;
#if GS_BIGSAVE
    Sint32      ring;
#endif

    if (width == 0)
    {
        Notice = "Nothing copied yet";
        return;
    }
    if (CursorX == CLIP_X && CursorZ == CLIP_Z)
    {
        Notice = "That is where it was copied";
        return;
    }
    if (LIST_FULL)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
    if (CursorX + width > MaxX + 1)
        width = MaxX + 1 - CursorX;
    if (CursorZ + height > MaxZ + 1)
        height = MaxZ + 1 - CursorZ;
#if !GS_BIGSAVE
    // (The ordinary build's entries count columns and rows in bytes.)
    if (CursorX > LOCAL_COORDINATE_MAX || CursorZ > LOCAL_COORDINATE_MAX)
    {
        Notice = "Past cell 255: editor build";
        return;
    }
#endif
#if GS_BIGSAVE
    // Into the ring: the place is grown first, and the cells count anew.
    ring = edRing(edRingSides(CursorX, CursorZ, CursorX + width - 1, CursorZ + height - 1));
    if (ring < 0)
        return;
#endif
    entry             = (LOCAL_EDIT *)&List.edits[List.count++];
    entry->map        = MAP_EDITS_LOCAL_ENTRY(MainRoutineStateWork.editorMode, MainRoutineStateWork.mapId);
    entry->srcColumn  = CLIP_X;
    entry->srcRow     = CLIP_Z;
    entry->destColumn = CursorX;
    entry->destRow    = CursorZ;
    entry->width      = width;
    entry->height     = height;
#if GS_BIGSAVE
    // (Laid as the editor opens again on the grown place.)
    Dirty = 1;
    if (ring > 0)
        return;
#endif
    scLocalEditPaste(entry);
    Dirty  = 1;
    Notice = "Pasted";
}

// Writes the list to the cartridge if it has changed.
static void edSave(void)
{
    if (!Dirty)
        return;
    Notice = "Saving the edits...";
    edDrawPanel();
    sySynch(2);
    if (scMapEditsWrite(&List) != 0)
    {
        Notice = "Save failed! Press A";
        edDrawPanel();
        do
            sySynch(1);
        while (!(PerWork.push & KEY_A));
    }
    Dirty = 0;
}

#if GS_BIGSAVE
// The editor build: whether the list can take an entry. A List with its 510 taken is written to
// the store and read again, its last 254 entries, while the store has room.
static Sint32 edRoom(void)
{
    if (TOTAL >= StoreRoom[0])
        return 0;
    if (List.count >= MAP_EDITS_MAX)
    {
        Notice = "Saving the edits...";
        edDrawPanel();
        sySynch(2);
        if (scMapEditsWrite(&List) != 0)
            return 0;
        Dirty = 0;
        scMapEditsRead(&List);
    }
    return 1;
}
#endif

// Takes the last paste back, if the list's last entry is one of this map's: the entry is dropped
// and the editor opens again, on the map loaded with what is left. Returns 1 when it leaves.
static Sint32 edUndo(void)
{
    const LOCAL_EDIT *last = (const LOCAL_EDIT *)&List.edits[List.count - 1];

    if (List.count == 0 || !MAP_EDITS_IS_LOCAL(last->map)
        || (last->map & MAP_EDITS_LOCAL_MAP_MASK) != (Uint32)MainRoutineStateWork.mapId)
    {
        Notice = "Nothing to undo here";
        return 0;
    }
    List.count--;
    Dirty                           = 1;
    MainRoutineStateWork.editorNote = NOTE_UNDONE;
    return 1;
}

// Goes back to the last checkpoint, after asking: the edits made since are forgotten and the
// checkpoint with them, so that the next time goes back to the one before. With no checkpoint
// every edit is forgotten, the World Map's too. Returns 1 when it leaves, to open again.
static Sint32 edForget(void)
{
    Uint32 push;
    Sint32 count;
    Sint32 last = edLastCheckpoint(&count);

    if (last < 0)
        Notice = "Forget ALL edits? A yes B no";
    else
        edNoticeCheckpoint("To checkpoint ", count, "? A yes B no");
    edDrawPanel();
    do
    {
        sySynch(1);
        push = PerWork.push;
    } while (!(push & (KEY_A | KEY_B)));
    Notice = 0;
    if (!(push & KEY_A))
        return 0;
#if GS_BIGSAVE
    // (The checkpoint may lie before List's first entry: the store is then cut there.)
    {
        Uint32 end = last < 0 ? 0 : last;

        if (end >= MAP_STORE_BASE(&List))
            List.count = end - MAP_STORE_BASE(&List);
        else
        {
            MAP_STORE_BASE(&List) = end;
            List.count            = 0;
        }
    }
#else
    List.count                      = last < 0 ? 0 : last;
#endif
    Dirty                           = 1;
    MainRoutineStateWork.editorNote = last < 0 ? NOTE_FORGOTTEN : NOTE_BACK;
    return 1;
}

#if GS_BIGSAVE
// Run-time chunks (book1/map_edits.h; the editor build, a joined place).

// As a row of chunks on the north or a column on the west is added or taken back the place's
// cells count anew: the cursor, the rectangle copied and the stamp taken move with them.
static void edShift(Sint32 side, Sint32 change)
{
    Uint8 *clip = MainRoutineStateWork.editorClip;
    Sint32 x    = side == SEAM_SIDE_WEST ? change * SEAM_CHUNK : 0;
    Sint32 z    = side == SEAM_SIDE_NORTH ? change * SEAM_CHUNK : 0;
    Sint32 stamp;

    if ((x | z) == 0)
        return;
    // (A cursor on a row or a column taken back is in the ring now, or at the edge: edMove.)
    CursorX += x;
    CursorZ += z;
    if (clip[2] != 0)
    {
        Sint32 column = CLIP_X + x;
        Sint32 row    = CLIP_Z + z;

        if ((Uint32)column > LOCAL_COORDINATE_MAX || (Uint32)row > LOCAL_COORDINATE_MAX)
            clip[2] = 0;
        EDITOR_WIDE_SET(clip[0], EDITOR_HIGH_CLIP_COLUMN, column);
        EDITOR_WIDE_SET(clip[1], EDITOR_HIGH_CLIP_ROW, row);
    }
    stamp = STAMP_X + x * 2;
    if ((Uint32)stamp > LOCAL_COORDINATE_MAX)
        Pen->quarter &= ~LOCAL_PEN_STAMP;
    EDITOR_WIDE_SET(Pen->stampColumn, EDITOR_HIGH_STAMP_COLUMN, stamp);
    stamp = STAMP_Z + z * 2;
    if ((Uint32)stamp > LOCAL_COORDINATE_MAX)
        Pen->quarter &= ~LOCAL_PEN_STAMP;
    EDITOR_WIDE_SET(Pen->stampRow, EDITOR_HIGH_STAMP_ROW, stamp);
}

// Adds (change 1) or takes back (-1) a row or a column of chunks on `side`. The list is written
// first, since the store's entries are moved when the place's cells move, and read again after.
// Returns 1 when done; else 0, and the notice says why not.
static Sint32 edGrowDo(Sint32 side, Sint32 change)
{
    static const char *const refusals[7] = {
        0,
        "Only a joined place grows",
        "No more: 63 across, 8 down",
        "No: edits would leave reach",
        "No added chunks on that side",
        "Not empty: edits touch them",
        "The save could not be written",
    };
    Sint32 result;

    edSave();
    Notice = change > 0 ? "Adding chunks..." : "Removing chunks...";
    edDrawPanel();
    sySynch(2);
    result = scMapStoreGrow(MainRoutineStateWork.mapId, side, change);
    // (The store may have been written again: the list is read as the editor opens.)
    scMapEditsRead(&List);
    Notice = refusals[result];
    if (result != MAP_GROW_DONE)
        return 0;
    edShift(side, change);
    return 1;
}

// The hand-made way: asked with L and R held as the pad is pushed outward at or past the place's
// outermost row or column on `side`. A adds a row or a column of empty chunks all along that
// side, SELECT takes the outermost one back if it was added in the game and no edit reads from
// it or writes to it, B does neither. Returns 1 when it leaves, to open again on the place as it
// now is.
static Sint32 edGrow(Sint32 side)
{
    static const char *const sides[4] = {"North", "South", "West", "East"};
    char  *out = NoticeLine;
    Uint32 push;

    out    = edPutString(out, sides[side]);
    out    = edPutString(out, ": A add, SELECT remove");
    *out   = 0;
    Notice = NoticeLine;
    edDrawPanel();
    do
    {
        sySynch(1);
        push = PerWork.push;
    } while (!(push & (KEY_A | KEY_B | KEY_SELECT)));
    Notice = 0;
    if ((push & KEY_B) || !edGrowDo(side, (push & KEY_A) ? 1 : -1))
        return 0;
    MainRoutineStateWork.editorNote = (push & KEY_A) ? NOTE_GROWN : NOTE_SHRUNK;
    return 1;
}

// The ring: an edit is about to write cells on the sides given (edRingSides). Returns 0 with
// none, the cells being the place's own. Else the place is grown on each side, the cursor, the
// rectangle copied and the stamp moving with the cells, and the editor is to open again (Again):
// 1, and the caller adds its entry to the list without laying it on the grid, which the loader
// does as the place is loaded again; or -1 when the list is full or a side could not be added
// (the notice says which), and no entry is to be made.
static Sint32 edRing(Uint32 sides)
{
    Uint32 grown = 0;
    Sint32 side;

    if (sides == 0)
        return 0;
    if (LIST_FULL)
    {
        Notice = "Full! Send the save, forget";
        return -1;
    }
    for (side = 0; side < 4; side++)
    {
        if (!(sides & (1 << side)))
            continue;
        if (!edGrowDo(side, 1))
            break;
        grown |= 1 << side;
    }
    if (grown != 0)
    {
        MainRoutineStateWork.editorNote = NOTE_RING + grown;
        Again                           = 1;
    }
    return grown == sides ? 1 : -1;
}

// As the editor is left for the scene: the outermost rows and columns of run-time chunks that
// hold nothing are given back, each side until its outermost holds something (syMapStoreGrow
// refuses one an entry reads from or writes to, and one the ROM has). The stamp taken moves with
// the cells.
static void edGiveBack(void)
{
    Sint32 side;

    for (side = 0; side < 4; side++)
    {
        while (scMapStoreGrow(MainRoutineStateWork.mapId, side, -1) == MAP_GROW_DONE)
            edShift(side, -1);
    }
}

// What to say when the cursor is at the end of what it can reach on a side of a joined place:
// the ring's own end, or why the place has no ring there.
static const char *edEdge(Sint32 side)
{
    Sint32 rows   = side < SEAM_SIDE_WEST;
    Sint32 chunks = ((rows ? GroundMaxZ : GroundMaxX) + SEAM_CHUNK) / SEAM_CHUNK;

    if (side == SEAM_SIDE_NORTH ? MinZ < GroundMinZ
        : side == SEAM_SIDE_SOUTH ? MaxZ > GroundMaxZ
        : side == SEAM_SIDE_WEST ? MinX < GroundMinX
                                 : MaxX > GroundMaxX)
        return "Lay an edit to go further";
    if (chunks >= (rows ? MAP_STORE_CHUNKS_HIGH : MAP_STORE_CHUNKS_WIDE))
        return rows ? "No more rows: 8 chunks down" : "No more columns: 63 across";
    return "No new ground on this side";
}
#endif

Sint32 scInit(void)
{
    MAIN_ROUTINE_STATE *party  = &MainRoutineStateWork;
    FIELD_STATE        *state  = RamHeapSlots->fieldState;
    MAP_STATE          *map    = RamHeapSlots->mapGrid;
    ACTOR              *leader = fdActorGetById(party->leaderActorId);
    Sint32              held   = 0;
    Sint32              tick   = 0;
    Sint32              again  = 0;

    // Nobody on the map.
    leader->scaleX = 0;
    fdActorSetSpriteFlags(leader, 0);
    AnchorX   = -1;
    SelX      = -1;
    Dirty     = 0;
    HelpShown = 0;
    Panel     = 0;
#if GS_BIGSAVE
    Again     = 0;
#endif
    Notice    = party->editorNote == NOTE_UNDONE      ? "Undone"
                : party->editorNote == NOTE_FORGOTTEN ? "All edits forgotten"
                : party->editorNote == NOTE_BACK      ? "Back at the checkpoint"
#if GS_BIGSAVE
                : party->editorNote == NOTE_GROWN     ? "Chunks added"
                : party->editorNote == NOTE_SHRUNK    ? "Chunks removed"
#endif
                                                      : 0;
#if GS_BIGSAVE
    if (party->editorNote >= NOTE_RING)
    {
        // Grown under an edit in the ring: on which sides.
        static const char *const sides[4] = {"north", "south", "west", "east"};
        char  *out = edPutString(NoticeLine, "Grown ");
        Sint32 side, said = 0;

        for (side = 0; side < 4; side++)
        {
            if (party->editorNote & (1 << side))
            {
                if (said++)
                    out = edPutString(out, ", ");
                out = edPutString(out, sides[side]);
            }
        }
        *out   = 0;
        Notice = NoticeLine;
    }
#endif
    if (party->editorMode >= MODE_COUNT)
        party->editorMode = LOCAL_EDIT_ALL;
    if (Pen->magic != LOCAL_PEN_MAGIC)
    {
        Pen->magic   = LOCAL_PEN_MAGIC;
        Pen->tile    = 0;
        Pen->quarter = 0;
    }
    QuarterX  = Pen->quarter & 1;
    QuarterZ  = Pen->quarter >> 1 & 1;
    PreviewAt = 0;
    scMapEditsRead(&List);
#if GS_BIGSAVE
    CheckLast = scMapStoreCheckpoint(&CheckCount);
    scMapStoreRoom(StoreRoom);
    // (The pictures the loader made are not changed where they are: the scene has run since.)
    scLocalPicturesShared();
#endif
    MinX    = FIXEDtoINT(map->minX) / CELL;
    MinZ    = FIXEDtoINT(map->minZ) / CELL;
    MaxX    = FIXEDtoINT(map->maxX) / CELL - 1;
    MaxZ    = FIXEDtoINT(map->maxZ) / CELL - 1;
    CursorX = EDITOR_WIDE(party->editorColumn, EDITOR_HIGH_COLUMN);
    CursorZ = EDITOR_WIDE(party->editorRow, EDITOR_HIGH_ROW);
#if GS_BIGSAVE
    // (A column or a row in the ring's west or north is negative.)
    CursorX    = (Sint16)CursorX;
    CursorZ    = (Sint16)CursorZ;
    // The place's own cells: a joined place's ground with its run-time chunks, which the camera's
    // bounds go a ring past (fdSeamGrownLoad).
    GroundMinX = MinX;
    GroundMinZ = MinZ;
    GroundMaxX = MaxX;
    GroundMaxZ = MaxZ;
    if (JOINED)
    {
        GroundMinX = GroundMinZ = 0;
        GroundMaxX = SEAM_GROWN_OF(map)->editor.width - 1;
        GroundMaxZ = SEAM_GROWN_OF(map)->editor.height - 1;
    }
#endif
    if (state->camera != 0)
        state->camera->y.fixed = 0;
    edMove(0, 0);
    state->transition      = SCENE_TRANSITION(TRANSITION_BACKDROP_FADE, 0);
    state->transitionFrame = 16;
    fdScriptStartScreenTransition();
    fdScriptWaitTransitionTicks();
    edDrawPanel();

    for (;;)
    {
        Uint32 keys;
        Uint32 push;
        Sint32 step;
        Sint32 dx = 0;
        Sint32 dz = 0;

        edShowMarks((tick >> 4) & 1);
        // Paint mode: the pen is shown in the cursor's quarter every other half second.
        edPreview(PAINTING && SelX < 0 && !STAMP_ON && ((tick >> 5) & 1));
        sySynch(1);
        edPreview(0);
        tick++;
        if ((tick & 127) == 0 && Notice == 0)
        {
#if GS_BIGSAVE
            HelpShown = (HelpShown + 1) % HELP_LINES;
#else
            HelpShown = (HelpShown + 1) & 3;
#endif
            edDrawPanel();
        }
        keys = PerWork.data;
        push = PerWork.push;

        if (push & KEY_START)
        {
            if ((keys & (KEY_L | KEY_R)) != (KEY_L | KEY_R))
                break;
            if (edForget())
            {
                again = 1;
                break;
            }
            edDrawPanel();
            continue;
        }
        if (push & KEY_SELECT)
        {
            // The next of the copies' modes or of the layers painted; with L held, the other kind.
            Sint32 mode = party->editorMode;

            if (keys & KEY_L)
                mode = mode < LOCAL_EDIT_MODES ? LOCAL_EDIT_MODES : LOCAL_EDIT_ALL;
            else if (mode < LOCAL_EDIT_MODES)
                mode = (mode + 1) % LOCAL_EDIT_MODES;
            else
            {
                // (A layer the map does not show is passed over.)
                do
                    mode = mode + 1 < MODE_COUNT ? mode + 1 : LOCAL_EDIT_MODES;
                while (map->enabled[mode - LOCAL_EDIT_MODES] == 0 && mode != party->editorMode);
            }
            party->editorMode = mode;
            AnchorX           = -1;
            SelX              = -1;
            Notice            = 0;
            edMove(0, 0);
        }
        else if (push & KEY_B)
        {
            if (keys & KEY_L)
            {
                if (edUndo())
                {
                    again = 1;
                    break;
                }
            }
            else if (PAINTING)
            {
                if (keys & KEY_R)
                    edPicker();
#if GS_BIGSAVE
                else if (IN_RING)
                {
                    // (Nothing to take a rectangle of: the blank tile is picked up.)
                    Pen->tile     = edTileHere();
                    Pen->quarter &= ~LOCAL_PEN_STAMP;
                    Notice        = "Picked up";
                }
#endif
                else
                {
                    // B is down: the tile is picked up, or the rectangle taken, as it is let go.
                    SelX   = CursorX * 2 + QuarterX;
                    SelZ   = CursorZ * 2 + QuarterZ;
                    Notice = 0;
                }
            }
#if GS_BIGSAVE
            else if (AnchorX < 0 && IN_RING)
                Notice = "New ground: nothing to copy";
#endif
            else if (AnchorX < 0)
            {
                AnchorX = CursorX;
                AnchorZ = CursorZ;
                Notice  = "Corner set: B at the other";
            }
            else
            {
                edCopy();
            }
            edDrawPanel();
        }
        else if (push & KEY_A)
        {
            if (keys & KEY_L)
                edCheckpoint();
            else if (!PAINTING)
                edPaste();
            else if (SelX >= 0)
                ; // (B is held: nothing is painted)
            else if (STAMP_ON)
                edStamp();
            else
                edPaint();
            // (The place grown under the edit: the editor opens again.)
            if (RING_AGAIN)
            {
                again = 1;
                break;
            }
            edDrawPanel();
        }
        if (SelX >= 0 && !(keys & KEY_B))
        {
            edSelected();
            edDrawPanel();
        }

        // The pad: a step as it goes down, then after a third of a second a step every other
        // tick; eight cells (in paint mode, quarters) a step with R held.
        if (keys & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
            held++;
        else
            held = 0;
#if GS_BIGSAVE
        // L and R held, the copies' mode, the pad pushed outward at the place's edge or past it:
        // chunks, the hand-made way.
        if (held == 1 && !PAINTING && (keys & (KEY_L | KEY_R)) == (KEY_L | KEY_R))
        {
            Sint32 side = (keys & KEY_UP) && CursorZ <= GroundMinZ      ? SEAM_SIDE_NORTH
                          : (keys & KEY_DOWN) && CursorZ >= GroundMaxZ  ? SEAM_SIDE_SOUTH
                          : (keys & KEY_LEFT) && CursorX <= GroundMinX  ? SEAM_SIDE_WEST
                          : (keys & KEY_RIGHT) && CursorX >= GroundMaxX ? SEAM_SIDE_EAST
                                                                        : -1;

            if (side >= 0)
            {
                if (edGrow(side))
                {
                    again = 1;
                    break;
                }
                AnchorX = -1;
                edDrawPanel();
                continue;
            }
        }
#endif
        if (held == 1 || (held > 20 && (held & 1)))
        {
            step = (keys & KEY_R) ? FAST_STEP : 1;
            if (keys & KEY_LEFT)
                dx = -step;
            if (keys & KEY_RIGHT)
                dx = step;
            if (keys & KEY_UP)
                dz = -step;
            if (keys & KEY_DOWN)
                dz = step;
            if (Notice != 0 && AnchorX < 0)
                Notice = 0;
#if GS_BIGSAVE
            {
                // A joined place: at the end of what the cursor reaches, the panel says why.
                Sint32 was = (CursorX * 2 + QuarterX) + (CursorZ * 2 + QuarterZ) * 0x10000;

                edMove(dx, dz);
                if (was == (CursorX * 2 + QuarterX) + (CursorZ * 2 + QuarterZ) * 0x10000 && JOINED && AnchorX < 0)
                {
                    Notice = edEdge(dz < 0 ? SEAM_SIDE_NORTH : dz > 0 ? SEAM_SIDE_SOUTH
                                    : dx < 0 ? SEAM_SIDE_WEST : SEAM_SIDE_EAST);
                    edDrawPanel();
                }
            }
#else
            edMove(dx, dz);
#endif
            // Paint mode: with A held the cursor paints as it goes (one tile; a stamp is laid
            // only as A goes down, an entry each).
            if (PAINTING && (keys & (KEY_A | KEY_L)) == KEY_A && SelX < 0 && !STAMP_ON)
            {
                edPaint();
                if (RING_AGAIN)
                {
                    again = 1;
                    break;
                }
                edDrawPanel();
            }
        }
    }
    Pen->quarter = (Pen->quarter & LOCAL_PEN_STAMP) | (QuarterX + QuarterZ * 2);

    edSave();
#if GS_BIGSAVE
    // Left for the scene: the rows and columns of chunks that hold nothing are given back.
    if (!again && JOINED)
        edGiveBack();
#endif
    REG_DISPCNT &= ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    REG_BLDCNT   = 0;
    mnWindowClose(Panel, 1);
    sySynch(1);
    if (again)
    {
        // The same scene again, where the cursor is: the map is loaded with the list as it now is.
        EDITOR_WIDE_SET(party->editorColumn, EDITOR_HIGH_COLUMN, CursorX);
        EDITOR_WIDE_SET(party->editorRow, EDITOR_HIGH_ROW, CursorZ);
        fdScriptSetDestination(SCENE_LOCAL_MAP_EDITOR, party->entrance);
    }
    else
    {
        // Back to the scene the party stood in: its place and its actors were kept as the editor
        // opened (FLAG_KEEP_PARTY_POSITION is still set).
        fdScriptSetDestination(party->editorScene, party->entrance);
    }
    return 0;
}

SCENE_ENTRANCE SceneEntrances[] = {
    {ENTRANCE_DEFAULT, CONDITION_ALWAYS, 8, 0, 8, FACING_SOUTH, 0, -1, -1, -1, -1, 0},
    {SCENE_TABLE_END},
};

Uint32 SceneExits[] = {
    SCENE_EXITS(LocalMapEditor),
    SCENE_EXIT_UNLESS(1, WorldMap, 0, EXIT_FLAG_NONE),
    SCENE_EXITS_END,
};

ACTOR_PLACE ActorPlacements[] = {
    {SCENE_TABLE_END},
};

CUE SceneCues[] = {
    {CUE_TABLE_END},
};
