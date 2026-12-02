#ifndef ALCHEMY_ICON_MENU_H
#define ALCHEMY_ICON_MENU_H

// The icon menu's state: the row of command icons the field menu, the File Screen, the shops and
// the Yes/No menu are chosen from.

#include "types.h"
#include "static_assert.h"
#include "window/window.h"

// A command icon of the icon menu: its OAM attributes, its place and its VRAM cache slot.
typedef struct ICON_MENU_ENTRY
{
    Uint32 link; // The sprite queue's link, then OAM attributes 0 and 1 and attribute 2
    Uint32 attr01;
    Uint32 attr2;
    Sint16 x;    // screen pixels; an icon at 0 is not drawn
    Sint16 y;    // screen pixels
    Uint16 unused;
    Uint16 slot; // VRAM cache entry of the icon's picture
} ICON_MENU_ENTRY;

// The icon menu: up to six command icons in a row, the windows of their labels, the icons' resource
// ids, the selection and the layout.
typedef struct ICON_MENU_STATE
{
#if GS_EXPANDED
    // More in the expanded build: the File Screen's Extras, Packs and Debug.
    ICON_MENU_ENTRY entries[9];
#else
    ICON_MENU_ENTRY entries[6];
#endif
    WINDOW         *window;          // the label window naming the selected icon
    WINDOW         *lowerWindow;     // password level / transfer explanation window, below heading
    WINDOW         *upperWindow;     // those menus' heading window
#if GS_EXPANDED
    Uint8           commandIcons[12]; // icon ids, also command names (MsgCommandName + id)
#else
    Uint8           commandIcons[8]; // icon ids, also command names (MsgCommandName + id)
#endif
    Sint16          selection;       // the icon chosen, 0 to count - 1
    Sint16          count;           // icons in the row, up to 6
    Sint16          width;           // tiles
    Sint16          labelBase;       // first label msg (+ selection), or 0 for command names
    Sint16          row;             // tiles
    Sint16          drawnSelection;  // selection explanation was last drawn for; -1 redraws
#if GS_EXPANDED
    // The File Screen's row: `shown` icons are drawn at a time (0 for a row that does not
    // scroll), the first of them icon `first`; `fileScreen` gives Packs and Debug their names.
    Sint16          first;
    Sint16          shown;
    Sint16          fileScreen;
#endif
} ICON_MENU_STATE;

STATIC_ASSERT(sizeof(ICON_MENU_ENTRY) == 20);
STATIC_ASSERT(offsetof(ICON_MENU_ENTRY, slot) == 18);
#if !GS_EXPANDED
STATIC_ASSERT(sizeof(ICON_MENU_STATE) == 152);
STATIC_ASSERT(offsetof(ICON_MENU_STATE, window) == 120);
STATIC_ASSERT(offsetof(ICON_MENU_STATE, selection) == 140);
STATIC_ASSERT(offsetof(ICON_MENU_STATE, labelBase) == 146);
STATIC_ASSERT(offsetof(ICON_MENU_STATE, drawnSelection) == 150);
#endif

#endif
