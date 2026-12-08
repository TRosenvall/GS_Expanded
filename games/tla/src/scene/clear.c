// The File Screen overlay (SceneIdClear), the first thing the player sees after the title: the
// title logo, the file menu (new game, continue, copy, erase, the Battle Arena and Update) and what
// a new game asks. A new game may bring The Broken Seal's data over, by password or link cable
// (scClearEnterPassword, scClearReceiveByLink), applied to Isaac's party
// (scClearApplyImportedData), and two secret button codes on the screen (scClearCheckButtonCodes)
// name more of the party.

// The password screen declares mnPointingHandLoadIntoSlot and mnNameCaretLoadIntoSlot itself,
// below, so window.h leaves them out.
#define OWN_mnPointingHandLoadIntoSlot
#define OWN_mnNameCaretLoadIntoSlot

#include "game/game.h"
#include "menu/menu.h"
#include "field/script_inline.h"
#include "field/field_engine_script.h"
#include "scene/scene.h"
#include "scene/title.h"
#include "window/screens.h"
#include "window/window.h"
#include "edition.h"
#include "field/call.h"
#include "macros.h"
#include "item_ids.h"
#include "field/field_engine.h"
#include "window/text_font.h"
#include "shop/shop.h"
#if GS_EXPANDED
#include "book1/scene_ids.h"
#include "sdk/bigsave.h"
#if GS_BIGSAVE
#include "book1/map_edits.h" // the Extras lines on the editor build's store
#endif
#if GS_EXPANDED
// What Reloaded changes as a Book 2 file begins, once the file's packs are known (the defaults
// below are set before they are): 500 coins where the game gives 200, and Piers knowing Frost
// where he knows Douse. Read from its gmMainRoutineStateInitDefaults (docs/reloaded/tla-code.md,
// section 9). Called for a new game, the hand-off from Book 1 and a Debug file.
// It stands here, with its three callers, since the game's own bank of code has no room for it.
static void gmReloadedBook2Begin(void)
{
    UNIT  *piers;
    Sint32 index;

    // Risen Star changes two of the same: Jenna knows Move, and Piers does not know Douse.
    if (GS_BOOK2_STAR)
    {
        gmUnitLearnPsynergy(JENNA, ABILITY_MOVE);
        piers = gmUnitGet(PIERS);
        for (index = 0; index < PSYNERGY_SLOTS - 1; index++)
        {
            if ((piers->psynergy[index].encodedAction & PSYNERGY_ABILITY_MASK) == ABILITY_DOUSE)
                piers->psynergy[index].encodedAction = 0;
        }
        return;
    }
    if (!GS_BOOK2_RELOADED)
        return;
    if (MainRoutineStateWork.coins == 200)
        MainRoutineStateWork.coins = 500;
    piers = gmUnitGet(PIERS);
    for (index = 0; index < PSYNERGY_SLOTS - 1; index++)
    {
        if ((piers->psynergy[index].encodedAction & PSYNERGY_ABILITY_MASK) == ABILITY_DOUSE)
            piers->psynergy[index].encodedAction = ABILITY_FROST;
    }
}
#endif
#endif

#if GS_EXPANDED
#include "b1_flags.h"
// A Free Roam file keeps Book 1's flags by book (syGameFlagOfBook, system_flags.c), and has this
// flag set to say so: one of the numbers neither book uses.
#define FLAG_FREE_ROAM_FLAGS_BY_BOOK 0xaa6
#include "book1/free_roam.h"
#include "book1/world.h" // where the pack's ship lies moored

// A flag of Book 1's as the loaded file keeps it. A Free Roam file's book is that of the scene it
// was saved in (book1/free_roam.h), and its Book 1 flags are found by a Book 1 scene's numbers.
static Sint32 scBook1FlagGet(Sint32 flag)
{
    Uint8  book = MainRoutineStateWork.book;
    Sint32 set;

    if (GS_FREE_ROAM)
        MainRoutineStateWork.book = BOOK_1;
    set                       = syGameFlagGet(flag);
    MainRoutineStateWork.book = book;
    return set;
}

// The Lost Age's flags a Free Roam file has from the start, by The Lost Age's own numbers (set
// while the file's book may be Book 1, when the flag functions would move them): the ship sails
// (FLAG_SHIP_CAN_SAIL: its actor is placed where it was left, A beside it boards it, and the
// Lemurian Ship's place on the map no longer leads to its deck), it has its wings
// (FLAG_SHIP_FLIES: Hover lifts it), and its first flight is behind it (FLAG_SHIP_TOOK_OFF:
// without it, sailing over the water off Atteka Inlet with the wings plays that scene, which
// hides the party and brings Kraden on deck).
static void scFreeRoamSetShipFlags(void)
{
    GS_FLAG_SET_AS_NUMBERED(FLAG_SHIP_CAN_SAIL);
    GS_FLAG_SET_AS_NUMBERED(FLAG_SHIP_FLIES);
    GS_FLAG_SET_AS_NUMBERED(FLAG_SHIP_TOOK_OFF);
    GS_FLAG_SET_AS_NUMBERED(FLAG_FREE_ROAM_BOTH_BOOKS);
}

// A Free Roam file of an earlier playtest, brought up to date as it is loaded, each step once.
// Playtests 142 to 145 have Book 1's flags at Book 1's own numbers: they are moved to where the
// file keeps them now. Playtests 142 to 146 are Book 1 files with a World Map of Book 1's own
// scene: the ship gets The Lost Age's flags, and where it lies is moved to The Lost Age's map,
// where the same land is FREE_ROAM_WORLD_SHIFT further east and south. A file saved on that World
// Map cannot keep its place there (what it kept of the scene's actors is of Book 1's scene, not
// The Lost Age's): the party arrives ashore by the entrance it last came onto the map by, and the
// ship is back where it was boarded. Returns whether that is so.
static Bool scFreeRoamMoveFlags(void)
{
    Bool placeLost = FALSE;

    static const Uint16 ranges[4][3] = {
        { 0x800, 0x9ff, 0xc00 }, { 0xec0, 0xfff, 0xac0 }, { 0x180, 0x1ff, 0xe80 }, { 0x400, 0x439, 0xe07 }
    };
    Uint32 range, from, to;

    if (!GS_FREE_ROAM)
        return FALSE;
    if (!syGameFlagGet(FLAG_FREE_ROAM_FLAGS_BY_BOOK))
    {
        for (range = 0; range < 4; range++)
        {
            for (from = ranges[range][0], to = ranges[range][2]; from <= ranges[range][1];
                 from++, to++)
            {
                if (GameFlagBytes[from >> 3] & (1 << (from & 7)))
                {
                    GameFlagBytes[from >> 3] &= ~(1 << (from & 7));
                    GameFlagBytes[to >> 3]   |= 1 << (to & 7);
                }
            }
        }
        syGameFlagSet(FLAG_FREE_ROAM_FLAGS_BY_BOOK);
    }
    if (!syGameFlagGet(FLAG_FREE_ROAM_BOTH_BOOKS))
    {
        scFreeRoamSetShipFlags();
        if (MainRoutineStateWork.shipX != 0)
        {
            MainRoutineStateWork.shipX += toFIXED(FREE_ROAM_WORLD_SHIFT);
            MainRoutineStateWork.shipZ += toFIXED(FREE_ROAM_WORLD_SHIFT);
        }
        if (MainRoutineStateWork.next == SCENE_B1_WORLD_MAP && !BOOK1_AT_CROSSBONE)
        {
            placeLost                          = TRUE;
            MainRoutineStateWork.ownerOverride = 0;
            MainRoutineStateWork.movementMode  = LEADER_MOVEMENT_WORLD_MAP;
            syGameFlagClear(FLAG_SAILING);
        }
        // The party's classes and stats were worked out by The Broken Seal's tables, and are The
        // Lost Age's now (GS_FILE_IS_BOOK1): worked out again.
        for (from = ISAAC; from <= PIERS; from++)
        {
            gmUnitUpdateClass(from);
            gmUnitCalculate(from);
        }
    }
    return placeLost;
}

// A Free Roam file has all seventy-two Djinn (the user, 6 December 2026: "We want to start with
// all 72 djinn in the player inventory"): each element's eighteen go nine and nine to its two
// Adepts, set, and are marked as found, so that none waits in the field. Once a file; an earlier
// playtest's file gets them as it is loaded, whatever Djinn it had found being kept where they are.
#define FLAG_FREE_ROAM_ALL_DJINN 0xaa8
static void scFreeRoamGiveDjinn(void)
{
    // By element (Venus, Mercury, Mars, Jupiter): its two Adepts.
    static const Uint8 adepts[4][2] = {
        { ISAAC, FELIX }, { MIA, PIERS }, { GARET, JENNA }, { IVAN, SHEBA }
    };
    Sint32 element, djinni;

    if (syGameFlagGet(FLAG_FREE_ROAM_ALL_DJINN))
        return;
    for (element = 0; element < 4; element++)
    {
        // The eighteen, not the element's two spare numbers after them.
        for (djinni = 0; djinni < DJINNI_SPARE_FIRST; djinni++)
        {
            Sint32 flag = FLAG_DJINNI(element * DJINN_PER_ELEMENT + djinni);

            if (syGameFlagGet(flag))
                continue;
            if (gmDjinnGive(adepts[element][djinni & 1], element, djinni) < 0)
                gmDjinnGive(adepts[element][(djinni & 1) ^ 1], element, djinni);
            syGameFlagSet(flag);
        }
    }
    gmDjinnSetAllForParty();
    for (element = ISAAC; element <= PIERS; element++)
    {
        gmUnitUpdateClass(element);
        gmUnitCalculate(element);
        gmUnitGet(element)->hp = gmUnitGet(element)->hpMax;
        gmUnitGet(element)->pp = gmUnitGet(element)->ppMax;
    }
    syGameFlagSet(FLAG_FREE_ROAM_ALL_DJINN);
}

// Until playtest 160 the pack gave each element's two spare numbers too ("Earth18", "Earth19"),
// so each Adept held ten of an element and the status page's one digit read 0. They are taken
// back from a file that has them.
static void scFreeRoamTakeSpareDjinn(void)
{
    Sint32 unitId, element, djinni;

    for (unitId = ISAAC; unitId <= PIERS; unitId++)
    {
        UNIT *unit    = gmUnitGet(unitId);
        Bool  changed = FALSE;

        for (element = 0; element < 4; element++)
        {
            for (djinni = DJINNI_SPARE_FIRST; djinni < DJINN_PER_ELEMENT; djinni++)
            {
                if ((unit->djinnHeld[element] & (1 << djinni)) == 0)
                    continue;
                unit->djinnHeld[element] &= ~(1 << djinni);
                unit->djinnHeldCounts[element]--;
                if ((unit->djinnSet[element] & (1 << djinni)) != 0)
                {
                    unit->djinnSet[element] &= ~(1 << djinni);
                    unit->djinnSetCounts[element]--;
                }
                syGameFlagClear(FLAG_DJINNI(element * DJINN_PER_ELEMENT + djinni));
                changed = TRUE;
            }
        }
        if (changed)
        {
            gmUnitUpdateClass(unitId);
            gmUnitCalculate(unitId);
        }
    }
}

// The Playtest pack turned off on a started file: its relics are taken from all eight characters,
// the Hermes' Water it gave Isaac in Book 1 is taken back, and everyone's stats are worked out
// again without it. Of the water only ever one is taken, and only if the party holds a bottle more
// (full or empty) than the story has given: one once Imil's chest is opened, none before. A full one
// goes first before Imil's is found, an empty one after, so that water the player has drawn stays.
// It stands here, with its caller, since the game's own bank of code has little room.
static void gmPackPlaytestTakeBack(void)
{
    Sint32 unitId, slot, bottles = 0;
    Sint32 found[2][2];   // the first Hermes' Water and the first Empty Bottle: whose, and where
    Sint32 story, kind;

    found[0][0] = found[1][0] = -1;
    for (unitId = ISAAC; unitId <= PIERS; unitId++)
    {
        UNIT *unit = gmUnitGet(unitId);

        for (slot = INVENTORY_SLOTS - 1; slot >= 0; slot--)
        {
            Sint32 item = unit->inventory[slot] & INVENTORY_ITEM_ID_MASK;

            if (item == ITEM_GS_PLAYTEST_RING)
            {
                unit->inventory[slot] = 0;
                continue;
            }
            if (item != ITEM_HERMES_WATER && item != ITEM_EMPTY_BOTTLE)
                continue;
            kind = item == ITEM_EMPTY_BOTTLE;
            bottles += 1 + ((unit->inventory[slot] & INVENTORY_QUANTITY_MASK) >> INVENTORY_QUANTITY_SHIFT);
            found[kind][0] = unitId;
            found[kind][1] = slot;
        }
    }
    // A Free Roam file has it too: Isaac's party is Book 1's (gmPackPlaytestGiveItems).
    if (GS_FILE_IS_BOOK1 || GS_FREE_ROAM)
    {
        story = scBook1FlagGet(FLAG_IMIL_EMPTY_BOTTLE) ? 1 : 0;
        kind  = story;
        if (found[kind][0] == -1)
            kind ^= 1;
        if (bottles > story && found[kind][0] != -1)
        {
            UNIT *unit = gmUnitGet(found[kind][0]);

            if (unit->inventory[found[kind][1]] & INVENTORY_QUANTITY_MASK)
                unit->inventory[found[kind][1]] -= INVENTORY_QUANTITY_STEP;
            else
                unit->inventory[found[kind][1]] = 0;
        }
    }
    for (unitId = ISAAC; unitId <= PIERS; unitId++)
    {
        UNIT  *unit = gmUnitGet(unitId);
        Sint32 to   = 0;

        // Close the gaps the items left.
        for (slot = 0; slot < INVENTORY_SLOTS; slot++)
        {
            if (unit->inventory[slot] != 0)
                unit->inventory[to++] = unit->inventory[slot];
        }
        while (to < INVENTORY_SLOTS)
            unit->inventory[to++] = 0;
        gmUnitCalculateStub(unitId);
    }
}
#endif

// The two secret button codes, each ended by 0, and for each whether it is unlocked, how many of
// its keys have been pressed in order, and whether a key is still held.
extern Uint16      ClearButtonCode[];
extern Uint16      ClearExtraButtonCode[];
extern Sint16      ClearCodeUnlocked;
extern Sint16      ClearExtraCodeUnlocked;
extern Sint16      ClearCodeProgress;
extern Sint16      ClearExtraCodeProgress;
extern Sint16      ClearCodeHeld;
extern Sint16      ClearExtraCodeHeld;

// The step of the logo's fade in (scClearFadeInBlend).
extern Uint16      ClearBlendTick[];

Sint32             scClearReceiveByLink(void);
Sint32             scClearEnterPassword(void);
#if GS_EXPANDED
// The expanded build's Code, in Update's place: a file's Golden Sun password is kept in its save
// when its data arrives (Book 1 finished, or a password entered) and shown on request.
Sint32        scClearPackPasswordData(Sint32 unused, Sint32 mode, Uint8 *out);
static void   scCodeStore(const Uint8 *data, Sint32 level);
static Sint32 scCodeStored(Uint8 *data);
static void   scCodeShow(Uint8 *data, Sint32 level);
// Room for the largest password's 175 bytes (PASSWORD_GOLD_BYTES), checksum included.
#define PASSWORD_GOLD_BYTES_FOR_CODE 180
// The entered password's bytes, decoded; defined with the password screen below.
extern Uint8  ClearDecodedPassword[];
// The level of the password scClearEnterPassword last took (enum PASSWORD_LEVEL).
Sint32        ClearEnteredPasswordLevel BSS_DATA;
#endif
void               scClearApplyImportedData(Sint32 level, Uint8 *in);
// Decodes length symbols of an entered password (src) into dest, undoing The Broken Seal's
// scFileScreenEncodePassword: each symbol less its place, the checksum symbols skipped, six bits a
// symbol, then every byte but the last XORed with the last. Returns the bytes written.
Sint32             scClearDecodePassword(Uint8 *src, Sint32 length, Uint8 *dest);

// The password screen's tables: the caret's bob, the rows of symbols as drawn, the symbol each key
// of the grid enters, a row at a time, 99 on a key with none, and the story flags a password brings
// in.
extern Sint8       ClearCursorBob[];
extern Uint8       ClearFirstPasswordRow[];
extern Uint8       ClearSecondPasswordRow[];
extern Uint8       ClearThirdPasswordRow[];
extern const Uint8 ClearPasswordGrid[];
extern Uint16      ClearImportedFlags[];

struct WINDOW;

const SCENE_ENTRANCE *scGetEntrances(void)
{
    return SceneEntrances;
}

const SCENE_REGION *scGetExitRegions(void)
{
    return 0;
}

const Uint32 *scGetExits(void)
{
    return SceneExits;
}

const ACTOR_PLACE *scGetActorPlacements(void)
{
    return ActorPlacements;
}

const CUE *scGetCues(void)
{
    return SceneCues;
}

// Loads the title logo onto BG2 as scTitleLoadBackground (title.c) does, and stops the leader's
// motion.
void scClearLoadBackground(void)
{
    Uint8     *resource;
    Sint32     resourceId;
    Uint16    *tilemap;
    Uint32     x;
    Uint32     y;
    Uint16     tile;
    BG_SCROLL *scroll;
    Sint32     blankTile;

    resourceId = RESOURCE_LOGO_ON_BLACK;
    syScreenFadeToBlack(0);
    REG_BG2CNT        = LOGO_BGCNT;
    BgScrollWork[2].y = 0;
    blankTile         = LOGO_BLANK_TILE;
    resource          = syResourceGetTableEntry(resourceId);
    syDMAXCopy(resource, (void *)BG_PLTT, DMA_COPY_WORDS(LOGO_PALETTE_COLORS / 2), REG_DMA3);
    resource += LOGO_PALETTE_COLORS * 2;
    scFieldDecompressTaggedLZ(resource, RamMapMetatileBuffer);
    // A screen's worth of 8-bit tiles.
    syDMAXCopy((void *)RamMapMetatileBuffer,
               LOGO_TILES,
               DMA_COPY_WORDS(DISPLAY_WIDTH * DISPLAY_HEIGHT / 4),
               REG_DMA3);

    tilemap = LOGO_MAP;
    tile    = LOGO_FIRST_TILE;
    for (y = 0; y < DISPLAY_TILE_HEIGHT; y++)
    {
        for (x = 0; x < DISPLAY_TILE_WIDTH; x++)
            *tilemap++ = tile++;
        *tilemap++ = blankTile;
        *tilemap++ = blankTile;
    }
    scroll = BgScrollWork;
    for (y = 0; y <= 3; y++)
    {
        scroll->y = 0;
        scroll->x = 0;
        scroll++;
    }
    syDMAXCopy(BgScrollWork, REG_BG0HOFS, DMA_COPY_WORDS(4), REG_DMA3);
    ((MAP_STATE *)RamHeapSlots->mapGrid)->dispcnt               = DISPCNT_BG2_ON | DISPCNT_OBJ_ON;
    fdActorGet(MainRoutineStateWork.leaderActorId)->motionFlags = 0;
}

// The event that fades BG0 and the sprites in over the logo, a step of the blend every second tick.
void scClearFadeInBlend(void)
{
    Sint32 frame;
    Uint32 level;

    frame             = ClearBlendTick[0] + 1;
    ClearBlendTick[0] = frame;
    level             = (Uint16)frame >> 1;
    IO_WRITE_QUEUE_PUSH((Uint32)&REG_BLDCNT,
                        BLDCNT_TGT1_BG0 | BLDCNT_TGT1_OBJ | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1
                            | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD,
                        IO_WRITE_HALFWORD);
    IO_WRITE_QUEUE_PUSH((Uint32)&REG_BLDALPHA,
                        (BLEND_WEIGHT_MAX - (Uint16)level) << 8 | (Uint16)level,
                        IO_WRITE_HALFWORD);
    if (level >= BLEND_WEIGHT_MAX)
        scFieldCloseEvent(scClearFadeInBlend);
}

// Follows the two secret button codes: each held key that matches the next key of a code advances
// it, a wrong key starts it again, and finishing a code unlocks it with a sound.
void scClearCheckButtonCodes(void)
{
    if (ClearCodeUnlocked == 0)
    {
        if (ClearCodeHeld != 0)
        {
            if (PerWork.data == 0)
                ClearCodeHeld = 0;
        }
        else if (PerWork.data != 0)
        {
            if (PerWork.data == ClearButtonCode[ClearCodeProgress])
            {
                ClearCodeProgress++;
                ClearCodeHeld = 1;
                if (ClearButtonCode[ClearCodeProgress] == 0)
                {
                    ClearCodeUnlocked = 1;
                    fdScriptPlaySound(SE_CHIME);
                }
            }
            else
            {
                ClearCodeProgress = 0;
            }
        }
    }
    if (ClearExtraCodeUnlocked == 0)
    {
        if (ClearExtraCodeHeld != 0)
        {
            if (PerWork.data == 0)
                ClearExtraCodeHeld = 0;
        }
        else if (PerWork.data != 0)
        {
            if (PerWork.data == ClearExtraButtonCode[ClearExtraCodeProgress])
            {
                ClearExtraCodeProgress++;
                ClearExtraCodeHeld = 1;
                if (ClearExtraButtonCode[ClearExtraCodeProgress] == 0)
                {
                    ClearExtraCodeUnlocked = 1;
                    fdScriptPlaySound(SE_CHIME);
                }
            }
            else
            {
                ClearExtraCodeProgress = 0;
            }
        }
    }
}

// Whether a save cannot be sent back to its Sanctum: it was made where Retreat is blocked, outside
// a town and off the world map. Holding L and Start as a file loads, or recovering a corrupted one,
// restarts the party at the Sanctum unless this returns -1.
Sint32 scClearIsRetreatBlocked(void)
{
    MAIN_ROUTINE_STATE *party;

    if (fdScriptGetFlag(FLAG_RETREAT_BLOCKED) == 0)
        return 0;
    party = &MainRoutineStateWork;

    if (party->sceneType == SCENE_TYPE_TOWN)
        return 0;
    if (party->next == SCENE_WORLD_MAP)
        return 0;
    return -1;
}

#include "text/msg_ids.h"

// The play time the save kept in the scene's own state, which an intact save's matches.
#define SAVED_PLAY_TIME           (*(Uint32 *)SceneLocalState)

// The game's state as a file holds it, from BupBuffer (system/definitions.h's save image): a save
// part's three sectors.
#define BUP_IMAGE_BYTES           (BUP_SECTORS_PER_PART * BUP_SECTOR_SIZE)
// Where the data a password or link screen brings in waits for gmDataTransferApply, as a save
// image: after the state set aside at the start of the map metatile buffer, free on this screen.
#define TRANSFERRED_SAVE          (RamMapMetatileBuffer + BUP_IMAGE_BYTES)
// A save image from the game flags to the units' end: the flags, the main routine's state and the
// party's units.
#define BUP_IMAGE_STATE_BYTES     (BUP_IMAGE_UNITS + sizeof(CharacterUnits) - BUP_IMAGE_GAME_FLAGS)

// The width of the answers "Yeah!" and "Wait a sec" to "Play on EASY level?" and the two questions
// after it, as each language's words need.
#define YEAH_WIDTH                BY_LANGUAGE(6, 8, 8, 10, 8, 8)

// The password and link screens read The Broken Seal's data into the game's state: KEEP_SAVE_IMAGE
// sets the state aside in the map metatile buffer first, and RESTORE_SAVE_IMAGE copies what the
// screen left to TRANSFERRED_SAVE and puts the state back.
#define COPY_SAVE_IMAGE(to, from) syWordsCopy(to, from, BUP_IMAGE_BYTES)
#define KEEP_SAVE_IMAGE()                                                                          \
    Uint8 *image = BupBuffer;                                                                      \
    COPY_SAVE_IMAGE(RamMapMetatileBuffer, image)
#define RESTORE_SAVE_IMAGE()                                                                       \
    {                                                                                              \
        COPY_SAVE_IMAGE(TRANSFERRED_SAVE, image);                                                  \
        COPY_SAVE_IMAGE(image, RamMapMetatileBuffer);                                              \
    }

// The Battle Arena lobby's entrance from the file menu.
#define LOBBY_FROM_FILE_MENU 1

// Goes back to the saved scene and entrance.
#define RETURN_TO_SAVED(party)                                                                     \
    {                                                                                              \
        (party)->next     = (party)->restartScene;                                                 \
        (party)->entrance = (party)->restartEntrance;                                              \
        fdWorldMapSetReturnLeavingScene((party)->next, (party)->entrance);                         \
        fdScriptClearFlag(FLAG_KEEP_PARTY_POSITION);                                               \
    }

#if GS_EXPANDED
// Debug's preset parties (docs/ideas/small-changes.md). A member's weapon, armour, shield or
// glove, and headgear, as he or she starts the test file.
typedef struct DEBUG_KIT
{
    Uint8  unit;
    Uint16 items[4];
} DEBUG_KIT;

// Book 1's: The Broken Seal's four at the end of their journey.
static const DEBUG_KIT DebugBook1Kits[] = {
    { ISAAC, { ITEM_GAIA_BLADE, ITEM_ASURAS_ARMOR, ITEM_EARTH_SHIELD, ITEM_WARRIORS_HELM } },
    { GARET, { ITEM_KIKUICHIMONJI, ITEM_DRAGON_SCALES, ITEM_DRAGON_SHIELD, ITEM_KNIGHTS_HELM } },
    { IVAN, { ITEM_SWIFT_SWORD, ITEM_FEATHERED_ROBE, ITEM_GUARDIAN_ARMLET, ITEM_LUCKY_CAP } },
    { MIA, { ITEM_ZODIAC_WAND, ITEM_ORACLES_ROBE, ITEM_SPIRIT_ARMLET, ITEM_MYTHRIL_CIRCLET } },
};

// Book 2's: all eight.
static const DEBUG_KIT DebugBook2Kits[] = {
    { FELIX, { ITEM_SOL_BLADE, ITEM_VALKYRIE_MAIL, ITEM_COSMOS_SHIELD, ITEM_MYTHRIL_HELM } },
    { JENNA, { ITEM_TISIPHONE_EDGE, ITEM_MYSTERIOUS_ROBE, ITEM_AERIAL_GLOVES, ITEM_ALASTORS_HOOD } },
    { SHEBA, { ITEM_LACHESIS_RULE, ITEM_IRIS_ROBE, ITEM_BIG_BANG_GLOVES, ITEM_PSYCHIC_CIRCLET } },
    { PIERS, { ITEM_EXCALIBUR, ITEM_XYLION_ARMOR, ITEM_MIRRORED_SHIELD, ITEM_MYTHRIL_HELM } },
    { ISAAC, { ITEM_MASAMUNE, ITEM_ASURAS_ARMOR, ITEM_AEGIS_SHIELD, ITEM_WARRIORS_HELM } },
    { GARET, { ITEM_EXCALIBUR, ITEM_DRAGON_SCALES, ITEM_DRAGON_SHIELD, ITEM_KNIGHTS_HELM } },
    { IVAN, { ITEM_TISIPHONE_EDGE, ITEM_WILD_COAT, ITEM_RIOT_GLOVES, ITEM_LUCKY_CAP } },
    { MIA, { ITEM_ATROPOS_ROD, ITEM_ARDAGH_ROBE, ITEM_AERIAL_GLOVES, ITEM_MYTHRIL_CIRCLET } },
};

// Raises each of the kits' members to `level`, hands out and puts on the kit, gives the party
// `djinnPerElement` Djinn of each element, set, and works out everyone's class and numbers.
static void scDebugOutfit(const DEBUG_KIT *kit, Sint32 count, Sint32 level, Sint32 djinnPerElement)
{
    Sint32 i;
    Sint32 item;
    Sint32 element;
    Sint32 djinni;

    for (i = 0; i < count; i++)
    {
        gmPartyAddMember(kit[i].unit);
        gmUnitLevelUpToStub(kit[i].unit, level);
        for (item = 0; item < 4; item++)
        {
            Sint32 slot = gmInventoryAddItemStub(kit[i].unit, kit[i].items[item]);

            if (slot >= 0)
                gmInventoryEquip(kit[i].unit, slot);
        }
    }
    for (djinni = 0; djinni < djinnPerElement; djinni++)
    {
        for (element = 0; element < 4; element++)
            gmDjinnGiveToParty(element, djinni);
    }
    gmDjinnSetAllForParty();
    for (i = 0; i < count; i++)
    {
        gmUnitUpdateClass(kit[i].unit);
        gmUnitCalculate(kit[i].unit);
        gmUnitGet(kit[i].unit)->hp = gmUnitGet(kit[i].unit)->hpMax;
        gmUnitGet(kit[i].unit)->pp = gmUnitGet(kit[i].unit)->ppMax;
    }
    gmPartyAdjustCoinsStub(100000);
}

// Book 1's test party: Isaac, Garet, Ivan and Mia, grown, at level 30 with The Broken Seal's 28
// Djinn and its last equipment.
static void scDebugMakeBook1Party(void)
{
    gmBook1EndChildhood();
    syGameFlagClear(FLAG_KEEP_MUSIC_ONCE);
    scDebugOutfit(DebugBook1Kits, ARRAY_COUNT(DebugBook1Kits), 30, 7);
}

// Book 2's test party: all eight at level 54 with the 72 Djinn and late equipment, the two
// parties together.
static void scDebugMakeBook2Party(void)
{
    syGameFlagSet(FLAG_REUNION);
    scDebugOutfit(DebugBook2Kits, ARRAY_COUNT(DebugBook2Kits), 54, 18);
}
#endif

#if GS_EXPANDED
// Vale Plaza's entrance for the farewell (The Broken Seal's VALE_PLAZA_FROM_SANCTUM).
#define B1_VALE_PLAZA_FROM_SANCTUM 12
// The level Isaac and Garet leave Vale at with the prologue skipped.
#define PROLOGUE_SKIP_LEVEL        3

static const Uint16 PrologueSkipFlags[] = {
#include "../book1/prologue_flags.inc"
};

// The prologue skipped: a new Book 1 file as it stands when Isaac and Garet take their leave of
// Vale. The two are grown and together, at PROLOGUE_SKIP_LEVEL, with what the end of the childhood
// gives them (Short Swords, Move and Retreat, the coins) and the Mars Star; every story flag of
// the stormy night, the day at Kraden's and Sol Sanctum is set, and no flag of a chest or a find,
// so everything there is still to be taken.
static void scPackSkipPrologue(void)
{
    Uint32 i;

    gmBook1EndChildhood();
    syGameFlagClear(FLAG_KEEP_MUSIC_ONCE);
    gmPartyAddMember(GARET);
    gmUnitLevelUpToStub(ISAAC, PROLOGUE_SKIP_LEVEL);
    gmUnitLevelUpToStub(GARET, PROLOGUE_SKIP_LEVEL);
    for (i = 0; i < ARRAY_COUNT(PrologueSkipFlags); i++)
        syGameFlagSet(PrologueSkipFlags[i]);
    gmInventoryAddItemStub(ISAAC, ITEM_MARS_STAR);
    for (i = ISAAC; i <= GARET; i++)
    {
        gmUnitUpdateClass(i);
        gmUnitCalculate(i);
        gmUnitGet(i)->hp = gmUnitGet(i)->hpMax;
        gmUnitGet(i)->pp = gmUnitGet(i)->ppMax;
    }
}
#endif

#if GS_EXPANDED
// The Free Roam pack (docs/ideas/small-changes.md, "Free roam"): a new Book 1 file that starts in
// Vale's plaza with the story over.
// The level all eight start at (the user's choice, 60; it was 30 until playtest 159).
#define FREE_ROAM_LEVEL 60
// Where in the plaza the party stands: on the grass south of the Psynergy Stone's pond.
#define FREE_ROAM_X     216
#define FREE_ROAM_Z     790

// The story flags of a finished Book 1, each place in its settled state after its own story
// (tools/gs-packs/free_roam_flags.tsv has the reason for each flag, set or left).
static const Uint16 FreeRoamFlags[] = {
#include "../book1/free_roam_flags.inc"
};

// The story flags of a finished Book 2, by The Lost Age's own numbers: each of its places in its
// settled state after its own story, every gate, guard and door the story opens opened
// (tools/gs-packs/free_roam_book2_flags.tsv has the reason for each flag, set or left).
#define FLAG_FREE_ROAM_BOOK2_FINISHED 0xaa9
static const Uint16 FreeRoamBook2Flags[] = {
#include "../book1/free_roam_book2_flags.inc"
    FLAG_FREE_ROAM_BOOK2_FINISHED
};

// Sets them, once a file (FLAG_FREE_ROAM_BOOK2_FINISHED marks a file that has had them): at the
// pack's start, and as a file of an earlier playtest is loaded. By their numbers as written, since
// the file's book may be Book 1 here, when the flag functions would take them for Book 1's.
static void scFreeRoamSetBook2Flags(void)
{
    Uint32 i;

    // The list as it changed after a file may have had it: Mars Lighthouse's beacon is lit, which
    // ends Prox's storm (prox.c keeps the rest of what the flag did away from a Free Roam file).
    GS_FLAG_SET_AS_NUMBERED(FLAG_MARS_BEACON_LIT);
    GS_FLAG_SET_AS_NUMBERED(FLAG_MARS_BEACON_BURNING);
    if (GS_FLAG_GET_AS_NUMBERED(FLAG_FREE_ROAM_BOOK2_FINISHED))
        return;
    for (i = 0; i < ARRAY_COUNT(FreeRoamBook2Flags); i++)
        GS_FLAG_SET_AS_NUMBERED(FreeRoamBook2Flags[i]);
    // The two parties are one: the flag alone (after-reunion music, the save's mark), not
    // gmPartyAddIsaacsParty, which would add members and share the Djinn out again.
    GS_FLAG_SET_AS_NUMBERED(FLAG_REUNION);
    // What the four tablets teach, whose flags the list sets so that their scenes do not play.
    gmUnitLearnPsynergy(SHEBA, ABILITY_REVEAL);
    gmUnitLearnPsynergy(FELIX, ABILITY_SAND);
    gmUnitLearnPsynergy(PIERS, ABILITY_PARCH);
    gmUnitLearnPsynergy(JENNA, ABILITY_BLAZE);
    // Book 1's list as it changed with this one: Sol Sanctum's door is no longer
    // locked (FLAG_VALE_RETURNED_FROM_MT_ALEPH, 0x879, left clear). A new file never had it.
    GameFlagBytes[FREE_ROAM_BOOK1_STORY_FLAG(0x879) >> 3] &= ~(1 << (FREE_ROAM_BOOK1_STORY_FLAG(0x879) & 7));
}

// A Free Roam file knows every summons the stone tablets teach, and no tablet stands anywhere
// (fdFreeRoamTakeFinds). The tablet's flag, which is its summons' number, only marks the tablet as
// read; what makes a summons known and listed is its bit of the party's summon mask
// (gmSummonLearn, as a tablet's cue calls it). Until playtest 162 only the flags were set, and the
// party knew none of the thirteen: a file of then learns them as it is loaded.
static void scFreeRoamTeachSummons(void)
{
    Sint32 summon;

    for (summon = SUMMON_ZAGAN; summon <= SUMMON_IRIS; summon++)
    {
        GS_FLAG_SET_AS_NUMBERED(FLAG_SUMMON_TABLET(summon));
        gmSummonLearn(summon);
    }
}

// A Free Roam file with no restart point (a new one, which starts in Vale's plaza by no entrance,
// or one saved before it had any) takes Vale's Sanctum: without one a defeat led to scene 0, the
// title. After that the places entered set it (fdSetRestartPoint).
static void scFreeRoamSetRestartPoint(void)
{
    extern char SceneIdB1Sanctum;

    if (MainRoutineStateWork.restartScene != 0)
        return;
    MainRoutineStateWork.restartScene    = (Sint32)&SceneIdB1Sanctum;
    MainRoutineStateWork.restartEntrance = FREE_ROAM_RESTART_ENTRANCE;
}

// Every item of both games that gives Psynergy while equipped (the item table's ITEM_TYPE_PSYNERGY
// rows), in the table's order. They are handed round the eight in turn.
static const Uint16 FreeRoamPsynergyItems[] = {
    ITEM_LASH_PEBBLE,  ITEM_POUND_CUBE,  ITEM_ORB_OF_FORCE, ITEM_DOUSE_DROP,   ITEM_FROST_JEWEL,
    ITEM_LIFTING_GEM,  ITEM_HALT_GEM,    ITEM_CLOAK_BALL,   ITEM_CARRY_STONE,  ITEM_CATCH_BEADS,
    ITEM_TREMOR_BIT,   ITEM_SCOOP_GEM,   ITEM_CYCLONE_CHIP, ITEM_BURST_BROOCH, ITEM_GRINDSTONE,
    ITEM_HOVER_JADE,   ITEM_TELEPORT_LAPIS,
};

// All eight are grown and together at FREE_ROAM_LEVEL with what they start with; every item that
// gives Psynergy while equipped is handed round, equipped; the flags above are set; all the Djinn
// are given (scFreeRoamGiveDjinn). No chest or find is given: those are still where they were.
static void scPackFreeRoamStart(void)
{
    Uint32 i;
    Sint32 item, holder = 0;

    gmBook1EndChildhood();
    syGameFlagClear(FLAG_KEEP_MUSIC_ONCE);
    for (i = ISAAC; i <= PIERS; i++)
    {
        gmPartyAddMember(i);
        gmUnitLevelUpToStub(i, FREE_ROAM_LEVEL);
    }
    for (i = 0; i < ARRAY_COUNT(FreeRoamFlags); i++)
        syGameFlagSet(FreeRoamFlags[i]);
    syGameFlagSet(FLAG_FREE_ROAM_FLAGS_BY_BOOK);
    // What the story teaches on the way and the flags above pass over: Hama's lesson, Reveal.
    gmUnitLearnPsynergy(IVAN, ABILITY_REVEAL);
    for (item = 0; item < (Sint32)ARRAY_COUNT(FreeRoamPsynergyItems); item++)
    {
        Sint32 slot = gmInventoryAddItemStub(ISAAC + holder, FreeRoamPsynergyItems[item]);

        if (slot >= 0)
            gmInventoryEquip(ISAAC + holder, slot);
        holder = (holder + 1) % 8;
    }
    for (i = ISAAC; i <= PIERS; i++)
    {
        gmUnitUpdateClass(i);
        gmUnitCalculate(i);
        gmUnitGet(i)->hp = gmUnitGet(i)->hpMax;
        gmUnitGet(i)->pp = gmUnitGet(i)->ppMax;
    }
    scFreeRoamGiveDjinn();
    scFreeRoamSetBook2Flags();
    scFreeRoamSetRestartPoint(), scFreeRoamTeachSummons();
    // The party's place is given, so the plaza's arrival scripts do not play (as for a test's
    // start, below).
    MainRoutineStateWork.x     = toFIXED(FREE_ROAM_X);
    MainRoutineStateWork.y     = 0;
    MainRoutineStateWork.z     = toFIXED(FREE_ROAM_Z);
    MainRoutineStateWork.layer = 0;
    fdScriptSetFlag(FLAG_KEEP_PARTY_POSITION);
    // A kept place resumes the music kept as the Pause menu last opened (gmMainRoutineRun); a new
    // file's is 0, silence, which the plaza had until its first door. None is kept: the plaza's own.
    MainRoutineStateWork.returnMusic = -1;
    // The ship is The Lost Age's own, on The Lost Age's World Map: it sails and flies from the
    // start, and lies moored west of Vale.
    scFreeRoamSetShipFlags();
    MainRoutineStateWork.shipX      = toFIXED(FREE_ROAM_SHIP_X + FREE_ROAM_WORLD_SHIFT);
    MainRoutineStateWork.shipZ      = toFIXED(FREE_ROAM_SHIP_Z + FREE_ROAM_WORLD_SHIFT);
    MainRoutineStateWork.shipFacing = FREE_ROAM_SHIP_FACING;
    MainRoutineStateWork.hazardLimit  = 16; // HAZARD_LIMIT_DEFAULT
    MainRoutineStateWork.hazardMode   = HAZARD_COUNT_ON_METATILES;
    MainRoutineStateWork.hazardDamage = 1;
    MainRoutineStateWork.haltedActor  = -1;
    MainRoutineStateWork.cloaked      = 0;
}
#endif

#if GS_BIGSAVE
// The editor build's rows of Extras (docs/bigsave-test.md). Their text is plain, in English only.
const char *ScEditorLines[MAP_STORE_LINES + 1];

// A box of lines over the screen, until A; with `ask`, until A or B. Returns 1 for A.
static Sint32 scEditorAsk(const char *const *lines, Sint32 count, Sint32 ask)
{
    void  *window = mnWindowCreate(0, 2, 30, count * 2 + 3, WINDOW_FLAG_INSTANT);
    Sint32 i;

    for (i = 0; i < count; i++)
        mnTextDrawStringInWindow((Uint8 *)lines[i], (Sint32)window, 0, i * 16);
    mnTextDrawStringInWindow((Uint8 *)(ask ? "A: go on     B: cancel" : "Press A"), (Sint32)window, 0, count * 16);
    // (A moment before a button counts, so that the press that opened the box is not it.)
    sySynch(20);
    do
        sySynch(1);
    while (!(PerWork.push & KEY_A) && !(ask && (PerWork.push & KEY_B)));
    i = (PerWork.push & KEY_A) != 0;
    mnWindowClose(window, 1);
    sySynch(1);
    return i;
}

static void scEditorBox(const char *const *lines, Sint32 count)
{
    scEditorAsk(lines, count, 0);
}

// A menu of rows over the screen. Returns the row chosen, or -1 for B.
static Sint32 scEditorMenu(const char *const *rows, Sint32 count)
{
    void  *window   = mnWindowCreate(1, 4, 28, count * 2 + 1, WINDOW_FLAG_INSTANT);
    Sint32 selected = 0;
    Sint32 dirty    = 1;
    Sint32 row;

    sySynch(1);
    for (;;)
    {
        if (dirty)
        {
            dirty = 0;
            mnWindowSpriteRedrawSavedRect(window);
            for (row = 0; row < count; row++)
            {
                mnTextDrawStringInWindow((Uint8 *)rows[row], (Sint32)window, 14, row * 16);
                if (row == selected)
                    mnTextDrawStringInWindow((Uint8 *)">", (Sint32)window, 2, row * 16);
            }
        }
        sySynch(1);
        if (PerWork.repeat & KEY_UP)
        {
            selected = selected == 0 ? count - 1 : selected - 1;
            dirty    = 1;
        }
        else if (PerWork.repeat & KEY_DOWN)
        {
            selected = selected == count - 1 ? 0 : selected + 1;
            dirty    = 1;
        }
        else if (PerWork.push & KEY_B)
        {
            selected = -1;
            break;
        }
        else if (PerWork.push & KEY_A)
            break;
    }
    mnWindowClose(window, 1);
    sySynch(1);
    return selected;
}

// (A line of a box holds 28 letters.)
static const char *const ScConsolidateWarning[] = {
    "CONSOLIDATE SAVES INTO ONE",
    "This DELETES saved files.",
    "One file can be kept; every",
    "other file is gone for good.",
    "Then the game has one save",
    "file and more editor room.",
};
static const char *const ScConsolidateKeep[] = { "Keep One File", "Keep None: Delete All", "Cancel" };
static const char *const ScConsolidateSure[] = { "No: Change Nothing", "Yes: Delete, Consolidate" };
static const char *const ScConsolidateDone[] = { "Done: one save file now.", "Extras, Editor Save: room." };
static const char *const ScConsolidateDoneNone[] = { "Done: every file is deleted.", "The game has room for one." };
static const char *const ScConsolidateChoose[] = { "Next: pick the file to KEEP.", "The list is the game's own,", "headed Copy; none is copied." };
static const char *const ScConsolidateNone[] = { "Nothing changed: no editor", "save, or file unreadable." };
static const char *const ScConsolidateFail[] = { "A write failed part way.", "Not consolidated: look at", "the files, then try again." };
static const char *const ScConsolidateIs[]   = { "Already consolidated:", "the game has one save file." };

// Extras, "Consolidate saves into one": the warning, which file to keep, a second question, then
// syBupConsolidate.
static void scConsolidate(void)
{
    extern Sint32 scBupConsolidate(Sint32 keep);
    extern Sint32 scBupIsConsolidated(void);
    Sint32        keep = -1;
    Sint32        row;

    if (scBupIsConsolidated())
    {
        scEditorBox(ScConsolidateIs, 2);
        return;
    }
    if (!scEditorAsk(ScConsolidateWarning, 6, 1))
        return;
    row = scEditorMenu(ScConsolidateKeep, 3);
    if (row != 0 && row != 1)
        return;
    if (row == 0)
    {
        // The game's own list of the files: the one chosen is loaded, and is the one kept.
        if (mnSaveScanFileSummaries() <= 0 || !scEditorAsk(ScConsolidateChoose, 3, 1)
            || mnSaveChooseAndLoadFile(FILE_LIST_COPY) != 0)
            return;
        keep = BupSlot;
    }
    if (scEditorMenu(ScConsolidateSure, 2) != 1)
        return;
    row = scBupConsolidate(keep);
    if (row == 0)
    {
        BupSlot = 0;
        scEditorBox(keep >= 0 ? ScConsolidateDone : ScConsolidateDoneNone, 2);
    }
    else if (row == 1)
        scEditorBox(ScConsolidateNone, 2);
    else
        scEditorBox(ScConsolidateFail, 3);
}
#endif

Sint32 scInit(void)
{
    Bool   started = FALSE;
    Uint32 mask;
    Sint32 result, i, limit, status, msg, recovery;

    scClearLoadBackground();
    sySetEvent(scClearCheckButtonCodes, EVENT_PASS_TICK);
    FieldStateWork->transition = 0;
    fdScriptStartScreenTransition();
    fdScriptWaitTransitionTicks();
#if GS_EXPANDED
    // After Book 1's ending (The Broken Seal's FILE_SCREEN_FROM_TITLE): the finished book may be
    // saved, and CLEAR_BOOK1_HANDOFF follows at once. The Broken Seal's epilogue with Jenna and
    // Kraden on the World Map and its "To Be Continued" are left out: Book 2 opens with them. The
    // file saved here is still a Book 1 file, and continuing it goes straight to the hand-off.
    if (MainRoutineStateWork.entrance == CLEAR_FROM_EPILOGUE && GS_FILE_IS_BOOK1)
    {
        do
        {
            // "Save your adventure?"
            mnFieldMessageShow((Sint32)MsgSaveYourAdventure,
                               FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_KEEP_OPEN);
            i = fdYesNoAsk(1);
            mnMessageCloseFinishedWindows();
            if (i != YES)
                break;
            // "Continue from this data to begin The Lost Age."
            mnFieldMessageShow((Sint32)MsgGsBook1SaveLeadsToBook2, FIELD_MESSAGE_ZOOM);
            // Where the file continues from, saved or restarted: this scene's hand-off.
            MainRoutineStateWork.entrance        = CLEAR_BOOK1_HANDOFF;
            MainRoutineStateWork.restartScene    = MainRoutineStateWork.next;
            MainRoutineStateWork.restartEntrance = CLEAR_BOOK1_HANDOFF;
            i                                    = mnSaveToChosenFile();
        } while (i == -1);
        fdScriptWait(60);
        MainRoutineStateWork.entrance = CLEAR_BOOK1_HANDOFF;
    }
    // Book 1 becomes Book 2. The game's state, a save image as it stands, is put where a link
    // transfer leaves The Broken Seal's; a new game of The Lost Age is started; and the image is
    // applied as data sent by cable (gmDataTransferApply): Isaac's party with its levels, items
    // and Djinn, the coins, the six story flags and the options wait for the reunion. The play
    // time runs on and the file's slot is kept. The Lost Age's intro follows and then Jenna's
    // prologue; its story crawl, which retells the book just played, is left to the File Screen's
    // Extras.
    if (MainRoutineStateWork.entrance == CLEAR_BOOK1_HANDOFF && GS_FILE_IS_BOOK1)
    {
        Uint8 *image    = BupBuffer;
        Uint32 playTime = PlayTimeTicks;
        Sint32 slot     = BupSlot;
        Uint8  code[PASSWORD_GOLD_BYTES_FOR_CODE];

        // The finished book's Gold password, kept in the Book 2 file for Code to show.
        scClearPackPasswordData(0, PASSWORD_LEVEL_GOLD, code);
        fdScriptClearFlag(FLAG_KEEP_PARTY_POSITION);
        COPY_SAVE_IMAGE(TRANSFERRED_SAVE, image);
        {
            // The file's packs go with it into Book 2.
            Uint8 packs0 = MainRoutineStateWork.packs[0];
            Uint8 packs1 = MainRoutineStateWork.packs[1];

            gmMainRoutineStateInitDefaults();
            MainRoutineStateWork.packs[0] = packs0;
            MainRoutineStateWork.packs[1] = packs1;
            gmReloadedBook2Begin();
        }
        MainRoutineStateWork.playTime = playTime;
        BupSlot                       = slot;
        Call3((void (*)())gmDataTransferApply, (Sint32)TRANSFERRED_SAVE, 0, 0);
        scCodeStore(code, PASSWORD_LEVEL_GOLD);
        // Felix's party keeps the names Book 1 began with: all eight were named there.
        {
            UNIT *before = (UNIT *)(TRANSFERRED_SAVE + BUP_IMAGE_UNITS);
            Sint32 member, letter;

            for (member = FELIX; member <= PIERS; member++)
            {
                if (before[member].name[0] == 0)
                    continue;
                for (letter = 0; letter < UNIT_NAME_SIZE; letter++)
                    CharacterUnits[member].name[letter] = before[member].name[letter];
            }
        }
        fdScriptSetDestination(SCENE_TITLE, TITLE_PROLOGUE);
        goto finish;
    }
#endif
    // After the epilogue: the cleared game may be saved, then the title.
    if (MainRoutineStateWork.entrance == CLEAR_FROM_EPILOGUE)
    {
        do
        {
            msg = (Sint32)MsgSaveYourAdventure;
            // "Save your adventure?"
            mnFieldMessageShow(msg, FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_KEEP_OPEN);
            i = fdYesNoAsk(TRUE);
            mnMessageCloseFinishedWindows();
            if (i != YES)
            {
                break;
            }
            // "You cannot resume your adventure with this data."
            mnFieldMessageShow(msg + 1, FIELD_MESSAGE_ZOOM);
            // Marks the file cleared (BUP_SUMMARY's sendFlag).
            MainRoutineStateWork.sendFlag = 1;
            gmPartyAddMember(JENNA);
            gmPartyAddMember(SHEBA);
            gmPartyAddMember(PIERS);
            gmPartyAddMember(GARET);
            gmPartyAddMember(IVAN);
            gmPartyAddMember(MIA);
            i = mnSaveToChosenFile();
        } while (i == -1);
        fdScriptWait(60);
        fdScriptFinishScreenTransition();
        sySoundPlay(SOUND_FADE_OUT_BGM);
        fdScriptWait(300);
        fdScriptSetDestination(SCENE_TITLE, TITLE_START);
        return 0;
    }
    SleepDisabled = 0;
top:
    result = mnSaveScanFileSummaries();
    if (result < 0 && DebugMode)
    {
        MainRoutineStateWork.idleSleepEnabled = 1;
        IdleSleepEnabled                      = 1;
        // "Unable to detect backup memory."
        mnFieldMessageShowCentered((Sint32)MsgNoBackupMemory, CENTERED_MESSAGE_WINDOW, 8);
    }
    if (result == 0 && !started)
    {
        sySynch(30);
        sySetEvent(scClearFadeInBlend, EVENT_PASS_TICK);
        sySynch(1);
        started = TRUE;
    }
#if GS_EXPANDED
    // The expanded build shows the row of icons with no files too, for its Credits.
    if (result >= 0)
        result = mnFileListSelectAction();
    else
        result = 0;
    // Packs: a file's packs, turned on and off as each allows once its file is started, and the
    // file written back. With no pack in the build it says so.
    if (result == FILE_ACTION_PACKS)
    {
        if (mnPacksCount() == 0)
        {
            mnFieldMessageShow((Sint32)MsgGsPacksNone, FIELD_MESSAGE_ZOOM);
            goto top;
        }
        // With no file saved there is none whose packs could be changed, and the list would
        // answer "Failed to load."
        if (mnSaveScanFileSummaries() == 0)
        {
            mnFieldMessageShow((Sint32)MsgGsPacksNoFile, FIELD_MESSAGE_ZOOM);
            goto top;
        }
        if (mnSaveChooseAndLoadFile(FILE_LIST_COPY) != 0)
            goto top;
        {
            Sint32 packs = MainRoutineStateWork.packs[0] | MainRoutineStateWork.packs[1] << 8;

            result = mnPacksMenuRun(packs, 1);
            if (result != -1 && result != packs)
            {
                MainRoutineStateWork.packs[0] = result;
                MainRoutineStateWork.packs[1] = result >> 8;
                // The Playtest pack, turned on, kits the party out; turned off, takes its kit
                // back.
                gmPackPlaytestOutfit();
                if ((packs & GS_PACK_PLAYTEST) && !(result & GS_PACK_PLAYTEST))
                    gmPackPlaytestTakeBack();
                if (!(packs & GS_PACK_PLAYTEST) && syGameFlagGet(FLAG_IN_PARTY(ISAAC)))
                    gmPackPlaytestGiveItems(ISAAC);
                mnSaveBuildFileSummary();
                if (mnSaveWriteFile(BupSlot) == 0)
                    mnFieldMessageShow((Sint32)MsgGameSaved, FIELD_MESSAGE_ZOOM);
            }
        }
        goto top;
    }
    // Debug: a test file of the chosen book, with that book's preset party. Nothing is saved
    // unless the player saves it.
    if (result == FILE_ACTION_DEBUG)
    {
        result = mnBookMenuChoose(BOOK_MENU_FOR_NEW_GAME);
        if (result == -1)
            goto top;
        gmMainRoutineStateInitDefaults();
        mnWindowColorApply(MainRoutineStateWork.windowHue, MainRoutineStateWork.windowBrightness);
        MainRoutineStateWork.book = result;
        // A test file can try packs too. They are chosen before its party is made, so that a pack
        // that changes classes, growth or equipment makes the party its own way.
        if (mnPacksCount() != 0)
        {
            Sint32 packs = mnPacksMenuRun(0, 0);

            if (packs != -1)
            {
                MainRoutineStateWork.packs[0] = packs;
                MainRoutineStateWork.packs[1] = packs >> 8;
            }
            result = MainRoutineStateWork.book;
        }
        if (result == BOOK_1)
        {
            gmBook1StartNewGame();
            scDebugMakeBook1Party();
            fdScriptSetDestination(SCENE_B1_VALE, 1);
        }
        else
        {
            gmReloadedBook2Begin();
            scDebugMakeBook2Party();
            fdScriptSetDestination(SCENE_DAILA, 1);
            // A test start patched into the ROM (Book1TestStart) takes a Book 2 Debug file to its
            // scene instead, as Felix's four before the reunion, with the test's flags and place.
            if (Book1TestStart[0] != BOOK1_TEST_START_NONE)
            {
                Sint32 i;

                for (i = ISAAC; i <= MIA; i++)
                    gmPartyRemoveMember(i);
                syGameFlagClear(FLAG_REUNION);
                for (i = 0; i < BOOK1_TEST_FLAG_COUNT; i++)
                {
                    if (Book1TestFlags[i] != 0)
                        syGameFlagSet(Book1TestFlags[i] & 0xfff);
                }
                if (!(Book1TestStart[1] & 0x8000))
                    syGameFlagSet(FLAG_NO_ENCOUNTERS);
                fdScriptSetDestination(Book1TestStart[0], Book1TestStart[1] & 0x0fff);
                if (Book1TestStart[4] != 0 || Book1TestStart[5] != 0)
                {
                    MainRoutineStateWork.x     = toFIXED(Book1TestStart[4]);
                    MainRoutineStateWork.y     = 0;
                    MainRoutineStateWork.z     = toFIXED(Book1TestStart[5]);
                    MainRoutineStateWork.layer = 0;
                    fdScriptSetFlag(FLAG_KEEP_PARTY_POSITION);
                    // What a fresh arrival resets and a kept place does not (fdModeRun).
                    MainRoutineStateWork.hazardLimit  = 16; // HAZARD_LIMIT_DEFAULT
                    MainRoutineStateWork.hazardMode   = HAZARD_COUNT_ON_METATILES;
                    MainRoutineStateWork.hazardDamage = 1;
                    MainRoutineStateWork.haltedActor  = -1;
                    MainRoutineStateWork.cloaked      = 0;
                }
            }
        }
        MainRoutineStateWork.debugFile = 1;
        goto finish;
    }
    if (result == FILE_ACTION_CREDITS)
    {
        // The row Extras' cursor is on, kept so that a page read comes back to its row.
#if GS_BIGSAVE
        // (The editor build's own rows are shown first: the list starts on the first of them.)
        Sint32 extrasRow = -1;
#else
        Sint32 extrasRow = 0;
#endif

    extras:
        result = mnExtrasMenuChoose(extrasRow);
        if (result != -1)
        {
            extrasRow  = result;
            result    += BOOK_MENU_CREDITS;
        }
        if (result == BOOK_MENU_CREDITS_BOOK_1)
        {
            // The Broken Seal's staff credits, played by Book 1's Title scene.
            gmMainRoutineStateInitDefaults();
            fdScriptSetDestination(SCENE_B1_TITLE, B1_TITLE_CREDITS_VIEWED);
            goto finish;
        }
        if (result == BOOK_MENU_CREDITS_BOOK_2)
        {
            gmMainRoutineStateInitDefaults();
            fdScriptSetDestination(SCENE_TITLE, TITLE_VIEW_CREDITS);
            goto finish;
        }
        if (result == BOOK_MENU_CREDITS_STORY)
        {
            // The Lost Age's story crawl, which a new game of Book 2 opens with.
            gmMainRoutineStateInitDefaults();
            fdScriptSetDestination(SCENE_TITLE, TITLE_VIEW_STORY_CRAWL);
            goto finish;
        }
        if (result == BOOK_MENU_CREDITS_EXPANDED)
        {
            mnFieldMessageShow((Sint32)MsgGsExpandedCredits, FIELD_MESSAGE_ZOOM);
            goto extras;
        }
#if GS_BIGSAVE
        // The editor build's three rows (docs/bigsave-test.md), numbered after the packs'.
        if (result >= BOOK_MENU_CREDITS_PACKS + mnPacksCount())
        {
            Sint32 row = result - BOOK_MENU_CREDITS_PACKS - mnPacksCount();

            if (row == 0)
            {
                // What the editor save holds, until A.
                extern void scBigSaveLine(char *out);
                char        lines[MAP_STORE_LINES * MAP_STORE_LINE];
                Sint32      line;

                scBigSaveLine(lines);
                for (line = 0; line < MAP_STORE_LINES; line++)
                    ScEditorLines[line] = &lines[line * MAP_STORE_LINE];
                scEditorBox(ScEditorLines, MAP_STORE_LINES);
                goto extras;
            }
            if (row == 1)
            {
                // The sprite editor, a scene of its own (book1/scene/sprite_editor.c); it comes
                // back to this screen.
                extern char SceneIdSpriteEditor;

                gmMainRoutineStateInitDefaults();
                fdScriptSetDestination((Sint32)&SceneIdSpriteEditor, 0);
                goto finish;
            }
            scConsolidate();
            goto top;
        }
#endif
        // A pack's row: its changes, and whose work it is, a page or more (MsgGsPackNotes and
        // on, a message a pack in the packs' order; kept up with the packs).
        if (result >= BOOK_MENU_CREDITS_PACKS)
        {
            // The first five packs' notes are numbered on from MsgGsPackNotes; a later pack's
            // message is named for it and stands at the end of the text.
            extern Uint8 MsgGsPackNotesReloaded[], MsgGsPackNotesStar[], MsgGsPackNotesFreeRoam[];
            Sint32       pack = result - BOOK_MENU_CREDITS_PACKS;

            mnFieldMessageShow(pack == 5   ? (Sint32)MsgGsPackNotesReloaded
                               : pack == 6 ? (Sint32)MsgGsPackNotesStar
                               : pack == 7 ? (Sint32)MsgGsPackNotesFreeRoam
                                           : (Sint32)MsgGsPackNotes + pack,
                               FIELD_MESSAGE_ZOOM);
            goto extras;
        }
        goto top;
    }
#else
    if (result > 0)
        result = mnFileListSelectAction();
    else
        result = 0;
#endif
    if (result == FILE_ACTION_NEW_GAME)
    {
        // Felix is named, and with either code Jenna, Sheba and Piers too.
        gmMainRoutineStateInitDefaults();
        mnWindowColorApply(MainRoutineStateWork.windowHue, MainRoutineStateWork.windowBrightness);
#if GS_EXPANDED
        // The expanded build asks the book first: The Broken Seal, The Lost Age or Free Roam,
        // which is a Book 1 file with the Free Roam pack and the map it needs (scPackFreeRoamStart).
        result = mnBookMenuChoose(BOOK_MENU_FOR_NEW_FILE);
        if (result == -1)
            goto top;
        i = 0;
        if (result == BOOK_MENU_FREE_ROAM)
        {
            result = BOOK_1;
            i      = GS_PACK_FREE_ROAM | GS_PACK_WORLD;
        }
        MainRoutineStateWork.book     = result;
        MainRoutineStateWork.packs[0] = i;
        // The file's packs are chosen before it starts, when there are any.
        if (mnPacksCount() != 0)
        {
            Sint32 packs = mnPacksMenuRun(i, 0);

            if (packs == -1)
                goto top;
            MainRoutineStateWork.packs[0] = packs;
            MainRoutineStateWork.packs[1] = packs >> 8;
            result                        = MainRoutineStateWork.book;
            gmReloadedBook2Begin();
        }
        if (result == BOOK_1)
        {
            // The Broken Seal starts with Isaac alone, a child with no coins. It takes no data
            // from another game: it is that game. Both books' leaders are named here, Isaac and
            // then Felix, and with either button code all eight in order; Book 2 does not ask
            // again when the book is handed on.
            // A Free Roam file's party reads The Lost Age's tables (GS_FILE_IS_BOOK1), but it sets
            // out as a Book 1 file's does, with The Broken Seal's starting levels and equipment:
            // the pack is set aside while the characters are made.
            {
                Uint8 packs0 = MainRoutineStateWork.packs[0];

                MainRoutineStateWork.packs[0] &= ~GS_PACK_FREE_ROAM;
                gmBook1StartNewGame();
                MainRoutineStateWork.packs[0] = packs0;
            }
            i = ISAAC;
            for (;;)
            {
                Bool all;

                sySynch(6);
                // The Broken Seal names Isaac before his childhood starts, so the name screen
                // shows him grown; here the childhood has started (gmBook1StartNewGame), and is
                // set aside while the name is entered.
                syGameFlagClear(FLAG_CHILDHOOD);
                result = mnNameEntryEditMemberName(i);
                syGameFlagSet(FLAG_CHILDHOOD);
                all    = ClearCodeUnlocked != 0 || ClearExtraCodeUnlocked != 0;
                if (result == -1)
                {
                    if (i == ISAAC)
                        goto top;
                    i = (all || i != FELIX) ? i - 1 : ISAAC;
                    continue;
                }
                if (i == PIERS || (!all && i == FELIX))
                    break;
                i = (all || i != ISAAC) ? i + 1 : FELIX;
            }
            goto leave;
        }
#endif
        i     = FELIX;
        limit = FELIX + 1;
        for (;;)
        {
            sySynch(6);
            result = mnNameEntryEditMemberName(i);
            if (result == -1)
            {
                if (i == FELIX)
                {
                    goto top;
                }
                i--;
                continue;
            }
            if (ClearCodeUnlocked != 0 || ClearExtraCodeUnlocked != 0)
            {
                limit = PIERS + 1;
            }
            if (++i >= limit)
            {
                break;
            }
        }
    ask:
        // "Transfer data from Golden Sun?"
        mnFieldMessageShow((Sint32)MsgTransferDataFromGoldenSun, QUESTION_MESSAGE);
        result = mnYesNoMenuRun(TRUE, 0, 0, 0);
        mnMessageCloseFinishedWindows();
        if (result == YES)
        {
            for (;;)
            {
                result = mnIconMenuChooseSendOption(SEND_OPTION_TRANSFER_METHOD);
                if (result == -1)
                {
                    goto top;
                }
                if (result == TRANSFER_METHOD_CABLE)
                {
                    KEEP_SAVE_IMAGE();
                    status = scClearReceiveByLink();
                    if (status != -1)
                    {
                        mnStatusScreenRun();
                    }
                    RESTORE_SAVE_IMAGE();
                    if (status == -1)
                    {
                        continue;
                    }
                    // Applied by cable (0) or by password (1); the last argument, 1 from Update,
                    // is one gmDataTransferApply does not take.
                    Call3((void (*)())gmDataTransferApply, (Sint32)TRANSFERRED_SAVE, 0, 0);
                }
                else if (result == TRANSFER_METHOD_PASSWORD)
                {
                    KEEP_SAVE_IMAGE();
                    gmMainRoutineStateInitDefaults();
#if !NEW_GAME_IGNORES_PASSWORD_CANCEL
                    status = scClearEnterPassword();
                    RESTORE_SAVE_IMAGE();
                    if (status == -1)
                    {
                        continue;
                    }
#else
                    scClearEnterPassword();
                    RESTORE_SAVE_IMAGE();
#endif
                    Call3((void (*)())gmDataTransferApply, (Sint32)TRANSFERRED_SAVE, 1, 0);
#if GS_EXPANDED
                    scCodeStore(ClearDecodedPassword, ClearEnteredPasswordLevel);
#endif
                }
                break;
            }
        }
        else
        {
            gmDataTransferGiveDefaultDjinn();
        }
        // Isaac is named, and with the second code Garet, Ivan and Mia too.
        i     = ISAAC;
        limit = ISAAC + 1;
        for (;;)
        {
            sySynch(6);
            result = mnNameEntryEditMemberName(i);
            if (result == -1)
            {
                if (i == ISAAC)
                {
                    goto ask;
                }
                i--;
                continue;
            }
#if GS_EXPANDED
            // The expanded build names all of Isaac's party with either button code, as a Book 1
            // start names all eight.
            if (ClearCodeUnlocked != 0 || ClearExtraCodeUnlocked != 0)
#else
            if (ClearExtraCodeUnlocked != 0)
#endif
            {
                limit = MIA + 1;
            }
            if (++i >= limit)
            {
                break;
            }
        }
        if (AnyFileCleared != 0)
        {
        save:
            msg = (Sint32)MsgPlayOnEasyLevel;
            // "Play on EASY level? (Characters start at Lost Age Clear Data levels)"
            mnFieldMessageShow(msg, QUESTION_MESSAGE);
            i = mnYesNoMenuRun(TRUE, (Sint32)MsgYeah, YEAH_WIDTH, 0);
            mnMessageCloseFinishedWindows();
            if (i == YES)
            {
                if (AnyFileCleared == 0)
                {
                    // "...Sorry, you have no Clear Data."
                    mnFieldMessageShow(msg + 1, FIELD_MESSAGE_ZOOM);
                }
                else
                {
                    KEEP_SAVE_IMAGE();
                    result = mnSaveChooseAndLoadFile(FILE_LIST_CLEARED);
                    if (result != 0)
                        goto save;
                    {
                        MAIN_ROUTINE_STATE *party = &MainRoutineStateWork;

                        mnWindowColorApply(party->windowHue, party->windowBrightness);
                        RESTORE_SAVE_IMAGE();
                        gmClearDataApply(TRANSFERRED_SAVE);
                        party->difficulty = DIFFICULTY_EASY;
                    }
                    goto leave;
                }
            }
            // "Play on HARD level? (Monsters are stronger)"
            mnFieldMessageShow((Sint32)MsgPlayOnHardLevel, QUESTION_MESSAGE);
            i = mnYesNoMenuRun(TRUE, (Sint32)MsgYeah, YEAH_WIDTH, 0);
            mnMessageCloseFinishedWindows();
            if (i == YES)
            {
                fdScriptSetFlag(FLAG_HARD_LEVEL);
                MainRoutineStateWork.difficulty = DIFFICULTY_HARD;
                goto leave;
            }
            // "Play on Normal level? (Default difficulty)"
            mnFieldMessageShow((Sint32)MsgPlayOnNormalLevel, QUESTION_MESSAGE);
            i = mnYesNoMenuRun(TRUE, (Sint32)MsgYeah, YEAH_WIDTH, 0);
            mnMessageCloseFinishedWindows();
            if (i != YES)
                goto save;
        }
    leave:
#if GS_EXPANDED
        if (MainRoutineStateWork.book == BOOK_1)
        {
            // The Broken Seal's start (its File Screen): the prologue, in which Isaac and Garet
            // are children, from Isaac's bedroom.
            // A test start patched into the ROM (Book1TestStart, book1/scene_ids.h): the party as
            // it leaves the prologue, with no random battles, at any scene.
            if (Book1TestStart[0] != BOOK1_TEST_START_NONE)
            {
                // With the Free Roam pack on, that pack's start, at the test's scene: any scene of
                // either book (the file's book follows the scene).
                if (GS_FREE_ROAM)
                {
                    scPackFreeRoamStart();
                    fdScriptClearFlag(FLAG_KEEP_PARTY_POSITION);
                }
                else
                {
                gmBook1EndChildhood();
                gmPartyAddMember(GARET);
                // Strong enough to win the battles a test walks into.
                gmUnitLevelUpToStub(ISAAC, 40);
                gmUnitLevelUpToStub(GARET, 40);
                // Reveal, to test its markers with.
                gmUnitLearnPsynergyStub(ISAAC, ABILITY_REVEAL);
                }
                // Coins, Game Tickets and Lucky Medals for the games a test may play.
                gmPartyAdjustCoinsStub(20000);
                {
                    Sint32 i;

                    for (i = 0; i < 4; i++)
                    {
                        gmInventoryAddItemStub(GARET, ITEM_GAME_TICKET);
                        gmInventoryAddItemStub(GARET, ITEM_LUCKY_MEDAL);
                    }
                }
                // Two story flags to set first (0 for none).
                if (Book1TestStart[2] != 0)
                    syGameFlagSet(Book1TestStart[2]);
                if (Book1TestStart[3] != 0)
                    syGameFlagSet(Book1TestStart[3]);
                {
                    Sint32 i;

                    for (i = 0; i < BOOK1_TEST_FLAG_COUNT; i++)
                    {
                        Uint32 flag = Book1TestFlags[i];

                        if (flag == 0)
                            continue;
                        if (!(flag & BOOK1_TEST_FLAG_AS_NUMBERED))
                            syGameFlagSet(flag);
                        else if (flag & BOOK1_TEST_FLAG_CLEAR)
                            GameFlagBytes[(flag & 0xfff) >> 3] &= ~(1 << (flag & 7));
                        else
                            GS_FLAG_SET_AS_NUMBERED(flag & 0xfff);
                    }
                }
                // The entrance's top bit leaves random battles on.
                if (!(Book1TestStart[1] & 0x8000))
                    syGameFlagSet(FLAG_NO_ENCOUNTERS);
                // The end of the childhood keeps the music through the next arrival (the
                // interlude's); a test start wants the scene's own.
                syGameFlagClear(FLAG_KEEP_MUSIC_ONCE);
                // The next bit puts Garet in front of the party (the Quality of Life pack's L).
                // and the one after adds Ivan and Mia first, so that Isaac goes to the back.
                if (Book1TestStart[1] & 0x2000)
                {
                    gmPartyAddMember(IVAN);
                    gmPartyAddMember(MIA);
                }
                // 0x4000 turns the party's order by one and 0x1000 by two.
                {
                    Sint32 turns = ((Book1TestStart[1] >> 14) & 1) + ((Book1TestStart[1] >> 12) & 1) * 2;
                    Sint32 count = gmPartyCountMembersStub();
                    Sint32 i;

                    while (turns-- > 0)
                    {
                        Sint32 first = MainRoutineStateWork.party[0];

                        for (i = 0; i < count - 1; i++)
                            MainRoutineStateWork.party[i] = MainRoutineStateWork.party[i + 1];
                        MainRoutineStateWork.party[count - 1] = first;
                    }
                }
                fdScriptSetDestination(Book1TestStart[0], Book1TestStart[1] & 0x0fff);
                // A place of the test's own: the scene takes it for the party's kept place, so
                // its arrival scripts do not play.
                if (Book1TestStart[4] != 0 || Book1TestStart[5] != 0)
                {
                    MainRoutineStateWork.x       = toFIXED(Book1TestStart[4]);
                    MainRoutineStateWork.y       = 0;
                    MainRoutineStateWork.z       = toFIXED(Book1TestStart[5]);
                    MainRoutineStateWork.layer   = 0;
                    fdScriptSetFlag(FLAG_KEEP_PARTY_POSITION);
                    // What a fresh arrival resets and a kept place does not (fdModeRun).
                    MainRoutineStateWork.hazardLimit  = 16; // HAZARD_LIMIT_DEFAULT
                    MainRoutineStateWork.hazardMode   = HAZARD_COUNT_ON_METATILES;
                    MainRoutineStateWork.hazardDamage = 1;
                    MainRoutineStateWork.haltedActor  = -1;
                    MainRoutineStateWork.cloaked      = 0;
                }
                goto finish;
            }
            // Free Roam: the file starts in the plaza, the story over. It comes before the
            // prologue's skip, which it makes moot.
            if (MainRoutineStateWork.packs[0] & GS_PACK_FREE_ROAM)
            {
                scPackFreeRoamStart();
                fdScriptSetDestination(SCENE_B1_VALE_PLAZA, 0);
                goto finish;
            }
            // The pack that skips the prologue: the file starts as the village sees the two off.
            if (MainRoutineStateWork.packs[0] & GS_PACK_PROLOGUE_SKIP)
            {
                scPackSkipPrologue();
                fdScriptSetDestination(SCENE_B1_VALE_PLAZA, B1_VALE_PLAZA_FROM_SANCTUM);
                goto finish;
            }
            B1_DEBUG_START_SETUP;
            fdScriptSetDestination(B1_DEBUG_START_SCENE, B1_DEBUG_START_ENTRANCE);
            goto finish;
        }
        // The pack that skips Book 2's prologue: the story crawl is passed over, The Lost Age's
        // intro plays ("Camelot presents") and the title scene then starts the file as Felix
        // wakes on Idejima (title.c, TITLE_PROLOGUE).
        if (MainRoutineStateWork.packs[0] & GS_PACK_BOOK2_PROLOGUE_SKIP)
        {
            fdScriptSetDestination(SCENE_TITLE, TITLE_PROLOGUE);
            goto finish;
        }
#endif
        fdScriptSetDestination(SCENE_TITLE, TITLE_STORY_CRAWL);
        goto finish;
    }
    if (result == FILE_ACTION_CONTINUE)
    {
        result = mnSaveChooseAndLoadFile(FILE_LIST_CONTINUE);
        if (result == -1)
            goto top;
        fdScriptSetFlag(FLAG_KEEP_PARTY_POSITION);
#if GS_EXPANDED
        // An earlier playtest's Free Roam file saved on Book 1's World Map arrives afresh.
        if (GS_FREE_ROAM)
            scFreeRoamGiveDjinn(), scFreeRoamTakeSpareDjinn();
        if (scFreeRoamMoveFlags())
            fdScriptClearFlag(FLAG_KEEP_PARTY_POSITION);
        // After the move above, which takes what an early file has at 0x800 to 0x9ff for Book 1's.
        if (GS_FREE_ROAM)
        {
            scFreeRoamSetBook2Flags();
            scFreeRoamSetRestartPoint(), scFreeRoamTeachSummons();
            // A file from before playtest 159, when the pack's level was 30, is brought up.
            {
                Sint32 unit;

                for (unit = ISAAC; unit <= PIERS; unit++)
                    gmUnitLevelUpToStub(unit, FREE_ROAM_LEVEL);
            }
        }
#endif
        {
            MAIN_ROUTINE_STATE *party = &MainRoutineStateWork;

            mnWindowColorApply(party->windowHue, party->windowBrightness);
            if (party->buildStamp != gmBuildStampGetTime())
            {
                RETURN_TO_SAVED(party);
            }
            else if (mask = KEY_L | KEY_START, (PerWork.data & mask) == mask)
            {
                if (scClearIsRetreatBlocked())
                {
                    // "Unfortunately, your data could not be recovered."
                    mnFieldMessageShow((Sint32)MsgDataCouldNotBeRecovered,
                                       FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_LOWER);
                    goto top;
                }
                RETURN_TO_SAVED(party);
                fdScriptSetFlag(FLAG_SAVE_RESTARTED_AT_SANCTUM);
            }
            else if (party->playTime != SAVED_PLAY_TIME)
            {
                recovery = (Sint32)MsgSomeDataIsCorrupted;
                // "Some data is corrupted and cannot be recovered."
                mnFieldMessageShow(recovery, FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_LOWER);
                // "Do you want to try to recover from a Sanctum?"
                mnFieldMessageShow(recovery + 1, QUESTION_MESSAGE);
                if (mnYesNoMenuRun(TRUE, 0, 0, 0) != YES)
                {
                    mnMessageCloseFinishedWindows();
                    goto top;
                }
                mnMessageCloseFinishedWindows();
                if (scClearIsRetreatBlocked())
                {
                    // "Unfortunately, your data could not be recovered."
                    mnFieldMessageShow(recovery + 2, FIELD_MESSAGE_ZOOM | FIELD_MESSAGE_LOWER);
                    goto top;
                }
                RETURN_TO_SAVED(party);
                fdScriptSetFlag(FLAG_SAVE_RECOVERED_AT_SANCTUM);
            }
        }
        fdScriptClearFlag(FLAG_MENU_OPEN);
        goto finish;
    }
    if (result == FILE_ACTION_COPY)
    {
        mnSaveCopyFile();
        goto top;
    }
    if (result == FILE_ACTION_ERASE)
    {
        mnSaveEraseSelectedFile();
        goto top;
    }
    if (result == FILE_ACTION_BATTLE)
    {
        result = mnSaveChooseAndLoadFile(FILE_LIST_BATTLE);
        if (result == -1)
            goto top;
#if GS_EXPANDED
        // The expanded build lets any file be chosen, then asks whose arena: Book 1's Battle
        // Arena or Book 2's lobby. A file with no Djinni is refused, as both games keep such a
        // file out of Battle; here it is told why.
        result = mnBookMenuChoose(BOOK_MENU_FOR_BATTLE);
        if (result == -1)
            goto top;
        // A Free Roam file is a file of both books, with all eight: either arena takes it as it
        // stands. Its book is made the arena's here, for the flags read below.
        if (GS_FREE_ROAM)
            MainRoutineStateWork.book = result;
        if (result == BOOK_2 && GS_FILE_IS_BOOK1)
        {
            // A Book 1 file has no Book 2 party yet.
            mnFieldMessageShow((Sint32)MsgGsArenaNeedsBook2File, FIELD_MESSAGE_ZOOM);
            goto top;
        }
        if (result == BOOK_1 && MainRoutineStateWork.book == BOOK_2 && !GS_FREE_ROAM)
        {
            // A Book 2 file in Book 1's arena fights with Isaac's party as the file holds it: the
            // one carried over from Book 1, or The Lost Age's default one. The file's flags are
            // Book 2's, which Book 1's arena would read by The Broken Seal's numbers, so the
            // state in memory is made a Book 1 one for the visit: every flag cleared, the party
            // Isaac, Garet, Ivan and Mia, their Djinn flagged as found, their classes worked out
            // by Book 1's tables, and every monster of Book 1's open to fight, since the file
            // keeps no record of the ones beaten there. The arena saves only its tallies, which
            // the two books' arenas share, so nothing of this reaches the file.
            Sint32 member, element, djinni, held = 0;

            for (member = ISAAC; member <= MIA; member++)
            {
                for (element = 0; element < ELEMENT_COUNT; element++)
                    held += CharacterUnits[member].djinnHeldCounts[element];
            }
            if (held == 0)
            {
                mnFieldMessageShow((Sint32)MsgGsArenaNeedsDjinni, FIELD_MESSAGE_ZOOM);
                goto top;
            }
            if (fdScriptGetFlag(FLAG_TRIAL_ROAD_HOLDS_EQUIPMENT))
                gmInventorySnapshotRestore();
            for (i = 0; i < 0x1000; i++)
                fdScriptClearFlag(i);
            MainRoutineStateWork.book = BOOK_1;
            for (member = ISAAC; member <= PIERS; member++)
                gmPartyRemoveMember(member);
            for (member = ISAAC; member <= MIA; member++)
            {
                gmPartyAddMember(member);
                for (element = 0; element < ELEMENT_COUNT; element++)
                {
                    for (djinni = 0; djinni < DJINN_PER_ELEMENT; djinni++)
                    {
                        if (CharacterUnits[member].djinnHeld[element] & (1 << djinni))
                            fdScriptSetFlag(FLAG_DJINNI(element * DJINN_PER_ELEMENT + djinni));
                    }
                }
                gmUnitCalculate(member);
            }
            fdScriptSetFlag(FLAG_MONSTER_BATTLE_ANY_ENEMY);
        }
        else
        {
            for (i = FLAG_DJINN_FIRST; i <= FLAG_DJINNI(DJINNI_WIND19); i++)
            {
                if (fdScriptGetFlag(i))
                    break;
            }
            if (i > FLAG_DJINNI(DJINNI_WIND19))
            {
                mnFieldMessageShow((Sint32)MsgGsArenaNeedsDjinni, FIELD_MESSAGE_ZOOM);
                goto top;
            }
        }
        if (result == BOOK_1)
        {
            // The Broken Seal's start of Battle (its File Screen): a file saved while Colosso
            // held the party's equipment gets it back, and its party is Isaac, Garet, Ivan and
            // Mia in order.
            MainRoutineStateWork.leaderActorId = ISAAC;
            if (fdScriptGetFlag(BOOK1_FLAG_COLOSSO_HOLDS_EQUIPMENT))
            {
                gmInventorySnapshotRestore();
                gmPartyRemoveMember(ISAAC);
                gmPartyRemoveMember(GARET);
                gmPartyRemoveMember(IVAN);
                gmPartyRemoveMember(MIA);
                gmPartyAddMember(ISAAC);
                gmPartyAddMember(GARET);
                gmPartyAddMember(IVAN);
                gmPartyAddMember(MIA);
            }
            mnWindowColorApply(MainRoutineStateWork.windowHue,
                               MainRoutineStateWork.windowBrightness);
            fdScriptClearFlag(FLAG_KEEP_PARTY_POSITION);
            fdScriptClearFlag(FLAG_MENU_OPEN);
            fdScriptSetFlag(BOOK1_FLAG_IN_BATTLE_ARENA);
            SleepDisabled = 1;
            fdScriptSetDestination((Sint32)&SceneIdB1BattleArena, 1);
            goto finish;
        }
#endif
        {
            MAIN_ROUTINE_STATE *party = &MainRoutineStateWork;

            party->leaderActorId      = ACTOR_FELIX;
            if (fdScriptGetFlag(FLAG_TRIAL_ROAD_HOLDS_EQUIPMENT))
                gmInventorySnapshotRestore();
            mnWindowColorApply(party->windowHue, party->windowBrightness);
            fdScriptClearFlag(FLAG_KEEP_PARTY_POSITION);
            fdScriptClearFlag(FLAG_MENU_OPEN);
            party->ownerOverride = 0;
            SleepDisabled        = 1;
            fdScriptSetDestination(SCENE_LOBBY, LOBBY_FROM_FILE_MENU);
        }
        goto finish;
    }
    if (result != FILE_ACTION_UPDATE)
        goto top;
link:
    result = mnSaveChooseAndLoadFile(FILE_LIST_UPDATE);
    if (result == -1)
        goto top;
    mnWindowColorApply(MainRoutineStateWork.windowHue, MainRoutineStateWork.windowBrightness);
#if GS_EXPANDED
    // The expanded build's Code. A Book 1 file gives its password once the book is finished (the
    // file that continues at the hand-off), of any level, packed from the file as it stands. A
    // Book 2 file shows the password kept when its data arrived, or takes one as Update does,
    // until the reunion. A Free Roam file has no password to give (its book is never finished) and
    // takes none: it is answered as a Book 1 file that is not finished.
    if (GS_FILE_IS_BOOK1 || GS_FREE_ROAM)
    {
        Uint8 code[PASSWORD_GOLD_BYTES_FOR_CODE];

        if (MainRoutineStateWork.entrance != CLEAR_BOOK1_HANDOFF
            || MainRoutineStateWork.next != SCENE_CLEAR)
        {
            mnFieldMessageShow((Sint32)MsgGsCodeFinishBook1, FIELD_MESSAGE_ZOOM);
            goto top;
        }
        result = mnIconMenuChooseSendOption(SEND_OPTION_PASSWORD_LEVEL);
        if (result == -1)
            goto link;
        scClearPackPasswordData(0, result, code);
        scCodeShow(code, result);
        goto top;
    }
    result = mnBookMenuChoose(BOOK_MENU_FOR_CODE);
    if (result == -1)
        goto link;
    if (result == 0)
    {
        Uint8 code[PASSWORD_GOLD_BYTES_FOR_CODE];

        result = scCodeStored(code);
        if (result == -1)
            mnFieldMessageShow((Sint32)MsgGsCodeNone, FIELD_MESSAGE_ZOOM);
        else
            scCodeShow(code, result);
        goto top;
    }
    if (fdScriptGetFlag(FLAG_REUNION))
    {
        mnFieldMessageShow((Sint32)MsgGsCodeAfterReunion, FIELD_MESSAGE_ZOOM);
        goto top;
    }
#endif
    for (;;)
    {
        // The menu keeps only the lowest bit of what it is asked to offer, so 2 offers the transfer
        // method as SEND_OPTION_TRANSFER_METHOD does.
        result = mnIconMenuChooseSendOption(2);
        if (result == -1)
        {
            goto link;
        }
        if (result == TRANSFER_METHOD_CABLE)
        {
            KEEP_SAVE_IMAGE();
            status = scClearReceiveByLink();
            if (status != -1)
            {
                mnStatusScreenRun();
            }
            RESTORE_SAVE_IMAGE();
            if (status == -1)
            {
                continue;
            }
            Call3((void (*)())gmDataTransferApply, (Sint32)TRANSFERRED_SAVE, 0, 1);
        }
        else if (result == TRANSFER_METHOD_PASSWORD)
        {
            KEEP_SAVE_IMAGE();
            gmMainRoutineStateInitDefaults();
            status = scClearEnterPassword();
            RESTORE_SAVE_IMAGE();
            if (status == -1)
            {
                continue;
            }
            Call3((void (*)())gmDataTransferApply, (Sint32)TRANSFERRED_SAVE, 1, 1);
#if GS_EXPANDED
            scCodeStore(ClearDecodedPassword, ClearEnteredPasswordLevel);
#endif
        }
        break;
    }
    if (ClearCodeUnlocked != 0 || ClearExtraCodeUnlocked != 0)
    {
        i     = ISAAC;
        limit = ISAAC + 1;
        for (;;)
        {
            sySynch(6);
            result = mnNameEntryEditMemberName(i);
            if (result == -1)
            {
                if (i == ISAAC)
                {
                    goto link;
                }
                i--;
                continue;
            }
#if GS_EXPANDED
            // The expanded build names all of Isaac's party with either button code, as a Book 1
            // start names all eight.
            if (ClearCodeUnlocked != 0 || ClearExtraCodeUnlocked != 0)
#else
            if (ClearExtraCodeUnlocked != 0)
#endif
            {
                limit = MIA + 1;
            }
            if (++i >= limit)
            {
                break;
            }
        }
    }
#if UPDATE_KEEPS_PARTY_POSITION
    fdScriptSetFlag(FLAG_KEEP_PARTY_POSITION);
#endif
finish:
#if GS_EXPANDED
    // The Playtest pack: whoever is in the party as the file starts or is taken up has its relic.
    gmPackPlaytestOutfit();
#endif
    FieldStateWork->exit = EXIT_KEEP_DESTINATION;
    fdScriptWait(30);
    sySoundPlay(SOUND_FADE_OUT_BGM);
    fdScriptFinishScreenTransition();
    fdScriptWaitTransitionTicks();
    fdScriptWait(60);
    return 0;
}

Sint32 scPrepareMap(void)
{
    return 0;
}

// The symbols of each level's password: The Broken Seal packs 173, 39 or 9 bytes
// (scFileScreenPackPasswordData), then two of its checksum, six bits a symbol and a tenth symbol
// after every nine.
#define PASSWORD_GOLD_LENGTH      260
#define PASSWORD_SILVER_LENGTH    61
#define PASSWORD_BRONZE_LENGTH    16
// The bytes each level decodes to, its checksum's two included.
#define PASSWORD_GOLD_BYTES       175
#define PASSWORD_SILVER_BYTES     41
#define PASSWORD_BRONZE_BYTES     11
// Five rows of ten.
#define PASSWORD_SYMBOLS_PER_PAGE 50
#define PASSWORD_SYMBOLS_PER_ROW  10
// Six bits: 64 symbols.
#define PASSWORD_SYMBOL_MASK      0x3f
// A place of the entered password that holds no symbol yet.
#define PASSWORD_SYMBOL_EMPTY     99
// The checksum's two bytes at the end of each level's (scClearCalculatePasswordCrc16).
#define PASSWORD_CRC_BYTES        2
#define PASSWORD_CRC_SEED         0xffff
#define PASSWORD_CRC_POLYNOMIAL   0x1021
// Top bit of its 16 bits.
#define PASSWORD_CRC_TOP_BIT      0x8000
// Where a password's parts start among its bytes: the four levels and the Djinn from the first, the
// story flags, then Silver's and Bronze's Psynergy items, which Gold has not; the stats rows after
// those, two party members to a row; and Gold's alone, the party's items, 15 a member in nine bits
// each, their quantities, five bits for each of the 23 items that stack (ClearImportedStackItems),
// and the coins, high byte first.
#define PASSWORD_FLAGS_BYTE       7
#define PASSWORD_KEY_ITEMS_BYTE   8
#define PASSWORD_STATS_ROW_BYTES  15
#define PASSWORD_ITEMS_BYTE       39
#define PASSWORD_QUANTITIES_BYTE  107
#define PASSWORD_COINS_BYTE       165
#define PASSWORD_STACK_ITEMS      23
// A stacking item's quantity in the password: its five bits.
#define PASSWORD_QUANTITY_MASK    (INVENTORY_QUANTITY_MASK >> INVENTORY_QUANTITY_SHIFT)
// A party member's base stats in the password, two words of fields: HP (11 bits), PP (11) and
// Attack (10); then Defense (10), Agility (10) and Luck (8) over four bits of 0. This game reads
// Attack, Defense and Agility back in nine bits and Luck in seven.
#define PASSWORD_HP_SHIFT         21
#define PASSWORD_PP_SHIFT         10
#define PASSWORD_DEFENSE_SHIFT    22
#define PASSWORD_AGILITY_SHIFT    12
#define PASSWORD_LUCK_SHIFT       4
// Eleven bits.
#define PASSWORD_PP_MASK          0x7ff
// Nine bits: Attack, Defense and Agility.
#define PASSWORD_STAT_MASK        0x1ff
// Seven bits.
#define PASSWORD_LUCK_MASK        0x7f
// A level in the password's first bytes: seven bits each.
#define PASSWORD_LEVEL_MASK       0x7f
// A password glyph's sprite: four tiles, 16 pixels square.
#define GLYPH_SPRITE_BYTES        (4 * TILE_SIZE_4BPP)
// A unit's Djinn, djinnHeld to djinnSetCounts.
#define UNIT_DJINN_BYTES          40

// The password as entered, a symbol a byte: a Gold password is 260 symbols, which the Japanese
// buffer holds exactly, as in The Broken Seal. The other editions reserve 320 symbols for it, and
// the Japanese 60 bytes after the decoded password; nothing in this game writes or reads past 260
// symbols or the decoded bytes, so the extra bytes are never used.
#define PASSWORD_BUFFER_SIZE      WHEN(LARGER_PASSWORD_BUFFER, 320, PASSWORD_GOLD_LENGTH)
// The password as the player enters it, a symbol a byte.
Uint8 ClearPasswordText[PASSWORD_BUFFER_SIZE] BSS_DATA;
// The entered password's bytes, decoded (scClearDecodePassword).
Uint8 ClearDecodedPassword[PASSWORD_GOLD_BYTES] BSS_DATA;
#if !LARGER_PASSWORD_BUFFER
// Unused: the Japanese edition's 60 bytes after the decoded password.
Uint8 ClearPasswordSpare[60] BSS_DATA;
#endif

// The password grid's glyph sprites, one for each place of a page.
typedef struct PASSWORD_STATE
{
    // Never written: each is handed to mnGlyphAddBlankSprite as the character of a place's sprite,
    // which that routine does not read, since the sprite starts blank.
    void *unusedCharacters[PASSWORD_SYMBOLS_PER_PAGE];
    void *tiles[PASSWORD_SYMBOLS_PER_PAGE]; // the tiles of each place's glyph sprite
    Uint8 shown[PASSWORD_SYMBOLS_PER_PAGE]; // the symbol each place shows
    Uint8 unused[26];                       // cleared on entry, read by nothing
} PASSWORD_STATE;

// The password's symbols in the font: in the Japanese edition kana in their
// order (charmap_ja.tsv's codes), あ to そ, た to ん and を, then with
// the voiced mark が to ぞ, だ, で, ど and ば to ぼ; in the others
// capitals without I and O, the digits 2 to 9, small letters without l and o, then ! ? # & $ % +
// and =.
#if LANGUAGE == LANGUAGE_JAPANESE
#    define SYMBOL_TA    15
#    define SYMBOL_N     44
#    define SYMBOL_WO    45
#    define SYMBOL_GA    46
#    define SYMBOL_DA    56
#    define SYMBOL_BA    59

// The character codes of kana that start runs in the font's order, as The Broken Seal's
// window/text_font.h names them.
#    define KANA_WO      134 // を
#    define KANA_A       145 // あ, then い to そ
#    define KANA_KA      150 // か, then き to そ
#    define KANA_TA      224 // た, then ち to ん
#    define KANA_TE      227 // て
#    define KANA_TO      228 // と
#    define KANA_HA      234 // は, then ひ to ほ
#    define KANA_N       253 // ん

// A kana's code with the voiced mark, FontMarkGlyphCodes's second.
#    define VOICED(code) ((code) | 1 << TEXT_MARK_SHIFT)
#else
#    define SYMBOL_DIGITS        24
#    define SYMBOL_SMALL_LETTERS 32
#    define SYMBOL_SIGNS         56
#endif

// The character a password symbol stands for, in the font's codes, a kana's voiced mark in its top
// bits.
void scClearGetPasswordCharacter(Sint32 symbol, Uint16 *text)
{
    text[1] = 0;
    text[2] = 0;
#if LANGUAGE != LANGUAGE_JAPANESE
    if (symbol <= 'H' - 'A')
        text[0] = symbol + 'A';
    else if (symbol <= 'N' - 'A' - 1)
        text[0] = symbol + 'A' + 1;
    else if (symbol <= 'Z' - 'A' - 2)
        text[0] = symbol + 'A' + 2;
    else if (symbol < SYMBOL_SMALL_LETTERS)
        text[0] = symbol - SYMBOL_DIGITS + '2';
    else if (symbol <= SYMBOL_SMALL_LETTERS + 'k' - 'a')
        text[0] = symbol - SYMBOL_SMALL_LETTERS + 'a';
    else if (symbol <= SYMBOL_SMALL_LETTERS + 'n' - 'a' - 1)
        text[0] = symbol - SYMBOL_SMALL_LETTERS + 'a' + 1;
    else if (symbol <= SYMBOL_SMALL_LETTERS + 'z' - 'a' - 2)
        text[0] = symbol - SYMBOL_SMALL_LETTERS + 'a' + 2;
    else if (symbol == SYMBOL_SIGNS)
        text[0] = '!';
    else if (symbol == SYMBOL_SIGNS + 1)
        text[0] = '?';
    else if (symbol == SYMBOL_SIGNS + 2)
        text[0] = '#';
    else if (symbol == SYMBOL_SIGNS + 3)
        text[0] = '&';
    else if (symbol == SYMBOL_SIGNS + 4)
        text[0] = '$';
    else if (symbol == SYMBOL_SIGNS + 5)
        text[0] = '%';
    else if (symbol == SYMBOL_SIGNS + 6)
        text[0] = '+';
    else
        text[0] = '=';
#else
    if (symbol < SYMBOL_TA)
        text[0] = symbol + KANA_A;
    else if (symbol < SYMBOL_N)
        text[0] = symbol - SYMBOL_TA + KANA_TA;
    else if (symbol == SYMBOL_WO)
        text[0] = KANA_WO;
    else if (symbol == SYMBOL_N)
        text[0] = KANA_N;
    else if (symbol < SYMBOL_DA)
        text[0] = VOICED(symbol - SYMBOL_GA + KANA_KA);
    else if (symbol == SYMBOL_DA)
        text[0] = VOICED(KANA_TA);
    else if (symbol == SYMBOL_DA + 1)
        text[0] = VOICED(KANA_TE);
    else if (symbol == SYMBOL_DA + 2)
        text[0] = VOICED(KANA_TO);
    else
        text[0] = VOICED(symbol - SYMBOL_BA + KANA_HA);
#endif
}

// The transferred data's game flags, and its main routine's state and what follows
// (system/definitions.h's save image).
#define TRANSFERRED_FLAGS              (TRANSFERRED_SAVE + BUP_IMAGE_GAME_FLAGS)
#define TRANSFERRED_MAIN_ROUTINE_STATE (TRANSFERRED_SAVE + BUP_IMAGE_MAIN_ROUTINE_STATE)

// The first letter of the greeting this screen answers The Broken Seal with, before V, T and S: the
// one its FILE_SCREEN_LINK_LANGUAGE_TAG waits for.
#define LINK_LANGUAGE_TAG              BY_LANGUAGE('C', 'U', 'E', 'S', 'F', 'I')

// Receiving by cable stops waiting after this long, almost three hours, and ends with "Data
// transfer was interrupted" once The Broken Seal goes unheard this long, as its LINK_SEND_TICKS and
// LINK_SILENT_TICKS.
#define LINK_RECEIVE_TICKS             600000
#define LINK_SILENT_TICKS              10

// The windows are as wide as each language's text needs.
#define RECEIVE_WINDOW_X               BY_LANGUAGE(6, 6, 5, 5, 2, 6)
#define RECEIVE_WINDOW_WIDTH           BY_LANGUAGE(18, 18, 20, 20, 26, 18)
#define STATUS_WINDOW_X                FRENCH_OR(2, 5)
#define STATUS_WINDOW_WIDTH            FRENCH_OR(26, 20)

// Receives The Broken Seal's data over the link cable: waits for that game to greet with "0000",
// answers with the greeting it waits for, receives its save image into TRANSFERRED_SAVE and reads
// the image's flags and units into the game's state. Returns 1, or -1 when B gives up or the link
// is lost.
Sint32 scClearReceiveByLink(void)
{
    void   *window;
    Sint32  i, idle, ok, shown;
    Sint32  mask, linkMask;
    Sint32  msg;
    Uint8  *flags;
    Uint16 *request;

    window = mnWindowCreate(RECEIVE_WINDOW_X, 5, RECEIVE_WINDOW_WIDTH, 8, WINDOW_FLAG_INSTANT);
    // "Preparing to receive", "saved Clear Data" and "B Button: Quit".
    msg    = (Sint32)MsgFieldPreparingToReceive;
    mnTextDrawMessage(msg, window, 0, 4);
    mnTextDrawMessage(msg + 1, window, 0, 16);
    mnTextDrawMessage(msg + 3, window, 0, 36);
    sySerialInit();
    sySynch(10);
restart:
    mask = LINK_STATUS_HEARD_BOTH;
    goto poll;
scan:
    if ((LinkStatusWork & mask) == mask)
    {
        Uint16 *signature = LinkPeerSignatures[SIO_ID_OF(REG_SIOCNT) ^ 1];

        // The Broken Seal sets its greeting to "0000" as it waits to send.
        if (signature[0] == '0' && signature[1] == '0' && signature[2] == '0'
            && signature[3] == '0')
        {
            request    = (Uint16 *)SerialTransfer.payload;
            request[0] = LINK_LANGUAGE_TAG;
            request[1] = 'V';
            request[2] = 'T';
            request[3] = 'S';
            goto receive;
        }
    }
    sySynch(1);
poll:
    if (!(PerWork.push & KEY_B))
        goto scan;
    fdScriptPlaySound(SE_MENU_CANCEL);
    goto close;
receive:
    sySynch(10);
    sySerialStartReceive(TRANSFERRED_SAVE);
    sySynch(10);
    linkMask = LINK_STATUS_HEARD_BOTH;
    idle     = 0;
    ok       = 1;
    shown    = 0;
    i        = 0;
transfer:
    if (!shown && SerialReceivedSize != 0)
    {
        shown = 1;
        mnWindowClose(window, 2);
        window = mnWindowCreate(STATUS_WINDOW_X, 10, STATUS_WINDOW_WIDTH, 4, WINDOW_FLAG_INSTANT);
        mnTextDrawMessage((Sint32)MsgFieldTransferringData, window, 0, 4);
    }
    if (i == 9 && SerialReceivedSize == 0)
    {
        request    = (Uint16 *)SerialTransfer.payload;
        request[0] = 0;
        request[1] = 0;
        request[2] = 0;
        request[3] = 0;
        sySerialRemoveIRQHandlers();
        sySynch(10);
        sySerialInit();
        sySynch(10);
        goto restart;
    }
    idle++;
    if ((LinkStatusWork & linkMask) == linkMask)
        idle = 0;
    if (idle == LINK_SILENT_TICKS)
    {
        ok = 0;
        goto done;
    }
    if (SerialReceiveDestination != 0)
    {
        sySynch(1);
        i++;
        if (i < LINK_RECEIVE_TICKS)
            goto transfer;
    }
done:
    if (!ok)
    {
        mnWindowSpritePrepareForRedraw(window);
        mnTextDrawMessage((Sint32)MsgFieldDataTransferWasInterrupted, window, 0, 4);
        do
        {
            sySynch(1);
        } while (!(PerWork.push & KEY_A));
    close:
        mnWindowClose(window, 2);
        return -1;
    }
    sySynch(10);
    sySerialRemoveIRQHandlers();
    sySynch(10);
    mnWindowClose(window, 2);
    // The flags and the fields before the Djinn recovery list come over in place, as both games
    // keep them; then The Broken Seal's main routine's state and units, moved on by as much as this
    // game's list is longer, so that its units land on this game's.
    flags = GameFlagBytes;
    syWordsCopy(flags,
                TRANSFERRED_FLAGS,
                BUP_IMAGE_MAIN_ROUTINE_STATE - BUP_IMAGE_GAME_FLAGS
                    + offsetof(MAIN_ROUTINE_STATE, djinnRecovery));
    syWordsCopy(flags + (BUP_IMAGE_MAIN_ROUTINE_STATE - BUP_IMAGE_GAME_FLAGS)
                    + (BUP_IMAGE_UNITS - BROKEN_SEAL_SAVE_IMAGE_UNITS),
                TRANSFERRED_MAIN_ROUTINE_STATE,
                BROKEN_SEAL_SAVE_IMAGE_UNITS + sizeof(CharacterUnits)
                    - BUP_IMAGE_MAIN_ROUTINE_STATE);
    gmUnitCalculate(0);
    gmUnitCalculate(1);
    gmUnitCalculate(2);
    gmUnitCalculate(3);
    syWordsCopy(TRANSFERRED_FLAGS, flags, BUP_IMAGE_STATE_BYTES);
    scFieldWindowColorApply(MainRoutineStateWork.windowHue, MainRoutineStateWork.windowBrightness);
    return 1;
}

#include "../window/screens_set_text_tile_rect.c"

extern Uint8       ClearFourthPasswordRow[];

extern Uint8       MsgFieldPasswordKana[];

Uint16             scClearCalculatePasswordCrc16(Uint32 length, Uint8 *p);
// The password screen calls these without the VRAM cache entry their definitions take
// (window/screens_name_entry.c).
void               mnPointingHandLoadIntoSlot(void);
void               mnNameCaretLoadIntoSlot(void);

// Gives a cursor its sprite.
static inline void scCursorAttach(MENU_CURSOR *cursor, WINDOW_SPR *sprite)
{
    cursor->anchor = sprite;
}

// Sets a cursor where it starts.
static inline void scCursorPlace(MENU_CURSOR *cursor, Sint32 x, Sint32 y)
{
    mnCursorSetPosImmediate(cursor, x, y);
}

// Moves a cursor and shows it.
static inline void scCursorShow(MENU_CURSOR *cursor, Sint32 x, Sint32 y)
{
    mnCursorSet(cursor, x, y, 1);
    mnCursorAdvance(cursor);
}

#if (LANGUAGE == LANGUAGE_JAPANESE)
// The Japanese grid has 20 columns of kana and its side column is 20.
#    define SIDE_COLUMN                   20
#    define SIDE_HIGHLIGHT_WIDTH          3
#    define CHECK_WINDOW_X                8
#    define CHECK_WINDOW_WIDTH            14
#    define CURSOR_ON_SIDE_COLUMN(column) ((column) == SIDE_COLUMN)
#else
#    define SIDE_COLUMN                   16
#    define SIDE_HIGHLIGHT_WIDTH          6
#    define CHECK_WINDOW_X                5
#    define CHECK_WINDOW_WIDTH            20
#    define CURSOR_ON_SIDE_COLUMN(column) ((column) > SIDE_COLUMN - 1)
#endif

#if (LANGUAGE == LANGUAGE_JAPANESE)
// Draws the kana to choose from and the side column's Space, Return and Finish into the lower
// window.
#    define DRAW_KEYS(window)                                                                      \
        {                                                                                          \
            msg = (Sint32)MsgFieldPasswordKana;                                                    \
            mnTextDrawMessageAsTiles(msg++, window, 0, 0);                                         \
            mnTextDrawMessageAsTiles(msg++, window, 0, 8);                                         \
            mnTextDrawMessageAsTiles(msg++, window, 0, 16);                                        \
            mnTextDrawMessageAsTiles(msg++, window, 0, 24);                                        \
            mnTextDrawMessageAsTiles(msg++, window, 48, 0);                                        \
            mnTextDrawMessageAsTiles(msg++, window, 48, 8);                                        \
            mnTextDrawMessageAsTiles(msg++, window, 48, 16);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 48, 24);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 96, 0);                                        \
            mnTextDrawMessageAsTiles(msg++, window, 96, 8);                                        \
            mnTextDrawMessageAsTiles(msg++, window, 96, 16);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 96, 24);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 144, 0);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 144, 8);                                       \
            mnWindowDrawDividerLine(window, 24, 0, 24, 5);                                         \
            mnTextDrawMessageAsTiles(msg++, window, 192, 0);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 192, 8);                                       \
            mnTextDrawMessageAsTiles(msg, window, 192, 24);                                        \
        }
#else
// Draws the symbols to choose from and the side column's Space, Return and Finish into the lower
// window.
#    define DRAW_KEYS(window)                                                                      \
        {                                                                                          \
            mnTextDrawStringInWindow(ClearFirstPasswordRow, window, 0, 0);                         \
            mnTextDrawStringInWindow(ClearSecondPasswordRow, window, 0, 8);                        \
            mnTextDrawStringInWindow(ClearThirdPasswordRow, window, 0, 16);                        \
            mnTextDrawStringInWindow(ClearFourthPasswordRow, window, 0, 24);                       \
            msg = (Sint32)MsgFieldSpace;                                                           \
            mnWindowDrawDividerLine(window, 20, 0, 20, 5);                                         \
            mnTextDrawMessageAsTiles(msg++, window, 160, 0);                                       \
            mnTextDrawMessageAsTiles(msg++, window, 160, 8);                                       \
            mnTextDrawMessageAsTiles(msg, window, 160, 24);                                        \
        }
#endif

// The rows of symbols to choose from, and the side column's keys beside them: Space moves on a
// place as R does, Return back a place as L does, and Finish checks the password as Start does. The
// third row has no side key.
enum
{
    KEY_ROW_SPACE            = 0,
    KEY_ROW_RETURN           = 1,
    KEY_ROW_WITHOUT_SIDE_KEY = 2,
    KEY_ROW_FINISH           = 3,
    KEY_ROWS                 = 4
};

// What A chose this tick: a symbol of the grid or a side key.
typedef enum PASSWORD_ACTION
{
    PASSWORD_ACTION_NONE = -1,
    PASSWORD_ACTION_SYMBOL,
    PASSWORD_ACTION_SPACE,
    PASSWORD_ACTION_RETURN,
    PASSWORD_ACTION_FINISH
} PASSWORD_ACTION;

// The password screen's stages: entering symbols; the last place just filled, which is drawn for a
// tick before the password is checked; and checking.
typedef enum PASSWORD_STAGE
{
    PASSWORD_STAGE_ENTERING,
    PASSWORD_STAGE_CHECK,
    PASSWORD_STAGE_LAST_ENTERED
} PASSWORD_STAGE;

// The password screen: chooses the password's level, then lets the player enter it on the grid of
// symbols, checks it and applies it; returns -1 when cancelled.
Sint32 scClearEnterPassword(void)
{
    MENU_CURSOR     handCursor;
    MENU_CURSOR     caretCursor;
    // A symbol's character as scClearGetPasswordCharacter writes it: its code and two zero
    // halfwords, of which only the code is drawn. The rest of the twelve are never written.
    Uint16          symbolText[12];
    Sint32          level;
    Sint32          place;
    WINDOW         *grid;
    Sint32          column;
    Sint32          row;
    Sint32          length;
    Sint32          pages;
    PASSWORD_STATE *passwordState;
    Sint32          drawColumn;
    Sint32          drawRow;
    Sint32          highlightWidth;
    Sint32          cursorX;
    Sint32          cursorY;
    Sint32          stage;
    Sint32          advance;
    WINDOW         *window;
    Sint32          action;
    Sint32          count;
    Sint32          page;
    Sint32          i;
    Sint32          msg;
    Sint32          frame;
    Sint32          crcLength;
    Sint32          entry;
    WINDOW_SPR     *sprite;
    Uint16         *palette;
    Sint32          height;

    syWindowLoadGraphics();
    mnWindowColorApply(MainRoutineStateWork.windowHue, MainRoutineStateWork.windowBrightness);
    // The highlight is the window palette with a grey background.
    palette = (Uint16 *)&BG_PLTT_COLOR(HIGHLIGHT_PALETTE, 0);
    syDMAXCopy(
        (const void *)&BG_PLTT_COLOR(WINDOW_PALETTE, 0), palette, DMA_COPY_WORDS(8), REG_DMA3);
    palette[WINDOW_BACKGROUND_COLOR] = RGB(24, 24, 24);
    level                            = mnIconMenuChooseSendOption(SEND_OPTION_PASSWORD_LEVEL);
    if (level == -1)
        return -1;
#if GS_EXPANDED
    ClearEnteredPasswordLevel = level;
#endif
    sySoundPlay(MUS_PASSWORD_ENTRY);
    place         = 0;
    column        = 0;
    row           = 0;
    passwordState = syHeapAllocateEWRAM(sizeof(PASSWORD_STATE));
    advance       = 0;
    mnGraphicsExpandVRAMTilesByColorTable(BG_CHAR_BLOCK(0) + PAGE_DIGITS_TILE * TILE_SIZE_4BPP);
    if (level == PASSWORD_LEVEL_GOLD)
    {
        length = PASSWORD_GOLD_LENGTH;
    }
    else
    {
        length = PASSWORD_SILVER_LENGTH;
        if (level != PASSWORD_LEVEL_SILVER)
            length = PASSWORD_BRONZE_LENGTH;
    }
    pages  = length / PASSWORD_SYMBOLS_PER_PAGE + 1;
    window = mnWindowCreate(1, 13, 29, 6, WINDOW_FLAG_INSTANT);
    DRAW_KEYS(window);
    grid = mnWindowCreate(5, 1, 20, 12, WINDOW_FLAG_INSTANT);
    for (i = 0; i != ARRAY_COUNT(passwordState->unused); i++)
        passwordState->unused[i] = 0;
    for (i = 0; i != PASSWORD_GOLD_LENGTH; i++)
        ClearPasswordText[i] = PASSWORD_SYMBOL_EMPTY;
    for (i = 0; i != PASSWORD_SYMBOLS_PER_PAGE; i++)
    {
        Sint32 symbolColumn = i % PASSWORD_SYMBOLS_PER_ROW;
        Sint32 y;
        Sint32 x;

        // Ten places a row, 12 pixels apart, with a gap after the fifth.
        x = symbolColumn * 12 + 8;
        y = i / PASSWORD_SYMBOLS_PER_ROW * 16 + 2;
        if (symbolColumn > 4)
            x = symbolColumn * 12 + 18;
        passwordState->tiles[i] =
            mnGlyphAddBlankSprite(grid, passwordState->unusedCharacters[i], x, y);
        passwordState->shown[i] = PASSWORD_SYMBOL_EMPTY;
        syWordsClearEntry(passwordState->tiles[i], GLYPH_SPRITE_BYTES);
    }
    entry = syVRAMCacheFindFreeEntry();
    if (entry < VRAM_CACHE_ENTRY_COUNT)
    {
        mnPointingHandLoadIntoSlot();
        sprite = mnWindowSpriteCreate(entry, WINDOW_SPRITE_SIZE_16X16, (WINDOW *)window, 0, 0);
        scCursorAttach(&handCursor, sprite);
        scCursorPlace(&handCursor, window->x * 8 - 2, window->y * 8 + 12);
    }
    entry = syVRAMCacheFindFreeEntry();
    if (entry < VRAM_CACHE_ENTRY_COUNT)
    {
        mnNameCaretLoadIntoSlot();
        sprite = mnWindowSpriteCreate(entry, WINDOW_SPRITE_SIZE_16X16, (WINDOW *)window, 0, 0);
        scCursorAttach(&caretCursor, sprite);
        sprite->depth               = OAM_DEPTH_FRONT;
        sprite->sprite.oam.priority = 0;
        scCursorPlace(&caretCursor, grid->x * 8 - 4, grid->y * 8 + 12);
    }
    height         = 1;
    drawColumn     = 0;
    drawRow        = 0;
    highlightWidth = 1;
    cursorX        = window->x * 8 - 8;
    cursorY        = window->y * 8 + 11;
    stage          = PASSWORD_STAGE_ENTERING;
    for (;;)
    {
        action = PASSWORD_ACTION_NONE;
        if (stage == PASSWORD_STAGE_LAST_ENTERED)
            stage = PASSWORD_STAGE_CHECK;
        mnWindowSetTextTileRect(
            window, drawColumn, drawRow, highlightWidth, height, WINDOW_PALETTE);
        if (stage == PASSWORD_STAGE_ENTERING)
        {
            if (PerWork.repeat & KEY_RIGHT)
            {
                sySoundPlay(SE_MENU_CURSOR_MOVE);
                {
                    Sint32 next = column + 1;

                    if (row == KEY_ROW_WITHOUT_SIDE_KEY)
                        column = next % SIDE_COLUMN;
                    else
                        column = next % (SIDE_COLUMN + 1);
                }
            }
            if (PerWork.repeat & KEY_LEFT)
            {
                sySoundPlay(SE_MENU_CURSOR_MOVE);
                if (row == KEY_ROW_WITHOUT_SIDE_KEY)
                    column = (column + SIDE_COLUMN - 1) % SIDE_COLUMN;
                else
                    column = (column + SIDE_COLUMN) % (SIDE_COLUMN + 1);
            }
            if (PerWork.repeat & KEY_DOWN)
            {
                sySoundPlay(SE_MENU_CURSOR_MOVE);
                row = (row + 1) % KEY_ROWS;
                if (column == SIDE_COLUMN && row == KEY_ROW_WITHOUT_SIDE_KEY)
                    row = KEY_ROW_FINISH;
            }
            if (PerWork.repeat & KEY_UP)
            {
                sySoundPlay(SE_MENU_CURSOR_MOVE);
                row = (row + KEY_ROWS - 1) % KEY_ROWS;
                if (column == SIDE_COLUMN && row == KEY_ROW_WITHOUT_SIDE_KEY)
                    row = KEY_ROW_RETURN;
            }
        }
        if (column == SIDE_COLUMN)
            highlightWidth = SIDE_HIGHLIGHT_WIDTH;
        else
            highlightWidth = 1;
        drawColumn = column;
        drawRow    = row;
        // The keys stand in groups of five, a blank tile between groups and before the side column.
        if (column > 4)
            drawColumn++;
        if (column > 9)
            drawColumn++;
        if (column > 14)
            drawColumn++;
        if (column > SIDE_COLUMN - 1)
            drawColumn++;
        mnWindowSetTextTileRect(window, drawColumn, row, highlightWidth, height, HIGHLIGHT_PALETTE);
        {
            Sint32 x = (window->x + column) * 8 - 8;
            Sint32 y = (window->y + row) * 8 + 11;

            if (column > 4)
                x = (window->x + column) * 8;
            if (column > 9)
                x += 8;
            if (column > 14)
                x += 8;
            if (CURSOR_ON_SIDE_COLUMN(column))
                x += 8;
            cursorX += (x - cursorX) / 2;
            cursorY += (y - cursorY) / 2;
        }
        scCursorShow(&handCursor, cursorX, cursorY);
        {
            Sint32 placeOnPage = place % PASSWORD_SYMBOLS_PER_PAGE;
            Sint32 y           = (placeOnPage / PASSWORD_SYMBOLS_PER_ROW * 2 + grid->y) * 8 - 2;
            Sint32 symbolColumn;
            Sint32 x;

            frame        = (FrameCount >> 1) & 7;
            symbolColumn = placeOnPage % PASSWORD_SYMBOLS_PER_ROW;
            x            = symbolColumn * 12 + grid->x * 8 + 16;

            if (symbolColumn > 4)
                x += 10;
            x += ClearCursorBob[frame];
            y += ClearCursorBob[(frame + 5) & 7];
            scCursorShow(&caretCursor, x, y);
        }
        if (advance > 0 && ++advance == 8)
        {
            advance = 0;
            place++;
        }
        if (advance == 0)
        {
            Uint16       raw;
            INPUT_STATE *input = &PerWork;

            // Space and Return repeat while A is held, as L and R do.
            if (column == SIDE_COLUMN && row == KEY_ROW_SPACE)
                raw = input->repeat;
            else if (column == SIDE_COLUMN && row == KEY_ROW_RETURN)
                raw = input->repeat;
            else
                raw = input->push;
            if ((raw & KEY_A) && stage == PASSWORD_STAGE_ENTERING)
            {
                action = PASSWORD_ACTION_SYMBOL;
                if (column == SIDE_COLUMN)
                {
                    if (row == KEY_ROW_SPACE)
                        action = PASSWORD_ACTION_SPACE;
                    else if (row == KEY_ROW_RETURN)
                        action = PASSWORD_ACTION_RETURN;
                    else if (row == KEY_ROW_FINISH)
                        action = PASSWORD_ACTION_FINISH;
                }
                else if (place < length)
                {
                    Sint32 code = ClearPasswordGrid[column + row * SIDE_COLUMN];

                    if (code <= PASSWORD_SYMBOL_MASK)
                    {
                        sySoundPlay(SE_MENU_CONFIRM);
                        ClearPasswordText[place] = code;
                        // DEAD: a remainder nothing reads; the ROM keeps the call.
                        __modsi3(place, PASSWORD_SYMBOLS_PER_ROW);
                        if (place < length - 1)
                        {
                            if (place % PASSWORD_SYMBOLS_PER_PAGE == PASSWORD_SYMBOLS_PER_PAGE - 1)
                                advance = 1;
                            else
                                place++;
                        }
                        else
                        {
                            stage = PASSWORD_STAGE_LAST_ENTERED;
                        }
                    }
                }
            }
            if (action != PASSWORD_ACTION_SYMBOL || stage == PASSWORD_STAGE_CHECK)
            {
                if (PerWork.push & KEY_START || action == PASSWORD_ACTION_FINISH
                    || stage == PASSWORD_STAGE_CHECK)
                {
                    Uint16              check;
                    WINDOW             *box;
                    MAIN_ROUTINE_STATE *party;
                    Sint16              crc;
                    Sint32              decodedLength;

                    decodedLength =
                        scClearDecodePassword(ClearPasswordText, length, ClearDecodedPassword);
                    crcLength = decodedLength - PASSWORD_CRC_BYTES;
                    check     = scClearCalculatePasswordCrc16(crcLength, ClearDecodedPassword);

                    stage     = PASSWORD_STAGE_ENTERING;
                    box       = mnWindowCreate(
                        CHECK_WINDOW_X, 12, CHECK_WINDOW_WIDTH, 3, WINDOW_FLAG_INSTANT);
                    crc = check;
                    if (ClearDecodedPassword[crcLength] == (Uint16)crc >> 8
                        && ClearDecodedPassword[decodedLength - 1] == (Uint16)crc % 256)
                    {
                        mnTextDrawMessageAsTiles((Sint32)MsgFieldPasswordAccepted, box, 0, 0);
                        sySoundPlay(SE_MENU_CONFIRM);
                        do
                        {
                            sySynch(1);
                        } while (!(PerWork.push & KEY_A));
                        sySoundPlay(SE_MENU_CONFIRM);
                        gmMainRoutineStateInitDefaults();
                        party                = &MainRoutineStateWork;
                        party->leaderActorId = ACTOR_ISAAC;
                        gmPartyRemoveMember(FELIX);
                        gmPartyRemoveMember(JENNA);
                        gmPartyRemoveMember(SHEBA);
                        gmPartyRemoveMember(PIERS);
                        gmPartyAddMember(ISAAC);
                        gmPartyAddMember(GARET);
                        gmPartyAddMember(IVAN);
                        gmPartyAddMember(MIA);
                        scClearApplyImportedData(level, ClearDecodedPassword);
                        mnWindowClose(box, 2);
                        mnWindowClose(grid, 2);
                        mnWindowClose(window, 2);
                        mnWindowColorApply(party->windowHue, party->windowBrightness);
                        sySoundPlay(MUS_THE_ADVENTURE_RESUMES);
                        sySynch(6);
                        mnNameEntryEditMemberName(0);
                        mnStatusScreenRun();
                        // DEAD: the flags and party copied where RESTORE_SAVE_IMAGE copies the
                        // whole stage next; the ROM keeps the copy.
                        syWordsCopy(TRANSFERRED_FLAGS, GameFlagBytes, BUP_IMAGE_STATE_BYTES);
                        return 0;
                    }
                    sySoundPlay(SE_MENU_CANCEL);
                    mnTextDrawMessageAsTiles((Sint32)MsgFieldInvalidPassword, box, 0, 0);
                    do
                    {
                        sySynch(1);
                    } while (!(PerWork.push & KEY_A) && !(PerWork.push & KEY_B));
                    mnWindowClose(box, 2);
                    mnWindowSpriteRedrawSavedRect(window);
                    DRAW_KEYS(window);
                }
                else if (PerWork.repeat & KEY_L || action == PASSWORD_ACTION_RETURN)
                {
                    if (place > 0)
                    {
                        sySoundPlay(SE_MENU_CURSOR_MOVE);
                        place--;
                    }
                }
                else if (PerWork.repeat & KEY_R || action == PASSWORD_ACTION_SPACE)
                {
                    if (place < length - 1)
                    {
                        sySoundPlay(SE_MENU_CURSOR_MOVE);
                        place++;
                    }
                }
                else if (PerWork.push & KEY_B)
                {
                    if (place > 0)
                    {
                        sySoundPlay(SE_MENU_CURSOR_MOVE);
                        place--;
                    }
                    else
                    {
                        sySoundPlay(SE_MENU_CANCEL);
                        mnWindowClose(grid, 2);
                        mnWindowClose(window, 2);
                        sySoundPlay(MUS_THE_ADVENTURE_RESUMES);
                        return -1;
                    }
                }
            }
        }
        page = place / PASSWORD_SYMBOLS_PER_PAGE;
        mnWindowSpriteRedrawSavedRect(grid);
        {
            Sint32 y;

            for (i = 0, y = 2; i != 4; i++, y += 2)
                mnWindowDrawDividerLine(grid, 0, y, 18, y);
        }
        for (i = 0; i != pages; i++)
        {
            Sint32 tile = i + PAGE_NUMBER_TILE;

            if (i == page)
                tile = i + PAGE_NUMBER_LIT_TILE;
            mnWindowSetTilemapEntry(grid, tile, i - pages + 18, 10, 0);
        }
        if (length < PASSWORD_SYMBOLS_PER_PAGE)
            count = length;
        else if (pages - 1 == page)
            count = length % PASSWORD_SYMBOLS_PER_PAGE;
        else
            count = PASSWORD_SYMBOLS_PER_PAGE;
        for (i = 0; i != count; i++)
        {
            Uint8 *entered = ClearPasswordText;
            Sint32 index   = i + page * PASSWORD_SYMBOLS_PER_PAGE;
            Sint32 raw     = entered[index];
            Uint8  code    = raw;

            if (code != passwordState->shown[i])
            {
                passwordState->shown[i] = raw;
                if (code == PASSWORD_SYMBOL_EMPTY)
                {
                    syWordsClearEntry(passwordState->tiles[i], GLYPH_SPRITE_BYTES);
                }
                else
                {
                    scClearGetPasswordCharacter(entered[index], symbolText);
                    mnGlyphDrawToTiles(symbolText[0], passwordState->tiles[i]);
                }
            }
        }
        for (; i != PASSWORD_SYMBOLS_PER_PAGE; i++)
        {
            if (passwordState->shown[i] != PASSWORD_SYMBOL_EMPTY)
            {
                passwordState->shown[i] = PASSWORD_SYMBOL_EMPTY;
                syWordsClearEntry(passwordState->tiles[i], GLYPH_SPRITE_BYTES);
            }
        }
        sySynch(1);
    }
}

// The block of a window's tilemap the two unused functions below fill: 16 by 8 entries, and the
// second's tiles from TILE_GRID_FIRST_TILE on.
#define TILE_GRID_COLUMNS    16
#define TILE_GRID_ROWS       8
#define TILE_GRID_FIRST_TILE 32

// Unused: unpacks compressedTiles into a scratch buffer and fills the block at the window's top
// left corner, in VRAM and in the window state's copy, with the window's tiles row by row, a row
// the window's width apart. The unpacked tiles go nowhere.
UNUSED void scClearFillTileGrid(WINDOW *window, const void *compressedTiles)
{
    WIN_STATE *state = (WIN_STATE *)RamHeapSlots->windowState;
    Uint16    *shadow;
    Uint16    *vram;
    void      *decodedTiles;
    Sint32     row;
    Sint32     column;
    Sint32     corner;

    decodedTiles = syHeapAllocateEWRAM(768);
    syDecompressTaggedLZ(compressedTiles, decodedTiles);
    corner = window->y * BG_SCREEN_WIDTH + window->x;
    vram   = (Uint16 *)WINDOW_TILEMAP_VRAM + corner;
    shadow = &state->tilemap[0][corner];
    for (row = 0; row < TILE_GRID_ROWS; row++)
    {
        for (column = 0; column < TILE_GRID_COLUMNS; column++)
        {
            Sint16 tile = WINDOW_TILE(window->width * row + column);

            *vram++     = tile;
            *shadow++   = tile;
        }
        vram   += BG_SCREEN_WIDTH - TILE_GRID_COLUMNS;
        shadow += BG_SCREEN_WIDTH - TILE_GRID_COLUMNS;
    }
    syHeapRelease(decodedTiles);
}

// Unused: fills the block at the window's top left corner with the tiles from TILE_GRID_FIRST_TILE
// on, in order; the scratch buffer it takes goes unused.
UNUSED void scClearFillTileGridInOrder(WINDOW *window)
{
    WIN_STATE *state = (WIN_STATE *)RamHeapSlots->windowState;
    Uint16    *shadow;
    Uint16    *vram;
    void      *buf;
    Sint32     row;
    Sint32     column;
    Sint32     corner;

    buf    = syHeapAllocateEWRAM(768);
    corner = window->y * BG_SCREEN_WIDTH + window->x;
    vram   = (Uint16 *)WINDOW_TILEMAP_VRAM + corner;
    shadow = &state->tilemap[0][corner];
    for (row = 0; row < TILE_GRID_ROWS; row++)
    {
        for (column = 0; column < TILE_GRID_COLUMNS; column++)
        {
            Sint16 tile = WINDOW_TILE(row * TILE_GRID_COLUMNS + column + TILE_GRID_FIRST_TILE);

            *vram++     = tile;
            *shadow++   = tile;
        }
        vram   += BG_SCREEN_WIDTH - TILE_GRID_COLUMNS;
        shadow += BG_SCREEN_WIDTH - TILE_GRID_COLUMNS;
    }
    syHeapRelease(buf);
}

extern Sint32 ClearImportedMembers[];
extern Uint16 ClearImportedKeyItems[];
extern Uint16 ClearImportedStackItems[];

// Applies a decoded password of the given level (PASSWORD_LEVEL) to Isaac's party: the unpacking of
// The Broken Seal's scFileScreenPackPasswordData.
void          scClearApplyImportedData(Sint32 level, Uint8 *in)
{
    Uint32 levelBits;
    Uint32 djinnBits;
    Uint8  flagBits;
    Uint8  keyItemBits;
    Uint32 packedStats[8];
    Sint32 i;
    Sint32 quantity;
    Sint32 n;
    Sint32 stackItem;
    Sint32 pos;
    Sint32 bit;

    // Bytes 0 to 6 hold the four levels, seven bits each, then the 28 Djinn, a bit each, sharing
    // byte 3.
    levelBits   = in[0] | in[1] << 8 | in[2] << 16 | (in[3] & 0xf0) << 20;
    djinnBits   = (in[3] & 0x0f) | in[4] << 4 | in[5] << 12 | in[6] << 20;
    flagBits    = in[PASSWORD_FLAGS_BYTE];
    keyItemBits = in[PASSWORD_KEY_ITEMS_BYTE];

    // Silver and Gold carry the stats rows. Each packs two party members in
    // PASSWORD_STATS_ROW_BYTES: each one's first word and the top 28 bits of its second, whose low
    // four bits are always 0.
    if (level != PASSWORD_LEVEL_BRONZE)
    {
        Sint32 statsOffset = PASSWORD_KEY_ITEMS_BYTE + (level != PASSWORD_LEVEL_GOLD);

        for (i = 0; i != 2; i++)
        {
            packedStats[i * 4] = in[statsOffset] << 24 | in[statsOffset + 1] << 16
                               | in[statsOffset + 2] << 8 | in[statsOffset + 3];
            packedStats[i * 4 + 1] = in[statsOffset + 4] << 24 | in[statsOffset + 5] << 16
                                   | in[statsOffset + 6] << 8 | in[statsOffset + 7];
            packedStats[i * 4 + 2] = in[statsOffset + 7] << 28 | in[statsOffset + 8] << 20
                                   | in[statsOffset + 9] << 12 | in[statsOffset + 10] << 4
                                   | in[statsOffset + 11] >> 4;
            packedStats[i * 4 + 3] = in[statsOffset + 11] << 28 | in[statsOffset + 12] << 20
                                   | in[statsOffset + 13] << 12 | in[statsOffset + 14] << 4;
            statsOffset += PASSWORD_STATS_ROW_BYTES;
        }
        for (i = 0; i != 4; i++)
        {
            BATTLE_BASE_STATS *stats =
                (BATTLE_BASE_STATS *)&gmUnitGet(ClearImportedMembers[i])->baseHp;
            Sint32 at = i * 8;

// The word of the packed stats at byte at.
#define WORD (*(Uint32 *)((Uint8 *)packedStats + at))
            stats->baseHp       = WORD >> PASSWORD_HP_SHIFT;
            stats->basePp       = WORD >> PASSWORD_PP_SHIFT & PASSWORD_PP_MASK;
            stats->baseAttack   = WORD & PASSWORD_STAT_MASK;
            at                 += 4;
            stats->baseDefense  = WORD >> PASSWORD_DEFENSE_SHIFT & PASSWORD_STAT_MASK;
            stats->baseAgility  = WORD >> PASSWORD_AGILITY_SHIFT & PASSWORD_STAT_MASK;
            stats->baseLuck     = WORD >> PASSWORD_LUCK_SHIFT & PASSWORD_LUCK_MASK;
#undef WORD
        }
    }

    for (i = 0; i != 6; i++)
    {
        if ((flagBits >> i) & 1)
            syGameFlagSet(ClearImportedFlags[i]);
        else
            syGameFlagClear(ClearImportedFlags[i]);
    }

    for (i = 0; i != 4; i++)
    {
        UNIT *unit             = gmUnitGet(ClearImportedMembers[i]);

        *(Uint8 *)&unit->level = levelBits >> (i * 7) & PASSWORD_LEVEL_MASK;
#if PASSWORD_LEVEL_SETS_EXPERIENCE
        unit->experience = gmUnitGetExperienceForLevel(i, unit->level);
#endif
    }

    gmDjinnGetRecoveryTable(0)->list.count = 0;
    for (i = 0; i != 4; i++)
    {
        UNIT *unit = gmUnitGet(ClearImportedMembers[i]);

        // DEAD: the three clears after the first; the ROM keeps the loop.
        for (n = 0; n != 4; n++)
            syWordsClearEntry(unit->djinnHeld, UNIT_DJINN_BYTES);
    }

    for (i = 0; i != ELEMENT_COUNT * TRANSFERRED_DJINN_PER_ELEMENT; i++)
    {
        Sint32 element = i / TRANSFERRED_DJINN_PER_ELEMENT;
        Sint32 number  = i % TRANSFERRED_DJINN_PER_ELEMENT;

        syGameFlagClear(FLAG_DJINNI(element * DJINN_PER_ELEMENT + number));
    }

    for (i = 0; i != ELEMENT_COUNT * TRANSFERRED_DJINN_PER_ELEMENT; i++)
    {
        if ((djinnBits >> i) & 1)
            gmDjinnGiveToParty(i / TRANSFERRED_DJINN_PER_ELEMENT,
                               i % TRANSFERRED_DJINN_PER_ELEMENT);
    }

    if (level != PASSWORD_LEVEL_GOLD)
    {
        gmUnitGet(ClearImportedMembers[0]);
        for (i = 0; i != 8; i++)
        {
            if ((keyItemBits >> i) & 1)
                gmPartyInventoryAdd(ClearImportedKeyItems[i]);
        }
    }

    if (level == PASSWORD_LEVEL_GOLD)
    {
        pos = PASSWORD_ITEMS_BYTE;
        bit = 0;
        for (i = 0; i != 4; i++)
        {
            UNIT *unit = gmUnitGet(ClearImportedMembers[i]);

            for (n = 0; n != INVENTORY_SLOTS; n++)
            {
                unit->inventory[n] =
                    (in[pos] << (bit + 1) | in[pos + 1] >> (7 - bit)) & INVENTORY_ITEM_ID_MASK;
                bit++;
                pos++;
                if (bit == 7)
                {
                    bit = 0;
                    pos++;
                }
            }
        }

        pos = PASSWORD_QUANTITIES_BYTE;
        bit = -1;
        for (i = 0; i != 4; i++)
        {
            UNIT *unit = gmUnitGet(ClearImportedMembers[i]);

            for (stackItem = 0; stackItem != PASSWORD_STACK_ITEMS; stackItem++)
            {
                quantity = 0;
                if (bit < 0)
                {
                    quantity = in[pos] << -bit & PASSWORD_QUANTITY_MASK;
                    pos++;
                    bit += 8;
                }
                quantity += in[pos] >> bit & PASSWORD_QUANTITY_MASK;
                bit      -= 5;
                if (bit == -5)
                {
                    pos++;
                    bit = 3;
                }
                quantity &= PASSWORD_QUANTITY_MASK;
                for (n = 0; n != INVENTORY_SLOTS; n++)
                {
                    if ((unit->inventory[n] & INVENTORY_ITEM_ID_MASK)
                        == ClearImportedStackItems[stackItem])
                        unit->inventory[n] |= quantity << INVENTORY_QUANTITY_SHIFT;
                }
            }
        }

        MainRoutineStateWork.coins = in[PASSWORD_COINS_BYTE] << 16
                                   | in[PASSWORD_COINS_BYTE + 1] << 8 | in[PASSWORD_COINS_BYTE + 2];
    }

    for (i = 0; i != 4; i++)
    {
        gmUnitUpdateClass(ClearImportedMembers[i]);
        gmUnitCalculate(ClearImportedMembers[i]);
    }
}

extern Uint16 ClearPasswordFlags[];
extern Sint32 ClearPasswordMembers[];
extern Uint16 ClearPasswordKeyItems[];
extern Uint16 ClearPasswordStackItems[];

// Unused: packs Isaac's party for a password of the given level (PASSWORD_LEVEL) as The Broken
// Seal's scFileScreenPackPasswordData does, and returns the byte count.
UNUSED Sint32 scClearPackPasswordData(Sint32 unused, Sint32 level, Uint8 *out)
{
    Sint32 length;
    Uint32 levelBits;
    Uint32 djinnBits;
    Uint8  keyItemBits;
    Uint8  flagBits;
    Uint32 packedStats[8];
    Sint32 i;
    Sint32 outputIndex;
    Sint32 bitOffset;
    Sint32 j;
    Sint32 k;
    Sint32 n;
    Sint32 m;

    length = PASSWORD_BRONZE_BYTES;
    switch (level)
    {
        case PASSWORD_LEVEL_GOLD  : length = PASSWORD_GOLD_BYTES - PASSWORD_CRC_BYTES; break;
        case PASSWORD_LEVEL_SILVER: length = PASSWORD_SILVER_BYTES - PASSWORD_CRC_BYTES; break;
        case PASSWORD_LEVEL_BRONZE: length = PASSWORD_BRONZE_BYTES - PASSWORD_CRC_BYTES; break;
    }
    for (i = 0; i != length; i++)
        out[i] = 0;
    levelBits   = 0;
    djinnBits   = 0;
    keyItemBits = 0;
    flagBits    = 0;
    for (i = 0; i != 8; i++)
        packedStats[i] = 0;
    for (i = 0; i != 6; i++)
    {
        if (syGameFlagGet(ClearPasswordFlags[i]))
            flagBits |= 1 << i;
    }
    i           = 0;
    outputIndex = 4;
    for (; i != 4; i++)
    {
        UNIT              *unit = gmUnitGet(ClearPasswordMembers[i]);
        BATTLE_BASE_STATS *base = (BATTLE_BASE_STATS *)&unit->baseHp;
        Sint32             value;

        if (base->baseHp > UNIT_CHARACTER_HP_MAX)
            base->baseHp = UNIT_CHARACTER_HP_MAX;
        value = (Uint16)base->baseHp;
        if ((Sint16)value < 0)
            base->baseHp = 0;
        if (base->basePp > UNIT_CHARACTER_HP_MAX)
            base->basePp = UNIT_CHARACTER_HP_MAX;
        value = (Uint16)base->basePp;
        if ((Sint16)value < 0)
            base->basePp = 0;
        if (base->baseAttack > UNIT_STAT_MAX)
            base->baseAttack = UNIT_STAT_MAX;
        value = base->baseAttack;
        if (value < 0)
            value = 0;
        base->baseAttack = value;
        if (base->baseDefense > UNIT_STAT_MAX)
            base->baseDefense = UNIT_STAT_MAX;
        value = base->baseDefense;
        if (value < 0)
            value = 0;
        base->baseDefense = value;
        if (base->baseAgility > UNIT_STAT_MAX)
            base->baseAgility = UNIT_STAT_MAX;
        value = base->baseAgility;
        if (value < 0)
            value = 0;
        base->baseAgility = value;
        if (base->baseLuck > UNIT_LUCK_MAX)
            base->baseLuck = UNIT_LUCK_MAX;
        value = base->baseLuck;
        if (value < 0)
            value = 0;
        base->baseLuck     = value;
        packedStats[i * 2] = (Uint32)base->baseHp << PASSWORD_HP_SHIFT
                           | base->basePp << PASSWORD_PP_SHIFT | base->baseAttack;
        *(Uint32 *)((Uint8 *)packedStats + outputIndex) =
            (Uint32)base->baseDefense << PASSWORD_DEFENSE_SHIFT
            | base->baseAgility << PASSWORD_AGILITY_SHIFT | base->baseLuck << PASSWORD_LUCK_SHIFT;
        if (unit->level > UNIT_LEVEL_MAX)
            unit->level = UNIT_LEVEL_MAX;
        value = unit->level;
        if (value == 0)
            unit->level = 1;
        levelBits |= unit->level << (i * 7);
        for (j = 0; j != 4; j++)
            djinnBits += unit->djinnHeld[j] << (j * 7);
        // Which of the eight Psynergy items (ClearPasswordKeyItems) any party member carries.
        for (j = 0; j != INVENTORY_SLOTS; j++)
        {
            Sint32 item = unit->inventory[j] & INVENTORY_ITEM_ID_MASK;

            for (k = 0; k != 8; k++)
            {
                if (item == ClearPasswordKeyItems[k])
                    keyItemBits |= 1 << k;
            }
        }
        outputIndex += 8;
    }
    // The largest password also carries inventories, stack counts and coins.
    if (level == PASSWORD_LEVEL_GOLD)
    {
        outputIndex = PASSWORD_ITEMS_BYTE;
        bitOffset   = 0;
        for (i = 0; i != 4; i++)
        {
            UNIT *unit = gmUnitGet(ClearPasswordMembers[i]);

            for (n = 0; n != INVENTORY_SLOTS; n++)
            {
                Uint16 item           = unit->inventory[n] & INVENTORY_ITEM_ID_MASK;

                out[outputIndex]     += item >> (bitOffset + 1);
                out[outputIndex + 1] += item << (7 - bitOffset);
                outputIndex++;
                bitOffset++;
                if (bitOffset == 7)
                {
                    bitOffset = 0;
                    outputIndex++;
                }
            }
        }
        outputIndex = PASSWORD_QUANTITIES_BYTE;
        bitOffset   = -1;
        for (i = 0; i != 4; i++)
        {
            UNIT *unit = gmUnitGet(ClearPasswordMembers[i]);

            for (m = 0; m != PASSWORD_STACK_ITEMS; m++)
            {
                Sint32 count = 0;
                Uint16 quantity;
                // FAKEMATCH(dead): the form kept; as no quantity copy.

                for (n = 0; n != INVENTORY_SLOTS; n++)
                {
                    if ((unit->inventory[n] & INVENTORY_ITEM_ID_MASK) == ClearPasswordStackItems[m])
                        count = unit->inventory[n] >> INVENTORY_QUANTITY_SHIFT;
                }
                quantity = count;
                if (bitOffset < 0)
                {
                    out[outputIndex] += (Uint16)count >> -bitOffset;
                    bitOffset        += 8;
                    outputIndex++;
                }
                out[outputIndex] += (Uint16)count << bitOffset;
                bitOffset        -= 5;
                if (bitOffset == -5)
                {
                    outputIndex++;
                    bitOffset = 3;
                }
            }
        }
        out[PASSWORD_COINS_BYTE]     = MainRoutineStateWork.coins >> 16;
        out[PASSWORD_COINS_BYTE + 1] = MainRoutineStateWork.coins >> 8;
        out[PASSWORD_COINS_BYTE + 2] = MainRoutineStateWork.coins;
    }
    // Silver and Gold carry the stats rows. Each packs two party members in
    // PASSWORD_STATS_ROW_BYTES: each one's first word and the top 28 bits of its second, whose low
    // four bits are always 0.
    if (level != PASSWORD_LEVEL_BRONZE)
    {
        Sint32 statsOffset = PASSWORD_KEY_ITEMS_BYTE + (level != PASSWORD_LEVEL_GOLD);

        for (i = 0; i != 2; i++)
        {
            out[statsOffset]       = packedStats[i * 4] >> 24;
            out[statsOffset + 1]   = packedStats[i * 4] >> 16;
            out[statsOffset + 2]   = packedStats[i * 4] >> 8;
            out[statsOffset + 3]   = packedStats[i * 4];
            out[statsOffset + 4]   = packedStats[i * 4 + 1] >> 24;
            out[statsOffset + 5]   = packedStats[i * 4 + 1] >> 16;
            out[statsOffset + 6]   = packedStats[i * 4 + 1] >> 8;
            out[statsOffset + 7]   = packedStats[i * 4 + 1];
            out[statsOffset + 7]  |= packedStats[i * 4 + 2] >> 28;
            out[statsOffset + 8]   = packedStats[i * 4 + 2] >> 20;
            out[statsOffset + 9]   = packedStats[i * 4 + 2] >> 12;
            out[statsOffset + 10]  = packedStats[i * 4 + 2] >> 4;
            out[statsOffset + 11]  = packedStats[i * 4 + 2] << 4;
            out[statsOffset + 11] |= packedStats[i * 4 + 3] >> 28;
            out[statsOffset + 12]  = packedStats[i * 4 + 3] >> 20;
            out[statsOffset + 13]  = packedStats[i * 4 + 3] >> 12;
            out[statsOffset + 14]  = packedStats[i * 4 + 3] >> 4;
            statsOffset           += PASSWORD_STATS_ROW_BYTES;
        }
    }
    out[0]                   = levelBits;
    out[1]                   = levelBits >> 8;
    out[2]                   = levelBits >> 16;
    out[3]                   = (levelBits >> 20 & 0xf0) | (djinnBits & 0x0f);
    out[4]                   = djinnBits >> 4;
    out[5]                   = djinnBits >> 12;
    out[6]                   = djinnBits >> 20;
    out[PASSWORD_FLAGS_BYTE] = flagBits;
    if (level != PASSWORD_LEVEL_GOLD)
        out[PASSWORD_KEY_ITEMS_BYTE] = keyItemBits;
    return length;
}

Sint32 scClearDecodePassword(Uint8 *src, Sint32 length, Uint8 *dest)
{
    Uint8  saved[PASSWORD_GOLD_LENGTH];
    Sint32 i;
    Sint32 shift   = 2;
    Sint32 k       = 0;
    Sint32 written = 0;
    Sint32 size    = PASSWORD_BRONZE_BYTES;
    Uint8  last;
    Uint8  symbol;

    if (length != PASSWORD_BRONZE_LENGTH)
    {
        size = PASSWORD_SILVER_BYTES;
        if (length != PASSWORD_SILVER_LENGTH)
            size = PASSWORD_GOLD_BYTES;
    }
    for (i = 0; i != size; i++)
        dest[i] = 0;
    for (i = 0; i != length; i++)
    {
        saved[i] = src[i];
        src[i]   = (saved[i] - i) & PASSWORD_SYMBOL_MASK;
    }

    for (i = 0; i != length; i++, k++)
    {
        // Every tenth symbol is the checksum of the nine before it.
        if (i % PASSWORD_SYMBOLS_PER_ROW > 8)
            continue;
        symbol = src[k];
        if (shift < 0)
        {
            dest[written] += symbol >> -shift;
            written++;
            if (written == size)
                break;
            shift += 8;
        }
        dest[written] += symbol << shift;
        shift         -= 6;
        if (shift == -6)
        {
            shift = 2;
            written++;
            if (written == size)
                break;
        }
    }
    last = dest[written - 1];
    for (i = 0; i != written - 1; i++)
        dest[i] ^= last;
    for (i = 0; i != length; i++)
        src[i] = saved[i];
    return written;
}

// The password's checksum, as The Broken Seal's scFileScreenCalculatePasswordCrc16 makes it: over
// length bytes at p, shifted a bit at a time from PASSWORD_CRC_SEED, PASSWORD_CRC_POLYNOMIAL
// subtracted when the top bit falls out, and the result complemented. The password screen checks it
// against a decoded password's last PASSWORD_CRC_BYTES.
Uint16 scClearCalculatePasswordCrc16(Uint32 length, Uint8 *p)
{
    Uint32 crc;
    Uint32 i;
    Uint32 j;

    crc = PASSWORD_CRC_SEED;
    i   = 0;
    if (length != 0)
    {
        do
        {
            crc ^= *p << 8;
            j    = 0;
            do
            {
                Uint32 high = crc & PASSWORD_CRC_TOP_BIT;
                Uint32 next = crc << 1;

                j++;
                crc = next - PASSWORD_CRC_POLYNOMIAL;
                if (high == 0)
                    crc = next;
            } while (j != 8);
            i++;
            p++;
        } while (i != length);
    }
    return ~crc;
}

// clang-format off
// The first secret code, as The Broken Seal's: Select three times. With it a new game names
// Jenna, Sheba and Piers as well as Felix (scInit).
Uint16 ClearButtonCode[] = {
    KEY_SELECT, KEY_SELECT, KEY_SELECT, 0,
};

// The second, longer code. With it a new game also names Garet, Ivan and Mia.
Uint16 ClearExtraButtonCode[] = {
    KEY_UP, KEY_DOWN, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_LEFT, KEY_RIGHT,
    KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT, KEY_UP, KEY_SELECT, 0,
#if EXTRA_BUTTON_CODE_PADDING
    0,
#endif
};

// The caret's bob in pixels: scClearEnterPassword adds the step (FrameCount >> 1) & 7 to its x
// and the step five on to its y, so that it circles over the place being entered.
Sint8 ClearCursorBob[] = {
    0, 1, 2, 3, 3, 2, 1, 0,
};

#if (LANGUAGE != LANGUAGE_JAPANESE)
// The password grid's four rows of symbols as DRAW_KEYS writes them, five to a group (the
// Japanese grid is kana, MsgFieldPasswordKana).
Uint8 ClearFirstPasswordRow[] = "ABCDE FGHJK LMNPQ R";
Uint8 ClearSecondPasswordRow[] = "STUVW XYZ23 45678 9";
Uint8 ClearThirdPasswordRow[] = "abcde fghij kmnpq r";
Uint8 ClearFourthPasswordRow[] = "stuvw xyz!? #&$%+ =";
#endif

// The six story flags of a password's PASSWORD_FLAGS_BYTE, by The Broken Seal's numbers, which
// gmDataTransferApply reads them by.
Uint16 ClearImportedFlags[] = {
    FLAG_BROKEN_SEAL_DODONPA_LOCKED_UP,
    FLAG_BROKEN_SEAL_WON_COLOSSO,
    FLAG_BROKEN_SEAL_HSU_RESCUED_WITHOUT_PARTY,
    FLAG_BROKEN_SEAL_CROSSBONE_ISLE_DEADBEARD_DEFEATED,
    FLAG_BROKEN_SEAL_VISITED_SICK_DORA,
    FLAG_BROKEN_SEAL_VAULT_WARNED_OF_ESCAPED_THIEVES,
};
// clang-format on

#include "shared/scene_entrances_mapless.c"

Uint32 SceneExits[] = {
    SCENE_EXITS_END,
};

ACTOR_PLACE ActorPlacements[] = {
    {SCENE_TABLE_END},
};

CUE SceneCues[] = {
    {CUE_TABLE_END},
};

Uint16 ClearBlendTick[] = {
    0,
};

Sint16 ClearCodeUnlocked      = 0;

Sint16 ClearExtraCodeUnlocked = 0;

Sint16 ClearCodeProgress      = 0;

Sint16 ClearExtraCodeProgress = 0;

Sint16 ClearCodeHeld          = 0;

Sint16 ClearExtraCodeHeld     = 0;

#undef YEAH_WIDTH
#undef COPY_SAVE_IMAGE
#undef BUP_IMAGE_BYTES
#undef KEEP_SAVE_IMAGE
#undef RESTORE_SAVE_IMAGE
#undef RETURN_TO_SAVED
#undef LOBBY_FROM_FILE_MENU
#undef TRANSFERRED_FLAGS
#undef TRANSFERRED_MAIN_ROUTINE_STATE
#undef TRANSFERRED_SAVE
#undef LINK_LANGUAGE_TAG
#undef RECEIVE_WINDOW_X
#undef RECEIVE_WINDOW_WIDTH
#undef STATUS_WINDOW_X
#undef STATUS_WINDOW_WIDTH
#undef SIDE_COLUMN
#undef SIDE_HIGHLIGHT_WIDTH
#undef CHECK_WINDOW_X
#undef CHECK_WINDOW_WIDTH
#undef CURSOR_ON_SIDE_COLUMN
#undef DRAW_KEYS
#undef TILE_GRID_COLUMNS
#undef TILE_GRID_ROWS
#undef TILE_GRID_FIRST_TILE
// The symbol each key of the password grid enters, a row of SIDE_COLUMN keys at a time, and 99
// (PASSWORD_SYMBOL_EMPTY) on a key with none.
const Uint8 ClearPasswordGrid[] = {
#if LANGUAGE == LANGUAGE_JAPANESE
    0,  1,  2,  3,  4,  20, 21, 22, 23, 24, 38, 39, 40, 41, 42, 56, 99, 99, 57, 58,
    5,  6,  7,  8,  9,  25, 26, 27, 28, 29, 43, 99, 45, 99, 44, 59, 60, 61, 62, 63,
    10, 11, 12, 13, 14, 30, 31, 32, 33, 34, 46, 47, 48, 49, 50, 99, 99, 99, 99, 99,
    15, 16, 17, 18, 19, 35, 99, 36, 99, 37, 51, 52, 53, 54, 55, 99, 99, 99, 99, 99,
#else
    0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
    22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
    44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
#endif
};

// The four whose data a Broken Seal password brings in, in its order.
// clang-format off
LATE_DATA Sint32 ClearImportedMembers[] = {
    ISAAC, GARET, IVAN, MIA,
};

// The key items a Broken Seal password gives Isaac's party, in its order.
LATE_DATA Uint16 ClearImportedKeyItems[] = {
    ITEM_ORB_OF_FORCE, ITEM_DOUSE_DROP, ITEM_FROST_JEWEL, ITEM_LIFTING_GEM,
    ITEM_HALT_GEM, ITEM_CLOAK_BALL, ITEM_CARRY_STONE, ITEM_CATCH_BEADS,
};

// The items a Broken Seal password gives a count of, in its order.
LATE_DATA Uint16 ClearImportedStackItems[] = {
    ITEM_HERB, ITEM_NUT, ITEM_VIAL, ITEM_POTION, ITEM_PSY_CRYSTAL,
    ITEM_ANTIDOTE, ITEM_ELIXIR, ITEM_WATER_OF_LIFE, ITEM_POWER_BREAD,
    ITEM_COOKIE, ITEM_APPLE, ITEM_HARD_NUT, ITEM_MINT, ITEM_LUCKY_PEPPER,
    ITEM_SMOKE_BOMB, ITEM_SLEEP_BOMB, ITEM_GAME_TICKET, ITEM_LUCKY_MEDAL,
    ITEM_SACRED_FEATHER, ITEM_OIL_DROP, ITEM_WEASELS_CLAW, ITEM_BRAMBLE_SEED,
    ITEM_CRYSTAL_POWDER, ITEM_NONE,
};

// The unused scClearPackPasswordData's copy of ClearImportedMembers.
LATE_DATA Sint32 ClearPasswordMembers[] = {
    ISAAC, GARET, IVAN, MIA,
};

// Its copy of ClearImportedFlags.
LATE_DATA Uint16 ClearPasswordFlags[] = {
    FLAG_BROKEN_SEAL_DODONPA_LOCKED_UP,
    FLAG_BROKEN_SEAL_WON_COLOSSO,
    FLAG_BROKEN_SEAL_HSU_RESCUED_WITHOUT_PARTY,
    FLAG_BROKEN_SEAL_CROSSBONE_ISLE_DEADBEARD_DEFEATED,
    FLAG_BROKEN_SEAL_VISITED_SICK_DORA,
    FLAG_BROKEN_SEAL_VAULT_WARNED_OF_ESCAPED_THIEVES,
};

// Its copy of ClearImportedKeyItems.
LATE_DATA Uint16 ClearPasswordKeyItems[] = {
    ITEM_ORB_OF_FORCE, ITEM_DOUSE_DROP, ITEM_FROST_JEWEL, ITEM_LIFTING_GEM,
    ITEM_HALT_GEM, ITEM_CLOAK_BALL, ITEM_CARRY_STONE, ITEM_CATCH_BEADS,
};

// Its copy of ClearImportedStackItems, without the end mark.
LATE_DATA Uint16 ClearPasswordStackItems[] = {
    ITEM_HERB, ITEM_NUT, ITEM_VIAL, ITEM_POTION, ITEM_PSY_CRYSTAL,
    ITEM_ANTIDOTE, ITEM_ELIXIR, ITEM_WATER_OF_LIFE, ITEM_POWER_BREAD,
    ITEM_COOKIE, ITEM_APPLE, ITEM_HARD_NUT, ITEM_MINT, ITEM_LUCKY_PEPPER,
    ITEM_SMOKE_BOMB, ITEM_SLEEP_BOMB, ITEM_GAME_TICKET, ITEM_LUCKY_MEDAL,
    ITEM_SACRED_FEATHER, ITEM_OIL_DROP, ITEM_WEASELS_CLAW, ITEM_BRAMBLE_SEED,
    ITEM_CRYSTAL_POWDER,
};
// clang-format on

#if GS_EXPANDED
// A password's bytes by level, before its checksum.
static const Uint8 CodeBytes[] = {
    PASSWORD_GOLD_BYTES - PASSWORD_CRC_BYTES,
    PASSWORD_SILVER_BYTES - PASSWORD_CRC_BYTES,
    PASSWORD_BRONZE_BYTES - PASSWORD_CRC_BYTES,
};
// Where the save keeps a password: bytes of MainRoutineStateWork no code names, the first run
// and then the second, whose last byte is the level plus one (0: none kept).
#define CODE_FIRST_RUN  sizeof(MainRoutineStateWork.unusedAfterWheelsPrizes)
#define CODE_LEVEL_BYTE (sizeof(MainRoutineStateWork.unusedAfterTransferredCoins) - 1)

// Keeps a password's bytes of the given level in the game's state, which the save holds.
static void scCodeStore(const Uint8 *data, Sint32 level)
{
    MAIN_ROUTINE_STATE *state = &MainRoutineStateWork;
    Sint32              i;

    for (i = 0; i < CodeBytes[level]; i++)
    {
        if (i < (Sint32)CODE_FIRST_RUN)
            state->unusedAfterWheelsPrizes[i] = data[i];
        else
            state->unusedAfterTransferredCoins[i - CODE_FIRST_RUN] = data[i];
    }
    state->unusedAfterTransferredCoins[CODE_LEVEL_BYTE] = level + 1;
}

// Reads the kept password into data. Returns its level, or -1 when the file keeps none.
static Sint32 scCodeStored(Uint8 *data)
{
    MAIN_ROUTINE_STATE *state = &MainRoutineStateWork;
    Sint32              level = state->unusedAfterTransferredCoins[CODE_LEVEL_BYTE] - 1;
    Sint32              i;

    if (level < PASSWORD_LEVEL_GOLD || level > PASSWORD_LEVEL_BRONZE)
        return -1;
    for (i = 0; i < CodeBytes[level]; i++)
    {
        if (i < (Sint32)CODE_FIRST_RUN)
            data[i] = state->unusedAfterWheelsPrizes[i];
        else
            data[i] = state->unusedAfterTransferredCoins[i - CODE_FIRST_RUN];
    }
    return level;
}

// Turns a password's bytes, its checksum included, into symbols as The Broken Seal's File Screen
// does (its scFileScreenEncodePassword): the bytes are masked with the last one, taken six bits
// at a time, every ninth symbol followed by the sum of its row, and each symbol offset by its
// place. Returns the symbol count.
static Sint32 scCodeEncode(Uint8 *data, Sint32 size, Uint8 *out)
{
    Sint32 xorKey       = data[size - 1];
    Sint32 symbolCount  = 0;
    Sint32 inputBit     = 0;
    Sint32 inputIndex   = 0;
    Sint32 groupSum     = 0;
    Sint32 groupSymbols = 0;
    Sint32 i, j, symbol, srcBit;

    for (i = 0; i != size - 1; i++)
        data[i] ^= xorKey;
    do
    {
        symbol = 0;
        for (j = 0; j != 6; j++)
        {
            srcBit = (data[inputIndex] >> (7 - inputBit)) & 1;
            inputBit++;
            if (inputBit == 8)
            {
                inputBit = 0;
                inputIndex++;
            }
            symbol |= srcBit << (5 - j);
            if (inputIndex == size)
                break;
        }
        groupSymbols++;
        out[symbolCount++]  = symbol;
        groupSum           += symbol;
        if (groupSymbols == PASSWORD_SYMBOLS_PER_ROW - 1)
        {
            out[symbolCount++] = groupSum & PASSWORD_SYMBOL_MASK;
            groupSum           = 0;
            groupSymbols       = 0;
        }
    } while (inputIndex != size);
    for (i = 0; i != symbolCount; i++)
        out[i] = (out[i] + i) & PASSWORD_SYMBOL_MASK;
    return symbolCount;
}

// Shows a password of the given level: its checksum is added to data, which has room for it, the
// whole is turned into symbols and those into the letters the entry screen draws.
static void scCodeShow(Uint8 *data, Sint32 level)
{
    Sint32 size = CodeBytes[level];
    Sint32 count, i;
    Uint16 crc, glyph[4];

    crc            = scClearCalculatePasswordCrc16(size, data);
    data[size]     = crc >> 8;
    data[size + 1] = crc;
    count          = scCodeEncode(data, size + PASSWORD_CRC_BYTES, ClearPasswordText);
    for (i = 0; i < count; i++)
    {
        scClearGetPasswordCharacter(ClearPasswordText[i], glyph);
        ClearPasswordText[i] = glyph[0];
    }
    mnCodeViewRun(ClearPasswordText, count);
}
#endif
