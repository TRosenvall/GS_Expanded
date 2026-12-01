/* Book 1: The Lost Age declares a scene's tables in field/scene_tables.h, and calls an exit region
 * a scene region. */
#ifndef BOOK1_FIELD_SCENE_H
#define BOOK1_FIELD_SCENE_H
#include "field/actor.h"
#include "field/scene_tables.h"
#define SCENE_EXIT_REGION SCENE_REGION

// A place on a map, as The Broken Seal's scenes pass one around.
typedef struct FIELD_POS
{
    FIXED x, y, z; // 16.16 fixed-point pixels
} FIELD_POS;
#endif
