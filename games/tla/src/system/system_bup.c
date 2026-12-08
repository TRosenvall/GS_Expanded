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

#if GS_EXPANDED
#include "sdk/bigsave.h"
#endif
#if GS_BIGSAVE
// The editor build's saves once consolidated (syBupConsolidate, further down; docs/bigsave-test.md):
// one file in the first two places, the sectors after them the sprite frames'.
Sint32 syBupIsConsolidated(void);
#define BUP_CONSOLIDATED_SECTORS 6
#endif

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

#if GS_BIGSAVE
    // (The places after the consolidated saves' are not looked at: no part is found there, and none
    // is written there, syBupSelectWriteSector.)
    for (index = 0; index < BUP_SECTOR_COUNT; index += BUP_SECTORS_PER_PART)
        state->partId[index] = BUP_PART_NONE;
    for (index = 0; index < (syBupIsConsolidated() ? BUP_CONSOLIDATED_SECTORS : BUP_SECTOR_COUNT);
         index += BUP_SECTORS_PER_PART)
#else
    for (index = 0; index < BUP_SECTOR_COUNT; index += BUP_SECTORS_PER_PART)
#endif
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
#if GS_BIGSAVE
    for (index = 0; index < (syBupIsConsolidated() ? BUP_CONSOLIDATED_SECTORS : BUP_SECTOR_COUNT);
         index += BUP_SECTORS_PER_PART)
#else
    for (index = 0; index < BUP_SECTOR_COUNT; index += BUP_SECTORS_PER_PART)
#endif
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
#if GS_BIGSAVE
#include "field/map_grid.h" // MapsWork: a drawn tile's sheet
#endif

#if GS_BIGSAVE
// The editor build (docs/bigsave-test.md) keeps the edits in the chip's second bank, further
// down. The two functions here are then sector 15's own, used once to carry an ordinary build's
// list over.
void   syMapEditsReadSector15(WORLD_EDITS *edits);
Sint32 syMapEditsWriteSector15(WORLD_EDITS *edits);
#define syMapEditsRead  syMapEditsReadSector15
#define syMapEditsWrite syMapEditsWriteSector15
#endif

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
                // (Sector 15's entries are the narrow ones in either build.)
                LOCAL_EDIT_NARROW *edit = (LOCAL_EDIT_NARROW *)&edits->edits[to];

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

#if GS_BIGSAVE
#undef syMapEditsRead
#undef syMapEditsWrite
#include "sdk/flash_data.h"
// The editor build's store (book1/map_edits.h, "The editor build"; docs/bigsave-test.md). The ROM
// declares the 128 KB flash chip (flashtab.c), whose two banks of 64 KB are chosen by a command.
// The saves stay in bank 0, which is chosen again after each look at bank 1; bank 1 holds the
// maps' edits: a header and its copy, the World Map's list in a sector of its own, and the local
// maps' list over thirteen sectors.

static void syBigSaveBank(Uint32 bank)
{
    FLASH_SEND_COMMAND(FLASH_COMMAND_BANK);
    FLASH_WRITE(0, bank);
}

// Reads from a sector of bank 1.
static void syMapStoreGet(Uint32 sector, Uint32 offset, void *dest, Uint32 size)
{
    syBigSaveBank(1);
    ReadFlash(sector, offset, (Uint8 *)dest, size);
    syBigSaveBank(0);
}

// The sum of `size` bytes' 32-bit words.
static Uint32 syMapStoreSum(const void *from, Uint32 size)
{
    const Uint32 *words = from;
    Uint32        sum   = 0;

    for (size /= 4; size != 0; size--)
        sum += *words++;
    return sum;
}

// The header as the chip has it: the first copy that passes its checks, of any version. Returns
// the version (1 to 3) with what an older header lacks zeroed, or 0, with an empty header, when
// neither copy does (bank 1 is not the store's: never written, or no second bank).
static Uint32 syMapStoreHeaderAny(MAP_STORE_HEADER *header)
{
    Uint32 copy;

    for (copy = 0; copy < MAP_STORE_HEADER_COPIES; copy++)
    {
        const Uint32 *words = (const Uint32 *)header;

        syMapStoreGet(MAP_STORE_HEADER_SECTOR + copy, 0, header, sizeof(*header));
        if (header->magic != MAP_STORE_MAGIC)
            continue;
        if (header->version == MAP_STORE_VERSION && header->count <= MAP_STORE_MAX
            && header->checksum == syMapStoreSum(header, sizeof(*header) - 4)
            && header->tileSectors + (header->count + MAP_STORE_PER_SECTOR - 1) / MAP_STORE_PER_SECTOR
                   <= MAP_STORE_SECTORS)
        {
            // (The frames' sectors are never the entries' or the tiles', nor bank 0's while the
            // saves have it all.)
            header->sprites &= ~(((1 << (header->count + MAP_STORE_PER_SECTOR - 1) / MAP_STORE_PER_SECTOR) - 1)
                                 | (((1 << header->tileSectors) - 1) << (MAP_STORE_SECTORS - header->tileSectors)));
            header->sprites &= MAP_SPRITE_BITS_DATA
                             | ((header->flags & MAP_STORE_CONSOLIDATED) ? MAP_SPRITE_BITS_SAVES : 0);
            return MAP_STORE_VERSION;
        }
        // (A version 4 header is 288 bytes, its checksum where this one has `sprites`: a version 5
        // one with no redrawn frames and three save files. A version 3 header is a version 4 one
        // with no drawn tiles, its `tileSectors` a zero. Either is written as version 5 the next
        // time, at the start of the game at the latest.)
        if ((header->version == MAP_STORE_VERSION_4 || header->version == MAP_STORE_VERSION_3)
            && header->count <= MAP_STORE_MAX
            && words[MAP_STORE_VERSION_4_WORDS] == syMapStoreSum(header, MAP_STORE_VERSION_4_WORDS * 4)
            && (header->version == MAP_STORE_VERSION_3 ? header->tileSectors == 0
                    : header->tileSectors + (header->count + MAP_STORE_PER_SECTOR - 1) / MAP_STORE_PER_SECTOR
                          <= MAP_STORE_SECTORS))
        {
            header->version = MAP_STORE_VERSION;
            header->sprites = 0;
            header->flags   = 0;
            header->zero    = 0;
            return MAP_STORE_VERSION;
        }
        if (header->count > MAP_STORE_SECTORS * MAP_STORE_OLD_PER_SECTOR)
            continue;
        // A version 2 header ends after the run-time chunks, a version 1 header before them.
        if (header->version == 2
            && words[MAP_STORE_VERSION_2_WORDS] == syMapStoreSum(header, MAP_STORE_VERSION_2_WORDS * 4))
        {
            header->sprites = 0;
            header->flags = header->zero = 0;
            header->pending = header->oldBad = 0;
            return 2;
        }
        if (header->version == 1
            && words[MAP_STORE_VERSION_1_WORDS] == syMapStoreSum(header, MAP_STORE_VERSION_1_WORDS * 4))
        {
            DMA_FILL32(0, header->grown, sizeof(header->grown));
            header->sprites = 0;
            header->flags = header->zero = 0;
            header->pending = header->oldBad = 0;
            return 1;
        }
    }
    DMA_FILL32(0, header, sizeof(*header));
    header->magic   = MAP_STORE_MAGIC;
    header->version = MAP_STORE_VERSION;
    return 0;
}

// The header of a store in this build's form (version 3, its entries all widened). Returns 0,
// with an empty header, when there is none: no store, or an older one that the start of the game
// has not carried over (syMapStoreWiden).
static Sint32 syMapStoreHeader(MAP_STORE_HEADER *header)
{
    if (syMapStoreHeaderAny(header) == MAP_STORE_VERSION && header->pending == 0)
        return 1;
    DMA_FILL32(0, header, sizeof(*header));
    header->magic   = MAP_STORE_MAGIC;
    header->version = MAP_STORE_VERSION;
    return 0;
}

// How many of the store's data sectors a count of entries takes.
static Uint32 syMapStoreSectors(Uint32 count)
{
    return (count + MAP_STORE_PER_SECTOR - 1) / MAP_STORE_PER_SECTOR;
}

// How many of data sector `sector`'s entries are in use.
static Uint32 syMapStoreUsed(const MAP_STORE_HEADER *header, Uint32 sector)
{
    Uint32 first = sector * MAP_STORE_PER_SECTOR;

    if (header->count <= first)
        return 0;
    return header->count - first > MAP_STORE_PER_SECTOR ? MAP_STORE_PER_SECTOR : header->count - first;
}

// Sets what the header says of a data sector from its first `used` entries: their sum, the
// maps they are for, the chunks they write to, whether a checkpoint is among them.
static void syMapStoreSummary(MAP_STORE_HEADER *header, Uint32 sector, const LOCAL_EDIT *entries,
                              Uint32 used)
{
    Uint32 maps = 0;
    Uint32 i;

    header->marks            &= ~(1 << sector);
    header->chunks[sector][0] = 0;
    header->chunks[sector][1] = 0;
    for (i = 0; i < used; i++)
    {
        const LOCAL_EDIT *edit = &entries[i];
        Uint32            map  = edit->map;
        Uint32            mode = MAP_EDITS_LOCAL_MODE(map);
        // The cells written to: a paint's one, a stamp's in quarter cells, a copy's.
        Uint32            left = edit->srcColumn, top = edit->srcRow, right = left, bottom = top;
        Uint32            c, r;

        if (map == MAP_EDITS_CHECKPOINT)
        {
            header->marks |= 1 << sector;
            continue;
        }
        if (!(map & MAP_EDITS_LOCAL))
            continue;
        maps |= 1 << (map & 31);
        if (mode == LOCAL_EDIT_STAMP)
        {
            left   = edit->destColumn >> 1;
            top    = edit->destRow >> 1;
            right  = (edit->destColumn + LOCAL_STAMP_WIDTH(edit->width) - 1) >> 1;
            bottom = (edit->destRow + LOCAL_STAMP_HEIGHT(edit->width) - 1) >> 1;
        }
        else if (mode != LOCAL_EDIT_PAINT)
        {
            left   = edit->destColumn;
            top    = edit->destRow;
            right  = left + edit->width - (edit->width != 0);
            bottom = top + edit->height - (edit->height != 0);
        }
        // (A chunk's bit is by its row and column in eights: a place of more than eight chunks
        // a way shares the bits, which costs a loader a sector read for nothing and never
        // keeps it from one it needs. A rectangle of eight chunks or more sets them all.)
        top  >>= 5;
        left >>= 5;
        for (r = top; r <= bottom >> 5 && r < top + 8; r++)
        {
            for (c = left; c <= right >> 5 && c < left + 8; c++)
                header->chunks[sector][(r >> 2) & 1] |= 1 << ((r & 3) * 8 + (c & 7));
        }
    }
    header->maps[sector] = maps;
    header->sums[sector] = syMapStoreSum(entries, used * sizeof(LOCAL_EDIT));
}

// Reads a data sector whole. Returns how many of its entries are in use, 0 when it fails its sum.
static Uint32 syMapStoreLoad(const MAP_STORE_HEADER *header, Uint32 sector, LOCAL_EDIT *out)
{
    Uint32 used = syMapStoreUsed(header, sector);

    if (used == 0)
        return 0;
    syMapStoreGet(MAP_STORE_FIRST_SECTOR + sector, 0, out, used * sizeof(LOCAL_EDIT));
    if (header->sums[sector] != syMapStoreSum(out, used * sizeof(LOCAL_EDIT)))
        return 0;
    return used;
}

// For the loaders (fdLocalEditsApply, fdSeamEditsApply): the entries of data sector `sector` into
// `out`, 4,096 bytes. Returns their count; 0 for a sector that has none for the local map `map`
// by the header (it is not read then) or fails its sum; MAP_STORE_ELSEWHERE for one with the
// map's bit and none of the bits of `chunks` (not read either; NULL for any chunk);
// MAP_STORE_END past the list's end.
Sint32 syMapStoreSector(Uint32 sector, Uint32 map, const Uint32 *chunks, LOCAL_EDIT *out)
{
    MAP_STORE_HEADER header;

    syMapStoreHeader(&header);
    if (sector >= syMapStoreSectors(header.count))
        return MAP_STORE_END;
    if (!(header.maps[sector] & (1 << (map & 31))))
        return 0;
    if (chunks != NULL
        && !((header.chunks[sector][0] & chunks[0]) | (header.chunks[sector][1] & chunks[1])))
        return MAP_STORE_ELSEWHERE;
    return syMapStoreLoad(&header, sector, out);
}

// Whether a record of run-time chunks is in use.
static Uint32 syMapStoreGrownAny(const MAP_STORE_GROWN *grown)
{
    return grown->sides[0] | grown->sides[1] | grown->sides[2] | grown->sides[3];
}

// The sum of the joined places' layouts, as the header keeps it: the ROM's, and 256 for each row
// of run-time chunks on a place's north and 1 for each column on its west (the header's records).
static Uint32 syMapStoreLayout(const MAP_STORE_HEADER *header)
{
    Uint32 layout = 0;
    Uint32 m;

    for (m = 0; m < SeamMapCount; m++)
        layout += SeamMaps[m].layout;
    for (m = 0; m < MAP_STORE_GROWN_PLACES; m++)
        layout += header->grown[m].sides[SEAM_SIDE_NORTH] * 256 + header->grown[m].sides[SEAM_SIDE_WEST];
    return layout;
}

Sint32 syMapStoreGrown(Uint32 map, Uint8 *sides)
{
    MAP_STORE_HEADER header;
    Uint32           i, side;
    Sint32           store = syMapStoreHeader(&header);

    for (side = 0; side < 4; side++)
        sides[side] = 0;
    for (i = 0; i < MAP_STORE_GROWN_PLACES; i++)
    {
        if (header.grown[i].map == map && syMapStoreGrownAny(&header.grown[i]))
        {
            for (side = 0; side < 4; side++)
                sides[side] = header.grown[i].sides[side];
        }
    }
    return store;
}

// Gives the SDK's flash library the save's timer and asks the chip what it is, with bank 1
// chosen (mGBA gives the game's code a 64 KB chip and makes it the larger one at that command).
// Returns 1 for a 128 KB chip. syMapStoreClose after it either way.
static Sint32 syMapStoreOpen(void)
{
    Uint32 i;

    SetFlashTimerIntr(BUP_FLASH_TIMER, &IrqHandlers[IRQ_TIMER0 + BUP_FLASH_TIMER]);
    syBigSaveBank(1);
    for (i = 0; i < BUP_FLASH_IDENTIFY_ATTEMPTS; i++)
    {
        if ((Uint16)IdentifyFlash() == 0)
            break;
    }
    syBigSaveBank(0);
    return i < BUP_FLASH_IDENTIFY_ATTEMPTS && FlashWork->romSize == FLASH_SIZE_128K;
}

static void syMapStoreClose(void)
{
    syIntFunction(IRQ_TIMER0 + BUP_FLASH_TIMER, 0, NULL);
}

// Writes 4,096 bytes to a sector of bank 1, unless it holds them already. Returns 0 when it does
// in the end.
static Sint32 syMapStorePut(Uint32 sector, void *from)
{
    Sint32 failed = 0;

    syBigSaveBank(1);
    if (VerifyFlashSector(sector, (Uint8 *)from) != 0)
        failed = ProgramFlashSectorWork(sector, (Uint8 *)from) != 0
              || VerifyFlashSector(sector, (Uint8 *)from) != 0;
    syBigSaveBank(0);
    return failed;
}

// Writes the header, then (with `copies` 2) its copy, through 4,096 bytes of the caller's: a write
// cut short leaves one of the two whole.
static Sint32 syMapStorePutHeader(MAP_STORE_HEADER *header, void *sector, Uint32 copies)
{
    Uint32 i;

    header->marks   &= (1 << syMapStoreSectors(header->count)) - 1;
    header->layout   = syMapStoreLayout(header);
    header->checksum = syMapStoreSum(header, sizeof(*header) - 4);
    DMA_FILL32(0, sector, BUP_SECTOR_SIZE);
    for (i = 0; i < sizeof(*header) / 4; i++)
        ((Uint32 *)sector)[i] = ((const Uint32 *)header)[i];
    return syMapStorePut(MAP_STORE_HEADER_SECTOR, sector) != 0
        || (copies > 1 && syMapStorePut(MAP_STORE_HEADER_SECTOR + 1, sector) != 0);
}

static Sint32 syMapSpritesVacate(MAP_STORE_HEADER *header, Uint32 data, Uint32 low, Uint32 high);

// The local maps' editor's list: the store's last entries, MAP_STORE_KEEP at most, so that the
// list has room for as many new ones again. `checksum` takes the count of the entries before
// them (MAP_STORE_BASE).
void syMapEditsRead(LOCAL_EDITS *edits)
{
    MAP_STORE_HEADER header;
    Uint32           base, i;

    syMapStoreHeader(&header);
    base            = header.count > MAP_STORE_KEEP ? header.count - MAP_STORE_KEEP : 0;
    edits->magic    = MAP_EDITS_MAGIC;
    edits->version  = MAP_EDITS_VERSION;
    edits->count    = header.count - base;
    edits->checksum = base;
    edits->layout   = header.layout;
    for (i = base; i < header.count;)
    {
        Uint32 sector = i / MAP_STORE_PER_SECTOR;
        Uint32 end    = (sector + 1) * MAP_STORE_PER_SECTOR;

        if (end > header.count)
            end = header.count;
        syMapStoreGet(MAP_STORE_FIRST_SECTOR + sector, i % MAP_STORE_PER_SECTOR * sizeof(LOCAL_EDIT),
                      &edits->edits[i - base], (end - i) * sizeof(LOCAL_EDIT));
        i = end;
    }
}

// Writes that list back: the store then ends with its entries, whatever it held after the
// entries before them. Only the data sectors the list lies in are written (each read, changed and
// written if it then differs), and after them the header and its copy; the entries past the new
// end stay on the chip, uncounted. Returns 0 when the store holds the list.
Sint32 syMapEditsWrite(LOCAL_EDITS *edits)
{
    MAP_STORE_HEADER header;
    Uint32           base   = edits->checksum;
    Uint32           total  = base + edits->count;
    Sint32           failed = 1;
    LOCAL_EDIT      *sector;
    Uint32           s, i;

    // (A store that the start of the game did not make is not written: syBigSaveBoot.)
    // (The drawn tiles' sectors, from the store's last one down, are not the entries'.)
    if (!syMapStoreHeader(&header) || total > (MAP_STORE_SECTORS - header.tileSectors) * MAP_STORE_PER_SECTOR
        || edits->count > MAP_EDITS_MAX)
        return 1;
    sector = syHeapAllocate(BUP_SECTOR_SIZE);
    if (sector == NULL)
        return 1;
    if (syMapStoreOpen())
    {
        failed = 0;
        // A sector the list now reaches that the sprite frames have is given up by them first.
        for (s = 0; s < syMapStoreSectors(total) && !failed; s++)
            failed = syMapSpritesVacate(&header, s, syMapStoreSectors(total),
                                        MAP_STORE_SECTORS - header.tileSectors);
        header.count = total;
        if (total != 0 && !failed)
        {
            s = base / MAP_STORE_PER_SECTOR;
            if (s > (total - 1) / MAP_STORE_PER_SECTOR)
                s = (total - 1) / MAP_STORE_PER_SECTOR;
            for (; s < syMapStoreSectors(total) && !failed; s++)
            {
                Uint32 used = syMapStoreUsed(&header, s);

                syMapStoreGet(MAP_STORE_FIRST_SECTOR + s, 0, sector, BUP_SECTOR_SIZE);
                for (i = 0; i < used; i++)
                {
                    if (s * MAP_STORE_PER_SECTOR + i >= base)
                        sector[i] = edits->edits[s * MAP_STORE_PER_SECTOR + i - base];
                }
                syMapStoreSummary(&header, s, sector, used);
                failed = syMapStorePut(MAP_STORE_FIRST_SECTOR + s, sector);
            }
        }
        if (!failed)
            failed = syMapStorePutHeader(&header, sector, MAP_STORE_HEADER_COPIES);
    }
    syMapStoreClose();
    syHeapRelease(sector);
    return failed;
}

// The entry of the store's last checkpoint, or -1 with none; *count takes how many there are.
// Only the sectors the header marks are read.
Sint32 syMapStoreCheckpoint(Sint32 *count)
{
    MAP_STORE_HEADER header;
    LOCAL_EDIT      *sector;
    Sint32           last = -1;
    Uint32           s, i, used;

    *count = 0;
    syMapStoreHeader(&header);
    sector = syHeapAllocate(BUP_SECTOR_SIZE);
    if (sector == NULL)
        return -1;
    for (s = 0; s < syMapStoreSectors(header.count); s++)
    {
        if (!(header.marks & (1 << s)))
            continue;
        used = syMapStoreLoad(&header, s, sector);
        for (i = 0; i < used; i++)
        {
            if (sector[i].map == MAP_EDITS_CHECKPOINT)
            {
                last = s * MAP_STORE_PER_SECTOR + i;
                (*count)++;
            }
        }
    }
    syHeapRelease(sector);
    return last;
}

// The World Map's own list (FreeRoamMapEdits): the store's sector of that, in sector 15's form.
void syMapEditsLoad(void)
{
    WORLD_EDITS *edits = &FreeRoamMapEdits;

    syMapStoreGet(MAP_STORE_WORLD_SECTOR, 0, edits, sizeof(*edits));
    if (edits->magic != MAP_EDITS_MAGIC || edits->version != MAP_EDITS_VERSION
        || edits->count > MAP_EDITS_MAX || edits->checksum != syMapEditsChecksum(edits))
    {
        DMA_FILL32(0, edits, sizeof(*edits));
        edits->magic   = MAP_EDITS_MAGIC;
        edits->version = MAP_EDITS_VERSION;
    }
}

Sint32 syMapEditsSave(void)
{
    WORLD_EDITS     *edits = &FreeRoamMapEdits;
    MAP_STORE_HEADER header;
    Sint32           failed = 1;

    if (!syMapStoreHeader(&header))
        return 1;
    edits->checksum = syMapEditsChecksum(edits);
    if (syMapStoreOpen())
        failed = syMapStorePut(MAP_STORE_WORLD_SECTOR, edits);
    syMapStoreClose();
    return failed;
}

// The drawn tiles (book1/map_edits.h, "The drawn tiles").

Uint32 syMapTileHash(const Uint32 *pixels)
{
    Uint32 hash = 0x47534554;
    Uint32 i;

    for (i = 0; i < 8; i++)
        hash = (hash << 5 | hash >> 27) ^ pixels[i];
    return (hash ^ hash >> 16) & 0xffff;
}

// A record's check: of its tile, its sheet, its slot and the ROM's tile's number.
static Uint32 syMapTileCheck(const MAP_TILE *tile)
{
    return (syMapTileHash(tile->pixels) + tile->sheet * 3 + tile->slot * 5 + tile->rom * 7 + 1) & 0xffff;
}

// The sheet a record is for: a resource, whichever map's row named it.
static Uint32 syMapTileResource(const MAP_TILE *tile)
{
    return MapsWork[tile->sheet & MAP_TILE_MAP_MASK].tiles[tile->sheet >> MAP_TILE_SHEET_SHIFT];
}

// How many records tile sector `index` (0 the store's last sector, 1 the one before) holds by the
// header.
static Uint32 syMapTilesUsed(const MAP_STORE_HEADER *header, Uint32 index)
{
    Uint32 used = header->maps[MAP_STORE_SECTORS - 1 - index];

    return index >= header->tileSectors ? 0 : used > MAP_TILES_PER_SECTOR ? MAP_TILES_PER_SECTOR : used;
}

// Reads a tile sector whole; a record that fails its check has MAP_TILE_NONE for its sheet.
static Uint32 syMapTilesLoad(const MAP_STORE_HEADER *header, Uint32 index, MAP_TILE *out)
{
    Uint32 used = syMapTilesUsed(header, index);
    Uint32 i;

    syMapStoreGet(MAP_STORE_FIRST_SECTOR + MAP_STORE_SECTORS - 1 - index, 0, out, BUP_SECTOR_SIZE);
    for (i = 0; i < used; i++)
    {
        if (out[i].check != syMapTileCheck(&out[i]) || out[i].slot >= 512
            || out[i].sheet >> MAP_TILE_SHEET_SHIFT > 2)
            out[i].sheet = MAP_TILE_NONE;
    }
    return used;
}

Sint32 syMapTilesSector(Uint32 index, MAP_TILE *out)
{
    MAP_STORE_HEADER header;

    syMapStoreHeader(&header);
    if (index >= header.tileSectors)
        return MAP_STORE_END;
    return syMapTilesLoad(&header, index, out);
}

Sint32 syMapTilesWrite(Uint32 index, MAP_TILE *records, Uint32 count)
{
    MAP_STORE_HEADER header;
    Sint32           failed = 1;
    Uint32           i, kept;

    if (!syMapStoreHeader(&header) || index >= MAP_STORE_SECTORS
        || index >= MAP_STORE_SECTORS - syMapStoreSectors(header.count))
        return 2;
    for (i = 0, kept = 0; i < count; i++)
    {
        if (records[i].sheet != MAP_TILE_NONE)
        {
            if (kept != i)
                records[kept] = records[i];
            records[kept].check = syMapTileCheck(&records[kept]);
            kept++;
        }
    }
    DMA_FILL32(0, &records[kept], BUP_SECTOR_SIZE - kept * sizeof(MAP_TILE));
    if (syMapStoreOpen())
    {
        // (The sprite frames give the sector up first, if it is theirs.)
        failed = syMapSpritesVacate(&header, MAP_STORE_SECTORS - 1 - index, syMapStoreSectors(header.count),
                                    MAP_STORE_SECTORS - 1 - index)
                     ? 2
                     : syMapStorePut(MAP_STORE_FIRST_SECTOR + MAP_STORE_SECTORS - 1 - index, records);
        if (!failed)
        {
            if (index >= header.tileSectors)
            {
                // (The sectors between, if any, are the tiles' too now, with nothing in them.)
                for (i = header.tileSectors; i < index; i++)
                    header.maps[MAP_STORE_SECTORS - 1 - i] = 0;
                header.tileSectors = index + 1;
            }
            header.maps[MAP_STORE_SECTORS - 1 - index]      = kept;
            header.sums[MAP_STORE_SECTORS - 1 - index]      = 0;
            header.chunks[MAP_STORE_SECTORS - 1 - index][0] = 0;
            header.chunks[MAP_STORE_SECTORS - 1 - index][1] = 0;
            // The lowest tile sectors with nothing in them go back to the entries.
            while (header.tileSectors != 0 && header.maps[MAP_STORE_SECTORS - header.tileSectors] == 0)
                header.tileSectors--;
            // (The sector's bytes are the caller's still: the header goes through them last.)
            failed = syMapStorePutHeader(&header, records, MAP_STORE_HEADER_COPIES);
        }
    }
    syMapStoreClose();
    return failed;
}

Sint32 syMapTilePut(const MAP_TILE *tile, Sint32 remove)
{
    MAP_STORE_HEADER header;
    MAP_TILE        *records;
    Uint32           resource = syMapTileResource(tile);
    Uint32           limit, index, used, i;
    Sint32           room   = -1;
    Sint32           result = 2;

    if (!syMapStoreHeader(&header))
        return 1;
    records = syHeapAllocate(BUP_SECTOR_SIZE);
    if (records == NULL)
        return 1;
    limit = MAP_STORE_SECTORS - syMapStoreSectors(header.count);
    for (index = 0; index < header.tileSectors; index++)
    {
        used = syMapTilesLoad(&header, index, records);
        for (i = 0; i < used; i++)
        {
            if (records[i].sheet != MAP_TILE_NONE && records[i].slot == tile->slot
                && syMapTileResource(&records[i]) == resource)
                break;
        }
        if (i < used)
        {
            if (remove)
                records[i].sheet = MAP_TILE_NONE;
            else
                records[i] = *tile;
            result = syMapTilesWrite(index, records, used);
            goto done;
        }
        if (room < 0 && used < MAP_TILES_PER_SECTOR)
            room = index;
    }
    if (remove)
        result = 0;
    else
    {
        if (room < 0 && header.tileSectors < limit)
            room = header.tileSectors;
        if (room >= 0)
        {
            used          = syMapTilesLoad(&header, room, records);
            records[used] = *tile;
            result        = syMapTilesWrite(room, records, used + 1);
        }
    }
done:
    syHeapRelease(records);
    return result;
}

void syMapStoreRoom(Uint32 *room)
{
    MAP_STORE_HEADER header;
    Uint32           i;

    Uint32           blocked = 0;
    Uint32           spare   = 0;

    syMapStoreHeader(&header);
    // The sprite frames' data sectors are neither's, but for those that bank 0 has room to take
    // (once the saves are consolidated).
    for (i = 0; i < 31; i++)
    {
        if (i < MAP_STORE_SECTORS)
            blocked += header.sprites >> i & 1;
        else if ((MAP_SPRITE_BITS_SAVES >> i & 1) && (header.flags & MAP_STORE_CONSOLIDATED))
            spare += !(header.sprites >> i & 1);
    }
    blocked = blocked > spare ? blocked - spare : 0;
    room[0] = (MAP_STORE_SECTORS - header.tileSectors - blocked) * MAP_STORE_PER_SECTOR;
    room[1] = 0;
    room[2] = 0;
    for (i = 0; i + blocked < MAP_STORE_SECTORS - syMapStoreSectors(header.count); i++)
    {
        room[1] += syMapTilesUsed(&header, i);
        room[2] += MAP_TILES_PER_SECTOR;
    }
}

// The redrawn sprite frames (book1/map_edits.h, "The redrawn sprite frames").

#include "b1_sprite_rows.h"
extern ANIMATION_METADATA SpriteAnimationMetadata[];

// Reads from a place: a sector of either bank.
static void syMapPlaceGet(Uint32 place, Uint32 offset, void *dest, Uint32 size)
{
    if (place & 16)
        syMapStoreGet(place & 15, offset, dest, size);
    else
        ReadFlash(place, offset, (Uint8 *)dest, size);
}

// Writes 4,096 bytes to a place unless it holds them already. Returns 0 when it does in the end.
static Sint32 syMapPlacePut(Uint32 place, void *from)
{
    if (place & 16)
        return syMapStorePut(place & 15, from);
    if (VerifyFlashSector(place, (Uint8 *)from) == 0)
        return 0;
    return ProgramFlashSectorWork(place, (Uint8 *)from) != 0 || VerifyFlashSector(place, (Uint8 *)from) != 0;
}

Uint32 syMapSpriteHash(const Uint8 *pixels, Uint32 size)
{
    const Uint32 *words = (const Uint32 *)pixels;
    Uint32        hash  = 0x47535046;

    for (size /= 4; size != 0; size--)
        hash = (hash << 5 | hash >> 27) ^ *words++;
    return (hash ^ hash >> 16) & 0xffff;
}

// A record's check: of its head's other fields and its frame's bytes.
static Uint32 syMapSpriteCheck(const MAP_SPRITE *head, const Uint8 *data)
{
    Uint32 sum = head->sprite * 3 + head->picture * 5 + head->width * 7 + head->height * 11
               + head->length * 13 + head->rom * 17 + 1;
    Uint32 i;

    for (i = 0; i < head->length; i++)
        sum = sum * 31 + data[i];
    return (sum ^ sum >> 16) & 0xffff;
}

// The offset after the record at `offset` of a sector in memory, or 0 when no whole record with
// a good check is there: a sector's records lie from its start, and end at the first that is not
// one.
static Uint32 syMapSpriteAt(const Uint8 *sector, Uint32 offset)
{
    const MAP_SPRITE *head = (const MAP_SPRITE *)(sector + offset);

    if (offset + sizeof(MAP_SPRITE) >= BUP_SECTOR_SIZE || head->length == 0
        || head->length > BUP_SECTOR_SIZE - sizeof(MAP_SPRITE) - offset
        || head->check != syMapSpriteCheck(head, (const Uint8 *)(head + 1)))
        return 0;
    return offset + MAP_SPRITE_SIZE(head->length);
}

// The index's entry for a sprite's picture, or with `script` for its animation's script record.
static MAP_SPRITE_ENTRY *syMapSpriteFindKind(Uint32 sprite, Uint32 picture, Sint32 script)
{
    MAP_SPRITE_INDEX *index = MAP_SPRITE_INDEX_AT;
    Uint32            i;

    if (index->magic != MAP_SPRITE_INDEX_MAGIC || index->count > MAP_SPRITE_INDEX_MAX)
        return NULL;
    for (i = 0; i < index->count; i++)
    {
        if (index->entries[i].sprite == sprite && index->entries[i].picture == picture
            && ((index->entries[i].place & MAP_SPRITE_SCRIPT) == MAP_SPRITE_SCRIPT) == (script != 0))
            return &index->entries[i];
    }
    return NULL;
}

MAP_SPRITE_ENTRY *syMapSpriteFindRow(Uint32 sprite, Uint32 picture)
{
    return syMapSpriteFindKind(sprite, picture, 0);
}

MAP_SPRITE_ENTRY *syMapSpriteFindScript(Uint32 sprite, Uint32 animation)
{
    return syMapSpriteFindKind(sprite, animation, 1);
}

Uint32 syMapAnimHash(const Uint8 *script)
{
    Uint32 hash = 0x47534153;
    Uint32 i;

    for (i = 0; i < 128; i += 2)
    {
        hash = (hash << 5 | hash >> 27) ^ (script[i] | script[i + 1] << 8);
        if (script[i] == 239 || script[i] == 241 || script[i] == 253 || script[i] == 254)
            break; // (ANIMCMD_END, _HOLD, _JUMP, _PLAY: the script's last command)
    }
    return (hash ^ hash >> 16) & 0xffff;
}

Uint8 *syMapAnimScript(Uint32 sprite, Uint32 animation)
{
    MAP_ANIMS *anims = MAP_ANIMS_AT;
    Uint32     i;

    if (MAP_SPRITE_INDEX_AT->magic != MAP_SPRITE_INDEX_MAGIC || anims->count > MAP_ANIM_MAX)
        return NULL;
    for (i = 0; i < anims->count; i++)
    {
        if (anims->anims[i].sprite == sprite && anims->anims[i].number == animation)
            return anims->anims[i].script;
    }
    return NULL;
}

Sint32 syMapAnimPicture(const Uint8 *script, Uint32 picture)
{
    MAP_ANIMS *anims = MAP_ANIMS_AT;
    Uint32     at    = script - (const Uint8 *)anims->anims;

    if (at >= sizeof(anims->anims))
        return 0;
    return picture >= anims->anims[at / sizeof(MAP_ANIM)].base;
}

MAP_SPRITE_ENTRY *syMapSpriteFind(void **pictures, Uint32 picture)
{
    MAP_SPRITE_INDEX *index = MAP_SPRITE_INDEX_AT;
    Uint32            i;

    if (index->magic != MAP_SPRITE_INDEX_MAGIC || index->count > MAP_SPRITE_INDEX_MAX || pictures == NULL)
        return NULL;
    for (i = 0; i < index->count; i++)
    {
        if (index->entries[i].picture == picture
            && (index->entries[i].place & MAP_SPRITE_SCRIPT) != MAP_SPRITE_SCRIPT
            && SpriteAnimationMetadata[index->entries[i].sprite].pictures == pictures)
            return &index->entries[i];
    }
    return NULL;
}

// Makes the index from the sectors the header names, through 4,096 bytes of the caller's.
static void syMapSpritesIndexFrom(const MAP_STORE_HEADER *header, Uint8 *sector)
{
    MAP_SPRITE_INDEX *index = MAP_SPRITE_INDEX_AT;
    Uint32            bit, offset, next;

    index->magic        = MAP_SPRITE_INDEX_MAGIC;
    index->count        = 0;
    MAP_ANIMS_AT->count = 0;
    for (bit = 0; bit < 31; bit++)
    {
        if (!(header->sprites >> bit & 1))
            continue;
        syMapPlaceGet(MAP_SPRITE_BIT_PLACE(bit), 0, sector, BUP_SECTOR_SIZE);
        for (offset = 0; (next = syMapSpriteAt(sector, offset)) != 0; offset = next)
        {
            const MAP_SPRITE *head = (const MAP_SPRITE *)(sector + offset);
            MAP_SPRITE_ENTRY *entry;

            if (head->sprite >= BOOK1_SPRITE_BANK_ROWS || index->count >= MAP_SPRITE_INDEX_MAX
                || syMapSpriteFindKind(head->sprite, head->picture, head->zero == MAP_SPRITE_KIND_SCRIPT) != NULL)
                continue;
            entry          = &index->entries[index->count++];
            entry->sprite  = head->sprite;
            entry->picture = head->picture;
            entry->place   = MAP_SPRITE_BIT_PLACE(bit);
            entry->offset  = offset;
            if (head->zero == MAP_SPRITE_KIND_SCRIPT)
            {
                // An added animation's script: played while the ROM's own script of that number
                // is still the one it was made over.
                const ANIMATION_METADATA *metadata = &SpriteAnimationMetadata[head->sprite];
                MAP_ANIMS                *anims    = MAP_ANIMS_AT;

                entry->place |= MAP_SPRITE_SCRIPT;
                if (anims->count < MAP_ANIM_MAX && head->length <= MAP_ANIM_SCRIPT && head->length >= 2
                    && head->picture < metadata->animationCount && metadata->animation != NULL
                    && metadata->animation[head->picture] != NULL
                    && syMapAnimHash(metadata->animation[head->picture]) == head->rom)
                {
                    MAP_ANIM *anim = &anims->anims[anims->count++];
                    Uint32    i;

                    anim->sprite = head->sprite;
                    anim->number = head->picture;
                    anim->base   = head->width;
                    for (i = 0; i < MAP_ANIM_SCRIPT; i++)
                        anim->script[i] = i < head->length ? ((const Uint8 *)(head + 1))[i] : 0;
                }
            }
            else if (head->zero != MAP_SPRITE_KIND_REDRAW)
                entry->place |= MAP_SPRITE_ADDED | MAP_SPRITE_VERIFIED;
        }
    }
}

void syMapSpritesIndex(void)
{
    MAP_STORE_HEADER header;
    Uint8           *sector = syHeapAllocate(BUP_SECTOR_SIZE);

    if (sector == NULL)
        return;
    syMapStoreHeader(&header);
    syMapSpritesIndexFrom(&header, sector);
    syHeapRelease(sector);
}

Sint32 syMapSpriteRead(const MAP_SPRITE_ENTRY *entry, MAP_SPRITE *head, Uint8 *data)
{
    Uint32 place = entry->place & MAP_SPRITE_PLACE;

    if (entry->offset + sizeof(*head) >= BUP_SECTOR_SIZE)
        return 0;
    syMapPlaceGet(place, entry->offset, head, sizeof(*head));
    if (head->sprite != entry->sprite || head->picture != entry->picture || head->length == 0
        || head->length > BUP_SECTOR_SIZE - sizeof(*head) - entry->offset)
        return 0;
    syMapPlaceGet(place, entry->offset + sizeof(*head), data, head->length);
    // (A frame ends with the byte that ends a picture, or the decoder would run on.)
    if (head->check != syMapSpriteCheck(head, data)
        || (head->zero != MAP_SPRITE_KIND_SCRIPT && data[head->length - 1] != 0))
        return 0;
    return head->length;
}

// A sector the frames may take: its bit of header.sprites, or -1. Bank 0's first, when the saves
// are consolidated; else the data sector nearest the middle of those from `low` to before `high`
// (the ones between the entries' and the tiles').
static Sint32 syMapSpritesFree(const MAP_STORE_HEADER *header, Uint32 low, Uint32 high)
{
    Sint32 best = -1;
    Sint32 far  = 0;
    Sint32 bit;

    if (header->flags & MAP_STORE_CONSOLIDATED)
    {
        for (bit = 16 + MAP_STORE_SAVE_SECTORS; bit < 16 + BUP_SECTOR_COUNT; bit++)
        {
            if (!(header->sprites >> bit & 1))
                return bit;
        }
    }
    for (bit = low; bit < (Sint32)high; bit++)
    {
        Sint32 distance = 2 * bit + 1 - (Sint32)(low + high);

        if (distance < 0)
            distance = -distance;
        if (!(header->sprites >> bit & 1) && (best < 0 || distance < far))
        {
            best = bit;
            far  = distance;
        }
    }
    return best;
}

// The entries or the tiles need data sector `data`: if the frames have it, its records are moved
// to another sector they may take (not one of `low` to before `high`'s complement: see
// syMapSpritesFree), the header is written, and the index made again. Returns 0 when the sector
// is free of them; 1 when there is nowhere to move them, or a write failed. Between
// syMapStoreOpen and syMapStoreClose.
static Sint32 syMapSpritesVacate(MAP_STORE_HEADER *header, Uint32 data, Uint32 low, Uint32 high)
{
    Uint8 *sector;
    Sint32 bit;
    Sint32 failed = 1;

    if (!(header->sprites >> data & 1))
        return 0;
    bit = syMapSpritesFree(header, low, high);
    if (bit < 0 || (Uint32)bit == data)
        return 1;
    sector = syHeapAllocate(BUP_SECTOR_SIZE);
    if (sector == NULL)
        return 1;
    syMapPlaceGet(MAP_SPRITE_BIT_PLACE(data), 0, sector, BUP_SECTOR_SIZE);
    if (syMapPlacePut(MAP_SPRITE_BIT_PLACE(bit), sector) == 0)
    {
        header->sprites = (header->sprites & ~(1 << data)) | 1 << bit;
        failed          = syMapStorePutHeader(header, sector, MAP_STORE_HEADER_COPIES);
        syMapSpritesIndexFrom(header, sector);
    }
    syHeapRelease(sector);
    return failed;
}

// Adds a record at `offset` of a sector in memory.
static void syMapSpriteAppend(Uint8 *sector, Uint32 offset, const MAP_SPRITE *from, const Uint8 *data)
{
    MAP_SPRITE *head  = (MAP_SPRITE *)(sector + offset);
    Uint8      *bytes = (Uint8 *)(head + 1);
    Uint32      i;

    *head = *from;
    for (i = 0; i < from->length; i++)
        bytes[i] = data[i];
    head->check = syMapSpriteCheck(head, bytes);
}

Sint32 syMapSpritePut(const MAP_SPRITE *from, const Uint8 *data, Sint32 remove)
{
    MAP_STORE_HEADER  header;
    MAP_SPRITE_ENTRY *entry  = syMapSpriteFindKind(from->sprite, from->picture,
                                                   from->zero == MAP_SPRITE_KIND_SCRIPT);
    Uint32            size   = MAP_SPRITE_SIZE(from->length);
    Sint32            oldBit = -1;
    Sint32            newBit = -1;
    Uint32            used   = 0;
    Uint32            end    = 0;
    Sint32            result = 1;
    Uint8            *old, *new;
    Uint32            i, next;
    Sint32            bit;

    if (!syMapStoreHeader(&header))
        return 1;
    if (!remove && (from->length == 0 || from->length > MAP_SPRITE_DATA_MAX))
        return 2;
    if (entry == NULL)
    {
        if (remove)
            return 0;
        if (MAP_SPRITE_INDEX_AT->count >= MAP_SPRITE_INDEX_MAX)
            return 2;
    }
    old = syHeapAllocate(2 * BUP_SECTOR_SIZE);
    if (old == NULL)
        return 1;
    new = old + BUP_SECTOR_SIZE;
    if (entry != NULL)
    {
        // The sector the frame's record is in, without it: the records after it moved down.
        Uint32 place = entry->place & MAP_SPRITE_PLACE;

        oldBit = place >= 16 ? (Sint32)place - 16 - MAP_STORE_FIRST_SECTOR : (Sint32)place + 16;
        syMapPlaceGet(place, 0, old, BUP_SECTOR_SIZE);
        used = entry->offset;
        next = syMapSpriteAt(old, used);
        if (next == 0)
            next = used;
        for (end = next; (i = syMapSpriteAt(old, end)) != 0; end = i)
            ;
        for (i = next; i < end; i++)
            old[used++] = old[i];
        for (i = used; i < BUP_SECTOR_SIZE; i++)
            old[i] = 0;
        if (!remove && used + size <= BUP_SECTOR_SIZE)
        {
            syMapSpriteAppend(old, used, from, data);
            used   += size;
            newBit  = oldBit;
        }
    }
    if (!remove && newBit < 0)
    {
        // Another of the frames' sectors with room after its records, or a sector not yet theirs.
        for (bit = 0; bit < 31; bit++)
        {
            if ((header.sprites >> bit & 1) && bit != oldBit)
            {
                syMapPlaceGet(MAP_SPRITE_BIT_PLACE(bit), 0, new, BUP_SECTOR_SIZE);
                for (end = 0; (i = syMapSpriteAt(new, end)) != 0; end = i)
                    ;
                if (end + size <= BUP_SECTOR_SIZE)
                {
                    newBit = bit;
                    break;
                }
            }
        }
        if (newBit < 0)
        {
            newBit = syMapSpritesFree(&header, syMapStoreSectors(header.count),
                                      MAP_STORE_SECTORS - header.tileSectors);
            end    = 0;
            if (newBit < 0)
            {
                result = 2;
                goto done;
            }
        }
        for (i = end; i < BUP_SECTOR_SIZE; i++)
            new[i] = 0;
        syMapSpriteAppend(new, end, from, data);
    }
    if (syMapStoreOpen())
    {
        // The new record first, so that a cut leaves the old one or both, never neither.
        result = 0;
        if (newBit >= 0 && newBit != oldBit)
        {
            result          = syMapPlacePut(MAP_SPRITE_BIT_PLACE(newBit), new);
            header.sprites |= 1 << newBit;
            // (A sector newly theirs is in the header before the old record is taken out.)
            if (!result)
                result = syMapStorePutHeader(&header, new, MAP_STORE_HEADER_COPIES);
        }
        if (!result && oldBit >= 0)
        {
            result = syMapPlacePut(MAP_SPRITE_BIT_PLACE(oldBit), old);
            if (!result && used == 0)
            {
                // The sector has no record left: it is free again.
                header.sprites &= ~(1 << oldBit);
                result          = syMapStorePutHeader(&header, old, MAP_STORE_HEADER_COPIES);
            }
        }
        syMapSpritesIndexFrom(&header, old);
    }
    syMapStoreClose();
done:
    syHeapRelease(old);
    return result;
}

void syMapSpriteRoom(Uint32 *room)
{
    MAP_SPRITE_INDEX *index = MAP_SPRITE_INDEX_AT;
    MAP_STORE_HEADER  header;
    Uint32            i;

    room[0] = room[1] = room[2] = room[3] = 0;
    if (!syMapStoreHeader(&header))
        return;
    if (index->magic == MAP_SPRITE_INDEX_MAGIC)
        room[0] = index->count;
    room[2] = MAP_STORE_SECTORS - header.tileSectors - syMapStoreSectors(header.count);
    room[3] = header.flags & MAP_STORE_CONSOLIDATED;
    for (i = 0; i < 31; i++)
    {
        if (header.sprites >> i & 1)
        {
            room[1]++;
            if (i < MAP_STORE_SECTORS)
                room[2]--;
        }
        else if ((MAP_SPRITE_BITS_SAVES >> i & 1) && room[3])
            room[2]++;
    }
}

Sint32 syBupIsConsolidated(void)
{
    MAP_STORE_HEADER header;

    return syMapStoreHeader(&header) && (header.flags & MAP_STORE_CONSOLIDATED) != 0;
}

// Consolidates the saves: see book1/map_edits.h and docs/bigsave-test.md, "One save file". The
// order is such that a cut of power leaves the file kept whole in one place or two, and the
// header says the saves are consolidated only when no part is left outside the first two places.
Sint32 syBupConsolidate(Sint32 keep)
{
    MAP_STORE_HEADER   header;
    BUP_WORKSPACE     *state;
    BUP_SECTOR_HEADER *part;
    Uint32             from   = BUP_SECTOR_COUNT;
    Uint32             target = BUP_SECTOR_COUNT;
    Sint32             result = 1;
    Uint32             place;

    if (!syMapStoreHeader(&header))
        return 1;
    if (header.flags & MAP_STORE_CONSOLIDATED)
        return 0;
    if (syBupInitState() != 0)
        goto done;
    state = RamHeapSlots->bupState;
    if (keep >= 0)
    {
        // The file kept must read back whole before anything is deleted.
        from = syBupFindLatestSector(keep);
        if (from >= BUP_SECTOR_COUNT || syBupReadSector(from) != 0)
            goto done;
    }
    result = 2;
    target = from;
    if (from < BUP_SECTOR_COUNT && !(keep == 0 && from < BUP_CONSOLIDATED_SECTORS))
    {
        // It is written again as file 1 (part 0) in one of the first two places, not the one it
        // lies in: over a free one, or over another file's, deleted first.
        target = from == 0 ? BUP_SECTORS_PER_PART : 0;
        if (from >= BUP_CONSOLIDATED_SECTORS && state->partId[0] != BUP_PART_NONE
            && state->partId[BUP_SECTORS_PER_PART] == BUP_PART_NONE)
            target = BUP_SECTORS_PER_PART;
        if (state->partId[target] != BUP_PART_NONE && syBupInvalidateSector(target))
            goto done;
        if (syBupReadSector(from) != 0)
            goto done;
        part         = (BUP_SECTOR_HEADER *)state->slot;
        part->partId = 0;
        part->count  = 1;
        if (syBupWriteSector(target) != 0)
            goto done;
    }
    // Every other part the chip has, the newest of a file or not.
    for (place = 0; place < BUP_SECTOR_COUNT; place += BUP_SECTORS_PER_PART)
    {
        if (place != target && state->partId[place] != BUP_PART_NONE && syBupInvalidateSector(place))
            goto done;
    }
    header.flags |= MAP_STORE_CONSOLIDATED;
    if (syMapStoreOpen() && syMapStorePutHeader(&header, state->slot, MAP_STORE_HEADER_COPIES) == 0)
        result = 0;
    syMapStoreClose();
done:
    syBupReleaseState();
    return result;
}

// Moves one local entry of a joined place by as many cells as the place has grown (as
// syMapEditsReadSector15 does a whole list). Returns 0 for an entry that is to be left out.
static Sint32 syMapStoreMove(LOCAL_EDIT *edit, Sint32 columns, Sint32 rows)
{
    Uint32 m;
    Sint32 scale, column, row;

    if (!MAP_EDITS_IS_LOCAL(edit->map))
        return 1;
    for (m = 0; m < SeamMapCount; m++)
    {
        if ((edit->map & MAP_EDITS_LOCAL_MAP_MASK) == (Uint32)SeamMaps[m].map)
            break;
    }
    if (m >= SeamMapCount)
        return 1;
    // (A stamp counts in quarter cells.)
    scale  = MAP_EDITS_LOCAL_MODE(edit->map) == LOCAL_EDIT_STAMP ? 2 : 1;
    column = edit->srcColumn + columns * scale;
    row    = edit->srcRow + rows * scale;
    if (SeamMapCount != 1 || (Uint32)column > LOCAL_COORDINATE_MAX || (Uint32)row > LOCAL_COORDINATE_MAX)
        return 0;
    edit->srcColumn = column;
    edit->srcRow    = row;
    // (A paint has its tile where a copy has its destination.)
    if (MAP_EDITS_LOCAL_MODE(edit->map) != LOCAL_EDIT_PAINT)
    {
        column = edit->destColumn + columns * scale;
        row    = edit->destRow + rows * scale;
        if ((Uint32)column > LOCAL_COORDINATE_MAX || (Uint32)row > LOCAL_COORDINATE_MAX)
            return 0;
        edit->destColumn = column;
        edit->destRow    = row;
    }
    return 1;
}

// Moves the store's local entries from the layout its header has to the one in force (the ROM's
// and the header's run-time chunks), or leaves out those that cannot be moved, sector by sector,
// and writes the store again. `read` and `second` are 4,096 bytes each. Returns 0 when written.
static Sint32 syMapStoreRelayout(MAP_STORE_HEADER *header, LOCAL_EDIT *read, LOCAL_EDIT *second)
{
    Uint32 layout  = syMapStoreLayout(header);
    Sint32 columns = ((Sint32)(layout & 255) - (Sint32)(header->layout & 255)) * SEAM_CHUNK;
    Sint32 rows    = ((Sint32)(layout >> 8) - (Sint32)(header->layout >> 8)) * SEAM_CHUNK;
    Uint32 sectors = syMapStoreSectors(header->count);
    Uint32 i, s, to;

    // The entries kept go to the store's start in the order they were: a sector is written
    // when it is full, by then read or behind the one being read.
    for (s = 0, to = 0; s < sectors; s++)
    {
        Uint32 used = syMapStoreLoad(header, s, read);

        for (i = 0; i < used; i++)
        {
            if (!syMapStoreMove(&read[i], columns, rows))
                continue;
            second[to % MAP_STORE_PER_SECTOR] = read[i];
            to++;
            if (to % MAP_STORE_PER_SECTOR == 0)
            {
                syMapStoreSummary(header, to / MAP_STORE_PER_SECTOR - 1, second, MAP_STORE_PER_SECTOR);
                syMapStorePut(MAP_STORE_FIRST_SECTOR + to / MAP_STORE_PER_SECTOR - 1, second);
            }
        }
    }
    if (to % MAP_STORE_PER_SECTOR != 0)
    {
        syMapStoreSummary(header, to / MAP_STORE_PER_SECTOR, second, to % MAP_STORE_PER_SECTOR);
        syMapStorePut(MAP_STORE_FIRST_SECTOR + to / MAP_STORE_PER_SECTOR, second);
    }
    header->count = to;
    return syMapStorePutHeader(header, read, MAP_STORE_HEADER_COPIES);
}

// Whether a local entry reads from or writes to the cells from `low` to before `high`, rows for a
// north or south side and columns for a west or east one.
static Sint32 syMapStoreTouches(const LOCAL_EDIT *edit, Uint32 side, Sint32 low, Sint32 high)
{
    Uint32 mode   = MAP_EDITS_LOCAL_MODE(edit->map);
    Sint32 shift  = mode == LOCAL_EDIT_STAMP; // (a stamp counts in quarter cells)
    Sint32 length = side < SEAM_SIDE_WEST ? edit->height : edit->width;
    Sint32 from   = side < SEAM_SIDE_WEST ? edit->srcRow : edit->srcColumn;
    Sint32 to     = side < SEAM_SIDE_WEST ? edit->destRow : edit->destColumn;

    if (mode == LOCAL_EDIT_STAMP)
        length = side < SEAM_SIDE_WEST ? LOCAL_STAMP_HEIGHT(edit->width) : LOCAL_STAMP_WIDTH(edit->width);
    if (mode == LOCAL_EDIT_PAINT)
    {
        length = 1;
        to     = from;
    }
    if (length == 0)
        length = 1;
    return ((from >> shift) < high && ((from + length - 1) >> shift) >= low)
        || ((to >> shift) < high && ((to + length - 1) >> shift) >= low);
}

Sint32 syMapStoreGrow(Uint32 map, Uint32 side, Sint32 change)
{
    MAP_STORE_HEADER header;
    MAP_STORE_GROWN *record = NULL;
    MAP_STORE_GROWN *spare  = NULL;
    const SEAM_MAP  *seam   = NULL;
    LOCAL_EDIT      *buffer;
    Sint32           result  = MAP_GROW_DONE;
    Sint32           columns = 0;
    Sint32           rows    = 0;
    Sint32           low     = 0;
    Uint32           m, s, i, total;

    for (m = 0; m < SeamMapCount; m++)
    {
        if ((Uint32)SeamMaps[m].map == map)
            seam = &SeamMaps[m];
    }
    if (seam == NULL)
        return MAP_GROW_NOT_JOINED;
    if (!syMapStoreHeader(&header))
        return MAP_GROW_FAILED;
    for (i = 0; i < MAP_STORE_GROWN_PLACES; i++)
    {
        if (!syMapStoreGrownAny(&header.grown[i]))
        {
            if (spare == NULL)
                spare = &header.grown[i];
        }
        else if (header.grown[i].map == map)
            record = &header.grown[i];
    }
    if (record == NULL)
    {
        if (change < 0)
            return MAP_GROW_NONE;
        if (spare == NULL)
            return MAP_GROW_LIMIT;
        // A new record: for this ROM's place.
        record          = spare;
        record->map     = map;
        record->layout  = seam->layout;
        record->chunksX = seam->chunksX;
        record->chunksY = seam->chunksY;
    }
    // (For tools/gs-maps/save_edits.py, which takes an empty row or column back as this does.)
    record->gapX = seam->chunksX * SEAM_CHUNK - seam->width;
    record->gapY = seam->chunksY * SEAM_CHUNK - seam->height;
    if (change < 0 && record->sides[side] == 0)
        return MAP_GROW_NONE;
    total = side < SEAM_SIDE_WEST
                ? seam->chunksY + record->sides[SEAM_SIDE_NORTH] + record->sides[SEAM_SIDE_SOUTH]
                : seam->chunksX + record->sides[SEAM_SIDE_WEST] + record->sides[SEAM_SIDE_EAST];
    // (The layout word cannot say which of several places moved: syMapStoreMove.)
    if (change > 0
        && (total >= (side < SEAM_SIDE_WEST ? MAP_STORE_CHUNKS_HIGH : MAP_STORE_CHUNKS_WIDE)
            || (!(side & 1) && SeamMapCount != 1)))
        return MAP_GROW_LIMIT;
    if (side == SEAM_SIDE_NORTH)
        rows = change * SEAM_CHUNK;
    if (side == SEAM_SIDE_WEST)
        columns = change * SEAM_CHUNK;
    // What is taken back, in the entries' cells: the outermost row or column of chunks; and with
    // the last one on the south or the east, the cells of the ROM's last chunks past its ground's
    // end, which only show while the place has run-time chunks there (fdSeamGrownLoad).
    if (side & 1)
    {
        low = (total - 1) * SEAM_CHUNK;
        if (record->sides[side] == 1)
            low -= side == SEAM_SIDE_SOUTH ? record->gapY : record->gapX;
    }
    buffer = syHeapAllocate(2 * BUP_SECTOR_SIZE);
    if (buffer == NULL)
        return MAP_GROW_FAILED;
    // Every entry of the place: none may be moved out of reach, and none may touch what is taken.
    for (s = 0; s < syMapStoreSectors(header.count) && result == MAP_GROW_DONE; s++)
    {
        Uint32 used = syMapStoreLoad(&header, s, buffer);

        for (i = 0; i < used; i++)
        {
            LOCAL_EDIT edit = buffer[i];

            if (!MAP_EDITS_IS_LOCAL(edit.map) || (edit.map & MAP_EDITS_LOCAL_MAP_MASK) != map)
                continue;
            if (change < 0)
            {
                if (syMapStoreTouches(&edit, side, low, (side & 1) ? (Sint32)total * SEAM_CHUNK : SEAM_CHUNK))
                    result = MAP_GROW_USED;
            }
            else if ((columns | rows) != 0 && !syMapStoreMove(&edit, columns, rows))
                result = MAP_GROW_REACH;
        }
    }
    if (result == MAP_GROW_DONE)
    {
        record->sides[side] += change;
        result               = MAP_GROW_FAILED;
        if (syMapStoreOpen()
            && ((columns | rows) != 0
                    ? syMapStoreRelayout(&header, buffer, (LOCAL_EDIT *)((Uint8 *)buffer + BUP_SECTOR_SIZE))
                    : syMapStorePutHeader(&header, buffer, MAP_STORE_HEADER_COPIES))
                   == 0)
            result = MAP_GROW_DONE;
        syMapStoreClose();
    }
    syHeapRelease(buffer);
    return result;
}

// An entry of the narrow form (sector 15's, and a version 1 or 2 store's) in the wide one.
static void syLocalEditWiden(const WORLD_EDIT *from, LOCAL_EDIT *to)
{
    const LOCAL_EDIT_NARROW *narrow = (const LOCAL_EDIT_NARROW *)from;

    to->map        = narrow->map;
    to->srcColumn  = narrow->srcColumn;
    to->srcRow     = narrow->srcRow;
    to->destColumn = narrow->destColumn;
    to->destRow    = narrow->destRow;
    to->width      = narrow->width;
    to->height     = narrow->height;
    if (narrow->map == MAP_EDITS_CHECKPOINT)
    {
        to->srcColumn = to->srcRow = to->destColumn = to->destRow = 0;
        to->width = to->height = 0;
    }
    else if (MAP_EDITS_LOCAL_MODE(narrow->map) == LOCAL_EDIT_PAINT)
    {
        // (A paint: its tile's halfword where a copy has its destination, then nothing.)
        to->destColumn = narrow->destColumn | narrow->destRow << 8;
        to->destRow    = 0;
    }
}

// How many entries of the old form a count has in the old form's data sector `sector`.
static Uint32 syMapStoreOldUsed(Uint32 count, Uint32 sector)
{
    Uint32 first = sector * MAP_STORE_OLD_PER_SECTOR;

    if (count <= first)
        return 0;
    return count - first > MAP_STORE_OLD_PER_SECTOR ? MAP_STORE_OLD_PER_SECTOR : count - first;
}

// Builds data sector `sector` of the wide form from the old form's entries on the chip (entry i of
// 8 bytes at byte (i % 512) * 8 of data sector i / 512): its `used` entries into `out`, the rest
// of its 4,096 bytes zero. `in` has room for 341 old entries. An entry from an old sector that
// header->oldBad marks is replaced by one that does nothing (a copy of no cells on a map that is
// none), so the entries after it keep their numbers.
static void syMapStoreWidenSector(const MAP_STORE_HEADER *header, Uint32 sector, Uint32 used,
                                  LOCAL_EDIT *out, WORLD_EDIT *in)
{
    Uint32 first = sector * MAP_STORE_PER_SECTOR;
    Uint32 i;

    DMA_FILL32(0, out, BUP_SECTOR_SIZE);
    for (i = 0; i < used;)
    {
        Uint32 old = (first + i) / MAP_STORE_OLD_PER_SECTOR;
        Uint32 at  = (first + i) % MAP_STORE_OLD_PER_SECTOR;
        Uint32 run = MAP_STORE_OLD_PER_SECTOR - at;

        if (run > used - i)
            run = used - i;
        syMapStoreGet(MAP_STORE_FIRST_SECTOR + old, at * sizeof(WORLD_EDIT), &in[i], run * sizeof(WORLD_EDIT));
        i += run;
    }
    for (i = 0; i < used; i++)
    {
        if (header->oldBad & (1 << ((first + i) / MAP_STORE_OLD_PER_SECTOR)))
            out[i].map = MAP_EDITS_LOCAL_ENTRY(LOCAL_EDIT_ALL, MAP_EDITS_LOCAL_MAP_MASK);
        else
            syLocalEditWiden(&in[i], &out[i]);
    }
}

// Carries a store of version 1 or 2 (entries of 8 bytes, 512 a sector) over to this build's (12
// bytes, 341 a sector) where it lies, or goes on with that after a start that was cut short.
// `out` is 4,096 bytes and `in` 2,728. Entries past the 4,433 the wide form holds are left out.
//
// The wide form's sector s holds entries the old form had in its sectors s * 2 / 3 to s, so the
// sectors are written from the last to the first, each made from old sectors not yet written
// over. Before any is written the header is written as it will be at the end (the sums, maps and
// chunks of the wide sectors, made by going through them once without writing), with `pending`
// the sectors to write, `oldBad` the old sectors that failed their sums and `oldSums` the old
// sums of the first two. After a cut the next start finds that header and goes through the
// pending sectors again: one that already has its new sum is done; any other is made again
// from the old entries, which for every sector but the first two lie in sectors before it, still
// as they were. The first two are made from their own old bytes among others: a cut while one
// of those two is being programmed leaves a sector that is neither, which the old sum kept shows,
// and the old entries it held (512 at most, the store's oldest) become entries that do nothing.
static void syMapStoreWiden(MAP_STORE_HEADER *header, Uint32 version, LOCAL_EDIT *out, WORLD_EDIT *in)
{
    Uint32 sectors, s, used;

    if (version != MAP_STORE_VERSION)
    {
        // (The sums are still the old form's here.)
        header->oldBad = 0;
        for (s = 0; s < MAP_STORE_SECTORS; s++)
        {
            used = syMapStoreOldUsed(header->count, s);
            if (used == 0)
                break;
            syMapStoreGet(MAP_STORE_FIRST_SECTOR + s, 0, out, used * sizeof(WORLD_EDIT));
            if (header->sums[s] != syMapStoreSum(out, used * sizeof(WORLD_EDIT)))
                header->oldBad |= 1 << s;
        }
        header->oldSums[0] = header->sums[0];
        header->oldSums[1] = header->sums[1];
        if (header->count > MAP_STORE_MAX)
            header->count = MAP_STORE_MAX;
        header->version = MAP_STORE_VERSION;
        header->marks   = 0;
        sectors         = syMapStoreSectors(header->count);
        for (s = 0; s < sectors; s++)
        {
            used = syMapStoreUsed(header, s);
            syMapStoreWidenSector(header, s, used, out, in);
            syMapStoreSummary(header, s, out, used);
        }
        header->pending = sectors;
        if (syMapStorePutHeader(header, out, MAP_STORE_HEADER_COPIES) != 0)
            return;
    }
    for (s = header->pending; s-- != 0;)
    {
        used = syMapStoreUsed(header, s);
        syMapStoreGet(MAP_STORE_FIRST_SECTOR + s, 0, out, used * sizeof(LOCAL_EDIT));
        if (header->sums[s] == syMapStoreSum(out, used * sizeof(LOCAL_EDIT)))
            continue;
        if (s < 2)
        {
            // Its own old bytes are among those it is made from: are they still the old ones?
            Uint32 o;

            for (o = 0; o <= s; o++)
            {
                Uint32 oldUsed = syMapStoreOldUsed(header->count, o);

                syMapStoreGet(MAP_STORE_FIRST_SECTOR + o, 0, out, oldUsed * sizeof(WORLD_EDIT));
                if (header->oldSums[o] != syMapStoreSum(out, oldUsed * sizeof(WORLD_EDIT)))
                    header->oldBad |= 1 << o;
            }
        }
        syMapStoreWidenSector(header, s, used, out, in);
        // (With an old sector newly found bad, the sector's sum is no longer the header's.)
        syMapStoreSummary(header, s, out, used);
        if (syMapStorePut(MAP_STORE_FIRST_SECTOR + s, out) != 0)
            return;
    }
    header->pending = 0;
    header->oldBad  = 0;
    syMapStorePutHeader(header, out, MAP_STORE_HEADER_COPIES);
}

// As the game starts. Nothing is done unless the chip, asked with bank 1 chosen, says it is a
// 128 KB one.
// - A bank 1 without the store has it made: an empty header first, with bank 0's sector of the
//   same number read before and, if the write turned out to land on it (a chip with one bank
//   after all), written back, the store then left unmade. Then an ordinary build's list in bank
//   0's sector 15, if it holds one, is carried over: its World Map edits to the World Map's
//   sector, its local maps' to the first data sectors, each widened, a checkpoint to each list
//   that has edits since its last. Sector 15 is left as it is.
// - A store of version 1 or 2 has its entries widened where they lie (syMapStoreWiden).
// - A record of run-time chunks (book1/map_edits.h) that was made on another ROM's place, one
//   with another layout number or other chunks, is dropped: the ROM has those chunks itself now.
// - A store made under another layout of the joined places (field/seam.h) has its local entries
//   moved or left out, sector by sector, and is written again.
void syBigSaveBoot(void)
{
    // (10,240 bytes that nothing uses before a map is loaded: the World Map's edits' place and
    // the room after it. `second` has 6,144.)
    WORLD_EDITS     *first  = &FreeRoamMapEdits;
    LOCAL_EDIT      *second = (LOCAL_EDIT *)((Uint8 *)first + BUP_SECTOR_SIZE);
    MAP_STORE_HEADER header;
    Uint32           i, to, version;

    // (No redrawn frame until the store is read.)
    MAP_SPRITE_INDEX_AT->magic = MAP_SPRITE_INDEX_MAGIC;
    MAP_SPRITE_INDEX_AT->count = 0;
    MAP_ANIMS_AT->count        = 0;
    if (!syMapStoreOpen())
    {
        syMapStoreClose();
        return;
    }
    version = syMapStoreHeaderAny(&header);
    if (version != 0 && (version != MAP_STORE_VERSION || header.pending != 0))
    {
        syMapStoreWiden(&header, version, (LOCAL_EDIT *)first, (WORLD_EDIT *)second);
        version = syMapStoreHeader(&header) ? MAP_STORE_VERSION : 0;
        if (version == 0)
        {
            // (Not carried over: left as it is, and no store is made over it.)
            syMapStoreClose();
            return;
        }
    }
    if (version != 0)
    {
        Uint32 dropped = 0;
        Uint32 m;

        for (i = 0; i < MAP_STORE_GROWN_PLACES; i++)
        {
            MAP_STORE_GROWN *grown = &header.grown[i];

            if (!syMapStoreGrownAny(grown))
                continue;
            for (m = 0; m < SeamMapCount; m++)
            {
                if ((Uint32)SeamMaps[m].map == grown->map && SeamMaps[m].layout == grown->layout
                    && SeamMaps[m].chunksX == grown->chunksX && SeamMaps[m].chunksY == grown->chunksY)
                    break;
            }
            if (m >= SeamMapCount)
            {
                grown->sides[0] = grown->sides[1] = grown->sides[2] = grown->sides[3] = 0;
                dropped         = 1;
            }
        }
        // (The header is written whenever the chip's differs: a version 3 or 4 one becomes
        // version 5 here.)
        if (header.layout != syMapStoreLayout(&header))
            syMapStoreRelayout(&header, (LOCAL_EDIT *)first, second);
        else
            syMapStorePutHeader(&header, first, MAP_STORE_HEADER_COPIES);
        syMapSpritesIndexFrom(&header, (Uint8 *)first);
    }
    else
    {
        Uint32 world;
        Uint32 marked = 1; // the local list's last entry is a checkpoint, or it has none

        // The guard: an empty header to bank 1's one sector (no copy yet), and bank 0's sector of
        // that number as it was.
        ReadFlash(MAP_STORE_HEADER_SECTOR, 0, (Uint8 *)second, BUP_SECTOR_SIZE);
        if (syMapStorePutHeader(&header, first, 1) != 0
            || VerifyFlashSector(MAP_STORE_HEADER_SECTOR, (Uint8 *)second) != 0)
        {
            if (VerifyFlashSector(MAP_STORE_HEADER_SECTOR, (Uint8 *)second) != 0)
                ProgramFlashSectorWork(MAP_STORE_HEADER_SECTOR, (Uint8 *)second);
            syMapStoreClose();
            return;
        }
        // Sector 15's list, if any: its local entries, widened, make the first data sectors
        // (510 of them are more than one sector's 341).
        syMapEditsReadSector15(first);
        DMA_FILL32(0, second, BUP_SECTOR_SIZE);
        for (i = 0, to = 0; i < first->count; i++)
        {
            Uint32 map = first->edits[i].column;

            if (map == MAP_EDITS_CHECKPOINT ? !marked : (map & MAP_EDITS_LOCAL) != 0)
            {
                marked = map == MAP_EDITS_CHECKPOINT;
                syLocalEditWiden(&first->edits[i], &second[to % MAP_STORE_PER_SECTOR]);
                to++;
                if (to % MAP_STORE_PER_SECTOR == 0)
                {
                    syMapStoreSummary(&header, to / MAP_STORE_PER_SECTOR - 1, second, MAP_STORE_PER_SECTOR);
                    syMapStorePut(MAP_STORE_FIRST_SECTOR + to / MAP_STORE_PER_SECTOR - 1, second);
                    DMA_FILL32(0, second, BUP_SECTOR_SIZE);
                }
            }
        }
        header.count = to;
        if (to % MAP_STORE_PER_SECTOR != 0)
        {
            syMapStoreSummary(&header, to / MAP_STORE_PER_SECTOR, second, to % MAP_STORE_PER_SECTOR);
            syMapStorePut(MAP_STORE_FIRST_SECTOR + to / MAP_STORE_PER_SECTOR, second);
        }
        // What is left is the World Map's list.
        for (i = 0, world = 0; i < first->count; i++)
        {
            Uint32 map = first->edits[i].column;

            if (map == MAP_EDITS_CHECKPOINT
                    ? world != 0 && first->edits[world - 1].column != MAP_EDITS_CHECKPOINT
                    : (map & MAP_EDITS_LOCAL) == 0)
                first->edits[world++] = first->edits[i];
        }
        for (i = world; i < MAP_EDITS_MAX; i++)
        {
            first->edits[i].column          = 0;
            first->edits[i].row             = 0;
            *(Uint32 *)first->edits[i].tiles = 0;
        }
        first->count    = world;
        first->layout   = 0;
        first->checksum = syMapEditsChecksum(first);
        syMapStorePut(MAP_STORE_WORLD_SECTOR, first);
        syMapStorePutHeader(&header, first, MAP_STORE_HEADER_COPIES);
    }
    syMapStoreClose();
}

// A number in decimal.
static char *syBigSaveNumber(char *out, Uint32 value)
{
    Uint32 divisor;

    for (divisor = 1; value / divisor >= 10; divisor *= 10)
        ;
    for (; divisor != 0; divisor /= 10)
        *out++ = '0' + value / divisor % 10;
    return out;
}

static char *syBigSaveText(char *out, const char *text)
{
    while (*text != 0)
        *out++ = *text++;
    return out;
}

// The lines for the screen (Extras, "Golden Sun: Expanded"), 28 characters at most each, at `out`
// and every MAP_STORE_LINE bytes after it, MAP_STORE_LINES of them. When bank 1 holds the store:
// "Editor save: 128 KB chip", "Edits 812, room for 3621" (the edits those of both lists; the room
// the local list's), "Tiles 37, room for 1187" and "Edits and tiles share room". Else "Editor
// save: none, chip" and the chip's id, read with bank 1 chosen (1362 or 09C2 is a 128 KB chip, on
// which the store could not be made; any other is a 64 KB one), and three empty lines.
void syBigSaveLine(char *out)
{
    static const char digits[] = "0123456789ABCDEF";
    MAP_STORE_HEADER  header;
    Uint32            world[2];
    Uint32            room[3];
    Uint32            frames[4];
    Uint32            count, id;
    Sint32            i;
    char             *line = out;

    for (i = 0; i < MAP_STORE_LINES; i++)
        out[i * MAP_STORE_LINE] = 0;
    line = syBigSaveText(line, "Editor save: ");
    if (syMapStoreHeader(&header))
    {
        syMapStoreGet(MAP_STORE_WORLD_SECTOR, 0, world, sizeof(world));
        count = header.count;
        if (world[0] == MAP_EDITS_MAGIC && world[1] >> 16 <= MAP_EDITS_MAX)
            count += world[1] >> 16;
        syMapStoreRoom(room);
        *syBigSaveText(line, "128 KB chip") = 0;
        line = syBigSaveNumber(syBigSaveText(out + MAP_STORE_LINE, "Edits "), count);
        *syBigSaveNumber(syBigSaveText(line, ", room for "), room[0] - header.count) = 0;
        line = syBigSaveNumber(syBigSaveText(out + MAP_STORE_LINE * 2, "Tiles "), room[1]);
        *syBigSaveNumber(syBigSaveText(line, ", room for "), room[2] - room[1]) = 0;
        syMapSpriteRoom(frames);
        line = syBigSaveNumber(syBigSaveText(out + MAP_STORE_LINE * 3, "Frames "), frames[0]);
        line = syBigSaveNumber(syBigSaveText(line, ", sectors "), frames[1]);
        *syBigSaveNumber(syBigSaveText(line, ", free "), frames[2]) = 0;
        *syBigSaveText(out + MAP_STORE_LINE * 4, "All three share the room") = 0;
        *syBigSaveText(out + MAP_STORE_LINE * 5,
                       frames[3] ? "Saves consolidated: one file" : "Saves: three files") = 0;
    }
    else
    {
        syBigSaveBank(1);
        id = ReadFlashId();
        syBigSaveBank(0);
        line = syBigSaveText(line, "none, chip ");
        for (i = 12; i >= 0; i -= 4)
            *line++ = digits[(id >> i) & 15];
        *line = 0;
    }
}
#else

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
#endif

#undef WAIT_DMA
#undef BUP_START_DMA
#undef BUP_HEADER_BYTES
#undef BUP_SECOND_PLAY_TIME_OFFSET
#undef BUP_BROKEN_SEAL_SECOND_PLAY_TIME_OFFSET
