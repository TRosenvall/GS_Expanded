#ifndef ALCHEMY_BOOK1_SCENE_IDS_H
#define ALCHEMY_BOOK1_SCENE_IDS_H

/// @file
/// Book 1's scene numbers: The Broken Seal's scenes, which follow The Lost
/// Age's own in gScenes (field/scenes.s). Only the expanded build has them.

#include "types.h"

/// Starts a new game as Book 1 (game/game_units.c).
void gmBook1StartNewGame(void);
/// Ends Book 1's prologue: the party three years later (game/game_units.c).
void gmBook1EndChildhood(void);

/// Book 1's interludes, in place of The Broken Seal's Title scene
/// (book1/scene/b1_title.c).
extern char SceneIdB1Title;
#define SCENE_B1_TITLE ((Sint32)&SceneIdB1Title)
// Book 1's Title scene's entrances of the expanded build's own: The Broken Seal's staff credits
// chosen from the New Game menu, after which the File Screen returns, and after Book 2's
// epilogue, after which the finished game is saved. The book's own ending no longer plays them.
// The Broken Seal's flags the Clear scene reads of a Book 1 file: Colosso holds the party's
// equipment, and the party is in the Battle Arena.
#define BOOK1_FLAG_COLOSSO_HOLDS_EQUIPMENT 0x952
#define BOOK1_FLAG_IN_BATTLE_ARENA         0x17e
extern char SceneIdB1BattleArena;
#define B1_TITLE_CREDITS_VIEWED       20
#define B1_TITLE_CREDITS_AFTER_BOOK_2 21

extern char SceneIdB1Vale;
#define SCENE_B1_VALE ((Sint32)&SceneIdB1Vale)
/// Vale's plaza, where the village sees Isaac and Garet off.
extern char SceneIdB1ValePlaza;
#define SCENE_B1_VALE_PLAZA ((Sint32)&SceneIdB1ValePlaza)
/// Isaac's house, where Book 1 starts: his mother wakes him on the night of
/// the storm.
extern char SceneIdB1CottageRoomsB;
#define SCENE_B1_COTTAGE_ROOMS_B ((Sint32)&SceneIdB1CottageRoomsB)
/// The entrance a new Book 1 game takes there, The Broken Seal's
/// COTTAGE_ROOMS_B_FROM_VALE_PLAZA_SOUTHEAST.
#define B1_COTTAGE_ROOMS_B_NEW_GAME 20

extern char SceneIdB1WorldMap;
#define SCENE_B1_WORLD_MAP ((Sint32)&SceneIdB1WorldMap)
// The Broken Seal's WORLD_MAP_FROM_FILE_SCREEN: the epilogue after the finished book's save.
#define BOOK1_WORLD_MAP_FROM_FILE_SCREEN 72

extern char SceneIdB1SolSanctumPsynergyStone;

extern char SceneIdB1SolSanctumMaze;

extern char SceneIdB1CottageRoomsA;

extern char SceneIdB1Vault;

extern char SceneIdB1LogRoomsA;

extern char SceneIdB1StoneRooms;

extern char SceneIdB1VaultRevisit;

extern char SceneIdB1LogRoomsB;

extern char SceneIdB1ValeCaveMouth;

extern char SceneIdB1ValeCaveKite;

extern char SceneIdB1ValeCaveLogs;

extern char SceneIdB1VaultCavePassage;

extern char SceneIdB1VaultCaveVambrace;

extern char SceneIdB1VaultCaveMouth;

extern char SceneIdB1GomaCaveEntrance;

extern char SceneIdB1GomaCavePond;

extern char SceneIdB1GomaCavePillar;

extern char SceneIdB1GomaCaveStream;

extern char SceneIdB1GomaCaveBridge;

extern char SceneIdB1Bilibin;

extern char SceneIdB1CottageRoomsC;

extern char SceneIdB1BilibinTreasury;

extern char SceneIdB1McCoyPalace;

extern char SceneIdB1McCoyPalaceGrounds;

extern char SceneIdB1BilibinBarricade;

extern char SceneIdB1Kolima;

extern char SceneIdB1LogRoomsC;

extern char SceneIdB1KolimaTunnel;

extern char SceneIdB1KolimaBridge;

extern char SceneIdB1KolimaForestEntrance;

extern char SceneIdB1KolimaForestGlade;

extern char SceneIdB1KolimaForestCliff;

extern char SceneIdB1KolimaForestFloodgate;

extern char SceneIdB1KolimaForestTree;

extern char SceneIdB1TreeRooms;

extern char SceneIdB1TretTreeBranch;

extern char SceneIdB1BilibinCaveIce;

extern char SceneIdB1BilibinCaveRapier;

extern char SceneIdB1BilibinCaveEntrance;

extern char SceneIdB1Imil;

extern char SceneIdB1IceRooms;

extern char SceneIdB1ImilFallsCave;

extern char SceneIdB1MercuryLighthouseEntrance;

extern char SceneIdB1MercuryLighthouseLower;

extern char SceneIdB1MercuryLighthouseMiddle;

extern char SceneIdB1MercuryLighthouseUpper;

extern char SceneIdB1MercuryLighthouseExterior;

extern char SceneIdB1MercuryLighthouseAerie;

extern char SceneIdB1FuchinTempleGrounds;

extern char SceneIdB1LacquerRoomsA;

extern char SceneIdB1FuchinFallsCaveEntrance;

extern char SceneIdB1FuchinFallsCaveZephyr;

extern char SceneIdB1FuchinFallsCaveDragonsEye;

extern char SceneIdB1FuchinFallsCaveArcticBlade;

extern char SceneIdB1FuchinFallsCaveOrbOfForce;

extern char SceneIdB1FuchinFallsCaveDragonStatue;

extern char SceneIdB1SolSanctumLunaSolRooms;

// A test start that needs no rebuild: a scene number and an entrance, which a test tool writes
// over these two halfwords of the built ROM (the symbol's address is in the build's map). A new
// Book 1 game then starts there with the party as it leaves the prologue and no random battles.
// The build itself leaves BOOK1_TEST_START_NONE, the game's own start.
#define BOOK1_TEST_START_NONE 0xffff
// The scene, its entrance, two flags to set, and a place in pixels (x, z; 0, 0 for the entrance's)
// to stand at instead, kept as a party returning from battle keeps its place.
extern const volatile Uint16 Book1TestStart[6];
// More flags for the test start, after the pack's own start. A flag with BOOK1_TEST_FLAG_AS_NUMBERED
// is one of The Lost Age's, by its own number (a plain one is Book 1's, kept where a Free Roam file
// keeps it); with BOOK1_TEST_FLAG_CLEAR as well it is cleared, not set.
#define BOOK1_TEST_FLAG_COUNT       64
#define BOOK1_TEST_FLAG_AS_NUMBERED 0x8000
#define BOOK1_TEST_FLAG_CLEAR       0x4000
extern const volatile Uint16 Book1TestFlags[BOOK1_TEST_FLAG_COUNT];

/// Where a new Book 1 game starts. Define B1_DEBUG_START_SCENE (and
/// B1_DEBUG_START_ENTRANCE) before this header to start somewhere else while
/// testing.
// What a test start does to the new game first: nothing, for the game's own start. To test the
// World Map as the party first sees it, start at SCENE_B1_WORLD_MAP, entrance 1, with
//     gmBook1EndChildhood(); gmPartyAddMember(GARET); syGameFlagSet(FLAG_NO_ENCOUNTERS);
#ifndef B1_DEBUG_START_SETUP
#define B1_DEBUG_START_SETUP                                                                       \
    do                                                                                             \
    {                                                                                              \
    } while (0)
#endif

#ifndef B1_DEBUG_START_SCENE
#define B1_DEBUG_START_SCENE SCENE_B1_COTTAGE_ROOMS_B
#define B1_DEBUG_START_ENTRANCE B1_COTTAGE_ROOMS_B_NEW_GAME
#endif

#endif
