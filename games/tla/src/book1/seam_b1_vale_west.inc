// Written by tools/gs-maps/join_maps.py from tools/gs-maps/joined/b1_vale_west: do not edit.
// The joined place b1_vale_west: each scene's place in it, its cells in ROM and its chunks
// (field/seam.h).

extern char MapIndexB1ValeWest;
extern const Uint32 TilesetB1ValeWestPlaceCells[];
extern const Uint8 TilesetB1ValeWestPlaceShape[];
extern char SceneIdB1Vale;
extern char MapIndexB1Vale;
static const SEAM_RECT SeamB1ValeWestValeRects[] = {
    // the scene's own grid: column, row, width, height; the layer (3: a stash, kept in the
    // grid as it is); then the place's column, and its row for a cell's picture and its ground
    {0, 0, 30, 94, 0, 30, 32, 32},
    {30, 0, 30, 94, 1, 30, 32, 32},
    {60, 0, 30, 94, 2, 30, 32, 32},
    {0, 96, 8, 4, 3, 64, 64, 64},
    {0, 101, 10, 3, 3, 72, 64, 64},
    {0, 0, 0, 0, 0, 0, 0, 0},
};
static const Sint16 SeamB1ValeWestValeCameraBoxes[] = {
    // what the camera may not show, in the scene's own pixels: left, top, right, bottom
    -480, 0, 0, 208,
    -480, 768, 0, 1504,
    -1,
};
extern char SceneIdB1ValeKradensCottage;
extern char MapIndexB1ValeKradensCottage;
static const SEAM_RECT SeamB1ValeWestValeKradensCottageRects[] = {
    // the scene's own grid: column, row, width, height; the layer (3: a stash, kept in the
    // grid as it is); then the place's column, and its row for a cell's picture and its ground
    {0, 0, 30, 35, 0, 0, 45, 53},
    {30, 0, 30, 35, 1, 0, 45, 53},
    {60, 0, 30, 35, 2, 0, 45, 53},
    {0, 35, 6, 3, 3, 82, 64, 64},
    {0, 0, 0, 0, 0, 0, 0, 0},
};
static const Sint16 SeamB1ValeWestValeKradensCottageCameraBoxes[] = {
    // what the camera may not show, in the scene's own pixels: left, top, right, bottom
    0, -336, 480, -128,
    0, 432, 480, 1168,
    -1,
};
extern char SceneIdLocalMapEditor;
static const SEAM_RECT SeamB1ValeWestEditorRects[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
static const Sint16 SeamB1ValeWestEditorCameraBoxes[] = {-1};
static const SEAM_PLACE SeamB1ValeWestPlaces[] = {
    // scene, its own map, its ground's corner (column, row) and size in the joined ground, rects, boxes
    {(Sint32)&SceneIdB1Vale, (Sint32)&MapIndexB1Vale, 30, 32, 30, 94, SeamB1ValeWestValeRects, SeamB1ValeWestValeCameraBoxes},
    {(Sint32)&SceneIdB1ValeKradensCottage, (Sint32)&MapIndexB1ValeKradensCottage, 0, 53, 30, 35, SeamB1ValeWestValeKradensCottageRects, SeamB1ValeWestValeKradensCottageCameraBoxes},
    // the local maps' editor: the whole place
    {(Sint32)&SceneIdLocalMapEditor, (Sint32)&MapIndexB1ValeWest, 0, 0, 60, 126, SeamB1ValeWestEditorRects, SeamB1ValeWestEditorCameraBoxes},
};
static const SEAM_CHARGE SeamB1ValeWestCharge[] = {
    // the place in charge of a rectangle of the joined ground: place, column, row, width, height
    {1, 0, 32, 31, 64},
    {0, 31, 32, 29, 96},
    {0, 0, 96, 31, 32},
};
static const SEAM_CHUNK_ROW SeamB1ValeWestChunks[] = {
    // a chunk's own, by row and then column: the place in charge (-1: by the rectangles), the
    // area's name, the music and the encounter table (-1: the scene's own)
    {0, -1, -1, -1}, // 0, 0 (grown: the nearest map's scene)
    {0, -1, -1, -1}, // 1, 0 (grown: the nearest map's scene)
    {-1, -1, -1, -1}, // 0, 1
    {-1, -1, -1, -1}, // 1, 1
    {-1, -1, -1, -1}, // 0, 2
    {-1, -1, -1, -1}, // 1, 2
    {-1, -1, -1, -1}, // 0, 3
    {-1, -1, -1, -1}, // 1, 3
};
#define SEAM_B1_VALE_WEST {(Sint32)&MapIndexB1ValeWest, 60, 126, 2, 4, 3, 3, 256, SeamB1ValeWestPlaces, SeamB1ValeWestCharge, TilesetB1ValeWestPlaceCells, TilesetB1ValeWestPlaceShape, SeamB1ValeWestChunks}
#define SEAM_B1_VALE_WEST_BLANK {0x00ff0000, 0x00ff0001, 0x00ff0001, 0}
