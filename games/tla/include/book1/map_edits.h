#ifndef ALCHEMY_BOOK1_MAP_EDITS_H
#define ALCHEMY_BOOK1_MAP_EDITS_H

// The maps' edits made in the game (docs/packs.md, "The map editor"): the World Map's, and Book
// 1's local maps' (below, "The local maps"). In a Free Roam file
// the World Map's scene opens an editor (hold L, press SELECT; games/tla/src/book1/scene/
// map_editor.c) in which patches of the map are copied and pasted. What it changes is kept on the
// cartridge, in the one flash sector the saves never use, and laid over the map as its tiles are
// loaded (fdWorldMapWriteLayerMetatileTile). tools/gs-maps/save_edits.py reads the sector out of
// a save file and writes the edits into tools/gs-packs/free_roam_world.tsv.
//
// The sector, 4,096 bytes at offset 0xF000 of a save file, all little-endian:
//
//   0x00  4  the magic, "GSME"
//   0x04  2  the version, 3 (1 and 2 are read too: 2 is the same without the local maps' copies,
//            1 also without checkpoints)
//   0x06  2  the count of entries, 0 to 510
//   0x08  4  the checksum: the sum of the bytes of the count's edits (8 bytes each), plus the
//            count
//   0x0C  4  the layout of the joined places the list was made under: the sum of their layout
//            numbers (field/seam.h, SEAM_MAP.layout), 0 while none is grown north or west and in
//            every list of before 7 December. A list read under another sum has its entries
//            for the joined place moved with the place's cells, or left out (syMapEditsRead).
//   0x10  8 each: the edits, 510 at most
//
// A World Map edit is one cell of one layer as it should be: a cell is 32 pixels of the world, two by two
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
//
// The local maps. In a Free Roam file any of Book 1's local maps opens an editor of its own (hold
// L, press SELECT; games/tla/src/book1/scene/local_map_editor.c) in which a rectangle of the
// map's cells is copied to another place of the same map. Its edits share the list, each one
// entry that says what was copied where, not what the cells hold:
//
//   0  2  bit 15 set, which no World Map edit's column has (and the whole never 0xFFFF, a
//         checkpoint); bits 12 to 14 the layer mode, 0 to 5 (LOCAL_EDIT_ALL and on); bits 0 to 11
//         the map, its row of MapsWork (map/resources.s; Book 1's follow The Lost Age's, in the
//         order of games/book1/src/map_rows.inc)
//   2  1  the source's column, in cells of 16 pixels   3  1  the source's row
//   4  1  the destination's column                     5  1  the destination's row
//   6  1  the width in cells                           7  1  the height
//
// A column and a row are counted in each layer from that layer's own start in the map's grid of
// 128 by 128 cells (the map's header; a joined map's are its own, not those of the scenes that
// share it). The modes: all (every layer's picture, and the ground: a cell's behavior, its
// attribute, the layer and priority it gives an actor, and its shape), the pictures of the three
// layers, the ground alone, and the picture of one layer (0 the ground's, 1, 2). The entries are
// played in order on the map as it is loaded (fdLocalEditsApply), before the scene's own code
// runs, so a copy may take cells an earlier one changed. tools/gs-maps/save_edits.py plays them
// on the map's tables.
//
// A paint. In the same editor's paint mode one 8-pixel tile of the map's tileset is put on one
// quarter of a cell of one picture layer. Such an entry has mode 6 (LOCAL_EDIT_PAINT):
//
//   0  2  as a copy's, the mode 6
//   2  1  the cell's column                            3  1  the cell's row
//   4  2  the tile as the map's table of cell pictures holds one: bits 0 to 9 the tile's number
//         as the layer counts it (the ground layer's 0 is tileset slot 0, an upper layer's is
//         slot 512), bit 10 mirrored left to right, bit 11 upside down, bits 12 to 15 the
//         palette row (0 to 13)
//   6  1  bits 0 and 1 the quarter (0 top left, 1 top right, 2 bottom left, 3 bottom right);
//         bits 2 and 3 the layer (0 the ground's, 1, 2)
//   7  1  zero
//
// It is played in its turn among the copies (fdLocalEditPaintCell): the cell takes the picture
// that is its own with that quarter changed, the one the map's table already has or, with none,
// a new one after the table's last (a table holds 4,095; with no room the paint is left out).
// A map's table in memory ends at the first picture whose four tiles are all 0xFFFF: the loader
// fills the room after a Book 1 map's own with that in a Free Roam file. Since the last
// checkpoint, and after the map's last copy, a quarter has one paint at most, which painting it
// again rewrites. A build of before the paints plays the copies and leaves the paints out (no
// layer is the one their mode names), so the version is still 3.
//
// A stamp. In paint mode a rectangle of quarter cells can be taken as the pen (B held while the
// cursor moves) and laid elsewhere on the layer painted. Such an entry has mode 7
// (LOCAL_EDIT_STAMP), and like a copy it says what was copied where, not what the tiles are:
//
//   0  2  as a copy's, the mode 7
//   2  1  the source's column, in quarter cells of 8 pixels (a cell's column times 2, plus 1 for
//         its right half): 0 to 255, which covers a layer's 128 cells and a joined place's
//   3  1  the source's row, in quarter cells
//   4  1  the destination's column, in quarter cells   5  1  the destination's row
//   6  1  bits 0 to 3 the width less 1, bits 4 to 7 the height less 1, in quarter cells: 16 by
//         16 at most
//   7  1  bits 0 and 1 the layer (0 the ground's, 1, 2); the rest zero
//
// It is played in its turn (fdLocalEditStampCells): the tiles of the source's quarters on that
// layer (each the picture table's halfword: number, flips, palette row) are read as they then
// are, all of them before any is written, so a stamp may lie over its own source; then every
// cell the destination touches takes the picture that is its own with those quarters changed,
// found in the map's table or added after its last, once a cell. A source quarter outside the
// grid (in a joined place, outside the window) leaves its destination quarter as it is, and a
// destination cell outside is left out; with no room in the table a cell is left as it is. A
// stamp is never rewritten: each one laid is an entry. A build of before the stamps leaves them
// out (no layer is the one their mode names), so the version is still 3.
//
// The editor build (GS_BIGSAVE, docs/bigsave-test.md). A ROM built with that switch declares the
// 128 KB flash chip and keeps the edits in the chip's second bank, the second 64 KB of the save
// file (offset 0x10000), sixteen sectors of 4,096 bytes; sector 15 above is left as it is. The
// entries are the same 8 bytes, in two lists:
//
//   sector 0       the header (below)
//   sector 1       the header's copy, written after it
//   sector 2       the World Map's list, in sector 15's form: "GSME", version 3, a count of 510
//                  at most, the checksum, a layout of 0, the entries: World Map edits and that
//                  editor's checkpoints, none of the local maps'
//   sectors 3-15   the local maps' list: 512 entries a sector with nothing else in it, 6,656 in
//                  all, entry i at byte (i % 512) * 8 of sector 3 + i / 512: the local maps'
//                  copies, paints and stamps and that editor's checkpoints
//
// The header, 276 bytes at the sector's start, the rest zeros:
//
//   0x00  4      the magic, "GSEB"
//   0x04  2      the version, 2 (1 is read too: 228 bytes, without the run-time chunks' table,
//                its checksum at 0xE0 the sum of the 56 words before it)
//   0x06  2      the count of the local list's entries, 0 to 6,656
//   0x08  4      the layout of the joined places the list was made under (as sector 15's)
//   0x0C  2      bit s set: data sector s (sector 3 + s) has a checkpoint among its counted entries
//   0x0E  2      zero
//   0x10  4 x13  each data sector's sum: the sum of the words of its counted entries
//   0x44  4 x13  each data sector's maps: bit (map & 31) set for the map (bits 0 to 11 of the
//                first halfword) of each of its counted local entries. A loader reads only the
//                sectors with its map's bit.
//   0x78  8 x13  each data sector's chunks, 64 bits (two words, the low first): bit
//                (row / 32 & 7) * 8 + (column / 32 & 7) set for every chunk of 32 by 32 cells
//                that a counted local entry writes to (a paint's cell, a copy's or a stamp's
//                destination). A joined place's loader, which lays the edits over the chunks it
//                has just copied in, reads only the sectors with one of those chunks' bits.
//   0xE0  12 x4  the run-time chunks (below) of four joined places at most, a record each:
//                  0  2  the place's map, its row of MapsWork (as an entry's bits 0 to 11)
//                  2  4  how many rows or columns of chunks were added in the game on the
//                        north, the south, the west and the east, a byte each; all 0: the
//                        record is free
//                  6  2  the place's layout number in the ROM the counts were made on top of
//                        (SEAM_MAP.layout)
//                  8  2  that ROM's chunksX and chunksY, a byte each
//                 10  2  zero
//   0x110 4      the checksum: the sum of the 68 words before it
//
// A sum is of 32-bit words, little-endian, not of bytes as sector 15's.
//
// A header that fails a check is passed over for its copy; with neither there is no store. A
// data sector whose counted entries do not add up to its sum is left out by the loaders. What a
// data sector holds past the count is not looked at (going back to a checkpoint only lowers the
// count). Each editor has its own checkpoints: the World Map's sets and goes back to those of
// the World Map's list, a local map's to those of the local list, and "forget all" empties the
// editor's own list alone.
//
// Writing (syMapEditsWrite): the data sectors that changed, then the header, then its copy, each
// only if the chip does not hold the same bytes already. Cut short after the data and before
// the header, the old header counts the old entries: right when entries were only added (the
// old ones' bytes, and so their sum, are as they were), and the last sector is left out by its
// sum when an old entry was rewritten. Cut short in a header, the other copy is whole.
//
// The local maps' editor holds the list's last entries only, in a WORLD_EDITS: as it opens the
// last 254 (MAP_STORE_KEEP), its `checksum` then the count of the entries before them
// (MAP_STORE_BASE); when its 510 are taken it writes them and starts again from the last 254.
// A paint looks for its quarter's own entry among those. The loaders read one sector at a time
// into 4,096 bytes of the heap (syMapStoreSector).
//
// Run-time chunks. In the editor build a joined place can be given rows and columns of empty
// chunks from inside the local maps' editor (L+R held, the pad pushed outward on the place's
// outermost row or column: local_map_editor.c, edGrow), on top of those its ROM has (the tool's
// grow.tsv). A chunk so added has no cells stored anywhere: it is blank wall as it comes into the
// window (fdSeamChunksIn), and what is built on it is the list's ordinary entries. Only the
// counts are kept, in the header's records above. The entries count in the place's cells with
// the run-time chunks in it, and the header's layout word is the ROM's layouts plus 256 for
// each run-time row on the north and 1 for each column on the west: adding on the north or the
// west moves the store's entries of the place 32 cells, as a place grown in the ROM does
// (syMapStoreRelayout), and is refused when an entry would be moved past what its bytes can
// say (cell 255; a stamp's quarter cell 255, which is cell 127).
//
// A record holds for the ROM it was made on. As the game starts, a record whose place's ROM
// layout number or chunks are no longer the record's is dropped: the place was joined again
// with those chunks in it (tools/gs-maps/save_edits.py grows the sources by the counts as it
// brings a save's edits in, so the next build's ROM has the chunks and its layout number is
// the one the entries were made under), or was grown or shrunk some other way. The layout word
// then says whether the entries are where the new ROM has the cells, and they are moved if not.
//
// As the game starts (syBigSaveBoot) a second bank without the store has it made, and a valid
// list in sector 15 (an ordinary build's) is copied into it, once: the World Map's edits to
// sector 2, the local maps' to sector 3, a checkpoint to each list that has edits since its last.
// A store made under another layout of the joined places is moved then too.

#include "types.h"
#include "sdk/bigsave.h"

#define MAP_EDITS_SECTOR    15
#define MAP_EDITS_MAGIC     0x454d5347 // "GSME"
#define MAP_EDITS_VERSION   3
#define MAP_EDITS_VERSION_1 1 // 1 (no checkpoints) and 2 (no local maps) are read, and written back as 3
#define MAP_EDITS_CHECKPOINT 0xffff // an entry's column
#define MAP_EDITS_MAX       510
#define MAP_EDITS_LAYER_BIT 0x8000

typedef struct WORLD_EDIT
{
    Uint16 column;
    Uint16 row; // and MAP_EDITS_LAYER_BIT
    Uint8  tiles[4];
} WORLD_EDIT;

// A local map's edit, in a WORLD_EDIT's place.
typedef struct LOCAL_EDIT
{
    Uint16 map; // MAP_EDITS_LOCAL, the mode and the map
    Uint8  srcColumn;
    Uint8  srcRow;
    Uint8  destColumn;
    Uint8  destRow;
    Uint8  width;
    Uint8  height;
} LOCAL_EDIT;

// A paint, in a LOCAL_EDIT's place.
typedef struct LOCAL_PAINT
{
    Uint16 map; // MAP_EDITS_LOCAL, LOCAL_EDIT_PAINT and the map
    Uint8  column;
    Uint8  row;
    Uint16 tile;  // the picture table's halfword: the tile, its flips, its palette row
    Uint8  where; // the quarter, and the layer times 4
    Uint8  zero;
} LOCAL_PAINT;

// A stamp, in a LOCAL_EDIT's place: columns and rows in quarter cells.
typedef struct LOCAL_STAMP
{
    Uint16 map; // MAP_EDITS_LOCAL, LOCAL_EDIT_STAMP and the map
    Uint8  srcColumn;
    Uint8  srcRow;
    Uint8  destColumn;
    Uint8  destRow;
    Uint8  size;  // the width less 1, and the height less 1 times 16
    Uint8  layer; // 0 to 2
} LOCAL_STAMP;

#define LOCAL_STAMP_WIDTH(size)    (((size) & 15) + 1)
#define LOCAL_STAMP_HEIGHT(size)   (((size) >> 4) + 1)
#define LOCAL_STAMP_SIDE           16

#define LOCAL_PAINT_QUARTER(where) ((where) & 3)
#define LOCAL_PAINT_LAYER(where)   (((where) >> 2) & 3)
// A map's cell pictures in memory: 4,095 at most, four halfwords each; a picture of four of these
// is none, the table's end.
#if GS_BIGSAVE
// (The editor build keeps the last of them for its notes, LOCAL_PICTURES.)
#define LOCAL_PAINT_PICTURES       4094
#define LOCAL_PEN_PICTURE          4095
#else
#define LOCAL_PAINT_PICTURES       4095
#define LOCAL_PEN_PICTURE          LOCAL_PAINT_PICTURES
#endif
#define LOCAL_PAINT_NO_TILE        0xffff
// The editor's pen, kept where the 4,096th picture would be, which no map has: it stays through
// the map being loaded again (an edit taken back).
typedef struct LOCAL_PEN
{
    Uint16 magic;
    Uint16 tile;    // as LOCAL_PAINT.tile
    Uint8  quarter; // bits 0 and 1 the cursor's quarter of its cell; LOCAL_PEN_STAMP: the pen is
                    // the stamp below, not the tile
    Uint8  stampColumn; // the stamp's source, in quarter cells
    Uint8  stampRow;
    Uint8  stampSize;   // as LOCAL_STAMP.size
} LOCAL_PEN;

#define LOCAL_PEN_STAMP            0x80

#define LOCAL_PEN_MAGIC            0x4e50
#define LOCAL_PEN_AT               ((LOCAL_PEN *)(0x02020000 + LOCAL_PEN_PICTURE * 8))

#if GS_BIGSAVE
// The editor build's notes on the table of cell pictures, where picture 4,094 would be, written
// as a map is loaded (fdLocalEditsApply). With them a paint or a stamp does not go through the
// whole table for each cell (fdLocalPictureSet): a new picture goes after `next`; a picture
// from `fresh` on was made for one cell and is that cell's alone, so painting the cell again
// changes it where it is and takes no other; only the last LOCAL_PICTURES_LOOK made are looked
// through for one that is the same. `fresh` is moved up to `next` whenever cells are copied (a
// copy's entry) and as a loader or the editor begins, and past a picture a second cell takes.
// A map whose own pictures leave no room for the notes has none (LOCAL_PICTURES_KNOWN is 0) and
// takes no paint.
typedef struct LOCAL_PICTURES
{
    Uint16 own;   // the map's own pictures
    Uint16 next;  // the table's first free picture
    Uint16 fresh; // from here to next: each one cell's alone
    Uint16 unused;
} LOCAL_PICTURES;

#define LOCAL_PICTURES_AT          ((LOCAL_PICTURES *)(0x02020000 + LOCAL_PAINT_PICTURES * 8))
#define LOCAL_PICTURES_LOOK        32
#define LOCAL_PICTURES_KNOWN(map)  (((MAP_STATE *)(map))->unusedAfterBasePriority[0])
#endif

#define MAP_EDITS_LOCAL            0x8000
#define MAP_EDITS_LOCAL_MAP_MASK   0x0fff
#define MAP_EDITS_LOCAL_MODE(map)  (((map) >> 12) & 7)
#define MAP_EDITS_IS_LOCAL(map)    (((map) & MAP_EDITS_LOCAL) && (map) != MAP_EDITS_CHECKPOINT)
#define MAP_EDITS_LOCAL_ENTRY(mode, map) (MAP_EDITS_LOCAL | (mode) << 12 | (map))

enum
{
    LOCAL_EDIT_ALL,
    LOCAL_EDIT_PICTURES,
    LOCAL_EDIT_GROUND,
    LOCAL_EDIT_LAYER_0,
    LOCAL_EDIT_LAYER_1,
    LOCAL_EDIT_LAYER_2,
    LOCAL_EDIT_MODES, // the copies' modes
    LOCAL_EDIT_PAINT = LOCAL_EDIT_MODES,
    LOCAL_EDIT_STAMP
};

typedef struct WORLD_EDITS
{
    Uint32   magic;
    Uint16   version;
    Uint16   count;
    Uint32   checksum;
    Uint32   layout;
    WORLD_EDIT edits[MAP_EDITS_MAX];
} WORLD_EDITS;

#if GS_BIGSAVE
// The editor build's store, in the chip's second bank (above).
#define MAP_STORE_MAGIC          0x42455347 // "GSEB"
#define MAP_STORE_VERSION        2
#define MAP_STORE_VERSION_1_WORDS 56 // a version 1 header's words before its checksum
#define MAP_STORE_GROWN_PLACES   4
// The most chunks a place has each way with its run-time ones: an entry's column and row are bytes.
#define MAP_STORE_CHUNKS_MAX     8
#define MAP_STORE_HEADER_SECTOR  0
#define MAP_STORE_HEADER_COPIES  2
#define MAP_STORE_WORLD_SECTOR   2
#define MAP_STORE_FIRST_SECTOR   3
#define MAP_STORE_SECTORS        13
#define MAP_STORE_PER_SECTOR     512
#define MAP_STORE_MAX            (MAP_STORE_SECTORS * MAP_STORE_PER_SECTOR)
// How many of the store's last entries the local maps' editor opens with.
#define MAP_STORE_KEEP           254
// In that editor's list: how many entries the store has before the list's first.
#define MAP_STORE_BASE(list)     ((list)->checksum)

// The sides of a joined place, as the run-time chunks' counts are kept.
enum
{
    SEAM_SIDE_NORTH,
    SEAM_SIDE_SOUTH,
    SEAM_SIDE_WEST,
    SEAM_SIDE_EAST
};

typedef struct MAP_STORE_GROWN
{
    Uint16 map;
    Uint8  sides[4]; // by SEAM_SIDE_...
    Uint16 layout;   // the ROM's the counts were made on
    Uint8  chunksX, chunksY;
    Uint16 zero;
} MAP_STORE_GROWN;

typedef struct MAP_STORE_HEADER
{
    Uint32 magic;
    Uint16 version;
    Uint16 count;
    Uint32 layout;
    Uint16 marks;
    Uint16 zero;
    Uint32 sums[MAP_STORE_SECTORS];
    Uint32 maps[MAP_STORE_SECTORS];
    Uint32 chunks[MAP_STORE_SECTORS][2];
    MAP_STORE_GROWN grown[MAP_STORE_GROWN_PLACES];
    Uint32 checksum;
} MAP_STORE_HEADER;

// The run-time chunks of the joined place `map`, by SEAM_SIDE_..., into four bytes (zeros with
// none, or no store).
void   syMapStoreGrown(Uint32 map, Uint8 *sides);
// Adds (change 1) or takes back (-1) a row or a column of run-time chunks on a side of the
// joined place `map`, moves the store's entries when the place's cells move, and writes the
// header. Returns one of:
enum
{
    MAP_GROW_DONE,
    MAP_GROW_NOT_JOINED, // the map is no joined place
    MAP_GROW_LIMIT,      // the place would be over MAP_STORE_CHUNKS_MAX chunks that way
    MAP_GROW_REACH,      // an entry would be moved past what it can address
    MAP_GROW_NONE,       // take back: no run-time chunks on that side
    MAP_GROW_USED,       // take back: an entry touches them
    MAP_GROW_FAILED      // no store, no memory, or the write failed
};
Sint32 syMapStoreGrow(Uint32 map, Uint32 side, Sint32 change);

// The entries of data sector `sector` into `out` (4,096 bytes), for a loader of the local map
// `map`: their count; 0 for a sector without that map's bit, or one that fails its sum;
// MAP_STORE_ELSEWHERE for one with the map's bit and none of the bits of `chunks` (two words as
// the header's; NULL for any chunk); MAP_STORE_END past the list's end.
#define MAP_STORE_END       (-1)
#define MAP_STORE_ELSEWHERE (-2)
Sint32 syMapStoreSector(Uint32 sector, Uint32 map, const Uint32 *chunks, WORLD_EDIT *out);
// (field_map_grid.c) Every cell picture made so far may be more than one cell's from here on.
void   fdLocalPicturesShared(void);
// The entry of the local list's last checkpoint, or -1; *count takes how many it has.
Sint32 syMapStoreCheckpoint(Sint32 *count);
#endif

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

// The same for a list of the caller's: the local maps' editor and their loader keep their own,
// the World Map's being under a local map's cell pictures. (The editor build: the local list's
// last entries, read and written back; the loaders use syMapStoreSector.)
void   syMapEditsRead(WORLD_EDITS *edits);
Sint32 syMapEditsWrite(WORLD_EDITS *edits);

// One local edit made on the loaded map's grid; the same with the view drawn again; and the
// cartridge's edits of the loaded map, all made in order (field_map_grid.c).
void fdLocalEditCopy(const LOCAL_EDIT *edit);
void fdLocalEditPaste(const LOCAL_EDIT *edit);
void fdLocalEditsApply(void);
// A paint (a LOCAL_PAINT) made on the cell whose word is given.
void fdLocalEditPaintCell(const LOCAL_EDIT *edit, Uint32 *cell);
// A stamp (a LOCAL_STAMP) made on a layer whose cell (0, 0) is at `cells`: sources are read from
// the cells of the rectangle window, and only cells of the rectangle clip are written (each a
// column, a row, a width and a height, in cells). field_map_grid.c.
void fdLocalEditStampCells(const LOCAL_EDIT *edit, Uint32 *cells, const Sint32 *window, const Sint32 *clip);
// The same on an ordinary map's grid.
void fdLocalEditStamp(const LOCAL_EDIT *edit);
// The local maps' editor's scene, after the World Map's editor's; it has no map of its own.
extern char SceneIdLocalMapEditor;
#define SCENE_LOCAL_MAP_EDITOR ((Sint32)&SceneIdLocalMapEditor)
// Asked by the field engine when SELECT is pressed with L held: in a Free Roam file on one of
// Book 1's local maps, leaves for that editor and returns 1.
Sint32 fdLocalMapEditorOpen(void);

// The editor's scene, after Book 1's in the scene table.
extern char SceneIdMapEditor;
#define SCENE_MAP_EDITOR ((Sint32)&SceneIdMapEditor)
// Asked by the World Map's zoom (L held) when SELECT is pressed: in a Free Roam file on The Lost
// Age's World Map, on foot, leaves for the editor and returns 1.
Sint32 fdMapEditorOpen(void);

#endif
