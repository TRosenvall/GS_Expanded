// gmUnitGet (moved here from TBS's game_units.c, keeping its gm prefix for TBS/TLA parity) and the
// game flags: bits, bytes and nibbles. Part of system.c.

#include "game/game_flags.h"

// Returns the unit of unitId: ISAAC to PIERS the characters, the ENEMY_BATTLE_SIZE from
// FIRST_ENEMY_UNIT the enemies of the current battle; NULL for anything else.
UNIT *gmUnitGet(Uint32 unitId)
{
    UNIT *states;
    UNIT *unit;

    if (unitId <= PIERS)
    {
        states = CharacterUnits;
        unit   = &states[unitId];
        return unit;
    }
    if (unitId - FIRST_ENEMY_UNIT < ENEMY_BATTLE_SIZE
        && (states = RamHeapSlots->enemyUnits) != NULL)
    {
        unit = &states[unitId - FIRST_ENEMY_UNIT];
        return unit;
    }
    return NULL;
}

// The game flags: 4096 bits in GameFlagBytes. A flag number's low three bits pick the bit and the
// next nine the byte; byte and nibble flags use the same numbering. Bits above the twelfth are
// dropped (GAME_FLAG_BYTE), so a number past 4095 wraps onto a flag below it rather than reaching
// other memory.

#if GS_EXPANDED
// A Free Roam file holds both books' flags in the one array. The two games use the same numbers
// for different things from 0x800 up, for the places visited and for the shops' rows, and The Lost
// Age uses none of 0xaa6 to 0xdff, 0xe07 to 0xe40 or 0xe79 to 0xeff (surveyed 6 December 2026,
// docs/ideas/free-roam-book2-base.md). While such a file is in Book 1, each of Book 1's flags of
// those kinds is kept so many numbers along, in that room: its story at 0xc00, its treasure at
// 0xac0, its places visited at 0xe80 and its shops' rows at 0xe07. The rest (the party, the Djinn,
// the system's, the temporaries, the enemies met) are the same flags in both books.
// The functions below are The Lost Age's, kept as they are under other names; the ones the game
// calls follow them and give each its flag's number for the book.
static Sint32 syGameFlagOfBook(Sint32 flag)
{
    if ((MainRoutineStateWork.packs[0] & GS_PACK_FREE_ROAM) && MainRoutineStateWork.book == BOOK_1)
    {
        Uint32 number = (Uint32)flag & 0xfff;

        if (number >= 0x800 && number <= 0x9ff)
            return number + 0x400;
        if (number >= 0xec0)
            return number - 0x400;
        if (number >= 0x180 && number <= 0x1ff)
            return number + 0xd00;
        if (number >= 0x400 && number <= 0x439)
            return number + 0xa07;
    }
    return flag;
}
#    define syGameFlagGet syGameFlagGetAsNumbered
#    define syGameFlagSet syGameFlagSetAsNumbered
#    define syGameFlagClear syGameFlagClearAsNumbered
#    define syGameFlagToggle syGameFlagToggleAsNumbered
#    define syGameFlagGetByte syGameFlagGetByteAsNumbered
#    define syGameFlagSetByte syGameFlagSetByteAsNumbered
#    define syGameFlagIncrementByte syGameFlagIncrementByteAsNumbered
#    define syGameFlagDecrementByte syGameFlagDecrementByteAsNumbered
#    define syGameFlagGetNibble syGameFlagGetNibbleAsNumbered
#    define syGameFlagSetNibble syGameFlagSetNibbleAsNumbered
#endif

// Returns 1 when `flags` is set and 0 when it is clear.
Sint32 syGameFlagGet(Sint32 flag)
{
    Sint32 bit = flag & 7;

    flag       = GAME_FLAG_BYTE(flag);
    return (GameFlagBytes[flag] >> bit) & 1;
}

// Sets `flags` and returns its byte number.
Sint32 syGameFlagSet(Sint32 flag)
{
    Sint32 bit         = GAME_FLAG_BIT(flag);
    Uint8 *flagsBytes  = GameFlagBytes;
    flag               = GAME_FLAG_BYTE(flag);

    flagsBytes[flag]  |= bit;
    return flag;
}

// Clears `flags`.
void syGameFlagClear(Sint32 flag)
{
    Sint32 bit         = GAME_FLAG_BIT(flag);
    Uint8 *flagsBytes  = GameFlagBytes;
    flag               = GAME_FLAG_BYTE(flag);

    flagsBytes[flag]  &= ~bit;
}

// Unused: flips `flags` and returns its new value.
Uint32 syGameFlagToggle(Sint32 flag)
{
    Sint32 bit         = GAME_FLAG_BIT(flag);
    Uint8 *flagsBytes  = GameFlagBytes;
    flag               = GAME_FLAG_BYTE(flag);

    flagsBytes[flag]  ^= bit;
    if (flagsBytes[flag] & bit)
        return 1;
    return 0;
}

// Returns the whole byte `flags` is in, a counter kept among the flags.
Sint32 syGameFlagGetByte(Sint32 flag)
{
    flag = GAME_FLAG_BYTE(flag);
    return GameFlagBytes[flag];
}

// Sets the whole byte `flags` is in.
Uint32 syGameFlagSetByte(Uint32 flag, Uint8 value)
{
    flag                = GAME_FLAG_BYTE(flag);
    GameFlagBytes[flag] = value;
    return flag;
}

// The most a counter byte among the flags holds.
#define GAME_FLAG_BYTE_MAX 255

// Unused: adds 1 to the byte `flags` is in, stopping at GAME_FLAG_BYTE_MAX, and returns it.
Uint8 syGameFlagIncrementByte(Sint32 flag)
{
    Uint8 *flagsBytes = GameFlagBytes;
    flag              = GAME_FLAG_BYTE(flag);

    if (flagsBytes[flag] < GAME_FLAG_BYTE_MAX)
        flagsBytes[flag]++;
    return flagsBytes[flag];
}

// Unused: takes 1 from the byte `flags` is in, stopping at 0, and returns it.
Uint8 syGameFlagDecrementByte(Sint32 flag)
{
    Uint8 *flagsBytes = GameFlagBytes;
    flag              = GAME_FLAG_BYTE(flag);

    if (flagsBytes[flag] != 0)
        flagsBytes[flag]--;
    return flagsBytes[flag];
}

// The bits of a nibble flag, low or high in its byte by its number's bit 2.
#define GAME_FLAG_NIBBLE_MASK 0xf

// Unused: returns the four bits a flag is in, 0 to 15.
Sint32 syGameFlagGetNibble(Uint32 flag)
{
    Sint32 shift = flag & 4;
    Sint32 mask  = GAME_FLAG_NIBBLE_MASK << shift;
    flag         = GAME_FLAG_BYTE(flag);

    return (GameFlagBytes[flag] & mask) >> shift;
}

// Unused: sets the four bits `flags` is in.
void syGameFlagSetNibble(Sint32 flag, Sint32 value)
{
    Sint32 nibble     = GAME_FLAG_NIBBLE_MASK;
    Sint32 shift      = flag & 4;
    Sint32 mask       = nibble << shift;
    Uint8 *flagsBytes = GameFlagBytes;
    flag              = GAME_FLAG_BYTE(flag);

    flagsBytes[flag]  = (flagsBytes[flag] & ~mask) | ((value & nibble) << shift);
}

#undef GAME_FLAG_BYTE_MAX
#undef GAME_FLAG_NIBBLE_MASK

#if GS_EXPANDED
#    undef syGameFlagGet
#    undef syGameFlagSet
#    undef syGameFlagClear
#    undef syGameFlagToggle
#    undef syGameFlagGetByte
#    undef syGameFlagSetByte
#    undef syGameFlagIncrementByte
#    undef syGameFlagDecrementByte
#    undef syGameFlagGetNibble
#    undef syGameFlagSetNibble
Sint32 syGameFlagGet(Sint32 flag)
{
    return syGameFlagGetAsNumbered(syGameFlagOfBook(flag));
}
Sint32 syGameFlagSet(Sint32 flag)
{
    return syGameFlagSetAsNumbered(syGameFlagOfBook(flag));
}
void syGameFlagClear(Sint32 flag)
{
    syGameFlagClearAsNumbered(syGameFlagOfBook(flag));
}
Uint32 syGameFlagToggle(Sint32 flag)
{
    return syGameFlagToggleAsNumbered(syGameFlagOfBook(flag));
}
Sint32 syGameFlagGetByte(Sint32 flag)
{
    return syGameFlagGetByteAsNumbered(syGameFlagOfBook(flag));
}
Uint32 syGameFlagSetByte(Uint32 flag, Uint8 value)
{
    return syGameFlagSetByteAsNumbered(syGameFlagOfBook(flag), value);
}
Uint8 syGameFlagIncrementByte(Sint32 flag)
{
    return syGameFlagIncrementByteAsNumbered(syGameFlagOfBook(flag));
}
Uint8 syGameFlagDecrementByte(Sint32 flag)
{
    return syGameFlagDecrementByteAsNumbered(syGameFlagOfBook(flag));
}
Sint32 syGameFlagGetNibble(Uint32 flag)
{
    return syGameFlagGetNibbleAsNumbered(syGameFlagOfBook(flag));
}
void syGameFlagSetNibble(Sint32 flag, Sint32 value)
{
    syGameFlagSetNibbleAsNumbered(syGameFlagOfBook(flag), value);
}
#endif

#if GS_EXPANDED
#include "scene_ids.h"
#include "book1/scene_ids.h"
#include "book1/free_roam.h"
#include "book1/map_edits.h"

// Book 1's rows of the scene table (field/scenes.s); the engines' and filler rows among them, 507
// to 511, are no scenes.
#define BOOK1_SCENE_ROW_FIRST 325
#define BOOK1_SCENE_ROW_LAST  529
// The entrances of Book 1's World Map for the visit to Crossbone Isle (book1/world.h,
// BOOK1_AT_CROSSBONE), which keeps Book 1's own World Map scene.
#define BOOK1_CROSSBONE_ENTRANCE_FIRST 74
#define BOOK1_CROSSBONE_ENTRANCE_LAST  77

// A Free Roam file is a file of both books: as each scene loads, the file's book becomes that
// scene's, so that everything asked of "the book" while it runs (its maps, flags, enemies, shops)
// is asked of the right one. A battle or a minigame keeps the book of the scene it began in, and
// the title and the File Screen leave it as it is. Never worked out from the next scene's number
// at any other time: that number changes while the old scene is still running.
// Book 1's scenes leave for Book 1's World Map by its entrances; in such a file that is The Lost
// Age's World Map, which takes the same entrance FREE_ROAM_ENTRANCE_FIRST further on
// (games/tla/src/scene/world_map.c).
// It stands here, away from its caller (gmMainRoutineRun), since the game's own bank of code has
// little room.
void syFreeRoamFollowScene(void)
{
    MAIN_ROUTINE_STATE *state = &MainRoutineStateWork;
    Sint32              next  = state->next;

    if (!(state->packs[0] & GS_PACK_FREE_ROAM))
        return;
    // A battle met on Book 1's land of The Lost Age's World Map is Book 1's
    // (fdEncounterRollWorldMap): its enemies, formations and rewards are read by the book.
    if (next == ENGINE_BATTLE && (state->entrance & FREE_ROAM_BOOK1_BATTLE))
    {
        state->entrance &= ~FREE_ROAM_BOOK1_BATTLE;
        state->book      = BOOK_1;
    }
    if ((next >= ENGINE_SUPER_LUCKY_DICE && next <= ENGINE_BATTLE) || next == SCENE_TITLE
        || next == SCENE_CLEAR || next == SCENE_LOCAL_MAP_EDITOR)
        return;
    if (next == SCENE_B1_WORLD_MAP
        && (Uint32)(state->entrance - BOOK1_CROSSBONE_ENTRANCE_FIRST)
               > BOOK1_CROSSBONE_ENTRANCE_LAST - BOOK1_CROSSBONE_ENTRANCE_FIRST)
    {
        next             = SCENE_WORLD_MAP;
        state->next      = next;
        state->entrance += FREE_ROAM_ENTRANCE_FIRST;
    }
    state->book = next >= BOOK1_SCENE_ROW_FIRST && next <= BOOK1_SCENE_ROW_LAST ? BOOK_1 : BOOK_2;
}
#endif
