// Saving: flash sectors, parts and the save workspace. Part of system.c.

// Starts DMA 3 copying from source_ to destination_ with control_.
#define BUP_START_DMA(source_, destination_, control_)                                             \
    syDMAXCopy((const void *)(source_), (void *)(destination_), (control_), REG_DMA3)

// Waits until `channel`'s transfer is done.
static __inline__ void syDMAWait(DMA_REGISTERS volatile *channel)
{
    while ((channel->control & DMA_BUSY) != 0)
    {
    }
}

// Waits until a BUP_START_DMA transfer is done.
#define WAIT_DMA()                              syDMAWait(DMA3)

// The bytes of a part's first sector that its BUP_SECTOR_HEADER takes, before the payload.
#define BUP_HEADER_BYTES                        sizeof(BUP_SECTOR_HEADER)

// Where a file's second copy of the play time lies in its part's second sector:
// mnSaveBuildFileSummary writes it to the first word of SceneLocalState, which opens the save
// image's second sector, after the part's header.
#define BUP_SECOND_PLAY_TIME_OFFSET             BUP_HEADER_BYTES
// Where The Broken Seal reads that copy, 256 bytes further into SceneLocalState:
// syBupLoadExtraSummary reads part BUP_PART_EXTRA's there.
#define BUP_BROKEN_SEAL_SECOND_PLAY_TIME_OFFSET (BUP_HEADER_BYTES + 256)

// Allocates the save workspace (heap slot HEAP_SLOT_BUP), installs the BUP_FLASH_TIMER handler of
// the SDK's flash library, identifies the flash chip (BUP_FLASH_IDENTIFY_ATTEMPTS tries, a tick
// apart) and reads each part's place, three sectors at a time, into the workspace's occupied,
// partId and counter tables: a place counts as taken when its signature and checksum are good, and
// of two copies of a part only the newer stays taken. Returns 1 when no flash chip answers, else 0.
Bool syBupInitState(void)
{
    BUP_WORKSPACE     *state;
    BUP_SECTOR_HEADER  header;
    BUP_SECTOR_HEADER *slot;
    Uint32             index;

    state = syHeapSlotAllocateEWRAM(HEAP_SLOT_BUP, sizeof(*state));
    DMA_FILL32(0, state, sizeof(*state));
    SetFlashTimerIntr(BUP_FLASH_TIMER, &IrqHandlers[IRQ_TIMER0 + BUP_FLASH_TIMER]);

    for (index = 0; index < BUP_FLASH_IDENTIFY_ATTEMPTS; index++)
    {
        if ((Uint16)IdentifyFlash() == 0)
            break;
        sySynch(1);
    }
    if (index >= BUP_FLASH_IDENTIFY_ATTEMPTS)
        return TRUE;

    for (index = 0; index < BUP_SECTOR_COUNT; index += BUP_SECTORS_PER_PART)
    {
        Uint32 status;
        Uint16 partId;
        Uint8  id;

        state->occupied[index] = 0;
        state->partId[index]   = BUP_PART_NONE;
        state->count[index]    = 0;
        status                 = syBupReadSector(index);
        BUP_START_DMA(state->slot, &header, DMA_COPY_WORDS(BUP_HEADER_BYTES / 4));
        WAIT_DMA();
        // FAKEMATCH(temporary): slot holds &header; as header. at its uses.
        slot = &header;

        if (syBupCompareBytes(slot->signature, (Uint8 *)BupSignature, sizeof(slot->signature)) != 0)
            continue;
        state->count[index] = slot->count;
        partId              = slot->partId;
        id                  = partId;
        if (id >= BUP_PART_NONE)
            continue;
        if (status != 0)
            continue;

        state->occupied[index] = 1;
        state->partId[index]   = partId;
        if (status < index)
        {
            for (; status < index; status++)
            {
                if (state->partId[status] == (Uint8)partId)
                {
                    if (state->count[status] < slot->count)
                        state->occupied[status] = 0;
                    else
                        state->occupied[index] = 0;
                }
            }
        }
    }
    return FALSE;
}

// Picks the free place, three sectors from a multiple of three, to write part `partId` to, at
// random among them. The last free place only goes to a part that already has a copy, so replacing
// a save always has room. Returns BUP_SECTOR_COUNT when there is no place to use.
Uint32 syBupSelectWriteSector(Sint32 partId)
{
    Uint32 empty[BUP_SECTOR_COUNT];
    Sint32 count;
    Uint32 index;
    Uint8 *occupied;
    Uint8  value;

    occupied = ((BUP_WORKSPACE *)RamHeapSlots->bupState)->occupied;
    count    = 0;
    for (index = 0; index < BUP_SECTOR_COUNT; index += BUP_SECTORS_PER_PART)
    {
        value     = *occupied;
        occupied += BUP_SECTORS_PER_PART;
        if (value == 0)
            empty[count++] = index;
    }
    index = BUP_SECTOR_COUNT;
    if (count != 0)
    {
        if (count == 1)
        {
            index = empty[0];
            if (syBupFindLatestSector(partId) == BUP_SECTOR_COUNT)
                index = BUP_SECTOR_COUNT;
        }
        else
        {
            // A free place at random, so the writes spread over the flash chip.
            index = syRandom() % count;
            index = empty[index];
        }
    }
    return index;
}

// Programs the workspace's three-sector buffer into flash from sector `sector` on and verifies
// each, through the SDK's flash library's function for this chip, calling the progress function
// before the first and after each. Returns 1 when a sector fails, else 0.
Uint32 syBupWriteSector(Sint32 sector)
{
    BUP_WORKSPACE *state               = RamHeapSlots->bupState;
    void           (*progress)(Sint32) = state->progress;

    if (progress != 0)
        progress(0);
    if (ProgramFlashSectorWork(sector, state->slot) != 0
        || VerifyFlashSector(sector, state->slot) != 0)
        return 1;
    if (progress != 0)
        progress(1);
    if (ProgramFlashSectorWork(sector + 1, state->slot + BUP_SECTOR_SIZE) != 0
        || VerifyFlashSector(sector + 1, state->slot + BUP_SECTOR_SIZE) != 0)
        return 1;
    if (progress != 0)
        progress(1);
    if (ProgramFlashSectorWork(sector + 2, state->slot + 2 * BUP_SECTOR_SIZE) != 0
        || VerifyFlashSector(sector + 2, state->slot + 2 * BUP_SECTOR_SIZE) != 0)
        return 1;
    if (progress != 0)
        progress(1);
    return 0;
}

// Reads the three flash sectors from `index` on into the workspace's sector buffer. Returns 0 when
// their checksum matches the header's.
Sint32 syBupReadSector(Sint32 index)
{
    BUP_WORKSPACE    *state = RamHeapSlots->bupState;
    BUP_SECTOR_HEADER header;

    ReadFlash(index, 0, state->slot, BUP_SECTOR_SIZE);
    ReadFlash(index + 1, 0, state->slot + BUP_SECTOR_SIZE, BUP_SECTOR_SIZE);
    ReadFlash(index + 2, 0, state->slot + 2 * BUP_SECTOR_SIZE, BUP_SECTOR_SIZE);
    BUP_START_DMA(state->slot, &header, DMA_COPY_WORDS(BUP_HEADER_BYTES / 4));
    WAIT_DMA();
    return (Uint16)syBupChecksumSector() - header.checksum;
}

// Saves the 12,272 bytes at `src`, three sectors less the header, as part `partId`: writes the new
// copy with the next counter, then invalidates the old one, updating the workspace's sector tables.
// Returns 0, or the step that failed: 1 no free place, 2 the new copy, 3 invalidating the old one,
// and, once the counter passes BUP_COUNTER_LIMIT and the copy is written again with counter 1 over
// the old place, 4 that write and 5 invalidating the new copy.
Sint32 syBupWritePart(Sint32 partId, void *src)
{
    BUP_WORKSPACE    *state = RamHeapSlots->bupState;
    BUP_SECTOR_HEADER header;
    volatile Uint32   zero;
    Uint32            current;
    Uint32            sector;

    zero = 0;
    BUP_START_DMA(&zero, state->slot, DMA_FILL_WORDS(sizeof(state->slot) / 4));
    WAIT_DMA();
    current = syBupFindLatestSector(partId);
    sector  = syBupSelectWriteSector(partId);
    if (sector >= BUP_SECTOR_COUNT)
        return 1;
    BUP_START_DMA(src,
                  state->slot + BUP_HEADER_BYTES,
                  DMA_COPY_WORDS((sizeof(state->slot) - BUP_HEADER_BYTES) / 4));
    WAIT_DMA();
    BUP_START_DMA(BupHeaderTemplate, &header, DMA_COPY_WORDS(sizeof(BupHeaderTemplate) / 4));
    WAIT_DMA();
    header.partId   = partId;
    header.checksum = syBupChecksumSector();
    header.count    = syBupGetLatestCounter(partId) + 1;
    BUP_START_DMA(&header, state->slot, DMA_COPY_WORDS(BUP_HEADER_BYTES / 4));
    WAIT_DMA();
    state->sectorCount = 0;
    state->sectorTotal = BUP_SECTORS_PER_PART;
    if (current < BUP_SECTOR_COUNT)
        state->sectorTotal = 2 * BUP_SECTORS_PER_PART;
    if (syBupWriteSector(sector) != 0)
        return 2;
    if (current < BUP_SECTOR_COUNT && syBupInvalidateSector(current) != 0)
        return 3;
    if (header.count > BUP_COUNTER_LIMIT)
    {
        header.count = 1;
        BUP_START_DMA(&header, state->slot, DMA_COPY_WORDS(BUP_HEADER_BYTES / 4));
        WAIT_DMA();
        if (syBupWriteSector(current) != 0)
            return 4;
        if (syBupInvalidateSector(sector) != 0)
            return 5;
        sector = current;
    }
    state->occupied[sector] = 1;
    state->partId[sector]   = partId;
    state->count[sector]    = header.count;
    return 0;
}

// Loads the current copy of part `partId` (12,272 bytes) into `dest`. Returns 1 when there is none
// and 0 otherwise.
Uint32 syBupReadPart(Sint32 partId, void *dest)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    Uint32         index;

    index = syBupFindLatestSector(partId);
    if (index >= BUP_SECTOR_COUNT)
        return 1;
    syBupReadSector(index);
    BUP_START_DMA(state->slot + BUP_HEADER_BYTES,
                  dest,
                  DMA_COPY_WORDS((sizeof(state->slot) - BUP_HEADER_BYTES) / 4));
    WAIT_DMA();
    return 0;
}

// Invalidates the current copy of part `partId`. Nothing calls it.
Uint32 syBupDeletePart(Sint32 partId)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    Sint32         index;

    index = syBupFindLatestSector(partId);
    if ((Uint32)index >= BUP_SECTOR_COUNT)
        return 1;
    state->sectorCount = 0;
    state->sectorTotal = BUP_SECTORS_PER_PART;
    if (syBupInvalidateSector(index))
        return 1;
    return 0;
}

// Sums the 12,272 payload bytes of the workspace's three-sector buffer, the checksum its header
// keeps.
Sint32 syBupChecksumSector(void)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    Uint32         limit;
    Uint32         offset;
    Sint32         sum;

    sum    = 0;
    offset = 0;
    limit  = BUP_CHECKSUM_BYTES - 1;
    for (; offset <= limit; offset += 8)
    {
        sum += state->slot[BUP_HEADER_BYTES + offset + 0];
        sum += state->slot[BUP_HEADER_BYTES + offset + 1];
        sum += state->slot[BUP_HEADER_BYTES + offset + 2];
        sum += state->slot[BUP_HEADER_BYTES + offset + 3];
        sum += state->slot[BUP_HEADER_BYTES + offset + 4];
        sum += state->slot[BUP_HEADER_BYTES + offset + 5];
        sum += state->slot[BUP_HEADER_BYTES + offset + 6];
        sum += state->slot[BUP_HEADER_BYTES + offset + 7];
    }
    return sum;
}

// Returns the first sector of the newest copy of part `partId`, or BUP_SECTOR_COUNT when it has
// none.
Uint32 syBupFindLatestSector(Sint32 partId)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    Uint32         latestCounter;
    Uint32         latestSector;
    Uint32         i;

    latestCounter = 0;
    latestSector  = BUP_SECTOR_COUNT;
    for (i = 0; i < BUP_SECTOR_COUNT; i += BUP_SECTORS_PER_PART)
    {
        if (state->occupied[i] != 0 && partId == state->partId[i])
        {
            if (latestCounter < state->count[i])
            {
                latestCounter = state->count[i];
                latestSector  = i;
            }
        }
    }
    return latestSector;
}

// Overwrites sector `index` with a header for no part (BUP_PART_NONE) and clears its occupied
// entry. Returns 0 on success and 1 on failure.
Bool syBupInvalidateSector(Sint32 index)
{
    BUP_WORKSPACE    *state = RamHeapSlots->bupState;
    BUP_SECTOR_HEADER header;
    volatile Uint32   zero;

    zero = 0;
    BUP_START_DMA(&zero, &header, DMA_FILL_WORDS(BUP_HEADER_BYTES / 4));
    WAIT_DMA();
    BUP_START_DMA(BupHeaderTemplate, &header, DMA_COPY_WORDS(sizeof(BupHeaderTemplate) / 4));
    WAIT_DMA();
    header.partId = BUP_PART_NONE;
    header.count  = 0;
    BUP_START_DMA(&header, state->slot, DMA_COPY_WORDS(BUP_HEADER_BYTES / 4));
    WAIT_DMA();
    if (syBupWriteSector(index) != 0)
        return TRUE;
    state->occupied[index] = 0;
    state->partId[index]   = BUP_PART_NONE;
    state->count[index]    = 0;
    return FALSE;
}

// Compares `count` bytes, as memcmp does.
Sint32 syBupCompareBytes(Uint8 *left, Uint8 *right, Sint32 count)
{
    Sint32 difference = 0;

    while (count != 0)
    {
        difference = *left - *right;
        if (difference != 0)
            break;
        count--;
        left++;
        right++;
    }
    return difference;
}

// Returns the highest counter among the copies of part `partId`.
Uint32 syBupGetLatestCounter(Sint32 partId)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    Uint32         latestCounter;
    Uint32         i;

    latestCounter = 0;
    for (i = 0; i < BUP_SECTOR_COUNT; i += BUP_SECTORS_PER_PART)
    {
        if (state->occupied[i] != 0 && partId == state->partId[i])
        {
            if (latestCounter < state->count[i])
                latestCounter = state->count[i];
        }
    }
    return latestCounter;
}

// Reads the summary of the latest save in each of the BUP_FILE_COUNT files, with its second play
// time from its next sector, clearing it first; returns how many files have one.
Sint32 syBupLoadFileSummaries(void)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    BUP_SUMMARY   *summary;
    Sint32         count;
    Uint32         file;

    summary = state->summary;
    count   = 0;
    for (file = 0; file < BUP_FILE_COUNT; file++)
    {
        Uint32 sector;

        DMA_FILL32(0, summary, sizeof(*summary));
        sector = syBupFindLatestSector(file);
        if (sector < BUP_SECTOR_COUNT)
        {
            ReadFlash(sector, 0, (Uint8 *)summary, sizeof(*summary));
            ReadFlash(sector + 1,
                      BUP_SECOND_PLAY_TIME_OFFSET,
                      (Uint8 *)&summary->secondPartPlayTime,
                      sizeof(summary->secondPartPlayTime));
#if GS_EXPANDED
            // The file's book and its packs, from its saved MainRoutineStateWork: the four bytes
            // from `book` to `packs`.
            ReadFlash(sector,
                      BUP_HEADER_BYTES + BUP_IMAGE_MAIN_ROUTINE_STATE
                          + offsetof(MAIN_ROUTINE_STATE, book),
                      &BUP_SUMMARY_BOOK(summary),
                      4);
#endif
            count++;
        }
        summary++;
    }
    return count;
}

// Unused: reads part BUP_PART_EXTRA's summary into the extra summary of the save's state, with its
// second play time from its next sector; returns 1, or 0 when the part has no copy.
Bool syBupLoadExtraSummary(void)
{
    BUP_WORKSPACE *state;
    BUP_SUMMARY   *summary;
    Uint32         index;

    state   = RamHeapSlots->bupState;
    summary = &state->extra;
    DMA_FILL32(0, summary, sizeof(*summary));
    index = syBupFindLatestSector(BUP_PART_EXTRA);
    if (index < BUP_SECTOR_COUNT)
    {
        ReadFlash(index, 0, (Uint8 *)summary, sizeof(*summary));
        // XXX (no evidence): whether part BUP_PART_EXTRA keeps The Broken Seal's layout; nothing in
        // this game calls this reader, and no code names a writer of the part.
        ReadFlash(index + 1,
                  BUP_BROKEN_SEAL_SECOND_PLAY_TIME_OFFSET,
                  (Uint8 *)&state->extra.secondPartPlayTime,
                  sizeof(state->extra.secondPartPlayTime));
        return TRUE;
    }
    return FALSE;
}

// Removes the flash timer handler and frees the save workspace's heap slot, with every block
// allocated after it in the same pool.
void syBupReleaseState(void)
{
    syIntFunction(IRQ_TIMER0 + BUP_FLASH_TIMER, 0, NULL);
    syHeapSlotRelease(HEAP_SLOT_BUP);
}

// Sets the function the save calls between sector writes (0 for none) and starts its count again at
// 0 of BUP_SECTORS_PER_PART; does nothing while no save workspace (heap slot HEAP_SLOT_BUP) is
// allocated.
void syBupSetProgressCallback(void (*progress)(Sint32 step))
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;

    if (state == 0)
        return;
    state->progress    = progress;
    state->sectorCount = 0;
    state->sectorTotal = BUP_SECTORS_PER_PART;
}

#if GS_EXPANDED
#include "book1/map_edits.h"
#include "field/seam.h"

// The sum the sector's header keeps: the bytes of its edits, plus their count.
static Uint32 syMapEditsChecksum(const WORLD_EDITS *edits)
{
    const Uint8 *bytes = (const Uint8 *)edits->edits;
    Uint32       sum   = edits->count;
    Uint32       i;

    for (i = 0; i < edits->count * sizeof(WORLD_EDIT); i++)
        sum += bytes[i];
    return sum;
}

// Reads the maps' edits from the cartridge (flash sector MAP_EDITS_SECTOR, which the saves never
// use) into a list of the caller's. A sector that is erased or fails its checks leaves an empty
// list. Reading needs no command to the chip, so neither the chip's kind nor the timer is asked.
void syMapEditsRead(WORLD_EDITS *edits)
{
    ReadFlash(MAP_EDITS_SECTOR, 0, (Uint8 *)edits, sizeof(*edits));
    if (edits->magic != MAP_EDITS_MAGIC || (Uint32)(edits->version - MAP_EDITS_VERSION_1) > 2
        || edits->count > MAP_EDITS_MAX || edits->checksum != syMapEditsChecksum(edits))
    {
        DMA_FILL32(0, edits, sizeof(*edits));
        edits->magic = MAP_EDITS_MAGIC;
    }
    // A joined place's entries count in the place's cells, which move when the place is grown
    // north or west (field/seam.h): the entries of a list made under another layout are moved
    // by as many chunks. With more than one joined place the sum of their layouts does not say
    // which one moved, and with a cell that would leave the place there is nowhere to move it:
    // those entries are left out.
    {
        Uint32 layout = 0;
        Uint32 m, from, to;
        Sint32 columns, rows;

        for (m = 0; m < SeamMapCount; m++)
            layout += SeamMaps[m].layout;
        if (edits->layout != layout)
        {
            columns = ((Sint32)(layout & 255) - (Sint32)(edits->layout & 255)) * SEAM_CHUNK;
            rows    = ((Sint32)(layout >> 8) - (Sint32)(edits->layout >> 8)) * SEAM_CHUNK;
            for (from = 0, to = 0; from < edits->count; from++)
            {
                LOCAL_EDIT *edit = (LOCAL_EDIT *)&edits->edits[to];

                edits->edits[to] = edits->edits[from];
                if (MAP_EDITS_IS_LOCAL(edit->map))
                {
                    for (m = 0; m < SeamMapCount; m++)
                    {
                        if ((edit->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)SeamMaps[m].map)
                            break;
                    }
                    if (m < SeamMapCount)
                    {
                        // (A stamp counts in quarter cells.)
                        Sint32 scale  = MAP_EDITS_LOCAL_MODE(edit->map) == LOCAL_EDIT_STAMP ? 2 : 1;
                        Sint32 column = edit->srcColumn + columns * scale;
                        Sint32 row    = edit->srcRow + rows * scale;

                        if (SeamMapCount != 1 || (Uint32)column > 255 || (Uint32)row > 255)
                            continue;
                        edit->srcColumn = column;
                        edit->srcRow    = row;
                        // (A paint has its tile where a copy has its destination.)
                        if (MAP_EDITS_LOCAL_MODE(edit->map) != LOCAL_EDIT_PAINT)
                        {
                            column = edit->destColumn + columns * scale;
                            row    = edit->destRow + rows * scale;
                            if ((Uint32)column > 255 || (Uint32)row > 255)
                                continue;
                            edit->destColumn = column;
                            edit->destRow    = row;
                        }
                    }
                }
                to++;
            }
            edits->count  = to;
            edits->layout = layout;
        }
    }
    // An older list is a version 3 list without what came later (checkpoints, the local maps'
    // copies): it is written back as version 3.
    edits->version = MAP_EDITS_VERSION;
}

// Writes a list to that sector and reads it back, as syBupWriteSector does a save's: the SDK's
// flash library is given the save's timer for the write and the chip is identified first.
// Returns 0 when the sector holds the edits.
Sint32 syMapEditsWrite(WORLD_EDITS *edits)
{
    Uint32 index;
    Sint32 failed;

    edits->checksum = syMapEditsChecksum(edits);
    SetFlashTimerIntr(BUP_FLASH_TIMER, &IrqHandlers[IRQ_TIMER0 + BUP_FLASH_TIMER]);
    for (index = 0; index < BUP_FLASH_IDENTIFY_ATTEMPTS; index++)
    {
        if ((Uint16)IdentifyFlash() == 0)
            break;
        sySynch(1);
    }
    failed = 1;
    if (index < BUP_FLASH_IDENTIFY_ATTEMPTS)
        failed = ProgramFlashSectorWork(MAP_EDITS_SECTOR, (Uint8 *)edits) != 0
              || VerifyFlashSector(MAP_EDITS_SECTOR, (Uint8 *)edits) != 0;
    syIntFunction(IRQ_TIMER0 + BUP_FLASH_TIMER, 0, NULL);
    return failed;
}

#include "sdk/bigsave.h"
#if GS_BIGSAVE
#include "sdk/flash_data.h"
// The test of the larger save chip (docs/bigsave-test.md). The ROM declares the 128 KB flash chip
// (flashtab.c), whose two banks of 64 KB are chosen by a command; everything the game keeps stays
// in bank 0, which is chosen again after each look at bank 1. Each time the game starts, sector 0
// of bank 1 is read: a sector that holds the test's pattern has its count raised and is written
// again, any other is written with the count 1.
#define BIG_SAVE_MAGIC  0x53424753 // "GSBS"
#define BIG_SAVE_SECTOR 0
#define BIG_SAVE_BYTES  4096

typedef struct BIG_SAVE_HEADER
{
    Uint32 magic;
    Uint32 count; // how many starts have found or made the pattern
    Uint32 check; // the count's bits turned over
} BIG_SAVE_HEADER;

static void syBigSaveBank(Uint32 bank)
{
    FLASH_SEND_COMMAND(FLASH_COMMAND_BANK);
    FLASH_WRITE(0, bank);
}

// The count in bank 1's test sector, or 0 when the pattern is not there.
static Uint32 syBigSaveCount(void)
{
    BIG_SAVE_HEADER header;

    syBigSaveBank(1);
    ReadFlash(BIG_SAVE_SECTOR, 0, (Uint8 *)&header, sizeof(header));
    syBigSaveBank(0);
    if (header.magic != BIG_SAVE_MAGIC || header.check != ~header.count)
        return 0;
    return header.count;
}

// As the game starts: raises the count, or starts it. Nothing is written unless the chip, asked
// with bank 1 chosen, says it is a 128 KB one (mGBA gives the game's code a 64 KB chip and makes
// it the larger one at that command). Bank 0's sector of the same number is read first and, if
// the write turned out to land on it (a chip with one bank after all), written back.
void syBigSaveBoot(void)
{
    // (Two sectors' room that nothing uses before a map is loaded: the World Map's edits' place.)
    Uint8           *sector = (Uint8 *)&FreeRoamMapEdits;
    Uint8           *backup = sector + BIG_SAVE_BYTES;
    BIG_SAVE_HEADER *header = (BIG_SAVE_HEADER *)sector;
    Uint32           count  = syBigSaveCount();
    Uint32           i;

    SetFlashTimerIntr(BUP_FLASH_TIMER, &IrqHandlers[IRQ_TIMER0 + BUP_FLASH_TIMER]);
    syBigSaveBank(1);
    for (i = 0; i < BUP_FLASH_IDENTIFY_ATTEMPTS; i++)
    {
        if ((Uint16)IdentifyFlash() == 0)
            break;
    }
    syBigSaveBank(0);
    if (i < BUP_FLASH_IDENTIFY_ATTEMPTS && FlashWork->romSize == FLASH_SIZE_128K)
    {
        ReadFlash(BIG_SAVE_SECTOR, 0, backup, BIG_SAVE_BYTES);
        for (i = 0; i < BIG_SAVE_BYTES; i++)
            sector[i] = i ^ (i >> 8) ^ 0x5a;
        header->magic = BIG_SAVE_MAGIC;
        header->count = count + 1;
        header->check = ~header->count;
        syBigSaveBank(1);
        if (ProgramFlashSectorWork(BIG_SAVE_SECTOR, sector) == 0)
            VerifyFlashSector(BIG_SAVE_SECTOR, sector);
        syBigSaveBank(0);
        if (VerifyFlashSector(BIG_SAVE_SECTOR, backup) != 0)
            ProgramFlashSectorWork(BIG_SAVE_SECTOR, backup);
    }
    syIntFunction(IRQ_TIMER0 + BUP_FLASH_TIMER, 0, NULL);
}

// The test's line for the screen, from what bank 1 holds now: "Big save: new" when this start
// wrote the pattern for the first time, "OK" and the count when a start found it there, "none"
// when it is not there (no second bank, or a write that did not hold); then the chip's id, read
// with bank 1 chosen.
void syBigSaveLine(char *out)
{
    static const char digits[] = "0123456789ABCDEF";
    const char       *text     = "Big save: ";
    Uint32            count    = syBigSaveCount();
    Uint32            id, divisor;
    Sint32            i;

    syBigSaveBank(1);
    id = ReadFlashId();
    syBigSaveBank(0);
    while (*text != 0)
        *out++ = *text++;
    text = count == 0 ? "none" : count == 1 ? "new" : "OK ";
    while (*text != 0)
        *out++ = *text++;
    if (count > 1)
    {
        for (divisor = 1; count / divisor >= 10; divisor *= 10)
            ;
        for (; divisor != 0; divisor /= 10)
            *out++ = digits[count / divisor % 10];
    }
    text = " (chip ";
    while (*text != 0)
        *out++ = *text++;
    for (i = 12; i >= 0; i -= 4)
        *out++ = digits[(id >> i) & 15];
    *out++ = ')';
    *out   = 0;
}
#endif

// The World Map's own list (FreeRoamMapEdits).
void syMapEditsLoad(void)
{
    syMapEditsRead(&FreeRoamMapEdits);
}

Sint32 syMapEditsSave(void)
{
    return syMapEditsWrite(&FreeRoamMapEdits);
}
#endif

#undef WAIT_DMA
#undef BUP_START_DMA
#undef BUP_HEADER_BYTES
#undef BUP_SECOND_PLAY_TIME_OFFSET
#undef BUP_BROKEN_SEAL_SECOND_PLAY_TIME_OFFSET
