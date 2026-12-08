#ifndef ALCHEMY_FIELD_SEAM_H
#define ALCHEMY_FIELD_SEAM_H

// Joined maps and the hand-over of the scene at a seam (docs/ideas/seamless-maps.md; the expanded
// build, a Free Roam file only). tools/gs-maps/join_maps.py joins two places' maps into one map
// resource and writes what is here for each (games/tla/src/book1/seam_<name>.inc, linked from
// book1/tables.c). The two places stay two scenes: each keeps its own pixels, counted from its own
// ground's corner, and as the leader crosses from one's ground to the other's the scene in charge
// is changed without loading the map again (field/field_seam.c).
//
// The place may be larger than the grid holds. Its cells are in ROM whole, a word a cell as the grid
// holds one and a byte for its shape, a layer's rows one after another and the three layers one
// under another (the tool's place_*.tsv tables, packed by ags-graphics). The grid's three layer
// quarters hold a window of two by two chunks of SEAM_CHUNK cells onto it, and as the view nears
// the window's edge the window moves a chunk: the two chunks kept are moved within the quarters,
// the two new ones copied from ROM, and the layers' starts moved by as much the other way, so a
// scene's own pixels stay what they were and nothing that is placed by them moves. A chunk is 512
// pixels, twice the screen map's 256, so the picture on the screen stays as it is. The grid's
// fourth quarter holds the stashes (the cells a scene copies doors from) and is never moved.
//
// A place may have empty chunks beyond its maps (the tool's grow.tsv), to be built on in the
// editor. They are cells of the place like any other; a scene's own pixels are negative north or
// west of its ground's corner.

#include "types.h"
// (GS_BIGSAVE's default; and what is built with the switch depends on this header.)
#include "sdk/bigsave.h"

#define SEAM_CHUNK        32 // a chunk's side, in cells
#define SEAM_WINDOW       64 // the window's, and a layer quarter's
#define SEAM_LAYER_STASH  3  // SEAM_RECT.layer of a stash
// MAP_STATE.seamEdits: not looked for yet (a map just loaded has 0), none, some.
#define SEAM_EDITS_UNKNOWN 0
#define SEAM_EDITS_NONE    1
#define SEAM_EDITS_SOME    2

// A rectangle of a scene's own grid and where its cells are in the place. A cell's picture and a
// cell's ground (behavior, attribute, shape) of a raised map are in different rows.
typedef struct SEAM_RECT
{
    Uint8  x, y, width, height; // in the scene's own grid; width 0 ends the list
    Uint8  layer;               // the layer the cells are of; SEAM_LAYER_STASH: joinedX and the rows
                                // are the grid's own, in its fourth quarter
    Sint16 joinedX;             // in the place's cells
    Sint16 pictureY;
    Sint16 groundY;
} SEAM_RECT;

// One of the places of a joined map. The last is the local maps' editor's (book1/map_edits.h): the
// whole place, its first cell the place's, with no rectangles and no camera boxes.
typedef struct SEAM_PLACE
{
    Sint32           scene;
    Sint32           map;         // the place's own map, whose points the scene reads
    Sint16           column, row; // its ground's corner in the joined ground, in cells
    Sint16           width, height; // its ground, in cells
    const SEAM_RECT *rects;
    const Sint16    *cameraBoxes; // what no map covers, in the scene's own pixels (MAP_STATE.cameraBoxes)
} SEAM_PLACE;

// The place in charge of a rectangle of the joined ground, in cells.
typedef struct SEAM_CHARGE
{
    Sint16 place, column, row, width, height;
} SEAM_CHARGE;

// What a chunk has of its own (the tool's chunks.tsv). Only the place in charge is read so far.
typedef struct SEAM_CHUNK_ROW
{
    Sint16 place;      // the place in charge of the whole chunk; -1: by the rectangles
    Sint16 area;       // the area's name; -1: the scene's own
    Sint16 music;      // -1: the scene's own
    Sint16 encounters; // the encounter table; -1: the scene's own
} SEAM_CHUNK_ROW;

typedef struct SEAM_MAP
{
    Sint32                map;
    Sint16                width, height;      // the joined ground, in cells
    Uint8                 chunksX, chunksY;   // the place, in chunks: its cells in ROM are as many
    Uint8                 placeCount;
    Uint8                 chargeCount;
    // 256 for each empty chunk the place was grown by on the north plus 1 for each on the west
    // (the tool's grow.tsv): the cartridge's edits count in the place's cells, so those made
    // under another number are moved as they are read (syMapEditsRead).
    Uint16                layout;
    const SEAM_PLACE     *places;
    const SEAM_CHARGE    *charge;
    const Uint32         *cells;              // chunksX * SEAM_CHUNK a row, three layers
    const Uint8          *shapes;
    const SEAM_CHUNK_ROW *chunks;             // by row, then column
} SEAM_MAP;

extern const SEAM_MAP SeamMaps[];
extern const Uint8    SeamMapCount;

#if GS_BIGSAVE
// Run-time chunks (the editor build; book1/map_edits.h, "Run-time chunks"). A place may have rows
// and columns of empty chunks added in the game's editor beyond those its ROM has. The ROM's
// tables stay as they are and so does everything counted by them: a place's corner, its
// rectangles, the rectangles of charge, a scene's own pixels and so a saved position. The
// run-time chunks lie outside the ROM's cells, at negative columns and rows on the west and the
// north and past its last on the east and the south, and what is here says how far the place
// now reaches. It is kept with the map's state, in the bytes of the fourth layer's place, which
// a field map does not have (MAPGRID_FIELD_STATE_SIZE gives them room), cleared as a map is
// loaded and set by fdSeamMapLoaded (fdSeamGrownLoad) from the store's header.
//
// - A chunk outside the ROM's is made as it comes into the window: every cell SeamBlanks' word
//   of its layer (the blank picture, a wall, no attribute, nothing for an actor) and its shape
//   (flat), as the tool writes the cells no map covers; the cartridge's entries are then laid
//   over it as over any chunk.
// - The cartridge's entries count in the place's cells with the run-time chunks in it: the ROM's
//   column plus 32 for each column of chunks on the west, and the rows alike (editor.column and
//   editor.row below are taken from the ROM's to get them).
// - A copy's source cell that the window does not hold is read from the ROM (fdSeamRomCell), where
//   the ordinary build leaves the cell out: what is built in a run-time chunk is copied from
//   ground that may be chunks away. Such a cell is the ROM's own, without what other edits made
//   of it: a copy of a copy is right only while its source is in the window with it.
// - The editor's place is the whole of it: `editor` below, the ROM's with its corner at the
//   place's first cell, which fdSeamCurrent gives in the ROM's place.
// - No scene is handed over in a run-time chunk: the scene the leader came in with stays in
//   charge, which is the nearest ROM chunk's unless he walked along the place's edge. No camera
//   box covers one.
// - The ring. While the local maps' editor is the scene, the window and the camera reach one
//   row or column of chunks further on every side the place could still be grown on (the limits
//   of syMapStoreGrow; none without a store): blank chunks like any outside the ROM's, kept
//   nowhere. left, top, right, bottom, endColumn and endRow below have the ring in them then;
//   `editor` never has, and its corner is what the entries, the editor's cursor and
//   fdSeamRomCell count from, so the cursor's column or row is negative in the ring's north and
//   west. The editor grows the place under the first edit laid in the ring and opens again
//   (book1/scene/local_map_editor.c, edRing). In any other scene these are the place's own.
typedef struct SEAM_GROWN
{
    Uint16     magic;             // SEAM_GROWN_MAGIC once set for the map loaded
    Sint16     left, top;         // the first cell the window may hold, in the ROM's cells: 0 or less
    Sint16     right, bottom;     // the ground's end (SEAM_MAP.width and height, or the chunks' end
                                  // on a side with run-time chunks or the ring)
    Sint16     endColumn, endRow; // the chunks' end
    Uint16     index;             // the joined map's place in SeamMaps
    SEAM_PLACE editor;            // the place with its run-time chunks, without the ring
} SEAM_GROWN;

#define SEAM_GROWN_MAGIC   0x5347
#define SEAM_GROWN_OF(map) ((SEAM_GROWN *)&((MAP_STATE *)(map))->layers[3])
// A layer's blank cell and (the fourth) the blank shape, by joined map as SeamMaps.
extern const Uint32 SeamBlanks[][4];
// (field_map_grid.c) Sets the loaded map's SEAM_GROWN for the joined place.
void fdSeamGrownLoad(const SEAM_MAP *seam);
// Copies width by height cells, whole chunks, from the place's cell (column, row), a chunk's
// corner in the ROM's cells, to the window's cell `to` (cells from a quarter's first), every
// layer: from ROM, or blank for a chunk the ROM has not.
void fdSeamChunksIn(const SEAM_MAP *seam, Sint32 column, Sint32 row, Sint32 to, Sint32 width, Sint32 height);
// A layer's cell as the ROM has it, and its shape, at the loaded place's (column, row) counted
// with the run-time chunks, as an entry counts: blank in a run-time chunk.
Uint32 fdSeamRomCell(Sint32 layer, Sint32 column, Sint32 row, Uint8 *shape);
#endif

// How far, in pixels, the leader must be inside another place's rectangle before that place takes
// charge: walking back and forth on the line does not hand the scene over each step.
#define SEAM_MARGIN     8

// The place in charge now, when a joined map is loaded; NULL otherwise.
const SEAM_PLACE *fdSeamCurrent(void);
// Before the map is loaded: a Free Roam file entering a joined place takes the joined map.
void              fdSeamChooseMap(void);
// After it is loaded, and again after the entrance is applied: the scene's view of the grid.
void              fdSeamMapLoaded(void);
void              fdSeamSetCamera(void);
// Each tick the player walks: hands the scene over. Returns 1 when it did.
Sint32            fdSeamUpdate(void);
// Each tick, before the layers are scrolled: moves the window when the view nears its edge.
void              fdSeamWindowUpdate(void);
// One of the cartridge's copies (book1/map_edits.h) made in the window of a joined place, as far
// as the window holds its cells. Returns 0, having done nothing, on any other map.
struct LOCAL_EDIT;
Sint32            fdSeamEditCopy(const struct LOCAL_EDIT *edit);
// The cells from a layer past the third's start to the scene's own first cell (0 on any other map).
Sint32            fdSeamWholeGridOffset(void);
// 1 when the cell at the scene's pixel (x, z) is another place's ground.
Sint32            fdSeamIsForeignGround(FIXED x, FIXED z);
// Loads map's own scene block (its points) over the loaded one (field_map_grid.c).
void              fdMapGridLoadSceneBlock(Sint32 map);

// The map's rectangle copies as a Book 1 scene calls them (book1/prelude.h), by the scene's own
// grid: on a joined map the rectangles are found in the joined grid, and a copy from or to cells
// that are not in it is left out.
void fdSeamCopyTilesIndicesRect(
    Sint32 srcX, Sint32 srcY, Uint32 destX, Uint32 destY, Uint32 width, Uint32 height);
void fdSeamCopyAttributeRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY);
void fdSeamCopyDrawnPicturesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY);
void fdSeamCopyRawMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY);
void fdSeamCopyMetatilesRect(
    Sint32 srcX, Sint32 srcY, Sint32 width, Sint32 height, Sint32 destX, Sint32 destY);
void fdSeamPlayMapEdit(const Uint16 *steps, Sint32 destX, Uint32 destY);

#endif
