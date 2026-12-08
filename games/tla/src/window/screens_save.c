// Save files, the file list and the saving screen's progress bar. Part of screens.c.

#include "game/stubs.h"
#include "field/stubs.h"

// Whether Battle's file list lets a file with no Djinni be chosen: the expanded build does, and
// tells the player afterwards why it cannot enter (scene/clear.c).
#if GS_EXPANDED
#define GS_ANY_FILE_BATTLES 1
#else
#define GS_ANY_FILE_BATTLES 0
#endif

// What mnSaveFindFreeFile returns when all BUP_FILE_COUNT files are in use.
#define SAVE_NO_FREE_FILE        999

// What the save functions return when they fail, after showing the message.
#define SAVE_ERROR_READ          -2 // a part could not be read
#define SAVE_ERROR_WRITE         -3 // writing failed: "Failed to save." (or "Failed to erase.")
#define SAVE_ERROR_ERASE         -4 // erasing failed: "Failed to erase."
#define SAVE_ERROR_NO_FILE       -5 // no empty file to copy into
#define SAVE_ERROR_NO_MEMORY     -9 // no backup memory: "Unable to detect backup memory."

// The play time shown stops at PLAY_TIME_HOURS_MAX hours and 59 minutes.
#define PLAY_TIME_HOURS_MAX      999
#define MINUTES_PER_HOUR         60
#define SECONDS_PER_MINUTE       60

// A two-digit field for mnStringFormatNumber: with 100 added, its last two digits keep their
// leading zero.
#define WITH_LEADING_ZERO(n)     ((n) + 100)

// The words from GameFlagBytes that a file's checksum sums.
#define BUP_CHECKSUM_WORDS       968

// The file list's glow: the middle colour that HIGHLIGHT_PALETTE's colours 8 to 11 sway round, red
// twice as far as green and blue.
#define FILE_LIST_GLOW_RED       22
#define FILE_LIST_GLOW_GREEN     16
#define FILE_LIST_GLOW_BLUE      20

// The tiles between two of the file list's party sprites, and between two of its Djinn counts, one
// for each element.
#define FILE_LIST_SPRITE_SPACING 3
// How high the file list lifts a party sprite, in pixels, and how far it brings it forward: the two
// cancel on screen, and its depth runs past the field's last slot, so it is drawn in front of every
// field sprite and behind the windows' (OAM_DEPTH_WINDOW).
#define FILE_LIST_SPRITE_LIFT    500

// The progress bar: twelve tiles wide at tile column 9, row 9 of the window map, drawn from tiles
// 128 on (mnSaveProgressOpen loads them), in seven stages.
#define PROGRESS_BAR_X           9
#define PROGRESS_BAR_Y           9
#define PROGRESS_BAR_WIDTH       12
#define PROGRESS_BAR_LAST_ROW    6
#define PROGRESS_BAR_FIRST_TILE  128

// The music fades out under the progress screen and back after it by this much of BGM_UNITY_SCALE a
// frame.
#define PROGRESS_MUSIC_FADE_STEP 30

// The save's progress callback: moves the progress bar on by `step` sectors and draws its row of
// WindowProgressBarRows, the last (PROGRESS_BAR_LAST_ROW) once the bar is full.
void mnSaveProgressAdvance(Sint32 step)
{
    BUP_WORKSPACE *save = RamHeapSlots->bupState;
    Uint32         row;
    const Uint8   *src;
    Uint16        *dest;
    Sint32         i;

    // A three-sector write moves the bar twice as far a sector.
    if ((Sint16)save->sectorTotal <= 3)
        step <<= 1;
    row = (Sint16)(save->sectorCount += step);
    if (row > PROGRESS_BAR_LAST_ROW)
        row = PROGRESS_BAR_LAST_ROW;
    dest = (Uint16 *)WINDOW_TILEMAP_VRAM + PROGRESS_BAR_Y * BG_SCREEN_WIDTH + PROGRESS_BAR_X;
    src  = WindowProgressBarRows + row * PROGRESS_BAR_WIDTH;
    for (i = 0; i < PROGRESS_BAR_WIDTH; i++)
        *dest++ = *src++ + WINDOW_TILE(PROGRESS_BAR_FIRST_TILE);
}

// Heading x coordinate: only French differs.
#define SAVING_X  FRENCH_OR(40, 76)
#define ERASING_X FRENCH_OR(48, 92)
#define COPYING_X FRENCH_OR(48, 84)

// What the progress screen says it is doing.
typedef enum SAVE_PROGRESS_KIND
{
    SAVE_PROGRESS_SAVING  = 0, // "Saving..." (MsgSaving)
    SAVE_PROGRESS_ERASING = 1, // "Erasing..." (MsgErasing)
    SAVE_PROGRESS_COPYING = 2  // "Copying..." (MsgCopying)
} SAVE_PROGRESS_KIND;

// Opens the progress screen for a SAVE_PROGRESS_KIND.
WINDOW *mnSaveProgressOpen(Uint32 kind)
{
    WINDOW *window;
    void   *tiles;
    Sint32  msg;

    window = mnWindowCreate(0, 0, 30, 20, 0);
    tiles  = syHeapAllocateEWRAM(256);
    syDecompressTaggedLZ(WindowProgressBarTiles, tiles);
    syDMAXCopy(tiles,
               BG_CHAR_BLOCK(0) + PROGRESS_BAR_FIRST_TILE * TILE_SIZE_4BPP,
               DMA_COPY_WORDS(64),
               REG_DMA3);
    switch (kind)
    {
        case SAVE_PROGRESS_SAVING:
            mnTextDrawMessage((Sint32)&MsgSaving, (Sint32)window, SAVING_X, 40);
            break;
        case SAVE_PROGRESS_ERASING:
            mnTextDrawMessage((Sint32)&MsgErasing, (Sint32)window, ERASING_X, 40);
            break;
        case SAVE_PROGRESS_COPYING:
            mnTextDrawMessage((Sint32)&MsgCopying, (Sint32)window, COPYING_X, 40);
            break;
    }
    msg = (Sint32)&MsgDoNotTurnThePower;
    mnTextDrawMessage(msg, (Sint32)window, 40, 88);
    mnTextDrawMessage(msg + 1, (Sint32)window, 40, 104);
    sySoundSetBGMVolumeTargetStub(0, PROGRESS_MUSIC_FADE_STEP);
    sySoundPlayStub(SE_STOP_EXIT_SE);
    sySynch(10);
    syHeapRelease(tiles);
    return window;
}

// Closes the progress screen.
WINDOW *mnSaveProgressClose(WINDOW *window)
{
    sySynch(10);
    fdPlayQueuedMusicStub();
    sySoundSetBGMVolumeTargetStub(BGM_UNITY_SCALE, PROGRESS_MUSIC_FADE_STEP);
    mnWindowClose(window, 0);
    return window;
}

// Stops DMA channel n.
#define DMA_STOP(n)                                                                                \
    do                                                                                             \
    {                                                                                              \
        volatile Uint16 *dma  = REG_DMA0 + (n) * 6;                                                \
        dma[5]               &= (Uint16)~DMA_START_TIMING_DRQ_REPEAT;                              \
        dma[5]               &= (Uint16)~DMA_ENABLE;                                               \
        dma[5];                                                                                    \
    } while (0)

// Runs syBupWritePart with interrupts masked and all four DMA channels stopped, setting
// mnSaveProgressAdvance as the save's progress callback around it, then restores IE and IME.
// mnSaveDeletePartMasked does the same around syBupDeletePart.
Sint32 mnSaveWritePartMasked(Sint32 partId, void *buf)
{
    volatile Uint32 ime;
    volatile Uint32 ie;
    Sint32          result;

    IRQ_LOCK(ime);
    ie = REG_IE;
    IO_WRITE16(0, &REG_IE);
    DMA_STOP(0);
    DMA_STOP(1);
    DMA_STOP(2);
    DMA_STOP(3);
    IRQ_UNLOCK(ime);
    syBupSetProgressCallback(mnSaveProgressAdvance);
    result = syBupWritePart(partId, buf);
    syBupSetProgressCallback(0);
    IRQ_LOCK(ime);
    REG_IE = ie;
    IRQ_UNLOCK(ime);
    return result;
}

// Deletes a part of a save file (syBupDeletePart) with interrupts masked and all four DMA channels
// stopped, setting mnSaveProgressAdvance as the save's progress callback around it, as
// mnSaveWritePartMasked does around syBupWritePart.
Sint32 mnSaveDeletePartMasked(Sint32 partId)
{
    volatile Uint32 ime;
    volatile Uint32 ie;
    Sint32          result;

    IRQ_LOCK(ime);
    ie = REG_IE;
    IO_WRITE16(0, &REG_IE);
    DMA_STOP(0);
    DMA_STOP(1);
    DMA_STOP(2);
    DMA_STOP(3);
    IRQ_UNLOCK(ime);
    syBupSetProgressCallback(mnSaveProgressAdvance);
    result = syBupDeletePart(partId);
    syBupSetProgressCallback(0);
    IRQ_LOCK(ime);
    REG_IE = ie;
    IRQ_UNLOCK(ime);
    return result;
}

// Unused: writes ticks as "HHH:MM:SS:CC", hours to hundredths, into out and returns out. Its
// stub is exported (stubs.s), but no overlay imports it and nothing calls it.
Uint8 *mnStringFormatStopwatch(Uint32 ticks, Uint8 *out)
{
    Uint8  digits[16];
    Uint8 *digitsCursor;
    Uint8 *textCursor;
    Uint32 fraction;
    Uint32 seconds;
    Uint32 minutes;
    Uint32 hours;
    Uint32 hundredths;

    fraction      = ticks % TICKS_PER_SECOND;
    ticks        /= TICKS_PER_SECOND;
    hundredths    = fraction * 100 / TICKS_PER_SECOND;
    seconds       = ticks % SECONDS_PER_MINUTE;
    ticks        /= SECONDS_PER_MINUTE;
    minutes       = ticks % MINUTES_PER_HOUR;
    hours         = ticks / MINUTES_PER_HOUR;

    digitsCursor  = mnStringFormatNumber(digits, hours, 3);
    *out          = *digitsCursor;
    digitsCursor++;
    textCursor  = out + 1;
    *textCursor = *digitsCursor;
    textCursor++;
    *textCursor = digitsCursor[1];
    textCursor++;
    *textCursor  = ':';

    digitsCursor = mnStringFormatNumber(digits, WITH_LEADING_ZERO(minutes), 2);
    textCursor++;
    *textCursor = digitsCursor[0];
    textCursor++;
    *textCursor = digitsCursor[1];
    textCursor++;
    *textCursor  = ':';

    digitsCursor = mnStringFormatNumber(digits, WITH_LEADING_ZERO(seconds), 2);
    textCursor++;
    *textCursor = digitsCursor[0];
    textCursor++;
    *textCursor = digitsCursor[1];
    textCursor++;
    *textCursor  = ':';

    digitsCursor = mnStringFormatNumber(digits, WITH_LEADING_ZERO(hundredths), 2);
    textCursor++;
    *textCursor = digitsCursor[0];
    textCursor++;
    *textCursor   = digitsCursor[1];
    textCursor[1] = 0;

    return out;
}

// Writes the play time `ticks` into `out` as hours and minutes, "hhh:mm" with the hours
// right-aligned in three characters, and returns `out`. The time stops at 999:59.
void *mnStringFormatPlayTime(Sint32 ticks, Uint8 *out)
{
    Uint8  digits[16];
    Uint32 totalMinutes;
    Uint32 hours;
    Sint32 minutes;
    Uint8 *digitsCursor;
    Uint8 *textCursor;

    totalMinutes = (Uint32)ticks / (TICKS_PER_SECOND * SECONDS_PER_MINUTE);
    if (totalMinutes > PLAY_TIME_HOURS_MAX * MINUTES_PER_HOUR + MINUTES_PER_HOUR - 1)
        totalMinutes = PLAY_TIME_HOURS_MAX * MINUTES_PER_HOUR + MINUTES_PER_HOUR - 1;

    hours        = totalMinutes / MINUTES_PER_HOUR;
    minutes      = totalMinutes % MINUTES_PER_HOUR;

    digitsCursor = mnStringFormatNumber(digits, hours, 3);
    *out         = *digitsCursor;
    digitsCursor++;
    textCursor  = out + 1;
    *textCursor = *digitsCursor;
    textCursor++;
    *textCursor = digitsCursor[1];
    minutes     = WITH_LEADING_ZERO(minutes);
    textCursor++;
    *textCursor  = ':';

    digitsCursor = mnStringFormatNumber(digits, minutes, 2);
    textCursor++;
    *textCursor = digitsCursor[0];
    textCursor++;
    *textCursor   = digitsCursor[1];
    textCursor[1] = 0;

    return out;
}

// Returns the first save file whose summary shows it empty (level 0), or SAVE_NO_FREE_FILE when all
// three are in use. The summaries must be loaded.
#if GS_EXPANDED
#include "sdk/bigsave.h"
#endif
#if GS_BIGSAVE
// The editor build's saves once consolidated are one file (docs/bigsave-test.md): the list shows
// and takes the first file only.
Sint32 syBupIsConsolidated(void);
#define FILE_LIST_FILES (syBupIsConsolidated() ? 1 : BUP_FILE_COUNT)
static const Uint8 FileListOneFile[] = "(consolidated: one file)";
#else
#define FILE_LIST_FILES BUP_FILE_COUNT
#endif

Uint32 mnSaveFindFreeFile(void)
{
    BUP_WORKSPACE *state = RamHeapSlots->bupState;
    BUP_SUMMARY   *summary;
    Uint32         i;

    summary = state->summary;
    for (i = 0; i < FILE_LIST_FILES; i++, summary++)
    {
        if (summary->level == 0)
            return i;
    }
    return SAVE_NO_FREE_FILE;
}

// Returns how many save files there are, leaving out those whose summary has its send flag set (the
// files saved at the end of the game) when `excludeSent` is nonzero, or SAVE_ERROR_NO_MEMORY when
// the backup memory cannot be read. It opens and releases the save workspace itself.
Sint32 mnSaveCountFilesExcludingSent(Sint32 excludeSent)
{
    Sint32         i;
    Sint32         count;
    BUP_SUMMARY   *summary;
    BUP_WORKSPACE *state;

    if (syBupInitState() != 0)
    {
        count = SAVE_ERROR_NO_MEMORY;
    }
    else
    {
        count = syBupLoadFileSummaries();
        if (excludeSent != 0)
        {
            state   = RamHeapSlots->bupState;
            summary = state->summary;
            for (i = 0; i < BUP_FILE_COUNT; i++)
            {
                if (summary[i].sendFlag != 0)
                    count--;
            }
        }
    }
    syBupReleaseState();
    return count;
}

// Update takes a file only before the reunion. The expanded build's Code, in its place, shows a
// file's code as well as taking one, and lists every file.
#if GS_EXPANDED
#define UPDATE_REFUSES_REUNITED 0
#else
#define UPDATE_REFUSES_REUNITED 1
#endif

// Loads the save file summaries for the File Screen and returns how many files there are: plus
// SAVE_SCAN_ALL_CLEARED when every file is cleared (its send flag set), or SAVE_ERROR_NO_MEMORY
// when the backup memory cannot be read. Sets the title's options from them: Battle when a file has
// found a Djinni, Update when a file has a level and FLAG_REUNION clear.
Sint32 mnSaveScanFileSummaries(void)
{
    Sint32 error;
    Sint32 sentCount;
    Sint32 fileCount;

    error     = syBupInitState();
    sentCount = 0;
    fileCount = SAVE_ERROR_NO_MEMORY;
    if (error == 0)
    {
        Sint32         i;
        BUP_WORKSPACE *state;

        fileCount                = syBupLoadFileSummaries();
        state                    = RamHeapSlots->bupState;
        AnyFileCleared           = 0;
        TitleBattleOptionEnabled = 0;
        TitleUpdateOptionEnabled = 0;
        for (i = 0; i < BUP_FILE_COUNT; i++)
        {
            if (state->summary[i].sendFlag != 0)
            {
                AnyFileCleared = 1;
                sentCount++;
            }
#if GS_EXPANDED
            // The expanded build offers Battle with any file, and says why one cannot enter.
            if (state->summary[i].level != 0)
#else
            if (state->summary[i].djinnCount != 0)
#endif
                TitleBattleOptionEnabled = 1;
            if (state->summary[i].level != 0
                && (!UPDATE_REFUSES_REUNITED || state->summary[i].reunited == 0))
                TitleUpdateOptionEnabled = 1;
        }
    }
    syBupReleaseState();
    if (fileCount != 0 && sentCount == fileCount)
        return fileCount + SAVE_SCAN_ALL_CLEARED;
    return fileCount;
}

// Prepares the save buffer for writing: stamps the main routine's state with the time and options,
// then fills the file summary shown on the file menus (the leader's name, level and class, the play
// time, area, coins, Djinn of each element, the party, the send flag and how many Djinn it has
// found) and its checksum, the sum of the BUP_CHECKSUM_WORDS words from GameFlagBytes on.
Sint32 mnSaveBuildFileSummary(void)
{
    Uint16       members[14];
    BUP_SUMMARY *summary;
    UNIT        *leader;
    Uint8       *src;
    Uint8       *dest;
    Uint32      *word;
    Sint32       i;
    Uint32       sum                = 0;

    // The summary's header comes before the save buffer.
    summary                         = (BUP_SUMMARY *)(BupBuffer - offsetof(BUP_SUMMARY, name));
    MainRoutineStateWork.buildStamp = gmBuildStampGetTimeStub(0);
    MainRoutineStateWork.playTime   = PlayTimeTicks;
    // A second copy of the play time, at the start of SceneLocalState.
    *(Uint32 *)SceneLocalState      = PlayTimeTicks;
    MainRoutineStateWork.idleSleepEnabled = IdleSleepEnabled;
    leader                                = gmUnitGet(MainRoutineStateWork.leaderActorId);
    dest                                  = summary->name;
    src                                   = leader->name;
    for (i = 0; i < (Sint32)sizeof(summary->name); i++)
        *dest++ = *src++;
    summary->level    = leader->level;
    summary->playTime = MainRoutineStateWork.playTime;
    summary->area =
        fdAreaGetNameIndexStub(MainRoutineStateWork.next, MainRoutineStateWork.entrance);
    summary->classId  = leader->classId;
    summary->coins    = MainRoutineStateWork.coins;
    summary->djinn[0] = gmPartySumDjinnCountsStub(0);
    summary->djinn[1] = gmPartySumDjinnCountsStub(1);
    summary->djinn[2] = gmPartySumDjinnCountsStub(2);
    summary->djinn[3] = gmPartySumDjinnCountsStub(3);
    // Up to four party members, ended by -1.
    gmPartyListMembersStub((Sint16 *)members);
    for (i = 0; i <= 3 && members[i] != BATTLE_UNIT_LIST_END; i++)
        summary->party[i] = members[i];
    summary->party[i]         = -1;
    summary->windowHue        = MainRoutineStateWork.windowHue;
    summary->windowBrightness = MainRoutineStateWork.windowBrightness;
    summary->sendFlag         = MainRoutineStateWork.sendFlag;
    summary->djinnCount       = 0;
    for (i = FLAG_DJINN_FIRST; i <= FLAG_DJINNI(DJINNI_WIND19); i++)
    {
        if (syGameFlagGet(i))
            summary->djinnCount++;
    }
    summary->reunited = syGameFlagGet(FLAG_REUNION) != 0;
    {
        Sint32 n;
        Uint32 ticks;

        ticks   = MainRoutineStateWork.buildStamp;
        word    = (Uint32 *)GameFlagBytes;
        // The checksum's words, counted in fours and multiplied back below.
        n       = BUP_CHECKSUM_WORDS / 4;
        i       = 0;
        n     <<= 2;
        IO_WRITE32(ticks, &summary->buildStamp);
        goto test;
        do
        {
            sum += *word++;
            i++;
        test:;
        } while (i < n);
    }
    summary->checksum = sum;
    return 0;
}

// Writes both halves of the save buffer, as they are, to save file `file`. Returns 0, or a
// SAVE_ERROR_* after showing its message.
Sint32 mnSaveWriteFile(Sint32 file)
{
    Sint32 result = 0;

    if (syBupInitState() != 0)
    {
        mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_NO_MEMORY;
    }
    else if (mnSaveWritePartMasked(file, BupBuffer) != 0)
    {
        mnFieldMessageShow((Sint32)&MsgSaveFailed, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_WRITE;
    }
    syBupReleaseState();
    return result;
}

// Writes the link lobby's tallies (MainRoutineStateWork.linkTallies) into the current file's first
// part (BupSlot), under the saving screen, leaving the rest of the part as it was saved. Returns -1
// when no file is current.
Sint32 mnSaveWriteLinkTallies(void)
{
    void  *part;
    Sint32 value;
    Sint32 result;
    Sint32 error;
    Sint32 progress;

    result = 0;
    part   = syHeapAllocateEWRAM(BUP_SECTORS_PER_PART * BUP_SECTOR_SIZE);
    value  = BupSlot;
    if (value != -1)
    {
        error = syBupInitState();
        if (error != 0)
        {
            mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
            result = SAVE_ERROR_NO_MEMORY;
        }
        else
        {
            Uint8 *tallies;

            error = syBupReadPart(BupSlot, part);
            // A failed read is reported, but the part is still written below from whatever the
            // buffer holds.
            if (error != 0)
            {
                mnFieldMessageShow((Sint32)&MsgSaveFailed, FIELD_MESSAGE_ZOOM);
                result = SAVE_ERROR_READ;
            }
            // The tallies' place in the part is their place in the save buffer.
            tallies  = (Uint8 *)part + (Sint32)MainRoutineStateWork.linkTallies;
            tallies -= (Sint32)BupBuffer;
            syWordsCopyEntry(tallies,
                             MainRoutineStateWork.linkTallies,
                             sizeof(MainRoutineStateWork.linkTallies));
            progress = (Sint32)mnSaveProgressOpen(SAVE_PROGRESS_SAVING);
            error    = mnSaveWritePartMasked(BupSlot, part);
            mnSaveProgressClose((WINDOW *)progress);
            if (error != 0)
            {
                mnFieldMessageShow((Sint32)&MsgSaveFailed, FIELD_MESSAGE_ZOOM);
                result = SAVE_ERROR_WRITE;
            }
        }
        syBupReleaseState();
        syHeapRelease(part);
        value = result;
    }
    return value;
}

// Saves the game to `file` (the last file for any past it) under "Saving...", then says "Your game
// was saved." or that it failed.
Sint32 mnSaveToFile(Uint32 file)
{
    Sint32 result = 0;
    Sint32 error;

    if (file > BUP_FILE_COUNT - 1)
        file = BUP_FILE_COUNT - 1;
    if (syBupInitState() != 0)
    {
        mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_NO_MEMORY;
    }
    else
    {
        syBupLoadFileSummaries();
        BupSlot = file;
        sySoundPlayStub(MUS_SAVED);
        mnFieldMessageShow((Sint32)&MsgSaving,
                           FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_KEEP_OPEN | FIELD_MESSAGE_LOWER);
        mnSaveBuildFileSummary();
        fdActorTableSnapshotStub();
        error = mnSaveWritePartMasked(file, BupBuffer);
        while (mnMessageAllTyped() == 0)
            sySynch(1);
        mnMessageCloseFinishedWindows();
        if (error != 0)
        {
            mnFieldMessageShow((Sint32)&MsgSaveFailed, FIELD_MESSAGE_ZOOM);
            result = SAVE_ERROR_WRITE;
        }
        else
        {
            mnFieldMessageShow((Sint32)&MsgGameSaved, FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_LOWER);
        }
    }
    syBupReleaseState();
    return result;
}

// Lets the player choose a file and saves the game to it, asking first before it writes over a file
// in use.
Sint32 mnSaveToChosenFile(void)
{
    Sint32         result = 0;
    Sint32         file;
    Sint32         error;
    Sint32         progress;
    BUP_WORKSPACE *state;

    if (syBupInitState() != 0)
    {
        mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_NO_MEMORY;
    }
    else
    {
        syBupLoadFileSummaries();
        file = mnFileListSelectFile(BupSlot, FILE_LIST_SAVE);
        if (file == -1)
        {
            result = file;
        }
        else
        {
            state = RamHeapSlots->bupState;
            if (state->summary[file].level != 0)
            {
                mnFieldMessageShow((Sint32)&MsgOverwriteConfirm,
                                   FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_KEEP_OPEN
                                       | FIELD_MESSAGE_LOWER);
                while (mnMessageAllTyped() == 0)
                    sySynch(1);
                if (mnYesNoMenuRun(1, 0, 0, NO) != YES)
                {
                    mnMessageCloseFinishedWindows();
                    goto done;
                }
                mnMessageCloseFinishedWindows();
            }
            BupSlot  = file;
            progress = (Sint32)mnSaveProgressOpen(SAVE_PROGRESS_SAVING);
            mnSaveBuildFileSummary();
            fdActorTableSnapshotStub();
            error = mnSaveWritePartMasked(file, BupBuffer);
            mnSaveProgressClose((WINDOW *)progress);
            mnMessageCloseFinishedWindows();
            if (error != 0)
            {
                mnFieldMessageShow((Sint32)&MsgSaveFailed, FIELD_MESSAGE_ZOOM);
                result = SAVE_ERROR_WRITE;
            }
            else
            {
                mnFieldMessageShow((Sint32)&MsgGameSaved, FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_LOWER);
            }
        }
    }
done:
    syBupReleaseState();
    return result;
}

// Lets the player choose a file for `purpose` (FILE_LIST_PURPOSE) and loads it, with its play time
// and Auto-Sleep setting. Returns 0, -1 when cancelled, or a SAVE_ERROR_* after showing its
// message.
Sint32 mnSaveChooseAndLoadFile(Sint32 purpose)
{
    Sint32 result = 0;
    Sint32 file;

    if (syBupInitState() != 0)
    {
        mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_NO_MEMORY;
    }
    else
    {
        syBupLoadFileSummaries();
        file = mnFileListSelectFile(BupSlot, purpose);
        if (file == -1)
        {
            result = file;
        }
        else if (syBupReadPart(file, BupBuffer) != 0)
        {
            mnFieldMessageShow((Sint32)&MsgLoadFailed, FIELD_MESSAGE_ZOOM);
            result = SAVE_ERROR_READ;
        }
        else
        {
            PlayTimeTicks    = MainRoutineStateWork.playTime;
#if GS_EXPANDED
            // Risen Star starts the battles' random numbers from the play time as a file loads.
            if (GS_BOOK2_STAR)
                BattleRandomSeed = MainRoutineStateWork.playTime;
#endif
            IdleSleepEnabled = MainRoutineStateWork.idleSleepEnabled;
            IdleTicks        = 0;
            BupSlot          = file;
        }
    }
    syBupReleaseState();
    return result;
}

// Selects a file and copies it to a free file. Its failures say "Failed to erase."
// (MsgEraseFailed), as erasing's do.
Sint32 mnSaveCopyFile(void)
{
    Sint32 result = 0;
    Sint32 file;   // the file chosen, then the free file it is copied into
    Sint32 status; // the read's, then the write's
    Sint32 progress;

    if (syBupInitState() != 0)
    {
        mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_NO_MEMORY;
    }
    else
    {
        syBupLoadFileSummaries();
        file = mnFileListSelectFile(0, FILE_LIST_COPY);
        if (file == -1)
        {
            result = file;
        }
        else
        {
            void *buf = BupBuffer;

            status    = syBupReadPart(file, buf);
            if (status != 0)
            {
                mnFieldMessageShow((Sint32)&MsgLoadFailed, FIELD_MESSAGE_ZOOM);
                result = SAVE_ERROR_READ;
            }
            else
            {
                file = mnSaveFindFreeFile();
                if (file == SAVE_NO_FREE_FILE)
                {
                    mnFieldMessageShow((Sint32)&MsgEraseFailed, FIELD_MESSAGE_ZOOM);
                    result = SAVE_ERROR_NO_FILE;
                }
                else
                {
                    progress = (Sint32)mnSaveProgressOpen(SAVE_PROGRESS_COPYING);
                    status   = mnSaveWritePartMasked(file, buf);
                    mnSaveProgressClose((WINDOW *)progress);
                    if (status != 0)
                    {
                        mnFieldMessageShow((Sint32)&MsgEraseFailed, FIELD_MESSAGE_ZOOM);
                        result = SAVE_ERROR_WRITE;
                    }
                    else
                    {
                        mnFieldMessageShow((Sint32)&MsgFileCopied, FIELD_MESSAGE_ZOOM);
                    }
                }
            }
        }
    }
    syBupReleaseState();
    return result;
}

#if (LANGUAGE == LANGUAGE_FRENCH)
// The French confirmation window is farther left.
#    define ERASE_CONFIRM_X 4
#else
#    define ERASE_CONFIRM_X 8
#endif

// Lets the player choose a file and, once they answer Yes, erases it.
Sint32 mnSaveEraseSelectedFile(void)
{
    Sint32 result = 0;
    Sint32 file;
    Sint32 progress;
    Sint32 error;

    if (syBupInitState() != 0)
    {
        mnFieldMessageShow((Sint32)&MsgNoBackupMemory, FIELD_MESSAGE_ZOOM);
        result = SAVE_ERROR_NO_MEMORY;
    }
    else
    {
        syBupLoadFileSummaries();
        file = mnFileListSelectFile(0, FILE_LIST_ERASE);
        if (file == -1)
        {
            result = file;
        }
        else
        {
            mnMessageOpenWindow(
                (Sint32)&MsgEraseConfirm, ERASE_CONFIRM_X, 1, MESSAGE_WINDOW_UNREAD);
            while (mnMessageAllTyped() == 0)
                sySynch(1);
            if (mnYesNoMenuRun(1, 0, 3, NO) != YES)
            {
                mnMessageCloseFinishedWindows();
            }
            else
            {
                mnMessageCloseFinishedWindows();
                progress = (Sint32)mnSaveProgressOpen(SAVE_PROGRESS_ERASING);
                error    = mnSaveDeletePartMasked(file);
                mnSaveProgressClose((WINDOW *)progress);
                if (error != 0)
                {
                    mnFieldMessageShow((Sint32)&MsgEraseFailed, FIELD_MESSAGE_ZOOM);
                    result = SAVE_ERROR_ERASE;
                }
                else
                {
                    mnFieldMessageShow((Sint32)&MsgFileErased, FIELD_MESSAGE_ZOOM);
                }
            }
        }
    }
    syBupReleaseState();
    return result;
}

// An event that makes colours 8-11 of HIGHLIGHT_PALETTE glow: each follows a sine wave of the frame
// counter, eight frames behind the one before.
void mnFileListUpdatePulse(void)
{
    Sint32          *frameCount;
    volatile Uint16 *palette;
    Sint32           colour;
    FIXED            sine;
    Sint32           i;

    frameCount = (Sint32 *)&FrameCount;
    palette    = (volatile Uint16 *)&BG_PLTT_COLOR(HIGHLIGHT_PALETTE, 8);
    for (i = 0; i <= 3; i++)
    {
#if FIX_SIGNED_OVERFLOW
        // Wrap the frame phase before sySin takes its low sixteen bits.
        sine = sySin((((Uint32)*frameCount + i * 8U) * (TRIG_TURN * 3 / 256U)) & TRIG_ANGLE_MASK);
#else
        sine = sySin((*frameCount + i * 8) * (TRIG_TURN * 3 / 256));
#endif
        colour = sine / (toFIXED(1) / 4);
        {
#if FIX_UNDEFINED_SHIFT
            // A negative sine must be shifted as unsigned bits.
            Uint32 red = (Uint32)colour << 1;
#else
            Uint32 red = colour << 1;
#endif
            Uint32 green  = colour;

            red          += FILE_LIST_GLOW_RED;
            green        += FILE_LIST_GLOW_GREEN;
            colour       += FILE_LIST_GLOW_BLUE;
            IO_WRITE16(RGB(red, green, colour), palette++);
        }
    }
}

// Starts the palette glow (mnFileListUpdatePulse) as an event.
void mnFileListStartPulse(void)
{
    sySetEvent((Sint32)mnFileListUpdatePulse, EVENT_PASS_TICK);
}

// Stops the palette glow.
void mnFileListStopPulse(void)
{
    syCloseEvent((Uint32)((Sint32)mnFileListUpdatePulse));
}

// The window tile the file list's chosen row is filled with, drawn in HIGHLIGHT_PALETTE, whose
// colours mnFileListUpdatePulse makes glow.
#define FILE_LIST_HIGHLIGHT_TILE 6

// Fills the `width` x `height` tile rectangle at (x, y) inside `window`, clipped to the screen as
// mnWindowSetTextTileBitRect clips, with FILE_LIST_HIGHLIGHT_TILE: the file list's glowing bar
// under the chosen file.
void mnFileListFillHighlight(WINDOW *window, Sint32 x, Sint32 y, Sint32 width, Sint32 height)
{
    WIN_STATE *state = (WIN_STATE *)RamHeapSlots->windowState;
    Sint32     sum;

    sum = x + window->x;
    x   = sum + 1;
    sum = y + window->y;
    y   = sum + 1;

    if (x < 0)
    {
        width += x;
        x      = 0;
    }
    if (x + width > (DISPLAY_TILE_WIDTH - 1))
        width = DISPLAY_TILE_WIDTH - x;

    if (y < 0)
    {
        height += y;
        y       = 0;
    }
    // BUG: the bottom is tested against the screen's width, so a rectangle ending below row
    // DISPLAY_TILE_HEIGHT writes past WIN_STATE.tilemap; the one caller, the file list's highlight,
    // never does.
#if FIX_RECT_BOTTOM_CLIP
    if (y + height > DISPLAY_TILE_HEIGHT - 1)
#else
    if (y + height > DISPLAY_TILE_WIDTH - 1)
#endif
        height = DISPLAY_TILE_HEIGHT - y;

    if (width > 0 && height > 0)
    {
        // Byte offsets: BG_SCREEN_WIDTH entries of 2 bytes a row.
        Sint32 yOffset = y * (BG_SCREEN_WIDTH * 2);
        Sint32 xOffset = x << 1;
        Sint32 offset  = yOffset + ((Sint32)state + xOffset);
        do
        {
            Sint32  remaining = width;
            Uint16 *cell      = (Uint16 *)(offset + offsetof(WIN_STATE, tilemap));
            if (remaining != 0)
            {
                do
                {
                    remaining--;
                    *cell++ = BG_TILE_PALETTE(HIGHLIGHT_PALETTE) | FILE_LIST_HIGHLIGHT_TILE;
                } while (remaining != 0);
            }
            height--;
            offset += BG_SCREEN_WIDTH * 2;
        } while (height != 0);
        state->dirty = 1;
    }
}

// Shows the party of save file `summary` (up to four party members) as sprites in a row from tile
// (x, y) inside `window`, and starts placing them every tick (mnFileListPlacePartySprites).
void mnFileListShowPartySprites(WINDOW *window, Sint32 x, Sint32 y, BUP_SUMMARY *summary)
{
    FILE_LIST_STATE *state = RamHeapSlots->menuState;
    Sint32           i;

    for (i = 0; i < 4 && summary->party[i] != -1; i++)
    {
        FIELD_SPR *sprite = (FIELD_SPR *)fdSpriteCreateStub(summary->party[i]);

        if (sprite != 0)
        {
            fdSpriteStartAnimationStub(sprite, ANIM_STAND);
            sprite->flags    = 0;
            sprite->priority = 0;
        }

        state->partyMemberIcons[i] = sprite;
        state->partyMemberX[i]     = (x + window->x + i * FILE_LIST_SPRITE_SPACING) * 8 + 16;
        state->partyMemberY[i]     = (y + window->y) * 8 + 16;
        state->partyMemberScale[i] = toFIXED(1);
    }

    sySetEvent(mnFileListPlacePartySprites, EVENT_PASS_TICK);
}

// Stops placing the party sprites of the file list and releases them.
void mnFileListHidePartySprites(void)
{
    FILE_LIST_STATE *state = RamHeapSlots->menuState;
    Sint32           i;

    syCloseEvent((Sint32)mnFileListPlacePartySprites);
    for (i = 0; i < 4; i++)
    {
        if (state->partyMemberIcons[i] != NULL)
        {
            fdSpriteDestroyStub(state->partyMemberIcons[i]);
            state->partyMemberIcons[i] = NULL;
        }
    }
}

// An event: draws each party sprite of the file list at its place and scale for this tick.
void mnFileListPlacePartySprites(void)
{
    FILE_LIST_STATE *state = (FILE_LIST_STATE *)RamHeapSlots->menuState;
    Sint32           scale[2];
    FIXED            pos[4];
    Sint32           index = 0;
    FIELD_SPR       *sprite;

    while (1)
    {
        sprite = state->partyMemberIcons[index];
        if (sprite != NULL)
        {
            scale[0] = state->partyMemberScale[index];
            scale[1] = state->partyMemberScale[index];
            pos[0]   = toFIXED(state->partyMemberX[index]);
            pos[1]   = toFIXED(FILE_LIST_SPRITE_LIFT);
            pos[2]   = toFIXED(state->partyMemberY[index]) + toFIXED(FILE_LIST_SPRITE_LIFT);
            pos[3]   = 0;
            fdRenderApplyProjectedPlacementStub((SPR *)sprite, pos, scale, FACING_SOUTH);
        }
        index += 1;
        if (index > 3)
        {
            break;
        }
    }
}

// Draws a saved game's Djinn of each element into `window`, four two-digit numbers 24 pixels apart
// at y 16; nothing when `window` is null.
void mnFileListDrawDjinnCounts(WINDOW *window, BUP_SUMMARY *summary)
{
    Sint32 i;

    if (window != 0)
    {
        for (i = 0; i < ELEMENT_COUNT; i++)
            mnTextDrawNumberAtOffset(
                summary->djinn[i], 2, window, i * FILE_LIST_SPRITE_SPACING * 8, 16);
    }
}

// Edition-specific x positions of the level and coin labels, in pixels.
#if (LANGUAGE == LANGUAGE_SPANISH)
#    define SUMMARY_LEVEL_X 64
#    define SUMMARY_COINS_X 56
#elif (LANGUAGE == LANGUAGE_FRENCH)
#    define SUMMARY_LEVEL_X 59
#    define SUMMARY_COINS_X 56
#elif (LANGUAGE == LANGUAGE_GERMAN) || (LANGUAGE == LANGUAGE_ITALIAN)
#    define SUMMARY_COINS_X 56
#else
#    define SUMMARY_COINS_X 48
#endif

// Draws a file's summary into window, when there is one: the leader's name, level and class, the
// play time and the coins.
void mnFileListDrawSummary(WINDOW *window, BUP_SUMMARY *summary)
{
    Uint32 playTime[4]; // the play time text
    Sint32 y;

    if (window != 0)
    {
        mnWindowSpritePrepareForRedraw(window);
        mnWindowDrawDividerLine(window, 0, 4, 13, 4);
        mnTextDrawStringAtOffset(summary->name, window, 0, 0);
        y = 0;
#if (LANGUAGE == LANGUAGE_SPANISH) || (LANGUAGE == LANGUAGE_FRENCH)
        mnTextDrawStringAtOffset((Uint8 *)StatusMenuLevelLetterString, window, SUMMARY_LEVEL_X, 0);
#else
        mnTextDrawStringInWindow((Uint8 *)StatusMenuLevelLetterString, (Sint32)window, 72, 0);
#endif
        mnTextDrawNumberAtOffset(summary->level, 2, window, 80, y);
#if GS_EXPANDED
        // The class is named as the file's own book names it, whatever book is loaded: a message
        // is found by the loaded book (mnMessageFind), so the book is the file's while it draws.
        {
            Sint32 loaded      = MainRoutineStateWork.book;
            Sint32 loadedPacks = MainRoutineStateWork.packs[0];

            // The file's packs too: a Free Roam file's classes are The Lost Age's whatever book
            // the scene it was saved in is of (GS_FILE_IS_BOOK1).
            MainRoutineStateWork.book     = BUP_SUMMARY_BOOK(summary);
            MainRoutineStateWork.packs[0] = BUP_SUMMARY_PACKS(summary);
            mnTextDrawMessageAsTiles(summary->classId + (Sint32)MsgClassName, window, 0, 16);
            MainRoutineStateWork.book     = loaded;
            MainRoutineStateWork.packs[0] = loadedPacks;
        }
#else
        mnTextDrawMessageAsTiles(summary->classId + (Sint32)MsgClassName, window, 0, 16);
#endif
#if (LANGUAGE == LANGUAGE_JAPANESE)
        y = 32;
        mnTextDrawNumberInWindow(summary->coins, 6, (Sint32)window, 24, y);
        mnTextDrawMessageAsTiles((Sint32)MsgCoins, window, 72, 32);
        mnTextDrawMessageAsTiles((Sint32)MsgStatusLabel, window, 0, 48);
        mnTextDrawStringInWindow(
            mnStringFormatPlayTime(summary->playTime, (Uint8 *)playTime), (Sint32)window, 48, 48);
#else
        mnTextDrawMessageAsTiles((Sint32)MsgStatusLabel, window, 0, 32);
        mnTextDrawStringInWindow(
            mnStringFormatPlayTime(summary->playTime, (Uint8 *)playTime), (Sint32)window, 48, 40);
        y = 48;
        mnTextDrawNumberInWindow(summary->coins, 6, (Sint32)window, 0, y);
#    if (LANGUAGE == LANGUAGE_FRENCH)
        // French takes the singular "Pièce" for one coin or none.
        if (summary->coins > 1)
            mnTextDrawMessageAsTiles((Sint32)MsgCoins, window, SUMMARY_COINS_X, 48);
        else
            mnTextDrawMessageAsTiles((Sint32)MsgPiece, window, SUMMARY_COINS_X, 48);
#    else
        mnTextDrawMessageAsTiles((Sint32)MsgCoins, window, SUMMARY_COINS_X, 48);
#    endif
#endif
    }
}

// Where the leader's name and the area name start in a file's row of the file list, in pixels: the
// European languages start both farther left.
#define FILE_LIST_LEADER_X BY_LANGUAGE(12, 12, 6, 6, 6, 6)
#define FILE_LIST_AREA_X   BY_LANGUAGE(72, 72, 62, 62, 62, 62)

// mnFileListSelectFile's result when no file can be chosen for its purpose.
#define SAVE_MENU_NO_FILE  -2

// Moves mnFileListSelectFile's cursor round the files, from selectedFile, to the first that is
// neither empty nor `unusable`; when every file is one or the other, the list never opens and
// returns SAVE_MENU_NO_FILE.
#define FILE_LIST_SKIP_FILES(unusable)                                                             \
    for (i = 0; i < BUP_FILE_COUNT && (save->summary[selectedFile].level == 0 || (unusable)); i++) \
    {                                                                                              \
        selectedFile++;                                                                            \
        if (selectedFile > BUP_FILE_COUNT - 1)                                                     \
            selectedFile = 0;                                                                      \
    }                                                                                              \
    if (i == BUP_FILE_COUNT)                                                                       \
    {                                                                                              \
        result = SAVE_MENU_NO_FILE;                                                                \
        goto done;                                                                                 \
    }

#if GS_EXPANDED
// Where a file's book badge starts in its row of the file list, in pixels, after the leader's
// name; the area starts 2 pixels later than the game has it (the English FILE_LIST_AREA_X) to
// leave a gap after the badge.
#define FILE_LIST_BOOK_X 54
#undef FILE_LIST_AREA_X
#define FILE_LIST_AREA_X 74
// A file's badge in the file list, by its book.
static const Uint8 FileListBook1Badge[] = "B1";
static const Uint8 FileListBook2Badge[] = "B2";
// A Free Roam file, a file of both books: its saved book is only that of the scene it was saved
// in, so its row has a badge of its own.
static const Uint8 FileListFreeRoamBadge[] = "FR";
// The menus' rows are messages of the expanded build's own (tools/gs-book1/merge_text.py), so each
// language has its own. The book menu's two rows.
// A new game's has a third, Free Roam, the file of both books (BOOK_MENU_FOR_NEW_FILE).
extern Uint8 MsgGsMenuFreeRoam[];
static const Uint8 *const BookMenuRows[]    = { MsgGsMenuBook1, MsgGsMenuBook2, MsgGsMenuFreeRoam };
// Extras' first rows: Book 1's staff credits, The Lost Age's story crawl and then its staff
// credits, and the build's own page. A row for each pack follows them (mnExtrasMenuChoose).
#define EXTRAS_FIXED_ROWS 4
#define EXTRAS_SHOWN_ROWS 5
static const Uint8 *const CreditsMenuRows[] = { MsgGsMenuCreditsBook1, MsgGsMenuStoryBook2,
                                                MsgGsMenuCreditsBook2, MsgGsMenuExpanded };
// Code's two rows.
static const Uint8 *const CodeMenuRows[]    = { MsgGsMenuCodeShow, MsgGsMenuCodeEnter };

// A menu of two to four rows of text under the file list's glow, the cursor starting on one.
// Returns the row chosen, or -1 when cancelled.
static Sint32 mnBookMenuChooseRow(const Uint8 *const *rows, Sint32 count, Sint32 selected)
{
    WINDOW *window;
    Sint32  dirty = 1;
    Sint32  result, row;

    window = mnWindowCreate(2, 9 - count, 26, count * 2 + 1, WINDOW_FLAG_INSTANT);
    for (row = 0; row < count; row++)
        mnTextDrawMessage((Sint32)rows[row], (Sint32)window, 8, row * 16);
    sySynch(1);
    while (1)
    {
        if (dirty != 0)
        {
            dirty = 0;
            mnWindowSpriteRedrawSavedRect(window);
            for (row = 1; row < count; row++)
                mnWindowDrawDividerLine(window, 0, row * 2, 25, row * 2);
            mnFileListFillHighlight(window, 0, selected * 2, 24, 1);
        }
        sySynch(1);
        if (PerWork.repeat & KEY_UP)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            selected = selected == 0 ? count - 1 : selected - 1;
            dirty    = 1;
        }
        else if (PerWork.repeat & KEY_DOWN)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            selected = selected == count - 1 ? 0 : selected + 1;
            dirty    = 1;
        }
        else if (PerWork.push & KEY_B)
        {
            sySoundPlayStub(SE_MENU_CANCEL);
            result = -1;
            break;
        }
        else if (PerWork.push & KEY_A)
        {
            sySoundPlayStub(SE_MENU_CONFIRM);
            result = selected;
            break;
        }
    }
    mnWindowClose(window, 2);
    sySynch(1);
    return result;
}

// The expanded build's book menu. Asked of a new game it returns the book chosen (enum Book); for
// Battle (BOOK_MENU_FOR_BATTLE) whose arena, the cursor starting on the loaded file's book; for
// the File Screen's Credits (BOOK_MENU_FOR_CREDITS) BOOK_MENU_CREDITS plus the credits chosen
// (Book 1's, Book 2's, the expanded build's own). -1 when cancelled.
Sint32 mnBookMenuChoose(Sint32 mode)
{
    Sint32 row;

    mnFileListStartPulse();
    if (mode == BOOK_MENU_FOR_BATTLE)
    {
        row = mnBookMenuChooseRow(BookMenuRows, 2, MainRoutineStateWork.book == BOOK_1 ? 0 : 1);
        if (row != -1)
            row = row == 0 ? BOOK_1 : BOOK_2;
        mnFileListStopPulse();
        sySynch(1);
        return row;
    }
    if (mode == BOOK_MENU_FOR_CODE)
    {
        row = mnBookMenuChooseRow(CodeMenuRows, 2, 0);
    }
    else if (mode == BOOK_MENU_FOR_CREDITS)
    {
        mnFileListStopPulse();
        row = mnExtrasMenuChoose(0);
        if (row != -1)
            row += BOOK_MENU_CREDITS;
        return row;
    }
    else
    {
        row = mnBookMenuChooseRow(BookMenuRows, mode == BOOK_MENU_FOR_NEW_FILE ? 3 : 2, 0);
        if (row != -1)
            row = row == 0 ? BOOK_1 : row == 1 ? BOOK_2 : BOOK_MENU_FREE_ROAM;
    }
    mnFileListStopPulse();
    sySynch(1);
    return row;
}

// The packs: changes to the games that a file can have on. With none on, a file is the faithful
// game. A pack names the packs it needs and the packs it cannot be combined with, as bits by their
// places in this table; turning one on turns on every pack it needs and turns off every pack that
// cannot be combined with those. Once a file is started, a pack can be turned on only if it is
// GS_PACK_ADDABLE and off only if it is GS_PACK_REMOVABLE.
#define GS_PACK_REMOVABLE 1
#define GS_PACK_ADDABLE   2
// Not a row of the packs menu: the file is made with it or without (Free Roam, chosen in place of
// a book). The menu changes no such pack, nor anything that would turn one off.
#define GS_PACK_HIDDEN    4
#define GS_PACK_MAX       5 // rows the menu shows when it has no more packs than that
#define GS_PACK_SCROLL    4 // rows it shows, scrolling, when it has more

extern Uint8 MsgGsPacksSeeExtras[];

typedef struct GS_PACK
{
    const Uint8 *name; // plain text
    Uint16       needs;
    Uint16       conflicts;
    Uint8        flags;
} GS_PACK;

// Text is kept in arrays, which the compiler puts with the code: a string written in place goes to
// a section of its own that the ROM's layout has no place for, and shifts everything after it.
static const Uint8 PackPlaytestName[]  = "Playtest";
static const Uint8 PackSkipName[]      = "Book 1 Prologue Skip";
static const Uint8 PackBook2SkipName[] = "Book 2 Prologue Skip";
static const Uint8 PackWorldName[]     = "Book 2 Map in Book 1";
static const Uint8 PackQolName[]       = "Quality of Life";
static const Uint8 PackReloadedName[]  = "Golden Sun: Reloaded";
static const Uint8 PackStarName[]      = "Fallen & Risen Star";
static const Uint8 PackFreeRoamName[]  = "Free Roam";

// A pack's place in this table is its bit in a file (GS_PACK_PLAYTEST and the rest,
// system/definitions.h).
static const GS_PACK GsPacks[] = {
    // Every character carries a Playtest Relic from the start, or from joining, which takes each
    // stat to its limit while it is carried (gmPackPlaytestOutfit, game_units.c). Either book.
    { PackPlaytestName, 0, 0, GS_PACK_REMOVABLE | GS_PACK_ADDABLE },
    // A new Book 1 file starts as Isaac and Garet take their leave of Vale, at level 3, with no
    // chest of the prologue or Sol Sanctum opened (clear.c). It acts once, as the file starts, so
    // it is neither added nor removed afterwards.
    { PackSkipName, 0, GS_PACK_FREE_ROAM, 0 },
    // A new Book 2 file starts as Felix wakes on Idejima, run aground near Daila (clear.c). It acts
    // once too.
    { PackBook2SkipName, 0, GS_PACK_FREE_ROAM, 0 },
    // Book 1 is played on The Lost Age's World Map (book1/world.h). A trial: the land and the
    // places are there; what plays on the map has not all been gone through.
    { PackWorldName, 0, 0, GS_PACK_REMOVABLE | GS_PACK_ADDABLE },
    // Small conveniences the original games do not have (GS_PACK_QUALITY_OF_LIFE). So far: Book 1's
    // Vault is entered by its north gate when walked onto from the north (world_map.c).
    { PackQolName, 0, 0, GS_PACK_REMOVABLE | GS_PACK_ADDABLE },
    // Golden Sun Reloaded, Caledor's rebalance of both games, included with their permission
    // (GS_PACK_RELOADED; tools/gs-packs/reloaded.py). It changes what a file is from its first
    // battle, so it is chosen as the file starts and neither added nor removed afterwards.
    { PackReloadedName, 0, GS_PACK_STAR | GS_PACK_FREE_ROAM, 0 },
    // Golden Sun: Fallen Star and Risen Star, VanishMantle's two hacks, included with their
    // permission, as one pack: Fallen Star in Book 1 and Risen Star in Book 2 (GS_PACK_STAR).
    // Like Reloaded it is chosen as the file starts and stays; the two rework the same tables,
    // so a file has one or the other.
    { PackStarName, 0, GS_PACK_RELOADED | GS_PACK_FREE_ROAM, 0 },
    // Free Roam: a new file starts in Vale's plaza after the story, with all eight characters,
    // every Psynergy item and each place in its settled state (scPackFreeRoamStart, clear.c). It
    // is chosen where a new game asks its book, not in the packs menu (GS_PACK_HIDDEN), and
    // brings The Lost Age's World Map with it; it is not for the rebalance packs, which were made
    // for the story as it is, and makes the prologues' skips moot. It stays for the file. Its
    // row in Extras, with its notes, is kept.
    { PackFreeRoamName, GS_PACK_WORLD,
      GS_PACK_RELOADED | GS_PACK_STAR | GS_PACK_PROLOGUE_SKIP | GS_PACK_BOOK2_PROLOGUE_SKIP,
      GS_PACK_HIDDEN },
    { NULL, 0, 0, 0 } // the end
};

Sint32 mnPacksCount(void)
{
    Sint32 count = 0;

    while (GsPacks[count].name != NULL)
        count++;
    return count;
}

// How a scrolling list follows its cursor, for the Extras and Packs menus: while there are rows
// past the last one shown the cursor stops on the row before it, and likewise on the second row
// while there are rows before the first, so that a row still to come is always in sight and the
// list is seen to go on. At either end of the list the cursor reaches the edge row. `top` is the
// row shown first, `count` how many are shown, `total` how many there are.
#define LIST_FOLLOW_CURSOR(top, selected, count, total)                                            \
    {                                                                                              \
        if ((selected) < (top) + 1)                                                                \
            (top) = (selected) - 1;                                                                \
        if ((selected) > (top) + (count) - 2)                                                      \
            (top) = (selected) - ((count) - 2);                                                    \
        if ((top) > (total) - (count))                                                             \
            (top) = (total) - (count);                                                             \
        if ((top) < 0)                                                                             \
            (top) = 0;                                                                             \
    }

// Extras: the credits and story rows, then a row for each pack by its name, which shows that
// pack's notes (MsgGsPackNotes and on). Five rows are shown and the list scrolls as the cursor
// passes the first or last of them, going round from the last row to the first; the screen has
// letters for no more names at once (see the packs menu). The cursor starts on `selected`.
// Returns the row chosen, the packs' rows numbered on from EXTRAS_FIXED_ROWS, or -1 when
// cancelled.
#if GS_BIGSAVE
// The editor build's own rows (docs/bigsave-test.md), shown first; they are numbered after the
// packs' rows, so that the other rows keep their numbers.
#define EXTRAS_EDITOR_ROWS 3
static const Uint8 ExtrasEditorSave[]        = "Editor save: what it holds";
static const Uint8 ExtrasSpriteEditor[]      = "Sprite editor";
static const Uint8 ExtrasConsolidate[]       = "Consolidate saves into one";
static const Uint8 *const ExtrasEditorRows[] = { ExtrasEditorSave, ExtrasSpriteEditor, ExtrasConsolidate };
// The row of the list shown in place `shown`, and the place a row is shown in.
#define EXTRAS_ROW(shown, total)                                                                   \
    ((shown) < EXTRAS_EDITOR_ROWS ? (total) - EXTRAS_EDITOR_ROWS + (shown) : (shown) - EXTRAS_EDITOR_ROWS)
#define EXTRAS_SHOWN(row, total)                                                                   \
    ((row) >= (total) - EXTRAS_EDITOR_ROWS ? (row) - ((total) - EXTRAS_EDITOR_ROWS) : (row) + EXTRAS_EDITOR_ROWS)
#else
#define EXTRAS_EDITOR_ROWS       0
#define EXTRAS_ROW(shown, total) (shown)
#define EXTRAS_SHOWN(row, total) (row)
#endif

Sint32 mnExtrasMenuChoose(Sint32 selected)
{
    Sint32  total = EXTRAS_FIXED_ROWS + mnPacksCount() + EXTRAS_EDITOR_ROWS;
    Sint32  count = total > EXTRAS_SHOWN_ROWS ? EXTRAS_SHOWN_ROWS : total;
    Sint32  top   = 0;
    Sint32  drawn = -1; // the row at the top when the names were last drawn
    Sint32  moved = 1;
    Sint32  result, row;
    WINDOW *window;

    if (selected < 0 || selected >= total)
        selected = EXTRAS_ROW(0, total);
    // (From here to the end `selected` is the place shown.)
    selected = EXTRAS_SHOWN(selected, total);
    mnFileListStartPulse();
    window = mnWindowCreate(2, 9 - count, 26, count * 2 + 1, WINDOW_FLAG_INSTANT);
    sySynch(1);
    while (1)
    {
        LIST_FOLLOW_CURSOR(top, selected, count, total);
        // The names are drawn only when the rows have moved, as the packs menu's are.
        if (top != drawn)
        {
            drawn = top;
            mnWindowSpritePrepareForRedraw(window);
            for (row = 0; row < count; row++)
            {
                Sint32 listed = EXTRAS_ROW(top + row, total);

#if GS_BIGSAVE
                if (top + row < EXTRAS_EDITOR_ROWS)
                    mnTextDrawString((Uint8 *)ExtrasEditorRows[top + row], (Sint32)window, 8, row * 16);
                else
#endif
                if (listed < EXTRAS_FIXED_ROWS)
                    mnTextDrawMessage((Sint32)CreditsMenuRows[listed], (Sint32)window, 8, row * 16);
                else
                    mnTextDrawString((Uint8 *)GsPacks[listed - EXTRAS_FIXED_ROWS].name,
                                     (Sint32)window, 8, row * 16);
            }
            sySynch(1);
            moved = 1;
        }
        if (moved != 0)
        {
            moved = 0;
            mnWindowSpriteRedrawSavedRect(window);
            for (row = 1; row < count; row++)
                mnWindowDrawDividerLine(window, 0, row * 2, 25, row * 2);
            mnFileListFillHighlight(window, 0, (selected - top) * 2, 24, 1);
        }
        sySynch(1);
        if (PerWork.repeat & KEY_UP)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            selected = selected == 0 ? total - 1 : selected - 1;
            moved    = 1;
        }
        else if (PerWork.repeat & KEY_DOWN)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            selected = selected == total - 1 ? 0 : selected + 1;
            moved    = 1;
        }
        else if (PerWork.push & KEY_B)
        {
            sySoundPlayStub(SE_MENU_CANCEL);
            result = -1;
            break;
        }
        else if (PerWork.push & KEY_A)
        {
            sySoundPlayStub(SE_MENU_CONFIRM);
            result = EXTRAS_ROW(selected, total);
            break;
        }
    }
    mnWindowClose(window, 2);
    mnFileListStopPulse();
    sySynch(1);
    return result;
}

// Whether packs a and b cannot be on together: either names the other.
static Bool mnPacksConflict(Sint32 a, Sint32 b)
{
    return ((GsPacks[a].conflicts >> b) & 1) || ((GsPacks[b].conflicts >> a) & 1);
}

// The set `packs` with pack `pack` turned on or off and the rules applied, or -1 when a rule
// forbids it for a file already started.
static Sint32 mnPacksToggle(Sint32 packs, Sint32 pack, Sint32 started)
{
    Sint32 count = mnPacksCount();
    Sint32 next  = packs;
    Sint32 i, j;
    Bool   changed;

    if ((packs >> pack) & 1)
    {
        // Off, and with it every pack that needs one turned off.
        next &= ~(1 << pack);
        do
        {
            changed = FALSE;
            for (i = 0; i < count; i++)
            {
                if (((next >> i) & 1) && (GsPacks[i].needs & ~next))
                {
                    next    &= ~(1 << i);
                    changed  = TRUE;
                }
            }
        } while (changed);
    }
    else
    {
        // On, with every pack it needs; then off with whatever cannot be combined with those, and
        // with what needed the ones turned off.
        Sint32 on = 1 << pack;

        do
        {
            changed = FALSE;
            for (i = 0; i < count; i++)
            {
                if (((on >> i) & 1) && (GsPacks[i].needs & ~on))
                {
                    on      |= GsPacks[i].needs;
                    changed  = TRUE;
                }
            }
        } while (changed);
        next |= on;
        for (i = 0; i < count; i++)
        {
            if (!((on >> i) & 1))
                continue;
            for (j = 0; j < count; j++)
            {
                if (((next >> j) & 1) && !((on >> j) & 1) && mnPacksConflict(i, j))
                    next &= ~(1 << j);
            }
        }
        do
        {
            changed = FALSE;
            for (i = 0; i < count; i++)
            {
                if (((next >> i) & 1) && (GsPacks[i].needs & ~next))
                {
                    next    &= ~(1 << i);
                    changed  = TRUE;
                }
            }
        } while (changed);
        // A pack that was to come on and cannot stay on with what it needs: nothing changes.
        if (!((next >> pack) & 1))
            return -1;
    }
    // A pack that is not a row of the menu is neither turned on nor off by one that is.
    for (i = 0; i < count; i++)
    {
        if ((GsPacks[i].flags & GS_PACK_HIDDEN) && (((packs ^ next) >> i) & 1))
            return -1;
    }
    if (started)
    {
        for (i = 0; i < count; i++)
        {
            Sint32 was = (packs >> i) & 1;
            Sint32 is  = (next >> i) & 1;

            if (!was && is && !(GsPacks[i].flags & GS_PACK_ADDABLE))
                return -1;
            if (was && !is && !(GsPacks[i].flags & GS_PACK_REMOVABLE))
                return -1;
        }
    }
    return next;
}

// The packs menu: a row for each pack, yellow when it is on, red when it is off and cannot be
// combined with one that is on, white otherwise, and under them what can still be done with the
// pack the cursor is on. A turns that pack on or off by the rules; Start accepts and returns the
// set; B returns -1. With more packs than GS_PACK_MAX the rows scroll as the cursor passes the
// first or last shown (and from the last pack round to the first), so no more names are on the
// screen at once than it has letters for. A GS_PACK_HIDDEN pack has no row: the rows are the
// packs in `shown`. A pack that cannot be turned on beside a hidden one that is on shows red, as
// any other in conflict; one a hidden pack needs stays yellow and A refuses it.
#define PACKS_HINT_TICKS 180

Sint32 mnPacksMenuRun(Sint32 packs, Sint32 started)
{
    Sint32  all      = mnPacksCount();
    Sint32  total    = 0;
    Sint32  count;
    Sint32  selected = 0; // the row the cursor is on
    Sint32  top      = 0; // the first row shown
    Uint8   shown[16];    // each row's pack
    Sint32  dirty    = 1;
    Sint32  ticks     = 0;
    Sint32  hint      = 0;
    Sint32  moved     = 0;
    Sint32  notedMsg  = 0;
    Sint32  notedHint = -1;
    Sint32  notedPack = -1;
    Sint32  result;
    Sint32  row, other;
    WINDOW *window;
    WINDOW *note;

    for (row = 0; row < all; row++)
    {
        if (!(GsPacks[row].flags & GS_PACK_HIDDEN))
            shown[total++] = row;
    }
    count = total;
    // With all five rows shown, a sixth pack's name ran the screen out of letters (it holds about
    // 110 with the notes; a trial with seven cut a name short), so a longer list
    // shows four at a time. Any four names in a row should stay under about 66 letters together.
    if (count > GS_PACK_MAX)
        count = GS_PACK_SCROLL;
    mnFileListStartPulse();
    // The list, and under it two lines: whether the chosen pack can be changed later, and by
    // turns the keys and where each pack's changes are listed (Extras' Pack Notes). The File
    // Screen's windows draw their letters as sprites, and the screen has room for about 114 of
    // them with the five names shown: a third line, or longer ones, are cut short.
    window = mnWindowCreate(2, 1, 26, count * 2 + 1, WINDOW_FLAG_INSTANT);
    note   = mnWindowCreate(2, count * 2 + 3, 26, 5, WINDOW_FLAG_INSTANT);
    sySynch(1);
    while (1)
    {
        Sint32 msg;

        // The names are drawn only when a pack's colour may have changed (at the start, and after
        // a pack is turned on or off): drawing them again each time the cursor moved made the
        // letters shiver. The cursor is the file list's highlight bar, laid over the window as it
        // was last drawn.
        if (dirty != 0)
        {
            dirty = 0;
            mnWindowSpritePrepareForRedraw(window);
            for (row = 0; row < count; row++)
            {
                Sint32 color = TEXT_COLOR_WHITE;

                if ((packs >> shown[top + row]) & 1)
                    color = TEXT_COLOR_YELLOW;
                else
                {
                    for (other = 0; other < all; other++)
                    {
                        if (((packs >> other) & 1) && mnPacksConflict(shown[top + row], other))
                            color = TEXT_COLOR_RED;
                    }
                }
                mnTextSetColor(color);
                mnTextDrawString((Uint8 *)GsPacks[shown[top + row]].name, (Sint32)window, 12,
                                 row * 16);
            }
            mnTextSetColor(TEXT_COLOR_WHITE);
            sySynch(1);
            moved = 1;
        }
        if (moved != 0)
        {
            moved = 0;
            mnWindowSpriteRedrawSavedRect(window);
            mnFileListFillHighlight(window, 0, (selected - top) * 2, 24, 1);
        }
        // The note is drawn again only when its words change.
        switch (GsPacks[shown[selected]].flags & (GS_PACK_REMOVABLE | GS_PACK_ADDABLE))
        {
            case GS_PACK_REMOVABLE | GS_PACK_ADDABLE: msg = (Sint32)MsgGsPackBoth; break;
            case GS_PACK_REMOVABLE                  : msg = (Sint32)MsgGsPackRemovable; break;
            case GS_PACK_ADDABLE                    : msg = (Sint32)MsgGsPackAddable; break;
            default                                 : msg = (Sint32)MsgGsPackFixed; break;
        }
        // A Free Roam file's map and the packs it cannot have are settled with it.
        if ((packs & GS_PACK_FREE_ROAM) && mnPacksToggle(packs, shown[selected], started) == -1)
            msg = (Sint32)MsgGsPackFixed;
        if (msg != notedMsg || hint != notedHint || (hint != 0 && selected != notedPack))
        {
            notedMsg  = msg;
            notedHint = hint;
            notedPack = selected;
            mnWindowSpritePrepareForRedraw(note);
            if (hint == 0)
            {
                mnTextDrawMessage(msg, (Sint32)note, 0, 0);
                mnTextDrawMessage((Sint32)MsgGsPacksKeys, (Sint32)note, 0, 16);
            }
            else
            {
                // By turns the two lines say where the pack's notes are: Extras, under its name.
                mnTextDrawMessage((Sint32)MsgGsPacksSeeExtras, (Sint32)note, 0, 0);
                mnTextDrawString((Uint8 *)GsPacks[shown[selected]].name, (Sint32)note, 0, 16);
            }
        }
        sySynch(1);
        // The two lines change every PACKS_HINT_TICKS.
        if (++ticks >= PACKS_HINT_TICKS)
        {
            ticks = 0;
            hint ^= 1;
        }
        if (PerWork.repeat & KEY_UP)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            selected = selected == 0 ? total - 1 : selected - 1;
            moved    = 1;
        }
        else if (PerWork.repeat & KEY_DOWN)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            selected = selected == total - 1 ? 0 : selected + 1;
            moved    = 1;
        }
        // The rows follow the cursor, and are drawn again when they have moved.
        {
            Sint32 was = top;

            LIST_FOLLOW_CURSOR(top, selected, count, total);
            if (top != was)
                dirty = 1;
        }
        if (PerWork.push & KEY_A)
        {
            Sint32 next = mnPacksToggle(packs, shown[selected], started);

            if (next == -1)
                sySoundPlayStub(SE_MENU_CANCEL);
            else
            {
                sySoundPlayStub(SE_MENU_CONFIRM);
                packs = next;
                dirty = 1;
            }
        }
        else if (PerWork.push & KEY_START)
        {
            sySoundPlayStub(SE_MENU_CONFIRM);
            result = packs;
            break;
        }
        else if (PerWork.push & KEY_B)
        {
            sySoundPlayStub(SE_MENU_CANCEL);
            result = -1;
            break;
        }
    }
    mnWindowClose(note, 2);
    mnWindowClose(window, 2);
    mnFileListStopPulse();
    sySynch(1);
    return result;
}
#endif

#if GS_EXPANDED
// Shows a code: `count` characters, five rows of ten to a page, in two groups of five. A and Right
// turn the page, Left turns back, and B, or A on the last page, closes it.
void mnCodeViewRun(const Uint8 *text, Sint32 count)
{
    WINDOW *window;
    Sint32  pages = (count + 49) / 50;
    Sint32  page  = 0;
    Sint32  drawn = -1;

    window = mnWindowCreate(5, 3, 20, 12, WINDOW_FLAG_INSTANT);
    sySynch(1);
    for (;;)
    {
        if (drawn != page)
        {
            Uint8  line[16];
            Sint32 row, column, length, index;

            drawn = page;
            mnWindowSpritePrepareForRedraw(window);
            for (row = 0; row < 5; row++)
            {
                length = 0;
                for (column = 0; column < 10; column++)
                {
                    index = page * 50 + row * 10 + column;
                    if (column == 5)
                        line[length++] = ' ';
                    if (index < count)
                        line[length++] = text[index];
                }
                line[length] = 0;
                mnTextDrawString(line, (Sint32)window, 8, row * 16);
            }
            line[0] = '1' + page;
            line[1] = '/';
            line[2] = '0' + pages;
            line[3] = 0;
            mnTextDrawString(line, (Sint32)window, 116, 64);
        }
        sySynch(1);
        if (PerWork.push & KEY_B)
        {
            sySoundPlayStub(SE_MENU_CANCEL);
            break;
        }
        if (PerWork.push & (KEY_A | KEY_RIGHT))
        {
            if ((PerWork.push & KEY_A) && page == pages - 1)
            {
                sySoundPlayStub(SE_MENU_CONFIRM);
                break;
            }
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            page = (page + 1) % pages;
        }
        else if (PerWork.push & KEY_LEFT)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            page = (page + pages - 1) % pages;
        }
    }
    mnWindowClose(window, 2);
    sySynch(1);
}
#endif

// The file list: lists the three files with each one's leader and area (or why it cannot be chosen)
// and, for the file under the cursor, its summary, its party and its Djinn, in that file's window
// colours. Returns the file chosen for `purpose` (FILE_LIST_PURPOSE), or -1 when cancelled.
Sint32 mnFileListSelectFile(Sint32 selectedFile, Sint32 purpose)
{
    WINDOW        *fileList;
    BUP_WORKSPACE *save;
    WINDOW        *summaryWindow;
    WINDOW        *partyWindow;
    WINDOW        *djinnWindow;
    BUP_SUMMARY   *summary;
    void          *heading;
    Bool           summaryDirty;
    Uint32         buildStamp;
    void          *menuState;
    Sint32         result;
    Sint32         i;
    Sint32         y;

    menuState     = syHeapSlotAllocate(HEAP_SLOT_MENU, MENU_STATE_SIZE);
    save          = RamHeapSlots->bupState;
    summaryWindow = NULL;
    partyWindow   = NULL;
    djinnWindow   = NULL;
    summaryDirty  = TRUE;
    buildStamp    = gmBuildStampGetTimeStub();
    if (selectedFile < 0)
        selectedFile = 0;
    // Move the cursor on to the first file the purpose can take.
    if (purpose == FILE_LIST_CONTINUE)
    {
        FILE_LIST_SKIP_FILES(save->summary[selectedFile].sendFlag != 0);
    }
    else if (purpose == FILE_LIST_BATTLE)
    {
        // FILE_LIST_SKIP_FILES, written out because this loop alone wraps the cursor when it
        // reaches BUP_FILE_COUNT rather than when it passes the last file.
        for (i = 0; i < BUP_FILE_COUNT
                    && (save->summary[selectedFile].level == 0
                        || (!GS_ANY_FILE_BATTLES && save->summary[selectedFile].djinnCount == 0));
             i++)
        {
            selectedFile++;
            if (selectedFile == BUP_FILE_COUNT)
                selectedFile = 0;
        }
        if (i == BUP_FILE_COUNT)
        {
            result = SAVE_MENU_NO_FILE;
            goto done;
        }
    }
    else if (purpose == FILE_LIST_CLEARED)
    {
        FILE_LIST_SKIP_FILES(save->summary[selectedFile].sendFlag == 0);
    }
    else if (purpose == FILE_LIST_UPDATE)
    {
        FILE_LIST_SKIP_FILES(UPDATE_REFUSES_REUNITED && save->summary[selectedFile].reunited != 0);
    }
    else if (purpose != FILE_LIST_SAVE)
    {
        FILE_LIST_SKIP_FILES(FALSE);
    }

    DMA_FILL32(0, menuState, MENU_STATE_SIZE);
    mnFileListStartPulse();
    fileList = mnWindowCreate(1, 2, 28, 7, WINDOW_FLAG_INSTANT);
    for (i = 0, summary = save->summary; i < BUP_FILE_COUNT; i++, summary++)
    {
#if GS_BIGSAVE
        if (i >= FILE_LIST_FILES)
        {
            if (i == 1)
                mnTextDrawString((Uint8 *)FileListOneFile, (Sint32)fileList, 10, i * 16);
        }
        else
#endif
        if (save->summary[i].level == 0)
        {
            mnTextDrawMessage((Sint32)MsgSaveNoData, (Sint32)fileList, 10, i * 16);
        }
        else if (save->summary[i].buildStamp < buildStamp)
        {
            mnTextDrawMessage((Sint32)MsgSaveContinue, (Sint32)fileList, 10, i * 16);
        }
        else if (save->summary[i].playTime != save->summary[i].secondPartPlayTime)
        {
            mnTextDrawMessage((Sint32)MsgSaveCorrupted, (Sint32)fileList, 10, i * 16);
        }
        else if (purpose == FILE_LIST_CLEARED && save->summary[i].sendFlag == 0)
        {
            mnTextDrawMessage((Sint32)MsgSaveNotCleared, (Sint32)fileList, 10, i * 16);
        }
        else if (purpose == FILE_LIST_UPDATE && UPDATE_REFUSES_REUNITED
                 && save->summary[i].reunited != 0)
        {
            mnTextDrawMessage((Sint32)MsgSavePostReunion, (Sint32)fileList, 10, i * 16);
        }
        else
        {
            y = i * 16;
            mnTextDrawString(summary->name, (Sint32)fileList, FILE_LIST_LEADER_X, y);
#if GS_EXPANDED
            // A file's area is named as its own book names it, whatever book is loaded: a
            // message is found by the loaded book (mnMessageFind), which would give a Book 2
            // file The Broken Seal's name of the same number while a Book 1 file is played, so
            // the book is the file's while its row draws.
            {
                Sint32 loaded = MainRoutineStateWork.book;

                MainRoutineStateWork.book = BUP_SUMMARY_BOOK(summary);
                mnTextDrawMessage(save->summary[i].area + (Sint32)MsgDebugAreaName,
                                  (Sint32)fileList,
                                  FILE_LIST_AREA_X,
                                  y);
                MainRoutineStateWork.book = loaded;
            }
#else
            mnTextDrawMessage(save->summary[i].area + (Sint32)MsgDebugAreaName,
                              (Sint32)fileList,
                              FILE_LIST_AREA_X,
                              y);
#endif
#if GS_EXPANDED
            // The file's book, between the leader's name and the area.
            mnTextDrawString((Uint8 *)((BUP_SUMMARY_PACKS(summary) & GS_PACK_FREE_ROAM)
                                           ? FileListFreeRoamBadge
                                       : BUP_SUMMARY_BOOK(summary) == BOOK_1 ? FileListBook1Badge
                                                                             : FileListBook2Badge),
                             (Sint32)fileList,
                             FILE_LIST_BOOK_X,
                             y);
#endif
        }
    }
    heading = mnTitleCreate(purpose, (WINDOW *)fileList, 72, -24);
    mnDjinnFiguresInitTopRowStub();
    for (i = 0, y = 144; i < 4; i++, y += 24)
        mnDjinnFiguresSetSlotPosStub(i, y, 128);
    mnDjinnFiguresSetShownStub(0);
    sySynch(1);

    while (1)
    {
        if (summaryDirty != 0)
        {
            summaryDirty = FALSE;
            if (save->summary[selectedFile].level != 0)
            {
                mnWindowColorApply(save->summary[selectedFile].windowHue,
                                   save->summary[selectedFile].windowBrightness);
                if (summaryWindow == NULL)
                    summaryWindow = mnWindowCreate(1, 10, 14, 9, WINDOW_FLAG_INSTANT);
                mnFileListDrawSummary(summaryWindow, &save->summary[selectedFile]);
                sySynch(1);
                if (partyWindow == NULL)
                    partyWindow = mnWindowCreate(16, 10, 13, 3, WINDOW_FLAG_INSTANT);
                mnFileListHidePartySprites();
                mnFileListShowPartySprites(
                    (WINDOW *)partyWindow, 0, 0, &save->summary[selectedFile]);
                sySynch(1);
                if (save->summary[selectedFile].djinn[0] + save->summary[selectedFile].djinn[1]
                        + save->summary[selectedFile].djinn[2]
                        + save->summary[selectedFile].djinn[3]
                    != 0)
                {
                    if (djinnWindow == NULL)
                        djinnWindow = mnWindowCreate(16, 14, 13, 5, WINDOW_FLAG_INSTANT);
                    mnFileListDrawDjinnCounts((WINDOW *)djinnWindow, &save->summary[selectedFile]);
                    mnDjinnFiguresSetShownStub(1);
                }
                else
                {
                    mnDjinnFiguresSetShownStub(0);
                    mnWindowClose(djinnWindow, 2);
                    djinnWindow = NULL;
                }
            }
            else
            {
                mnWindowColorApply(MainRoutineStateWork.windowHue,
                                   MainRoutineStateWork.windowBrightness);
                mnDjinnFiguresSetShownStub(0);
                mnFileListHidePartySprites();
                mnWindowClose(djinnWindow, 2);
                mnWindowClose(partyWindow, 2);
                mnWindowClose(summaryWindow, 2);
                djinnWindow   = NULL;
                partyWindow   = NULL;
                summaryWindow = NULL;
            }
            mnWindowSpriteRedrawSavedRect(fileList);
            mnWindowDrawDividerLine(fileList, 0, 2, 27, 2);
            mnWindowDrawDividerLine(fileList, 0, 4, 27, 4);
            mnFileListFillHighlight(fileList, 0, selectedFile * 2, 26, 1);
        }
        mnTitleBob(heading);
        sySynch(1);
        if (PerWork.repeat & KEY_UP)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            summaryDirty = TRUE;
            do
            {
                selectedFile = (selectedFile + FILE_LIST_FILES - 1) % FILE_LIST_FILES;
                if (purpose == FILE_LIST_SAVE)
                    break;
            } while (save->summary[selectedFile].level == 0
                     || (purpose == FILE_LIST_CONTINUE && save->summary[selectedFile].sendFlag != 0)
                     || (purpose == FILE_LIST_BATTLE && !GS_ANY_FILE_BATTLES
                         && save->summary[selectedFile].djinnCount == 0)
                     || (purpose == FILE_LIST_CLEARED && save->summary[selectedFile].sendFlag == 0)
                     || (purpose == FILE_LIST_UPDATE && UPDATE_REFUSES_REUNITED
                         && save->summary[selectedFile].reunited != 0));
        }
        else if (PerWork.repeat & KEY_DOWN)
        {
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
            summaryDirty = TRUE;
            do
            {
                selectedFile = (selectedFile + FILE_LIST_FILES + 1) % FILE_LIST_FILES;
                if (purpose == FILE_LIST_SAVE)
                    break;
            } while (save->summary[selectedFile].level == 0
                     || (purpose == FILE_LIST_CONTINUE && save->summary[selectedFile].sendFlag != 0)
                     || (purpose == FILE_LIST_BATTLE && !GS_ANY_FILE_BATTLES
                         && save->summary[selectedFile].djinnCount == 0)
                     || (purpose == FILE_LIST_CLEARED && save->summary[selectedFile].sendFlag == 0)
                     || (purpose == FILE_LIST_UPDATE && UPDATE_REFUSES_REUNITED
                         && save->summary[selectedFile].reunited != 0));
        }
        else if (PerWork.push & KEY_B)
        {
            sySoundPlayStub(SE_MENU_CANCEL);
            result = -1;
            break;
        }
        else if (PerWork.push & KEY_A)
        {
            sySoundPlayStub(SE_MENU_CONFIRM);
            result = selectedFile;
            break;
        }
    }
    mnDjinnFiguresReleaseTopRowStub();
    mnFileListHidePartySprites();
    mnWindowClose(djinnWindow, 2);
    mnWindowClose(partyWindow, 2);
    mnWindowClose(summaryWindow, 2);
    mnWindowClose(fileList, 2);
    mnFileListStopPulse();
    syHeapSlotRelease(HEAP_SLOT_MENU);
    mnWindowColorApply(MainRoutineStateWork.windowHue, MainRoutineStateWork.windowBrightness);
    sySynch(1);
done:
    return result;
}

#undef SAVING_X
#undef ERASING_X
#undef COPYING_X
#undef DMA_STOP
#undef ERASE_CONFIRM_X
#undef SUMMARY_LEVEL_X
#undef SUMMARY_COINS_X
#undef FILE_LIST_LEADER_X
#undef FILE_LIST_AREA_X
#undef SAVE_MENU_NO_FILE
#undef FILE_LIST_BOOK_X
#undef FILE_LIST_SKIP_FILES
#undef FILE_LIST_HIGHLIGHT_TILE
#undef BUP_CHECKSUM_WORDS
#undef FILE_LIST_GLOW_RED
#undef FILE_LIST_GLOW_GREEN
#undef FILE_LIST_GLOW_BLUE
