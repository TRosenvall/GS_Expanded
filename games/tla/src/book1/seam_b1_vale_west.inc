// Written by tools/gs-maps/join_maps.py from tools/gs-maps/joined/b1_vale_west: do not edit.
// The joined map b1_vale_west: each scene's place in it and its view of the grid (field/seam.h).

extern char MapIndexB1ValeWest;
extern char SceneIdB1Vale;
extern char MapIndexB1Vale;
static const SEAM_RECT SeamB1ValeWestValeRects[] = {
    // the scene's own grid: column, row, width, height; then the joined grid's column, and its
    // row for a cell's picture and for a cell's ground
    {0, 0, 30, 64, 30, 0, 0},
    {30, 0, 30, 64, 30, 64, 64},
    {60, 0, 30, 64, 94, 0, 0},
    {0, 96, 8, 4, 64, 64, 64},
    {0, 101, 10, 3, 72, 64, 64},
    {0, 0, 0, 0, 0, 0, 0},
};
static const Sint16 SeamB1ValeWestValeCameraBoxes[] = {
    // what the camera may not show, in the scene's own pixels: left, top, right, bottom
    -480, 0, 0, 224,
    -480, 784, 0, 1024,
    -1,
};
extern char SceneIdB1ValeKradensCottage;
extern char MapIndexB1ValeKradensCottage;
static const SEAM_RECT SeamB1ValeWestValeKradensCottageRects[] = {
    // the scene's own grid: column, row, width, height; then the joined grid's column, and its
    // row for a cell's picture and for a cell's ground
    {0, 0, 30, 35, 0, 14, 22},
    {30, 0, 30, 35, 0, 78, 86},
    {60, 0, 30, 35, 64, 14, 22},
    {0, 35, 6, 3, 82, 64, 64},
    {0, 0, 0, 0, 0, 0, 0},
};
static const Sint16 SeamB1ValeWestValeKradensCottageCameraBoxes[] = {
    // what the camera may not show, in the scene's own pixels: left, top, right, bottom
    0, -352, 480, -128,
    0, 432, 480, 672,
    -1,
};
static const SEAM_PLACE SeamB1ValeWestPlaces[] = {
    // scene, its own map, its ground's corner (column, row) and size in the joined ground, rects, boxes
    {(Sint32)&SceneIdB1Vale, (Sint32)&MapIndexB1Vale, 30, 0, 30, 64, SeamB1ValeWestValeRects, SeamB1ValeWestValeCameraBoxes},
    {(Sint32)&SceneIdB1ValeKradensCottage, (Sint32)&MapIndexB1ValeKradensCottage, 0, 22, 30, 35, SeamB1ValeWestValeKradensCottageRects, SeamB1ValeWestValeKradensCottageCameraBoxes},
};
static const SEAM_CHARGE SeamB1ValeWestCharge[] = {
    // the place in charge of a rectangle of the joined ground: place, column, row, width, height
    {1, 0, 0, 31, 64},
    {0, 31, 0, 29, 64},
};
#define SEAM_B1_VALE_WEST {(Sint32)&MapIndexB1ValeWest, 60, 64, 2, 2, SeamB1ValeWestPlaces, SeamB1ValeWestCharge}
