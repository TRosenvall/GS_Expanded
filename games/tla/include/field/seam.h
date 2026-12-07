#ifndef ALCHEMY_FIELD_SEAM_H
#define ALCHEMY_FIELD_SEAM_H

// Joined maps and the hand-over of the scene at a seam (docs/ideas/seamless-maps.md; the expanded
// build, a Free Roam file only). tools/gs-maps/join_maps.py joins two places' maps into one map
// resource and writes what is here for each (games/tla/src/book1/seam_<name>.inc, linked from
// book1/tables.c). The two places stay two scenes: each keeps its own pixels, counted from its own
// ground's corner, and as the leader crosses from one's ground to the other's the scene in charge
// is changed without loading the map again (field/field_seam.c).

#include "types.h"

// A rectangle of a scene's own grid and where its cells are in the joined grid. A cell's picture
// and a cell's ground (behavior, attribute, shape) of a raised map are in different rows.
typedef struct SEAM_RECT
{
    Uint8 x, y, width, height; // in the scene's own grid; width 0 ends the list
    Uint8 joinedX;
    Uint8 pictureY;
    Uint8 groundY;
} SEAM_RECT;

// One of the places of a joined map.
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
    Uint8 place, column, row, width, height;
} SEAM_CHARGE;

typedef struct SEAM_MAP
{
    Sint32             map;
    Uint8              width, height; // the joined ground, in cells
    Uint8              placeCount;
    Uint8              chargeCount;
    const SEAM_PLACE  *places;
    const SEAM_CHARGE *charge;
} SEAM_MAP;

extern const SEAM_MAP SeamMaps[];
extern const Uint8    SeamMapCount;

// How far, in pixels, the leader must be inside another place's rectangle before that place takes
// charge: walking back and forth on the line does not hand the scene over each step.
#define SEAM_MARGIN     8
// A map whose south rows were left out of the joined ground (Vale's way to the plaza): the joined
// map is used north of this many rows from its south edge, and the place's own map south of it,
// loaded with a fade at the same spot. Two rows further north going back.
#define SEAM_SOUTH_ROWS 6

// The place in charge now, when a joined map is loaded; NULL otherwise.
const SEAM_PLACE *fdSeamCurrent(void);
// Before the map is loaded: a Free Roam file entering a joined place takes the joined map.
void              fdSeamChooseMap(void);
// After it is loaded, and again after the entrance is applied: the scene's view of the grid.
void              fdSeamMapLoaded(void);
void              fdSeamSetCamera(void);
// Each tick the player walks: hands the scene over, or loads the other map. Returns 1 when it did.
Sint32            fdSeamUpdate(void);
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
