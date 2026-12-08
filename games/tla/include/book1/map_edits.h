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
// World Map's entries are the same 8 bytes; the local maps' are 12 (the store's version 3, from
// 8 December), so that a joined place's size is not what an entry can say:
//
//   0   2  the first halfword as above: bit 15, the mode, the map; 0xFFFF a checkpoint
//   2   2  a copy's source column     4  2  its source row
//   6   2  its destination's column   8  2  its destination's row
//   10  1  its width                  11 1  its height (255 cells at most each)
//
// A paint has its cell's column at 2 and row at 4, its tile's halfword at 6, zero at 8, the
// quarter and the layer at 10 (as the 8-byte paint's byte 6) and zero at 11. A stamp has its
// source and destination as a copy's, in quarter cells, its size's byte at 10 and its layer at
// 11. A checkpoint's other ten bytes are zero. (LOCAL_EDIT, LOCAL_PAINT, LOCAL_STAMP below; the
// 8-byte form is LOCAL_EDIT_NARROW.) Two lists:
//
//   sector 0       the header (below)
//   sector 1       the header's copy, written after it
//   sector 2       the World Map's list, in sector 15's form: "GSME", version 3, a count of 510
//                  at most, the checksum, a layout of 0, the entries: World Map edits and that
//                  editor's checkpoints, none of the local maps'
//   sectors 3-15   the local maps' list, from sector 3 up: 341 entries a sector (the sector's
//                  last 4 bytes unused), entry i at byte (i % 341) * 12 of sector 3 + i / 341:
//                  the local maps' copies, paints and stamps and that editor's checkpoints.
//                  (Versions 1 and 2: 512 entries of 8 bytes a sector, 6,656 in all.)
//                  And the drawn tiles (below), from sector 15 down, 102 records of 40 bytes a
//                  sector. A sector is the entries' or the tiles': the list's are the first
//                  (count + 340) / 341, the tiles' the last `tileSectors` of the header, and
//                  neither kind takes a sector while the two together would be more than 13.
//                  With no tile drawn the list has all 13, 4,433 entries; each sector of tiles
//                  takes 341 entries' room for 102 tiles (2,000 entries, 6 sectors, leave 7 for
//                  714 tiles; 13 sectors of tiles hold 1,326).
//
//                And the redrawn sprite frames (below), in whichever data sectors the header's
//                `sprites` names: sectors neither the list nor the tiles have reached. The
//                list or the tiles, needing a sector the frames have, have its records moved
//                to another first (syMapSpritesVacate), and are refused only when the frames
//                have nowhere to go.
//
// The header, 296 bytes at the sector's start, the rest zeros:
//
//   0x00  4      the magic, "GSEB"
//   0x04  2      the version, 5. (4: 288 bytes, without the last three fields below, its
//                checksum at 0x11C the sum of the 71 words before it. 3: as 4 without drawn
//                tiles, its 0x0E a zero. Either is read as 5 with no frames and the saves not
//                consolidated, and written as 5 as the game starts, its data sectors untouched.)
//                (1: 228 bytes, without the run-time chunks' table, its
//                checksum at 0xE0 the sum of the 56 words before it. 2: 276 bytes, its checksum
//                at 0x110. Either has 8-byte entries and is widened as the game starts.)
//   0x06  2      the count of the local list's entries, 0 to 4,433
//   0x08  4      the layout of the joined places the list was made under (as sector 15's)
//   0x0C  2      bit s set: data sector s (sector 3 + s) has a checkpoint among its counted entries
//   0x0E  2      `tileSectors`: how many of the store's last data sectors are the drawn tiles'
//   0x10  4 x13  each data sector's sum: the sum of the words of its counted entries
//                (a tiles' sector: 0)
//   0x44  4 x13  each data sector's maps (a tiles' sector: how many records it holds, from its
//                start): bit (map & 31) set for the map (bits 0 to 11 of the
//                first halfword) of each of its counted local entries. A loader reads only the
//                sectors with its map's bit.
//   0x78  8 x13  each data sector's chunks, 64 bits (two words, the low first): bit
//                (row / 32 & 7) * 8 + (column / 32 & 7) set for every chunk of 32 by 32 cells
//                that a counted local entry writes to (a paint's cell, a copy's or a stamp's
//                destination). A joined place's loader, which lays the edits over the chunks it
//                has just copied in, reads only the sectors with one of those chunks' bits. In
//                a place of more than 8 chunks a way two chunks share a bit: a sector may then
//                be read for nothing, and none that is needed is passed over.
//   0xE0  12 x4  the run-time chunks (below) of four joined places at most, a record each:
//                  0  2  the place's map, its row of MapsWork (as an entry's bits 0 to 11)
//                  2  4  how many rows or columns of chunks were added in the game on the
//                        north, the south, the west and the east, a byte each; all 0: the
//                        record is free
//                  6  2  the place's layout number in the ROM the counts were made on top of
//                        (SEAM_MAP.layout)
//                  8  2  that ROM's chunksX and chunksY, a byte each
//                 10  2  zero
//   0x110 2      `pending`: 0, or while an older store is being widened (below) the data
//                sectors not yet written in the 12-byte form
//   0x112 2      `oldBad`: while pending, bit s set when the old form's data sector s failed
//                its sum
//   0x114 4 x2   `oldSums`: while pending, the old form's sums of its data sectors 0 and 1
//   0x11C 4      `sprites`: the sectors that hold redrawn sprite frames, a bit each: bit b from
//                0 to 12 is data sector b; bit 16 + k, for k from 6 to 14, is the first bank's
//                sector k, which the frames may take only while the saves are consolidated
//   0x120 2      `flags`: bit 0, the saves are consolidated (below, "One save file")
//   0x122 2      zero
//   0x124 4      the checksum: the sum of the 73 words before it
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
// The drawn tiles (the pixel editor: book1/scene/local_map_editor.c, edPixels; docs/packs.md,
// "The pixel editor"). A record is one 8 by 8 tile of a map's tileset as the user drew it, 40
// bytes (MAP_TILE):
//
//    0  2  the sheet: bits 0 to 11 a map, its row of MapsWork, and bits 12 to 13 which of that
//          row's three sheets of 512 tiles (0 to 2: tiles A, B and C, char blocks 1 to 3). The
//          record is for that sheet's resource: every map whose row names the same resource in
//          any of its three places shows the tile, and a second record for the same resource
//          and slot, made on whichever map, replaces the first.
//    2  2  the slot in the sheet, 0 to 511
//    4  2  the record's check (syMapTileCheck: of all its other bytes)
//    6  2  a number made of the ROM's own tile in that slot when the record was made
//          (syMapTileHash)
//    8  32 the tile as VRAM holds one: 8 rows of 8 pixels, 4 bits a pixel, a row's left pixel
//          its lowest bits; never flipped. A pixel is a colour 0 to 15 of whatever palette row
//          a picture shows the tile with; 0 is clear.
//
// Tile sector t (0 the store's last sector) is data sector 12 - t; the header's `maps` of that
// data sector is the count of its records, which lie from its start with no gaps. A record
// that fails its check is passed over, so the sectors have no sums: a write cut short before
// the header leaves the old count, under which the records are the old ones or, for one
// rewritten in place, the new one. (A cut in the sector's own erase and write loses that
// sector's records, 102 at most, as it does a list sector's entries.)
//
// After a map's sheets are loaded (fdMapGridLoadMap, which a joined place's loading is too),
// each record for one of the map's three sheets is written over its slot in VRAM
// (fdMapTilesApply). First the ROM's tile there is looked at: if its number is no longer the
// record's, the ROM's tile has changed since the tile was drawn, and the record is dropped
// instead (the sector is written again without it). That is how a tile baked into the sources
// (tools/gs-maps/save_edits.py) leaves the store: the next build's ROM has the drawn tile in
// the slot. It also keeps a record from landing on another tile when a joined place's tileset
// has been numbered afresh. The animation's own tiles (sheet D) are not drawn, and a slot the
// map's tileset animation writes to is refused by the editor.
//
// The redrawn sprite frames (the sprite editor: book1/scene/sprite_editor.c; docs/
// editing-maps-by-hand.md, "The sprite editor"). A sprite's picture is 8 bits a pixel, a colour
// of the sprites' 224 (palettes 0 to 13; 0 is clear), packed in the ROM by the sprite's codec. A
// frame redrawn in the game is a record, 12 bytes and the frame (MAP_SPRITE):
//
//    0  2  the sprite: the first row of SpriteAnimationMetadata that has these pictures (rows
//          share pictures: Book 1's Dora is The Lost Age's)
//    2  1  the picture, its number in that row's list of pictures
//    3  1  the sprite's width when the frame was drawn    4  1  its height    5  1  zero
//    6  2  the frame's length in bytes, 1 to 4,084
//    8  2  the record's check (syMapSpriteCheck: of the other fields and the frame's bytes)
//   10  2  a number made of the ROM's own picture, unpacked, when the frame was drawn
//          (syMapSpriteHash)
//   12     the frame, packed as the field's decoder reads a raw picture (codec 0): a byte from 1
//          to 223 a pixel of that colour, a byte from 224 to 255 that many clear pixels less
//          223, a zero the end; then zeros to a multiple of 4 bytes
//
// A sector's records lie one after another from its start and end at the first bytes that are
// not a whole record with a good check; a sector is written whole (records taken out are closed
// up), so a write cut short loses that sector's frames, 11 of a person's on average, and no
// other's. A new record is written before the old one of the same picture is taken out. A 32 by
// 32 frame packs to about 350 bytes (1,040 at most among the ROM's own), a 64 by 64 one to about
// 700 (3,092 at most); a frame of more than 4,084 bytes is refused by the editor.
//
// As the game starts, the head of every record is read into an index in memory, 6 bytes a
// frame, 255 frames at most (MAP_SPRITE_INDEX: the first 2,048 bytes of the EWRAM heap, with the
// added animations' scripts after it, which
// the editor build's heap starts after). The field, about to draw a layer's picture
// (fdSpriteComposePicture), looks its pictures and picture number up there: nothing is read
// from the chip for a picture that was not redrawn. For one that was, the record is read (its
// check made again), and the first time since the start the ROM's own picture is unpacked once
// and its number compared with the record's: if the ROM's picture is another now (the frame was
// built into the sheets by tools/gs-maps/save_sprites.py, or the sheet changed), the record is
// marked dead in the index and the ROM's picture drawn, from then on; the sprite editor takes
// dead and stale records off the cartridge as it opens. The record's frame is drawn through the
// layer's colour mode as the ROM's would be.
//
// Added animations (the sprite editor's "Give This Its Own Frames"; docs/editing-maps-by-hand.md).
// A party sheet that fills an animation number with another pose's script can be given a script
// of its own for it, made from a leader's: the same commands and timings, its pictures new
// ones numbered after the sheet's last. Two more kinds of record keep it, told by the head's
// byte 5 (MAP_SPRITE_KIND_...), which a redrawn picture's has zero: the script (255: `picture`
// is the animation's number, byte 3 the first new picture's number, `rom` a number made of the
// ROM's own script of that number, the bytes the script, 56 at most), and each new picture (the
// animation's number plus 1; packed as any frame, `rom` zero). The store's version is still 5:
// the header is the same, and a build of before them takes neither for what it is not (a
// script's record fails as a frame; the sprite editor of playtests 172 and 173 takes the new
// pictures and scripts off the cartridge as it opens, seeing no ROM picture under them).
// As the game starts the scripts are copied into memory after the index, eight at most
// (MAP_ANIMS), but not one whose ROM script is no longer the one it was made over (the sheet has
// the animation itself now: tools/gs-maps/save_sprites.py wrote it in). The field asks for a
// sprite's script there before it takes the ROM's (fdSpriteStartAnimation,
// fdSpriteAnimationStart), and a layer running such a script draws its new pictures from their
// records and nothing at all for one that has no record: the ROM's list of pictures is never
// read past its end (fdSpriteComposePicture).
//
// One save file (syBupConsolidate; Extras, "Consolidate saves into one"; docs/bigsave-test.md).
// The game's saves are parts of three sectors in five places of the first bank's sectors 0 to
// 14; a file is written to a free place before its old copy is invalidated, so three files need
// four places and one file needs two. Consolidating keeps one file (or none) as part 0 in one of
// the first two places, invalidates every other part, and sets header.flags' bit 0. From then
// on the editor build's saves look at and write the first two places only (syBupInitState,
// syBupSelectWriteSector), the File Screen lists one file, and sectors 6 to 14 of the first bank
// are the sprite frames' to take, before any data sector of the second bank. Sector 15, the
// ordinary build's list, is left as it is. The order of the writes: the file kept is read
// whole first (nothing is changed if it does not read back); a place among the first two that
// another file has is invalidated; the file is written there as part 0; then every other part
// is invalidated; the header is marked last. A cut of power before the mark leaves a save that
// is not consolidated, with the file kept whole in one place or two.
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
// (syMapStoreRelayout), and is refused when an entry would be moved past what its halfwords can
// say (cell 65,535), which no place reaches. A place is at most 8 chunks high and 63 across
// with its run-time chunks (MAP_STORE_CHUNKS_HIGH, _WIDE; docs/ideas/seamless-maps.md, "What
// still limits a place").
//
// The editor adds them by itself under the first edit laid past the place's edge (its ring:
// field/seam.h, "The ring"; local_map_editor.c, edRing) and, as it is left, takes back every
// outermost row or column that no entry reads from or writes to (edGiveBack), so none stays
// stored empty. With the last one on the south or the east, the cells between the ROM's
// ground's end and its chunks' end count as that row's or column's, since the game shows them
// only while the place has run-time chunks there: a record keeps those two gaps (gapX, gapY)
// for tools/gs-maps/save_edits.py, which leaves an empty row out of a bake by the same rule.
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
//
// Widening (syMapStoreWiden, as the game starts). A store of version 1 or 2 is carried over
// where it lies: the 12-byte form's sector s holds entries the 8-byte form had in its sectors
// s * 2 / 3 to s, so the sectors are written from the last to the first, each made from old
// sectors not yet written over. First the header is written as it will be (version 4, the new
// sectors' sums, maps and chunks) with `pending` set; a store with `pending` is no store to the
// loaders and the editor, and the next start goes on: a pending sector that already has its
// new sum is done, another is made again from the old entries, which lie in sectors before it
// for every sector but the first two. Those two are made from their own old bytes among
// others, so a cut of power while one of them is being programmed (flash sectors 4 and 3, the
// last two writes) loses the old entries that sector held and that were not yet carried over
// (entries 512 to 681, or 0 to 340): the old sum kept in the header shows it, and they become
// entries that do nothing (a copy of no cells on map 0xFFF), the rest keeping their numbers.
// A store of more than 4,433 entries keeps its first 4,433. An old sector that failed its sum
// before (which the loaders left out) is carried over as entries that do nothing.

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

// A local map's edit as sector 15 holds one (and as the editor build's store held one before its
// version 3), in a WORLD_EDIT's place: columns and rows are bytes. The ordinary build's
// LOCAL_EDIT is this; the editor build's is wider (below) and is made from this as an ordinary
// build's list or an older store is carried over (syLocalEditWiden).
typedef struct LOCAL_EDIT_NARROW
{
    Uint16 map;
    Uint8  srcColumn;
    Uint8  srcRow;
    Uint8  destColumn;
    Uint8  destRow;
    Uint8  width;
    Uint8  height;
} LOCAL_EDIT_NARROW;

#if GS_BIGSAVE
// The editor build's entries, 12 bytes: columns and rows are halfwords, so a joined place's size
// is not what an entry can say (book1/map_edits.h, "The editor build"). The three kinds share the
// first ten bytes' layout, a paint's tile where a copy has its destination's column, and a
// paint's `where` and a stamp's `size` where a copy has its width, as in the narrow form.
#define LOCAL_COORDINATE_MAX 0xffff
typedef struct LOCAL_EDIT
{
    Uint16 map; // MAP_EDITS_LOCAL, the mode and the map; MAP_EDITS_CHECKPOINT: a checkpoint, the rest zero
    Uint16 srcColumn;
    Uint16 srcRow;
    Uint16 destColumn;
    Uint16 destRow;
    Uint8  width;
    Uint8  height;
} LOCAL_EDIT;

typedef struct LOCAL_PAINT
{
    Uint16 map;
    Uint16 column;
    Uint16 row;
    Uint16 tile;
    Uint16 zero;
    Uint8  where;
    Uint8  zero2;
} LOCAL_PAINT;

// (Columns and rows in quarter cells.)
typedef struct LOCAL_STAMP
{
    Uint16 map;
    Uint16 srcColumn;
    Uint16 srcRow;
    Uint16 destColumn;
    Uint16 destRow;
    Uint8  size;
    Uint8  layer;
} LOCAL_STAMP;
#else
#define LOCAL_COORDINATE_MAX 255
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
#endif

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
    Uint8  stampColumn; // the stamp's source, in quarter cells (the editor build: the low byte,
    Uint8  stampRow;    // the rest in LOCAL_EDITOR_WIDE)
    Uint8  stampSize;   // as LOCAL_STAMP.size
} LOCAL_PEN;

// What the editor keeps between its openings in bytes (its cursor's cell and the corner of the
// rectangle copied, in MainRoutineStateWork; the stamp's source, in the pen): the editor build
// keeps a high byte for each in MainRoutineStateWork.editorHigh, by EDITOR_HIGH_....
enum
{
    EDITOR_HIGH_COLUMN,
    EDITOR_HIGH_ROW,
    EDITOR_HIGH_CLIP_COLUMN,
    EDITOR_HIGH_CLIP_ROW,
    EDITOR_HIGH_STAMP_COLUMN,
    EDITOR_HIGH_STAMP_ROW,
    EDITOR_HIGH_COUNT
};
#if GS_BIGSAVE
#define EDITOR_WIDE(low, which) ((Sint32)((low) | MainRoutineStateWork.editorHigh[which] << 8))
#define EDITOR_WIDE_SET(low, which, value) \
    ((low) = (value), MainRoutineStateWork.editorHigh[which] = (Uint32)(value) >> 8)
#else
#define EDITOR_WIDE(low, which)            ((Sint32)(low))
#define EDITOR_WIDE_SET(low, which, value) ((low) = (value))
#endif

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
// The local maps' editor's list in the editor build: a WORLD_EDITS with the wider entries.
typedef struct LOCAL_EDITS
{
    Uint32     magic;
    Uint16     version;
    Uint16     count;
    Uint32     checksum;
    Uint32     layout;
    LOCAL_EDIT edits[MAP_EDITS_MAX];
} LOCAL_EDITS;
#else
typedef WORLD_EDITS LOCAL_EDITS;
#endif

#if GS_BIGSAVE
// The editor build's store, in the chip's second bank (above).
#define MAP_STORE_MAGIC          0x42455347 // "GSEB"
#define MAP_STORE_VERSION        5
#define MAP_STORE_VERSION_4      4 // 288 bytes, its checksum at 0x11C: no redrawn sprite frames
#define MAP_STORE_VERSION_3      3 // as 4, with no drawn tiles
#define MAP_STORE_VERSION_4_WORDS 71 // a version 3 or 4 header's words before its checksum
#define MAP_STORE_VERSION_1_WORDS 56 // a version 1 header's words before its checksum
#define MAP_STORE_VERSION_2_WORDS 68 // a version 2 header's
#define MAP_STORE_OLD_PER_SECTOR 512 // a version 1 or 2 store's entries of 8 bytes a sector
#define MAP_STORE_GROWN_PLACES   4
// The most chunks a place has with its run-time ones, across and down (docs/ideas/
// seamless-maps.md, "What still limits a place"): across, a scene's pixels are 16.16 numbers and its tables' halfwords, 2,047
// cells either way from its corner; down, a layer's start in the grid is kept in 16 bits as rows
// times 128 (MAP_LAYER.originY), 255 rows either way.
#define MAP_STORE_CHUNKS_WIDE    63
#define MAP_STORE_CHUNKS_HIGH    8
#define MAP_STORE_HEADER_SECTOR  0
#define MAP_STORE_HEADER_COPIES  2
#define MAP_STORE_WORLD_SECTOR   2
#define MAP_STORE_FIRST_SECTOR   3
#define MAP_STORE_SECTORS        13
#define MAP_STORE_PER_SECTOR     341 // of 12 bytes: 4,092 bytes, the sector's last 4 unused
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
    // How many cells the ROM's last chunks have past its ground's end, across and down (zeros in
    // a record last written before 9 December).
    Uint8  gapX, gapY;
} MAP_STORE_GROWN;

typedef struct MAP_STORE_HEADER
{
    Uint32 magic;
    Uint16 version;
    Uint16 count;
    Uint32 layout;
    Uint16 marks;
    Uint16 tileSectors;
    Uint32 sums[MAP_STORE_SECTORS];
    Uint32 maps[MAP_STORE_SECTORS];
    Uint32 chunks[MAP_STORE_SECTORS][2];
    MAP_STORE_GROWN grown[MAP_STORE_GROWN_PLACES];
    Uint16 pending; // data sectors not yet written in the 12-byte form (syMapStoreWiden); else 0
    Uint16 oldBad;  // while pending: bit s set, the old form's data sector s failed its sum
    Uint32 oldSums[2]; // while pending: the old form's sums of its first two data sectors
    Uint32 sprites;    // the sectors of redrawn sprite frames (below, MAP_SPRITE_BIT_...)
    Uint16 flags;      // MAP_STORE_CONSOLIDATED
    Uint16 zero;
    Uint32 checksum;
} MAP_STORE_HEADER;

// header.flags: the saves were consolidated (syBupConsolidate): there is one file, kept in bank
// 0's sectors 0 to 5, and bank 0's sectors 6 to 14 are the sprite frames' to take.
#define MAP_STORE_CONSOLIDATED 1

// The redrawn sprite frames (above, "The redrawn sprite frames"). A sector of the chip is a
// `place` here: bank 0's sectors are places 0 to 15, bank 1's 16 to 31. Bit b of header.sprites
// is data sector b (place 19 + b) for b from 0 to 12, and bank 0's sector b - 16 for b from 22 to
// 30 (only while the saves are consolidated).
#define MAP_SPRITE_BITS_DATA     0x00001fff
#define MAP_SPRITE_BITS_SAVES    0x7fc00000
#define MAP_SPRITE_BIT_PLACE(b)  ((b) < 16 ? 16 + MAP_STORE_FIRST_SECTOR + (b) : (b) - 16)
// The saves' sectors once consolidated: two places of three.
#define MAP_STORE_SAVE_SECTORS   6

typedef struct MAP_SPRITE
{
    Uint16 sprite;  // the row of SpriteAnimationMetadata that owns the pictures
    Uint8  picture; // which of its pictures
    Uint8  width;   // the sprite's size when the frame was drawn
    Uint8  height;
    Uint8  zero;    // the record's kind: MAP_SPRITE_KIND_... (below)
    Uint16 length;  // the bytes of the frame after this head, 1 to MAP_SPRITE_DATA_MAX
    Uint16 check;   // syMapSpriteCheck: of the other fields and the frame's bytes
    Uint16 rom;     // syMapSpriteHash of the ROM's own picture, decoded, when the frame was drawn
} MAP_SPRITE;

// MAP_SPRITE.zero, a record's kind (above, "Added animations"):
// 0, a redrawn picture of the sheet's own;
#define MAP_SPRITE_KIND_REDRAW 0
// 1 to 254, a picture the sheet does not have, of the added animation of that number less 1;
#define MAP_SPRITE_KIND_ADDED(animation) ((animation) + 1)
// 255, an added animation's script: `picture` is the animation's number, `width` the first
// picture number it added (the sheet's count of pictures when it was made), `rom` the number
// made of the ROM's own script of that number (syMapAnimHash), the frame's bytes the script.
#define MAP_SPRITE_KIND_SCRIPT 255

#define MAP_SPRITE_DATA_MAX  (4096 - 12)
#define MAP_SPRITE_SIZE(length) (sizeof(MAP_SPRITE) + (((length) + 3) & ~3))

// The frames the store has, in memory from the start of the game: the first 1,024 bytes of the
// EWRAM heap, which the editor build's heap starts after (syHeapInit). The field looks a picture
// up here before it draws one (fdSpriteComposePicture), so no flash is read for a frame that was
// not redrawn.
typedef struct MAP_SPRITE_ENTRY
{
    Uint16 sprite;
    Uint8  picture;
    Uint8  place;  // bits 0 to 4 the place; MAP_SPRITE_ADDED, MAP_SPRITE_VERIFIED, MAP_SPRITE_DEAD
    Uint16 offset; // of the record's head in its sector
} MAP_SPRITE_ENTRY;

#define MAP_SPRITE_PLACE     0x1f
// The ROM's picture was decoded once since the game started and is still the one the frame was
// drawn over;
#define MAP_SPRITE_VERIFIED  0x40
// or it is another now (the frame was baked into the sources, or the sheet changed): the frame is
// not shown, and the sprite editor takes it off the cartridge when it next opens.
#define MAP_SPRITE_DEAD      0x80
// A picture the sheet does not have (an added animation's): there is no ROM picture to compare.
#define MAP_SPRITE_ADDED     0x20
// All three: the entry is an added animation's script record, `picture` its animation's number.
#define MAP_SPRITE_SCRIPT    0xe0
#define MAP_SPRITE_INDEX_MAX 255
#define MAP_SPRITE_INDEX_BYTES 2048
#define MAP_SPRITE_INDEX_MAGIC 0x5846

typedef struct MAP_SPRITE_INDEX
{
    Uint16           magic;
    Uint16           count;
    MAP_SPRITE_ENTRY entries[MAP_SPRITE_INDEX_MAX];
} MAP_SPRITE_INDEX;

extern Uint8 EwramHeap[];
#define MAP_SPRITE_INDEX_AT ((MAP_SPRITE_INDEX *)EwramHeap)

// The added animations, in memory after the index: a sprite's animation number given a script
// of its own, which the field plays in place of the ROM's (fdSpriteStartAnimation). The script
// is the game's, two bytes a command, and its pictures from `base` on are the store's records.
#define MAP_ANIM_MAX     8
#define MAP_ANIM_SCRIPT  56 // a script's bytes at most: 28 commands
typedef struct MAP_ANIM
{
    Uint16 sprite;
    Uint8  number;
    Uint8  base;
    Uint8  script[MAP_ANIM_SCRIPT];
} MAP_ANIM;

typedef struct MAP_ANIMS
{
    Uint32   count;
    MAP_ANIM anims[MAP_ANIM_MAX];
} MAP_ANIMS;

#define MAP_ANIMS_AT ((MAP_ANIMS *)(EwramHeap + 1536))

// The added script of a sprite's animation, or NULL.
Uint8 *syMapAnimScript(Uint32 sprite, Uint32 animation);
// Whether `picture`, asked for by a layer running `script`, is one an added animation added (a
// picture the sheet does not have, which must never be looked for in the ROM's list).
Sint32 syMapAnimPicture(const Uint8 *script, Uint32 picture);
// A number made of a ROM script's commands up to the one that ends it.
Uint32 syMapAnimHash(const Uint8 *script);

// A number made of `size` bytes of pixels (a multiple of 4), 16 bits.
Uint32 syMapSpriteHash(const Uint8 *pixels, Uint32 size);
// The index's entry for a picture of the sprite whose pictures are `pictures` (a row's
// ANIMATION_METADATA.pictures), or NULL.
MAP_SPRITE_ENTRY *syMapSpriteFind(void **pictures, Uint32 picture);
// The same by the owner's row.
MAP_SPRITE_ENTRY *syMapSpriteFindRow(Uint32 sprite, Uint32 picture);
// The same for an added animation's script record.
MAP_SPRITE_ENTRY *syMapSpriteFindScript(Uint32 sprite, Uint32 animation);
// Reads an entry's record: its head, and its frame into `data` (room for MAP_SPRITE_DATA_MAX
// bytes and 4 more). Returns the frame's length, or 0 when the record is not there or fails its
// check.
Sint32 syMapSpriteRead(const MAP_SPRITE_ENTRY *entry, MAP_SPRITE *head, Uint8 *data);
// Puts a frame in the store in place of the one for its sprite and picture, or with `remove`
// takes that one out; `head` needs its sprite, picture, width, height, zero (the kind: a script's
// record is apart from a picture's of the same number), length and rom. Returns
// 0 when the store holds it, 1 when a write failed (or there is no store), 2 with no room.
Sint32 syMapSpritePut(const MAP_SPRITE *head, const Uint8 *data, Sint32 remove);
// room[0]: the frames kept; room[1]: the sectors they are in; room[2]: the sectors they could
// still take; room[3]: 1 when the saves are consolidated.
void   syMapSpriteRoom(Uint32 *room);
// Makes the index again from the cartridge.
void   syMapSpritesIndex(void);
// Consolidates the saves (docs/bigsave-test.md): file `keep` (0 to 2; -1 none) becomes the one
// file, the others are deleted, and the store's header is marked. Returns 0 when done, 1 when
// nothing was changed (no store, no such file, or the file does not read back), 2 when a write
// failed part way.
Sint32 syBupConsolidate(Sint32 keep);
// 1 while the saves are consolidated.
Sint32 syBupIsConsolidated(void);

// A drawn tile's record (above, "The drawn tiles").
typedef struct MAP_TILE
{
    Uint16 sheet;
    Uint16 slot;
    Uint16 check;
    Uint16 rom;
    Uint32 pixels[8];
} MAP_TILE;

#define MAP_TILES_PER_SECTOR 102
#define MAP_TILE_MAP_MASK    0x0fff
#define MAP_TILE_SHEET_SHIFT 12
#define MAP_TILE_SHEET_SLOTS 512
#define MAP_TILE_NONE        0xffff // a sheet: a record read that failed its check, or one to leave out
#define MAP_TILE_SHEETS      3

// A tile's number as a record keeps the ROM's (16 bits).
Uint32 syMapTileHash(const Uint32 *pixels);
// Tile sector `index`'s records into `out`, 4,096 bytes: their count (a bad one's sheet is
// MAP_TILE_NONE), or MAP_STORE_END past the tiles' last sector.
Sint32 syMapTilesSector(Uint32 index, MAP_TILE *out);
// Writes tile sector `index` from `records`, `count` of them, 4,096 bytes of the caller's that
// are spoilt: those whose sheet is MAP_TILE_NONE are left out. Returns 0 when the store holds
// them, 1 when the write failed, 2 when the sector is not the tiles' to take.
Sint32 syMapTilesWrite(Uint32 index, MAP_TILE *records, Uint32 count);
// Puts a record in the store, in place of the one for its sheet's resource and slot if there is
// one; or, with `remove`, takes that one out. Returns as syMapTilesWrite does (2: no room).
Sint32 syMapTilePut(const MAP_TILE *tile, Sint32 remove);
// room[0]: how many entries the local list may hold beside the tiles drawn; room[1]: how many
// tiles are drawn; room[2]: how many may be beside the list's entries.
void   syMapStoreRoom(Uint32 *room);
// The loader's: writes the store's tiles for map `index`'s sheets over their slots in VRAM,
// which holds the ROM's, and drops the records the ROM's tile has changed under.
void   fdMapTilesApply(Sint32 index);
// The editor's. `tile` is a tile of the map loaded, counted from char block 1's first (0 to
// 1,535). The ROM's own pixels of it into `out`, 8 words (0 when the heap has no room to decode
// the sheet in):
Sint32 fdMapTileRom(Uint32 tile, Uint32 *out);
// and `pixels` to the store as that tile's record, or the record taken out when they are the
// ROM's own. Returns as syMapTilePut does.
Sint32 fdMapTileStore(Uint32 tile, const Uint32 *pixels);
// The Extras screen's lines (syBigSaveLine): so many, so many bytes apart.
#define MAP_STORE_LINES 6
#define MAP_STORE_LINE  32

// The run-time chunks of the joined place `map`, by SEAM_SIDE_..., into four bytes (zeros with
// none, or no store). Returns 1 when there is a store, which could take more.
Sint32 syMapStoreGrown(Uint32 map, Uint8 *sides);
// Adds (change 1) or takes back (-1) a row or a column of run-time chunks on a side of the
// joined place `map`, moves the store's entries when the place's cells move, and writes the
// header. Returns one of:
enum
{
    MAP_GROW_DONE,
    MAP_GROW_NOT_JOINED, // the map is no joined place
    MAP_GROW_LIMIT,      // the place would be over MAP_STORE_CHUNKS_WIDE or _HIGH chunks that way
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
Sint32 syMapStoreSector(Uint32 sector, Uint32 map, const Uint32 *chunks, LOCAL_EDIT *out);
// (field_map_grid.c) Every cell picture made so far may be more than one cell's from here on.
void   fdLocalPicturesShared(void);
// (field_map_grid.c) Drops the cell pictures made by paints and stamps that no cell of the grid
// has any more and closes the table up, the cells renumbered: called as a joined place's chunks
// come into the window, before their edits are played. A chunk that comes in again has its
// paints and stamps played again on the ROM's cells, each cell taking a new picture while the
// one it had when the chunk left stayed in the table: without this the table filled after a
// few crossings of a place with many paints (seen 8 December: 3,000 paints on Vale's west
// side, full after the window's third move) and no paint or stamp took any more, in the scene
// or in the editor, until the map was loaded again.
void   fdLocalPicturesCollect(void);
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
void   syMapEditsRead(LOCAL_EDITS *edits);
Sint32 syMapEditsWrite(LOCAL_EDITS *edits);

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
