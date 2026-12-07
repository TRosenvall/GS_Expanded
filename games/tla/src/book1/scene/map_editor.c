// The map editor of a Free Roam file (book1/map_edits.h; docs/packs.md, "The map editor"): The
// Lost Age's World Map with nobody on it, a cursor the view follows, and a clipboard. Patches of
// small tiles are copied and pasted; each changed cell becomes an edit in FreeRoamMapEdits, which
// the map's loader lays over the tiles (fdWorldMapWriteLayerMetatileTile), and the list is
// written to the cartridge as the editor is left. The World Map's scene sends the party here
// (fdMapEditorOpen) as it would to a battle, and it goes back the same way, to where it stood.
// The whole editor runs in the scene's initialization, before the field engine's own loop.

#include "game/game.h"
#include "field/field.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "field/perspective.h"
#include "window/screens.h"
#include "window/window.h"
#include "book1/map_edits.h"

Sint32 scMapEditsSave(void);
void   scMapEditsInstall(void);
Sint32 scMapEditsFirstMetatile(void);

// The world is 1,024 small tiles each way (16 pixels each); the cursor keeps this far from its
// edges, where the camera stops.
#define SMALL_TILES     1024
#define CURSOR_MIN      8
#define CURSOR_MAX      1012
// The clipboard's most small tiles each way: a world tile, which the view can always hold whole.
#define CLIP_MAX        32
// The cursor's step with R held.
#define FAST_STEP       8
// The tile map of the ground layer, a byte a small tile, 64 by 64; the upper layer's follows it.
#define TILE_MAP        ((Uint8 *)BG_SCREEN_BLOCK(8))
// The ground sheet's black and white tiles, which the cursor flashes.
#define TILE_BLACK      0
#define TILE_WHITE      7

// The panel's rows of the screen, at the top. The World Map's view is drawn in a mode without
// the layer windows are drawn on, so the screen is split: these rows show that layer alone, and
// the view begins below them (edSplitScreen).
#define PANEL_TILE_ROWS 5
#define PANEL_LINES     (PANEL_TILE_ROWS * 8)
// A line of the vertical blank, after the World Map's own work there.
#define SPLIT_BLANK_LINE 226

enum
{
    LAYERS_BOTH   = 3,
    LAYERS_GROUND = 1,
    LAYERS_UPPER  = 2
};

Sint32    CursorX;
Sint32    CursorZ;
Sint32    AnchorX; // -1: no corner marked
Sint32    AnchorZ;
Sint32    ClipWidth;
Sint32    ClipHeight;
Sint32    PasteLayers;
Sint32    UndoValid;
Sint32    Dirty;
Sint32    FirstMetatile;
WINDOW   *Panel;
const char *Notice;
Uint8     Clip[2][CLIP_MAX * CLIP_MAX];
WORLD_EDITS Undo;
char      Line[64];
Sint32    HelpShown;
char      NoticeLine[40];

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

// The line interrupt, twice a frame. In the vertical blank it leaves only the windows' layer and
// the sprites on, in the tiled mode, for the panel's rows; at the panel's last line it gives the
// rest of the frame back to the World Map's view.
static void edSplitScreen(void)
{
    Uint32 line = PANEL_LINES;

    if (REG_VCOUNT >= DISPLAY_HEIGHT)
    {
        REG_DISPCNT =
            REG_DISPCNT & ~(DISPCNT_MODE_MASK | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
    }
    else
    {
        REG_DISPCNT = (REG_DISPCNT & ~DISPCNT_MODE_MASK) | DISPCNT_MODE_2 | DISPCNT_BG2_ON
                    | DISPCNT_BG3_ON;
        line        = SPLIT_BLANK_LINE;
    }
    REG_DISPSTAT = (REG_DISPSTAT & 0xff) | (line << 8);
}

// A cell in view: the word of the cell at (column, row) of a layer, whose low half is its
// metatile.
static Uint32 *edCell(Sint32 layer, Sint32 column, Sint32 row)
{
    return (Uint32 *)RamMapBlocks + layer * 1024 + (row & 31) * 32 + (column & 31);
}

// The small tile shown at (x, z) of a layer, in small tiles; right only inside the tiles in view.
static Sint32 edSmallTile(Sint32 layer, Sint32 x, Sint32 z)
{
    Uint32 metatile = *edCell(layer, x >> 1, z >> 1) & 0xffff;

    return RamMapMetatileBuffer[metatile * 4 + (z & 1) * 2 + (x & 1)];
}

// Writes one byte of a layer's tile map, by the halfword: video memory takes no single bytes.
static void edPoke(Sint32 layer, Sint32 x, Sint32 z, Sint32 tile)
{
    Sint32           at   = layer * 4096 + (z & 63) * 64 + (x & 63);
    volatile Uint16 *word = (volatile Uint16 *)(TILE_MAP + (at & ~1));
    Uint32           both = *word;

    if (at & 1)
        both = (both & 0x00ff) | (tile << 8);
    else
        both = (both & 0xff00) | tile;
    *word = both;
}

// Shows the small tile at (x, z) as the map has it (mark 0) or as a marker: the ground black or
// white, the upper layer clear above it.
static void edMark(Sint32 x, Sint32 z, Sint32 mark)
{
    if (mark == 0)
    {
        edPoke(0, x, z, edSmallTile(0, x, z));
        edPoke(1, x, z, edSmallTile(1, x, z));
    }
    else
    {
        edPoke(0, x, z, mark == 1 ? TILE_BLACK : TILE_WHITE);
        edPoke(1, x, z, 0);
    }
}

// Whether the marked corner is near enough to the cursor to lie in the tile maps.
static Sint32 edAnchorInView(void)
{
    Sint32 dx = AnchorX - CursorX;
    Sint32 dz = AnchorZ - CursorZ;

    return AnchorX >= 0 && dx > -16 && dx < 16 && dz > -18 && dz < 12;
}

static void edMarkers(Sint32 mark)
{
    if (edAnchorInView())
        edMark(AnchorX, AnchorZ, mark ? 2 : 0);
    edMark(CursorX, CursorZ, mark);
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

// The keys, shown in turn while there is no notice.
static const char *const Help[4] = {
    "B,B copy  A paste  L+B undo",
    "SELECT layers  R fast  START end",
    "L+A checkpoint",
    "L+R+START back to checkpoint",
};

static Sint32 edLastCheckpoint(Sint32 *count);

// The panel: what a paste writes, the entries used of 510 (edits and checkpoints), the number of
// checkpoints, the clipboard's size and the cursor's small tile; and below, the notice of what
// was just done, or the keys.
static void edDrawPanel(void)
{
    char  *out = Line;
    Sint32 checkpoints;

    mnWindowSpriteRedrawSavedRect(Panel);
    edLastCheckpoint(&checkpoints);
    out = edPutString(out, PasteLayers == LAYERS_BOTH     ? "Both"
                           : PasteLayers == LAYERS_GROUND ? "Grnd"
                                                          : "Uppr");
    out = edPutString(out, " ");
    out = edPutNumber(out, FreeRoamMapEdits.count);
    out = edPutString(out, "/510 c");
    out = edPutNumber(out, checkpoints);
    out = edPutString(out, " ");
    out = edPutNumber(out, ClipWidth);
    out = edPutString(out, "x");
    out = edPutNumber(out, ClipHeight);
    out = edPutString(out, " ");
    out = edPutNumber(out, CursorX);
    out = edPutString(out, ",");
    out = edPutNumber(out, CursorZ);
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
    mnTextDrawStringInWindow((Uint8 *)(Notice != 0 ? Notice : Help[HelpShown]), (Sint32)Panel, 0, 16);
}

// Loads and draws the tiles in view round a point of the caller's (the middle of a patch, so that
// the whole patch lies in them), or with none round the camera again.
static void edViewRound(Sint32 *point)
{
    WORLD_MAP_VIEW *view = (WORLD_MAP_VIEW *)RamHeapSlots->mapGrid;
    Sint32         *kept = view->origin;

    if (point != 0)
        view->origin = point;
    fdWorldMapUpdateCurrentTileBlock();
    view->origin = kept;
}

// The tiles in view hold all of a patch of at most 512 pixels a side when loaded round this
// point: they reach 256 pixels west of it and 320 north, and at least 256 east and 192 south.
static void edViewPatch(Sint32 x, Sint32 z, Sint32 width, Sint32 height)
{
    Sint32 point[3];

    point[0] = toFIXED(x * 16 + width * 8);
    point[1] = 0;
    point[2] = toFIXED(z * 16 + height * 8 + 64);
    edViewRound(point);
}

// Moves the cursor and the camera with it. One small tile is a step the view draws for itself,
// a column or a row a tick; a longer one, or one that brings other tiles into view, has the view
// loaded again.
static void edMove(Sint32 dx, Sint32 dz)
{
    Sint32 x      = CursorX + dx;
    Sint32 z      = CursorZ + dz;
    Sint32 reload = dx > 1 || dx < -1 || dz > 1 || dz < -1;

    if (x < CURSOR_MIN)
        x = CURSOR_MIN;
    if (x > CURSOR_MAX)
        x = CURSOR_MAX;
    if (z < CURSOR_MIN)
        z = CURSOR_MIN;
    if (z > CURSOR_MAX)
        z = CURSOR_MAX;
    if (x == CursorX && z == CursorZ)
        return;
    edMarkers(0);
    if (((x * 16 + 8 - 256) >> 9) != ((CursorX * 16 + 8 - 256) >> 9)
        || ((z * 16 + 8 - 320) >> 9) != ((CursorZ * 16 + 8 - 320) >> 9))
        reload = 1;
    CursorX = x;
    CursorZ = z;
    // The camera cuts there and a tick passes.
    fdCameraMoveWithinMapBounds(toFIXED(x * 16 + 8), -1, toFIXED(z * 16 + 8), 0);
    if (reload)
        edViewRound(0);
    edDrawPanel();
}

// The entry of the last checkpoint, or -1 with none; *count takes how many there are.
static Sint32 edLastCheckpoint(Sint32 *count)
{
    Sint32 last = -1;
    Sint32 i;

    *count = 0;
    for (i = 0; i < FreeRoamMapEdits.count; i++)
    {
        if (FreeRoamMapEdits.edits[i].column == MAP_EDITS_CHECKPOINT)
        {
            last = i;
            (*count)++;
        }
    }
    return last;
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
    WORLD_EDITS *edits = &FreeRoamMapEdits;
    WORLD_EDIT  *entry;
    Sint32       count;
    Sint32       last = edLastCheckpoint(&count);

    if (last == edits->count - 1)
    {
        Notice = last < 0 ? "No edits to checkpoint" : "No edits since the last one";
        return;
    }
    if (edits->count >= MAP_EDITS_MAX)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
    entry         = &edits->edits[edits->count++];
    entry->column = MAP_EDITS_CHECKPOINT;
    entry->row    = MAP_EDITS_CHECKPOINT;
    *(Uint32 *)entry->tiles = 0;
    // The last paste is behind the checkpoint now: taking it back would take the checkpoint too.
    UndoValid = 0;
    Dirty     = 1;
    edNoticeCheckpoint("Checkpoint ", count + 1, " set");
}

// Copies the whole list, a word at a time.
static void edCopyEdits(const WORLD_EDITS *from, WORLD_EDITS *to)
{
    const Uint32 *source = (const Uint32 *)from;
    Uint32       *dest   = (Uint32 *)to;
    Uint32        i;

    for (i = 0; i < sizeof(WORLD_EDITS) / 4; i++)
        dest[i] = source[i];
}

// The second corner: copies the patch between the corners, both layers, to the clipboard.
static void edCopy(void)
{
    Sint32 x      = AnchorX < CursorX ? AnchorX : CursorX;
    Sint32 z      = AnchorZ < CursorZ ? AnchorZ : CursorZ;
    Sint32 width  = (AnchorX < CursorX ? CursorX - AnchorX : AnchorX - CursorX) + 1;
    Sint32 height = (AnchorZ < CursorZ ? CursorZ - AnchorZ : AnchorZ - CursorZ) + 1;
    Sint32 layer, row, column;

    AnchorX = -1;
    if (width > CLIP_MAX || height > CLIP_MAX)
    {
        Notice = "Too big: 32 by 32 at most";
        return;
    }
    edViewPatch(x, z, width, height);
    for (layer = 0; layer < 2; layer++)
        for (row = 0; row < height; row++)
            for (column = 0; column < width; column++)
                Clip[layer][row * CLIP_MAX + column] = edSmallTile(layer, x + column, z + row);
    edViewRound(0);
    ClipWidth  = width;
    ClipHeight = height;
    Notice     = "Copied";
}

// Pastes the clipboard with its top left at the cursor, into the layers chosen: every cell it
// changes takes an edit, its own again if it has one. Stops when the list is full.
static void edPaste(void)
{
    WORLD_EDITS *edits = &FreeRoamMapEdits;
    Sint32     full  = 0;
    Sint32     layer, row, column, part;
    Sint32     checkpoints;
    // An edit made before the last checkpoint is not rewritten: the cell takes a new one after
    // it, which shows in its place, and going back to the checkpoint brings the old one back.
    Uint32     firstOwn = FirstMetatile + edLastCheckpoint(&checkpoints) + 1;

    if (ClipWidth == 0)
    {
        Notice = "Nothing copied yet";
        return;
    }
    edCopyEdits(edits, &Undo);
    UndoValid = 1;
    edViewPatch(CursorX, CursorZ, ClipWidth, ClipHeight);
    for (layer = 0; layer < 2; layer++)
    {
        if (!(PasteLayers & (1 << layer)))
            continue;
        for (row = CursorZ >> 1; row <= (CursorZ + ClipHeight - 1) >> 1; row++)
        {
            for (column = CursorX >> 1; column <= (CursorX + ClipWidth - 1) >> 1; column++)
            {
                Uint32    metatile = *edCell(layer, column, row) & 0xffff;
                Uint32    tiles = 0;
                Sint32    changed = 0;
                WORLD_EDIT *edit;

                for (part = 0; part < 4; part++)
                {
                    Sint32 x = column * 2 + (part & 1) - CursorX;
                    Sint32 z = row * 2 + (part >> 1) - CursorZ;

                    Uint32 tile = RamMapMetatileBuffer[metatile * 4 + part];

                    if (x >= 0 && x < ClipWidth && z >= 0 && z < ClipHeight
                        && tile != Clip[layer][z * CLIP_MAX + x])
                    {
                        tile    = Clip[layer][z * CLIP_MAX + x];
                        changed = 1;
                    }
                    tiles |= tile << (part * 8);
                }
                if (!changed)
                    continue;
                // A cell shown through an edit's metatile has that edit.
                if (metatile >= firstOwn && metatile < (Uint32)FirstMetatile + edits->count)
                {
                    edit = &edits->edits[metatile - FirstMetatile];
                }
                else if (edits->count < MAP_EDITS_MAX)
                {
                    edit         = &edits->edits[edits->count++];
                    edit->column = column & 511;
                    edit->row    = (row & 511) | (layer ? MAP_EDITS_LAYER_BIT : 0);
                }
                else
                {
                    full = 1;
                    continue;
                }
                for (part = 0; part < 4; part++)
                    edit->tiles[part] = tiles >> (part * 8);
                Dirty = 1;
            }
        }
    }
    scMapEditsInstall();
    edViewRound(0);
    Notice = full ? "Full! Send the save, forget" : "Pasted";
}

// Takes the last paste back.
static void edUndo(void)
{
    if (!UndoValid)
    {
        Notice = "Nothing to undo";
        return;
    }
    edCopyEdits(&Undo, &FreeRoamMapEdits);
    UndoValid        = 0;
    Dirty            = 1;
    scMapEditsInstall();
    edViewRound(0);
    Notice = "Undone";
}

// Writes the list to the cartridge if it has changed.
static void edSave(void)
{
    if (!Dirty)
        return;
    Notice = "Saving the edits...";
    edDrawPanel();
    sySynch(2);
    if (scMapEditsSave() != 0)
    {
        Notice = "Save failed! Press A";
        edDrawPanel();
        do
            sySynch(1);
        while (!(PerWork.push & KEY_A));
    }
    Dirty = 0;
}

// Goes back to the last checkpoint, after asking: the edits made since are forgotten and the
// checkpoint with them, so that the next time goes back to the one before. With no checkpoint
// every edit is forgotten. The cartridge is written at once.
static void edForget(void)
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
    if (push & KEY_A)
    {
        FreeRoamMapEdits.count = last < 0 ? 0 : last;
        UndoValid              = 0;
        Dirty                  = 1;
        // The metatiles of the entries that stay are theirs already; the view is loaded again.
        edSave();
        edViewRound(0);
        if (last < 0)
            Notice = "All edits forgotten";
        else
            edNoticeCheckpoint("Back at checkpoint ", count, "");
    }
    else
    {
        Notice = 0;
    }
}

Sint32 scInit(void)
{
    FIELD_STATE    *state  = RamHeapSlots->fieldState;
    WORLD_MAP_VIEW *view   = (WORLD_MAP_VIEW *)RamHeapSlots->mapGrid;
    ACTOR          *leader = fdActorGetById(MainRoutineStateWork.leaderActorId);
    Sint32          held   = 0;
    Sint32          tick   = 0;

    // Nobody on the map.
    leader->scaleX = 0;
    fdActorSetSpriteFlags(leader, 0);
    AnchorX       = -1;
    ClipWidth     = 0;
    ClipHeight    = 0;
    PasteLayers   = LAYERS_BOTH;
    UndoValid     = 0;
    Dirty         = 0;
    Notice        = 0;
    HelpShown     = 0;
    FirstMetatile = scMapEditsFirstMetatile();
    CursorX       = MainRoutineStateWork.x >> 20;
    CursorZ       = MainRoutineStateWork.z >> 20;
    if (CursorX < CURSOR_MIN)
        CursorX = CURSOR_MIN;
    if (CursorX > CURSOR_MAX)
        CursorX = CURSOR_MAX;
    if (CursorZ < CURSOR_MIN)
        CursorZ = CURSOR_MIN;
    if (CursorZ > CURSOR_MAX)
        CursorZ = CURSOR_MAX;
    // The map is seen from steeper than the World Map's 45 degrees, nearer to a plan.
    view->pitch = -DEGtoANG(65);
    fdCameraMoveWithinMapBounds(toFIXED(CursorX * 16 + 8), -1, toFIXED(CursorZ * 16 + 8), 0);
    edViewRound(0);
    state->transition      = SCENE_TRANSITION(TRANSITION_CENTRE_LINE, CENTRE_LINE_STEADY);
    state->transitionFrame = 16;
    fdScriptStartScreenTransition();
    fdScriptWaitTransitionTicks();
    Panel = mnWindowCreate(0, 0, 30, PANEL_TILE_ROWS, WINDOW_FLAG_INSTANT);
    sySynch(1);
    syIntFunction(IRQ_VCOUNT, SPLIT_BLANK_LINE, edSplitScreen);
    edDrawPanel();

    for (;;)
    {
        Uint32 keys;
        Uint32 push;
        Sint32 step;
        Sint32 dx = 0;
        Sint32 dz = 0;

        // The cursor flashes black, then white; the marked corner stays white between.
        edMarkers((tick & 8) ? 1 + ((tick >> 4) & 1) : 0);
        if (!(tick & 8) && edAnchorInView())
            edMark(AnchorX, AnchorZ, 2);
        sySynch(1);
        tick++;
        if ((tick & 127) == 0 && Notice == 0)
        {
            HelpShown = (HelpShown + 1) & 3;
            edDrawPanel();
        }
        keys = PerWork.data;
        push = PerWork.push;

        if (push & KEY_START)
        {
            if ((keys & (KEY_L | KEY_R)) == (KEY_L | KEY_R))
            {
                edMarkers(0);
                edForget();
                edDrawPanel();
                continue;
            }
            break;
        }
        if (push & KEY_SELECT)
        {
            PasteLayers = PasteLayers == LAYERS_BOTH     ? LAYERS_GROUND
                          : PasteLayers == LAYERS_GROUND ? LAYERS_UPPER
                                                         : LAYERS_BOTH;
            Notice      = 0;
            edDrawPanel();
        }
        else if (push & KEY_B)
        {
            edMarkers(0);
            if (keys & KEY_L)
            {
                edUndo();
            }
            else if (AnchorX < 0)
            {
                AnchorX = CursorX;
                AnchorZ = CursorZ;
                Notice  = "Corner marked: B at the other corner";
            }
            else
            {
                edCopy();
            }
            edDrawPanel();
        }
        else if (push & KEY_A)
        {
            edMarkers(0);
            if (keys & KEY_L)
                edCheckpoint();
            else
                edPaste();
            edDrawPanel();
        }

        // The pad: a step as it goes down, then after a third of a second a step every other
        // tick; eight small tiles a step with R held.
        if (keys & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
            held++;
        else
            held = 0;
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
            edMove(dx, dz);
        }
    }

    edMarkers(0);
    edSave();
    syIntFunction(IRQ_VCOUNT, 0, 0);
    mnWindowClose(Panel, 1);
    sySynch(1);
    // Back to the World Map where the party stood: its place and its actors were kept as the
    // editor opened (FLAG_KEEP_PARTY_POSITION is still set).
    fdScriptSetDestination(SCENE_WORLD_MAP, MainRoutineStateWork.entrance);
    return 0;
}

SCENE_ENTRANCE SceneEntrances[] = {
    {ENTRANCE_DEFAULT, CONDITION_ALWAYS, 9776, 0, 5322, FACING_SOUTH, 0, -1, -1, -1, -1, 0},
    {SCENE_TABLE_END},
};

Uint32 SceneExits[] = {
    SCENE_EXITS(MapEditor),
    SCENE_EXIT_UNLESS(1, WorldMap, 0, EXIT_FLAG_NONE),
    SCENE_EXITS_END,
};

ACTOR_PLACE ActorPlacements[] = {
    {SCENE_TABLE_END},
};

CUE SceneCues[] = {
    {CUE_TABLE_END},
};
