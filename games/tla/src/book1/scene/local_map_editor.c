// The local maps' editor of a Free Roam file (book1/map_edits.h; docs/packs.md, "The map
// editor"): the map of the scene it was opened in, loaded afresh with its edits and nobody on it,
// a cursor the view follows, and a rectangle copied. A paste copies the rectangle's cells to the
// cursor in the layers the mode names, and adds an entry that says so to the list, which is
// written to the cartridge as the editor is left; the map's loader plays the entries again
// (fdLocalEditsApply). The field engine sends the party here (fdLocalMapEditorOpen) as it would
// to a battle, and it goes back the same way, to where it stood. Taking an edit back shortens
// the list and opens the scene again, which loads the map with what is left. The whole editor
// runs in the scene's initialization, before the field engine's own loop.

#include "game/game.h"
#include "field/field.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "field/map_grid.h"
#include "window/screens.h"
#include "window/window.h"
#include "book1/map_edits.h"

void   scMapEditsRead(WORLD_EDITS *edits);
Sint32 scMapEditsWrite(WORLD_EDITS *edits);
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

// What the editor says as it opens again (MainRoutineStateWork.editorNote).
enum
{
    NOTE_NONE,
    NOTE_UNDONE,
    NOTE_FORGOTTEN,
    NOTE_BACK
};

Sint32      CursorX;
Sint32      CursorZ;
Sint32      MinX, MinZ, MaxX, MaxZ; // the map's cells, the last ones included
Sint32      AnchorX;                // -1: no corner marked
Sint32      AnchorZ;
Sint32      Dirty;
Sint32      PanelRow;
Sint32      HelpShown;
WINDOW     *Panel;
const char *Notice;
char        Line[64];
char        NoticeLine[40];
WORLD_EDITS List;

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

static const char *const Modes[LOCAL_EDIT_MODES] = {"All", "Pict", "Grnd", "Lay0", "Lay1", "Lay2"};

// The keys, shown in turn while there is no notice. A line of the panel holds 28 characters.
static const char *const Help[4] = {
    "B,B copy  A paste  L+B undo",
    "SEL mode  R fast  START end",
    "L+A checkpoint",
    "L+R+START back to checkpoint",
};

// The entry of the last checkpoint, or -1 with none; *count takes how many there are.
static Sint32 edLastCheckpoint(Sint32 *count)
{
    Sint32 last = -1;
    Sint32 i;

    *count = 0;
    for (i = 0; i < List.count; i++)
    {
        if (List.edits[i].column == MAP_EDITS_CHECKPOINT)
        {
            last = i;
            (*count)++;
        }
    }
    return last;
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

// Shows two rectangles of cells through the screen's two windows, inside which the map's layers
// are lightened or darkened: the cells a paste would write, or with a corner marked those between
// it and the cursor; and the cells copied.
static void edShowMarks(Sint32 dark)
{
    MAP_STATE *map   = RamHeapSlots->mapGrid;
    MAP_LAYER *layer = &map->layers[0];
    Uint8     *clip  = MainRoutineStateWork.editorClip;
    // (A joined place's window starts where the layer's start says, which may be before the grid's
    // first cell: field/seam.h.)
    Sint32     left  = FIXEDtoINT(layer->x) - (Sint16)layer->originX * CELL;
    Sint32     top   = FIXEDtoINT(layer->y) - (Sint16)layer->originY / MAPGRID_SIZE * CELL;
    Sint32     x     = CursorX;
    Sint32     z     = CursorZ;
    Sint32     width = 1;
    Sint32     height = 1;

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
    x         = x * CELL - left;
    z         = z * CELL - top;
    REG_WIN0H = edSpan(x, x + width * CELL, DISPLAY_WIDTH);
    REG_WIN0V = edSpan(z, z + height * CELL, DISPLAY_HEIGHT);
    x         = clip[0] * CELL - left;
    z         = clip[1] * CELL - top;
    REG_WIN1H = edSpan(x, x + clip[2] * CELL, DISPLAY_WIDTH);
    REG_WIN1V = edSpan(z, z + clip[3] * CELL, DISPLAY_HEIGHT);
    REG_WININ = (WININ_WIN0_ALL | WININ_WIN1_ALL);
    REG_WINOUT = WINOUT_WIN01_ALL & ~WINOUT_WIN01_CLR;
    REG_BLDCNT = BLDCNT_TGT1_BG1 | BLDCNT_TGT1_BG1 << 1 | BLDCNT_TGT1_BG1 << 2 | BLDCNT_TGT1_BD
               | (dark ? BLDCNT_EFFECT_DARKEN : BLDCNT_EFFECT_LIGHTEN);
    REG_BLDY     = MARK_SHADE;
    REG_DISPCNT |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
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
    out = edPutNumber(out, List.count);
    out = edPutString(out, "/510 ");
    out = edPutNumber(out, MainRoutineStateWork.editorClip[2]);
    out = edPutString(out, "x");
    out = edPutNumber(out, MainRoutineStateWork.editorClip[3]);
    out = edPutString(out, " ");
    out = edPutNumber(out, CursorX);
    out = edPutString(out, ",");
    out = edPutNumber(out, CursorZ);
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
    out = edPutString(Line, "Ground ");
    out = edPutNumber(out, layer->metatiles[cell].collisionCode);
    if (layer->metatiles[cell].collisionCode == 255)
        out = edPutString(out, " wall");
    out = edPutString(out, "  a");
    out = edPutNumber(out, layer->metatiles[cell].attributeB);
    out = edPutString(out, "  s");
    out = edPutNumber(out, layer->terrainIds[cell]);
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 16);
    mnTextDrawStringInWindow((Uint8 *)(Notice != 0 ? Notice : Help[HelpShown]), (Sint32)Panel, 0, 32);
}

// Moves the cursor, and the camera with it: it cuts there and a tick passes. The camera is kept
// at height 0, where a cell of the grid is drawn at its own place whatever its ground's height.
static void edMove(Sint32 dx, Sint32 dz)
{
    Sint32 x = CursorX + dx;
    Sint32 z = CursorZ + dz;

    if (x < MinX)
        x = MinX;
    if (x > MaxX)
        x = MaxX;
    if (z < MinZ)
        z = MinZ;
    if (z > MaxZ)
        z = MaxZ;
    CursorX = x;
    CursorZ = z;
    fdCameraMoveWithinMapBounds(toFIXED(x * CELL + CELL / 2), 0, toFIXED(z * CELL + CELL / 2), 0);
    edDrawPanel();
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
    WORLD_EDIT *entry;
    Sint32      count;
    Sint32      last = edLastCheckpoint(&count);

    if (last == List.count - 1)
    {
        Notice = last < 0 ? "No edits to checkpoint" : "No edits since the last one";
        return;
    }
    if (List.count >= MAP_EDITS_MAX)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
    entry                   = &List.edits[List.count++];
    entry->column           = MAP_EDITS_CHECKPOINT;
    entry->row              = MAP_EDITS_CHECKPOINT;
    *(Uint32 *)entry->tiles = 0;
    Dirty                   = 1;
    edNoticeCheckpoint("Checkpoint ", count + 1, " set");
}

// The second corner: the rectangle between the corners is the one copied. Nothing is read yet; a
// paste copies the cells as they then are.
static void edCopy(void)
{
    Uint8 *clip = MainRoutineStateWork.editorClip;

    clip[0] = AnchorX < CursorX ? AnchorX : CursorX;
    clip[1] = AnchorZ < CursorZ ? AnchorZ : CursorZ;
    clip[2] = CursorX + AnchorX - 2 * clip[0] + 1;
    clip[3] = CursorZ + AnchorZ - 2 * clip[1] + 1;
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

    if (width == 0)
    {
        Notice = "Nothing copied yet";
        return;
    }
    if (CursorX == clip[0] && CursorZ == clip[1])
    {
        Notice = "That is where it was copied";
        return;
    }
    if (List.count >= MAP_EDITS_MAX)
    {
        Notice = "Full! Send the save, forget";
        return;
    }
    if (CursorX + width > MaxX + 1)
        width = MaxX + 1 - CursorX;
    if (CursorZ + height > MaxZ + 1)
        height = MaxZ + 1 - CursorZ;
    entry             = (LOCAL_EDIT *)&List.edits[List.count++];
    entry->map        = MAP_EDITS_LOCAL_ENTRY(MainRoutineStateWork.editorMode, MainRoutineStateWork.mapId);
    entry->srcColumn  = clip[0];
    entry->srcRow     = clip[1];
    entry->destColumn = CursorX;
    entry->destRow    = CursorZ;
    entry->width      = width;
    entry->height     = height;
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
    List.count                      = last < 0 ? 0 : last;
    Dirty                           = 1;
    MainRoutineStateWork.editorNote = last < 0 ? NOTE_FORGOTTEN : NOTE_BACK;
    return 1;
}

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
    Dirty     = 0;
    HelpShown = 0;
    Panel     = 0;
    Notice    = party->editorNote == NOTE_UNDONE      ? "Undone"
                : party->editorNote == NOTE_FORGOTTEN ? "All edits forgotten"
                : party->editorNote == NOTE_BACK      ? "Back at the checkpoint"
                                                      : 0;
    if (party->editorMode >= LOCAL_EDIT_MODES)
        party->editorMode = LOCAL_EDIT_ALL;
    scMapEditsRead(&List);
    MinX    = FIXEDtoINT(map->minX) / CELL;
    MinZ    = FIXEDtoINT(map->minZ) / CELL;
    MaxX    = FIXEDtoINT(map->maxX) / CELL - 1;
    MaxZ    = FIXEDtoINT(map->maxZ) / CELL - 1;
    CursorX = party->editorColumn;
    CursorZ = party->editorRow;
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
            party->editorMode = (party->editorMode + 1) % LOCAL_EDIT_MODES;
            Notice            = 0;
            edDrawPanel();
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
            else
                edPaste();
            edDrawPanel();
        }

        // The pad: a step as it goes down, then after a third of a second a step every other
        // tick; eight cells a step with R held.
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

    edSave();
    REG_DISPCNT &= ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    REG_BLDCNT   = 0;
    mnWindowClose(Panel, 1);
    sySynch(1);
    if (again)
    {
        // The same scene again, where the cursor is: the map is loaded with the list as it now is.
        party->editorColumn = CursorX;
        party->editorRow    = CursorZ;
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
