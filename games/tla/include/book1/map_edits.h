#ifndef ALCHEMY_BOOK1_MAP_EDITS_H
#define ALCHEMY_BOOK1_MAP_EDITS_H

// The World Map's edits made in the game (docs/packs.md, "The map editor"). In a Free Roam file
// the World Map's scene opens an editor (hold L, press SELECT; games/tla/src/book1/scene/
// map_editor.c) in which patches of the map are copied and pasted. What it changes is kept on the
// cartridge, in the one flash sector the saves never use, and laid over the map as its tiles are
// loaded (fdWorldMapWriteLayerMetatileTile). tools/gs-maps/save_edits.py reads the sector out of
// a save file and writes the edits into tools/gs-packs/free_roam_world.tsv.
//
// The sector, 4,096 bytes at offset 0xF000 of a save file, all little-endian:
//
//   0x00  4  the magic, "GSME"
//   0x04  2  the version, 2 (1 is read too: the same without checkpoints)
//   0x06  2  the count of entries, 0 to 510
//   0x08  4  the checksum: the sum of the bytes of the count's edits (8 bytes each), plus the
//            count
//   0x0C  4  zero
//   0x10  8 each: the edits, 510 at most
//
// An edit is one cell of one layer as it should be: a cell is 32 pixels of the world, two by two
// small tiles (the editor works by the small tile and writes the whole cell it changes).
//
//   0  2  the cell's column, 0 to 511, on The Lost Age's map (The Broken Seal's column + 128)
//   2  2  the cell's row, 0 to 511 (The Broken Seal's row + 128); bit 15 is the layer, 0 the
//         ground and 1 the upper
//   4  4  the cell's four small tiles of that layer's sheet: top left, top right, bottom left,
//         bottom right
//
// An entry whose column is 0xFFFF (its other bytes 0xFFFF and zeros) is a checkpoint, set in the
// editor (L+A): it marks the list as it stood then, and going back to it cuts the list there.
// The entries are in the order they were made and a later one wins. Since the last checkpoint a
// cell of a layer has one edit at most, which a new paste rewrites; an edit from before the last
// checkpoint is left as it is and the paste adds another after it, so that cutting the list at
// the checkpoint brings the older one back. A checkpoint takes one of the 510 entries.
//
// A sector that is erased (all 0xFF) or fails any of the checks holds no edits.

#include "types.h"

#define MAP_EDITS_SECTOR    15
#define MAP_EDITS_MAGIC     0x454d5347 // "GSME"
#define MAP_EDITS_VERSION   2
#define MAP_EDITS_VERSION_1 1 // no checkpoints; read, and written back as version 2
#define MAP_EDITS_CHECKPOINT 0xffff // an entry's column
#define MAP_EDITS_MAX       510
#define MAP_EDITS_LAYER_BIT 0x8000

typedef struct WORLD_EDIT
{
    Uint16 column;
    Uint16 row; // and MAP_EDITS_LAYER_BIT
    Uint8  tiles[4];
} WORLD_EDIT;

typedef struct WORLD_EDITS
{
    Uint32   magic;
    Uint16   version;
    Uint16   count;
    Uint32   checksum;
    Uint32   zero;
    WORLD_EDIT edits[MAP_EDITS_MAX];
} WORLD_EDITS;

// The edits in memory while a Free Roam file is on the World Map or in the editor: read from the
// cartridge as the map's view is set up (syMapEditsLoad), changed by the editor, written back as
// the editor is left (syMapEditsSave). It lies in the 10 KB after the World Map's cells in view
// that the expanded build's local maps use for their metatiles (system/ewram.s).
extern WORLD_EDITS FreeRoamMapEdits;

// Entry number i is shown through a metatile of its own, this one plus i: the metatiles after the
// last the Free Roam pack's own list adds (field_map_grid.c).
Sint32 fdMapEditsFirstMetatile(void);
// Writes each edit's four small tiles into its metatile.
void   fdMapEditsInstall(void);
// Reads the sector into FreeRoamMapEdits; one that fails its checks leaves no edits.
void   syMapEditsLoad(void);
// Sets the checksum and writes FreeRoamMapEdits to the sector. Returns 0 when it is written and
// reads back the same.
Sint32 syMapEditsSave(void);

// The editor's scene, after Book 1's in the scene table.
extern char SceneIdMapEditor;
#define SCENE_MAP_EDITOR ((Sint32)&SceneIdMapEditor)
// Asked by the World Map's zoom (L held) when SELECT is pressed: in a Free Roam file on The Lost
// Age's World Map, on foot, leaves for the editor and returns 1.
Sint32 fdMapEditorOpen(void);

#endif
