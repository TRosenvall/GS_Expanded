// Book 1's Title scene: The Broken Seal's own (games/tbs/src/scene/title.c), compiled here with
// its title intro, for the entrances the story sends the party to.
//
// - From Vale's plaza, at the end of the prologue (TITLE_FROM_VALE_PLAZA): The Broken Seal's title
//   intro without its prompt (the view rising up the peak to the sun, then the title picture for
//   five seconds), after which the childhood ends and the party wakes in Vale three years later.
//   The intro is The Broken Seal's own code (its menu/title_intro.c), compiled into this scene.
// - From the Lemurian ship (the ending): The Broken Seal's staff credits, then the save of the
//   finished game. From the World Map: "To Be Continued".

#include "book1/prelude.h"
#include "game/game.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "book1/scene_ids.h"
#include "b1_world.h"

// The title intro's functions that are used before they are defined.
Sint32 scB1TitleShowTitleScreen(Sint32 prompt);
void   scB1TitleLoadIntroBackgrounds(void);
void   scB1TitleUpdateIntroSprites(void);
void   scB1TitlePaletteFadeInit(void);
void   scB1TitlePaletteFadeSetCurrent(Sint32 mode, Sint32 selectedPalettes);
void   scB1TitlePaletteFadeStart(Sint32 ticks);
void   scB1TitlePaletteFadeUpdate(void);
void   scB1TitlePaletteFadeBuildColors(Uint32 mode, Uint16 *src, Uint16 *dest,
                                       Sint32 selectedPalettes);
Sint32 scB1TitlePaletteFadeClampChannel(Sint32 value);
Sint32 scB1TitlePaletteFadeClampShiftedChannel(Sint32 value);
// The "Press Start" prompt's tiles, which the story's showing of the intro never draws.
#define B1TitlePromptTiles ((Uint8 *)0)

// The Broken Seal's names the intro uses that this engine spells otherwise or lacks.
// The credits' picture decoder, the engine's own, which The Broken Seal's credits copy to RAM.
extern const Uint8 mnCreditsDecodeBackgroundCode[];
#define OBJ_Y_RANGE              256
#define RamMapGridMetatileBuffer RamMapMetatileBuffer
#define OFFSCREEN_TILE           511
#define LOGO_PALETTE_COLORS      224
// The palette fade's curves, defined after their use.
extern Uint16 TitlePaletteFadeChannelCurve[32];
extern Uint16 TitlePaletteFadeChannelCurveLight[32];
extern Uint16 TitlePaletteFadeChannelCurveContrast[32];
#define SCREEN_TILE_BYTES        (DISPLAY_TILE_HEIGHT * DISPLAY_TILE_WIDTH * TILE_SIZE_8BPP)

#include "../../../../book1/src/scene/shared/b1_title_intro.c"

// The staff credits: The Broken Seal's menu/credits.c. What it shares with the engine: the flash
// library's cells it borrows for its scroll (as The Lost Age's credits do), the picture decoder it
// copies to RAM and the credits' font, which The Lost Age kept, and the battle backdrops it shows.
extern Uint32      FlashNumRemainingBytes, FlashWork, ProgramFlashSectorWork, WaitForFlashWriteWork;
void               mnCreditsDecodeBackground();
extern Uint8       CreditsDecodeBackgroundCodeSize[];
extern const Uint8 DisplayScrollFont[];
#define CreditsFont                         DisplayScrollFont
// The scroll's position in pixels, in the low half of WaitForFlashWriteWork.
#define CreditsScrollPosition               (*(Uint16 *)&WaitForFlashWriteWork)
#define HEAP_SLOT_RAM_CODE_TEMP             HEAP_SLOT_RAM_CODE
// Two screen block entries as one word (The Broken Seal's definitions.h).
#define MAP_ENTRY_PAIR(left, right)         ((right) << 16 | (left))
#define BATTLE_BACKGROUND_COLORS            (8 * PALETTE_COLORS)
#define RESOURCE_GOMA_CAVE_BACKDROP         RESOURCE_B1_GOMA_CAVE_BACKDROP
#define RESOURCE_FUCHIN_FALLS_CAVE_BACKDROP RESOURCE_IMIL_FUCHIN_FALLS_BACKDROP
#include "../../../../book1/src/scene/shared/b1_credits.c"

// Stops the credits' scroll: its three events, which point into this overlay, and its sprite
// buffer. The Broken Seal left them to the scene change; this engine keeps events across one.
static void scB1CreditsStop(void)
{
    syCloseEvent(scB1CreditsUpdateTextSprites);
    syCloseEvent(scB1CreditsDrawEnteringLine);
    syCloseEvent(scB1CreditsScrollBackgrounds);
    syHeapRelease(SCROLL_OBJECTS);
    // The scroll wrote its sprites straight to OAM, where the last lines would stay: each entry is
    // switched off (attribute 0's disable bit).
    {
        volatile Uint16 *attribute = (volatile Uint16 *)OAM;
        Sint32           i;

        for (i = 0; i < 128; i++)
            attribute[i * 4] = 0x0200;
    }
}

// The scene itself: The Broken Seal's title.c (tools/gs-book1/port_scenes.py's copy).
// The Broken Seal's names for it (its scene/title.h and menu/menu.h).
typedef struct TITLE_SPR
{
    // [0] the queue link syOAMAddSpriteAtDepth writes; [1] OAM attributes 0 and 1; [2] attribute 2.
    Uint32 attribute[3];
} TITLE_SPR;
typedef struct SCROLL_PAIR
{
    Uint16 x; // pixels
    Uint16 y; // pixels
} SCROLL_PAIR;
#define LOGO_BGCNT      (BGCNT_PRIORITY(1) | BGCNT_256_COLORS | BGCNT_SCREEN_BASE(6))
#define LOGO_MAP        ((Uint16 *)BG_SCREEN_BLOCK(6))
#define LOGO_FIRST_TILE 416
#define LOGO_TILES      (BG_CHAR_BLOCK(0) + LOGO_FIRST_TILE * TILE_SIZE_8BPP)
extern SCENE_ENTRANCE ScreenEntrances[];
// The variables The Broken Seal keeps in title_bss.s: the lettering's reveal tick and its sprites.
Sint16    TitleRevealTick;
TITLE_SPR TitleSprites[18];
#include "../../../../book1/src/scene/shared/b1_title_scene.c"

// The Lost Age's scenes prepare their map before the party is placed; this one has none.
Sint32 scPrepareMap(void)
{
    return 0;
}
