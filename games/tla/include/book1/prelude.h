#ifndef BOOK1_PRELUDE_H
#define BOOK1_PRELUDE_H

// What every Book 1 scene source starts with (tools/gs-book1/port_scenes.py): The Lost Age's
// declarations for what The Broken Seal's scenes take from headers this engine does not have, and
// The Broken Seal's names for what The Lost Age calls differently.

// A Book 1 scene copies rectangles of its map by its own grid's columns and rows. On a joined map
// (field/seam.h) its cells are elsewhere in the grid, so every such copy goes through the engine's
// fdSeam routines, which find them; on any other map they do what the routines named here do.
#define fdMapGridCopyMetatileTilesIndicesRect scSeamCopyTilesIndicesRect
#define fdMapCopyMetatileAttributeRect        scSeamCopyAttributeRect
#define fdMapGridCopyDrawnPicturesRect        scSeamCopyDrawnPicturesRect
#define fdMapCopyRawMetatilesRect             scSeamCopyRawMetatilesRect
#define fdMapCopyMetatilesRect                scSeamCopyMetatilesRect
#define fdMapGridPlayMapEdit                  scSeamPlayMapEdit

#include "area_ids.h"
#include "flags.h"
#include "scene_ids.h"
#include "sounds.h"
#include "sprite_ids.h"
#include "game/game.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "field/actor.h"
#include "field/actor_script.h"
#include "field/field_blend.h"
#include "field/field_psynergy_state.h"
#include "field/map_grid.h"
#include "field/scene_tables.h"
#include "field/sprite.h"
#include "field/weather.h"
#include "field/field_effect.h"
#include "graphics/glyph.h"
#include "graphics/palette_buffers.h"
#include "scene/scene.h"
#include "shop/shop.h"
#include "b1_encounter_zones.h" // The Broken Seal's zone numbers, the rows of Book 1's zone table
#include "window/menu_list.h"
#include "window/window.h"
#include "field/scene.h" // Book 1's own: the scene region and position types
#include "field/line_scroll.h" // Book 1's own: the line scroll's state, by The Broken Seal's names

// The party's leader, the first actor (The Broken Seal's name for it).
enum
{
    ACTOR_PARTY_LEADER = 0
};

// An actor placed only while its place is in view (fdAssignViewFlags).
enum
{
    CONDITION_IN_VIEW = 0
};

// A watching actor that keeps its own motion (fdActorWatchAndStartScript's target).
enum
{
    ACTOR_WATCH_KEEP_MOTION = 0x10000
};

// The last actor id a scene places: The Lost Age's treasure spots take the ids from
// FIELD_TREASURE_ACTOR on (The Broken Seal places actors up to id 65, this engine up to 63).
enum
{
    ACTOR_LAST_ID = FIELD_TREASURE_ACTOR - 1
};

// fdActorSetBlendMode's modes, which The Lost Age passes as the OAM's own.
enum
{
    ACTOR_BLEND_NORMAL      = OBJ_MODE_NORMAL,
    ACTOR_BLEND_TRANSLUCENT = OBJ_MODE_SEMI_TRANSPARENT
};

// An exit into a battle: exit kind `exit` fights formation `group` (The Lost Age's exit words and
// ENGINE_BATTLE are The Broken Seal's).
#define EXIT_TO_BATTLE(exit, group) (((Uint32)(exit) << 20) + ((Uint32)(group) << 12) + ENGINE_BATTLE)

// The movement type whose script clears an actor's sprite and collision flags, by The Broken
// Seal's name.
#define MOVEMENT_TYPE_RESET_ACTION MOVEMENT_TYPE_CLEAR_COLLISION

// The Broken Seal's names for constants The Lost Age has under another.
#define PALETTES_SPRITES           PALETTES_OBJECTS
#define PALETTE_TINT_DIM           PALETTE_TINT_WARM
#define PALETTE_TINT_DIMMER        PALETTE_TINT_WARM_DARK

// The Broken Seal's names for functions The Lost Age has under another.
#define gmFlagGet                   syGameFlagGet
#define gmFlagSet                   syGameFlagSet
#define gmFlagClear                 syGameFlagClear
#define syImportGameFlagSet         syGameFlagSet // a second import of the same stub
#define fdCameraWaitForMove()       fdCameraWaitForArrival()
#define syFieldActorCreate          scFieldActorCreate
#define syFieldActorSetMoveTargetFX scFieldActorSetMoveTargetFX
#define syFieldActorSetMoveTarget   scFieldActorSetMoveTarget
#define fdActorSetColorMode         fdActorSetSpriteColorMode
#define syRandomNext()              syRandom()
#define syMathRemainderUnsigned(a, b) ((Uint32)(a) % (Uint32)(b))
#define sySetOrUpdateTickEvent      sySetTickEvent
#define syFieldActorWatchAndStartScript fdActorWatchAndStartScript
#define syFieldActorCheckMovementCollision(actor, pos) fdMapGridCheckCollision(actor, (struct POS *)(pos))
#define fdScriptAppendActorPlacements(table) fdScriptSpawnActorsAfterLast((Sint32)(table))
#define fdPsynergyStopCasterUpdate  fdBattleEffectStopMainActor
#define fdMapGridCopyMetatileAttributeRect fdMapCopyMetatileAttributeRect
#define fdMapGridScrollStateView    fdMapStateView
// The Broken Seal's fdSetMetatileBehaviorAt takes whole pixels; The Lost Age's inline of the same
// name takes 16.16 pixels, as the function under both does.
#define fdSetMetatileBehaviorAt(layer, x, z, behavior)                                             \
    fdMapGridSetMetatileBehaviorAt(layer, toFIXED(x), toFIXED(z), behavior)

// A metatile's behavior, as The Broken Seal numbers it. The Broken Seal says with a behavior what
// The Lost Age says with a metatile's attribute bits: a jump, a ledge, a climb, hazardous ground,
// the second battle zone. A converted map has them translated (tools/gs-book1/convert_maps.py);
// a scene that reads or changes a metatile in play goes through these, which translate the same
// way, so that a log set afloat is a jump to this engine too.
#define BOOK1_BEHAVIOR_BITS                                                                        \
    (MAP_METATILE_SECOND_ZONE | MAP_METATILE_HAZARD | MAP_METATILE_LEDGE | MAP_METATILE_CLIMBABLE  \
     | MAP_METATILE_JUMP)
static inline void scB1SetMetatileBehavior(MAP_METATILE *metatile, Sint32 behavior)
{
    Sint32 code = behavior;
    Sint32 bits = 0;

    switch (behavior)
    {
        case 240:
        case 241: code = 0, bits = MAP_METATILE_SECOND_ZONE; break;
        case 249: code = METATILE_BEHAVIOR_JUMP_FORWARD; break; // a landing that jumps again
        case 250: code = 0, bits = MAP_METATILE_HAZARD; break;
        case 251: code = METATILE_BEHAVIOR_CLOAK; break;
        case 252: code = 0, bits = MAP_METATILE_LEDGE; break;
        case 253: code = 0, bits = MAP_METATILE_CLIMBABLE; break;
        case 254: code = 0, bits = MAP_METATILE_JUMP; break;
    }
    metatile->collisionCode = code;
    metatile->attributeB    = (metatile->attributeB & ~BOOK1_BEHAVIOR_BITS) | bits;
}
static inline Sint32 scB1GetMetatileBehavior(const MAP_METATILE *metatile)
{
    if (metatile->attributeB & MAP_METATILE_JUMP)
        return 254;
    if (metatile->attributeB & MAP_METATILE_CLIMBABLE)
        return 253;
    if (metatile->attributeB & MAP_METATILE_LEDGE)
        return 252;
    if (metatile->attributeB & MAP_METATILE_HAZARD)
        return 250;
    if (metatile->collisionCode == METATILE_BEHAVIOR_CLOAK)
        return 251;
    if (metatile->collisionCode == METATILE_BEHAVIOR_JUMP_FORWARD)
        return 249;
    return metatile->collisionCode;
}
// The metatile of a layer at (x, z) in 16.16 pixels, as fdMapGridSetMetatileBehaviorAt finds it.
static inline MAP_METATILE *scB1MetatileAt(Uint32 layer, FIXED x, FIXED z)
{
    MAP_STATE *state = RamHeapSlots->mapGrid;

    if (state == NULL)
        return NULL;
    return state->layers[layer & 3].metatiles + FIELD_METATILE(x) + FIELD_METATILE(z) * MAPGRID_SIZE;
}
static inline void scB1SetMetatileBehaviorAt(Uint32 layer, FIXED x, FIXED z, Sint32 behavior)
{
    MAP_METATILE *metatile = scB1MetatileAt(layer, x, z);

    if (metatile != NULL)
        scB1SetMetatileBehavior(metatile, behavior);
}
static inline Sint32 scB1GetMetatileBehaviorAt(Uint32 layer, FIXED x, FIXED z)
{
    MAP_METATILE *metatile = scB1MetatileAt(layer, x, z);

    return metatile != NULL ? scB1GetMetatileBehavior(metatile) : 0;
}
#define fdMapGridSetMetatileBehaviorAt scB1SetMetatileBehaviorAt
#define fdMapGridGetMetatileBehaviorAt scB1GetMetatileBehaviorAt
// The Broken Seal's item picker chooses an item to drop.
#define mnItemPickerRun(unit, slot) mnItemPickerRunToDrop(unit, slot)
// Clears the field's busy flag and ends Reveal. The Lost Age's routine ends its ring of light and
// Sand as well unless told to skip them: bits 1 and 2 of field_mode_items.c's PSYNERGY_END_SKIP.
#define fdEndBusyAndReveal()        fdScriptEndLastingPsynergy((1 << 1) | (1 << 2))
// A movement type is passed as a script is.
#define fdActorSetMovementTypeById(actorId, movement)                                              \
    fdActorSetMovementTypeById(actorId, (const void *)(movement))
// A scene's own copy of the effect spawner (scene/shared/field_effect_spawn.c, Book 1's own).
#define fdEffectSpawn               scFieldEffectSpawn
// The Broken Seal's rain is The Lost Age's fdGroundParticlesStart; The Lost Age's own
// fdWeatherStartRain is another effect. The import list names it scBook1WeatherStartRain, since two
// of The Lost Age's scenes define an fdGroundParticlesStart of their own.
#define fdWeatherStartRain()        scBook1WeatherStartRain()

void scBook1WeatherStartRain(void);

// Adds two units to the party and announces them together, as The Lost Age's
// fdScriptAddTwoPartyMembers does within the main image.
static inline void fdScriptAddPartyMemberPair(Sint32 first, Sint32 second)
{
    gmPartyAddMember(first);
    gmPartyAddMember(second);
    mnPartyShowPairJoinedMessage(first, second);
}

// Holds an item's picture up over the leader, as when the party finds it.
static inline void gmItemShowFound(Sint32 item, Sint32 flags)
{
    fdItemDisplayShowItem(item, flags);
}

// Skips `count` of the script's lines.
static inline void fdScriptSkipMessages(Sint32 count)
{
    FieldStateWork->msg += count;
}

#define syFieldMenuArrowCreate      mnArrowCreate
#define syFieldMenuArrowSetPos      mnArrowSetPos

// The same, by the names The Broken Seal's sources took on 30 November 2026 (its scenes' own
// inlines are sc..., and its ticks are ticks).
#define scFieldActorWatchAndStartScript fdActorWatchAndStartScript
#define scFieldActorCheckMovementCollision(actor, pos) fdMapGridCheckCollision(actor, (struct POS *)(pos))
#define scFieldGameFlagSetByte      syGameFlagSetByte
#define scFieldActorJumpDownLedge   fdActorJumpDownLedge
#define scFieldMenuArrowCreate      mnArrowCreate
#define scFieldMenuArrowSetPos      mnArrowSetPos
#define scFieldActorSetDestinationOffset fdActorSetDestinationOffsetById
#define fdPsynergyCancel            fdPsynergyStopMindReadWave
#define fdMapGridCopyMetatileTilesRect fdMapGridCopyMetatileTilesIndicesRect
#define scLineScrollInitWave        fdLineScrollInitWave
// An actor's script parameter and footprint side, which The Lost Age's ACTOR still names timer and
// userValue.
#define scriptParameter             timer
#define footprintSide               userValue
// An OAM attribute's matrix number, and a vector's three coordinates, as The Broken Seal's
// system headers have them.
#define OBJ_MATRIX(n)               OBJ_AFFINE_MATRIX(n)
static inline const Sint32 *syVector3Coordinates(const VECTOR3 *vector)
{
    return &vector->x;
}
// The script word a scene's own code reads (The Broken Seal's field/actor_script.h).
#define SW_SCENE_WORD               23

// Names The Lost Age's headers declare for routines of its own that The Broken Seal's scenes
// define differently, each scene its own copy: Book 1's scenes keep theirs under another name.
#define scSetActorSpritePriority        scB1SetActorSpritePriority
#define scPlaceTranslucentBlackActorFX  scB1PlaceTranslucentBlackActorFX
#define scMapGridFillCollisionRectangle scB1MapGridFillCollisionRectangle

// The Broken Seal's names for variables and constants.
#define PerPush                     PerWork.push
#define PerRepeat                   PerWork.repeat
#define PaletteFadeState            ((PALETTE_FADE *)RamHeapSlots->paletteFade)
#define BLUE_SHIFT                  RGB_BLUE_SHIFT
#define GREEN_SHIFT                 RGB_GREEN_SHIFT
#define ANIM_LEADER_STRIDE          ANIM_LEADER_SWING
#define WeatherStateWork            ((WEATHER_STATE *)RamHeapSlots->weather)
// Sol Sanctum's floating lights keep their state in The Broken Seal's heap slot 33, which is this
// engine's unusedAfterPaletteFade: no code of The Lost Age's allocates or reads it, and a scene
// change clears it with the others.
#define HEAP_SLOT_SOL_SANCTUM_LIGHTS offsetof(HEAP_SLOTS, unusedAfterPaletteFade)

// Writes a value to a 16-bit register, as The Broken Seal's macro does.
#ifndef IO_WRITE16
#define IO_WRITE16(v, reg)                                                                         \
    do                                                                                             \
    {                                                                                              \
        Uint32 value_ = (v);                                                                       \
        *(reg)        = value_;                                                                    \
    } while (0)
#endif

// A facing in the northern quarter, between northwest and northeast.
#define FACING_IS_NORTH(facing)                                                                    \
    ((Uint32)((facing) - (FACING_NORTHWEST + 1)) <= FACING_NORTHEAST - FACING_NORTHWEST - 2)

// The large things the party rolls, a table each scene with any holds
// (scene/shared/pushed_actor_tables.c).
extern Uint32 PushedActorRectangleKinds[];

// The one way into Sol Sanctum's Elemental Star room, which the room and its eruption each hold
// (scene/shared/sol_sanctum_star_room_entrances.c).
extern SCENE_ENTRANCE SolSanctumStarRoomEntrances[];

// Sol Sanctum's statue scene's three strips of cloud, packed, which its overlay links from an
// object of its own (games/book1/tbs/src/graphics/sol_sanctum_statue/rows.list.s).
extern Uint8 SolSanctumStatueSpriteRowsGraphics[];

// The World Map scene's names.
#include "menu/menu.h"
#include "game/game_flags.h"
#define fdWorldMapUnfreeze          fdWorldMapReloadPendingAreaGraphics
#define fdSetWorldMapGridTile       fdSetWorldMapWindowMetatileTile
#define syFieldGameFlagGetByte      scFieldGameFlagGetByte
#define syFieldGameFlagSetByte      syGameFlagSetByte
// Carried through the air (a sandstorm, the drop onto the World Map): The Broken Seal runs only its
// key check, so the menus and shortcuts still answer. The Lost Age has no mode of that name, but any
// mode past LEADER_MOVEMENT_NONE gets ActorKeyCheckScript (fdActorStartMovementModeScript).
// LEADER_MOVEMENT_KEYS is wall climbing, which reads no menu or shortcut key.
#define LEADER_MOVEMENT_AIRBORNE    (LEADER_MOVEMENT_NONE + 1)
#define TRANSITION_CENTER_LINE      TRANSITION_CENTRE_LINE
#define CENTER_LINE_STEADY          CENTRE_LINE_STEADY
// The item both games have at this number, by The Broken Seal's name for it.
#define ITEM_BLACK_ORB              ITEM_BLACK_CRYSTAL

// The lighthouse whose lighting the World Map shows from afar.
typedef enum WORLD_MAP_LIGHTHOUSE
{
    WORLD_MAP_LIGHTHOUSE_MERCURY,
    WORLD_MAP_LIGHTHOUSE_VENUS,
} WORLD_MAP_LIGHTHOUSE;

// Vault's names.
#include "window/window.h"
// The window state's heap block, which The Broken Seal names as a variable.
#define WindowStateWork               ((Uint8 **)&RamHeapSlots->windowState)
#define WINDOW_STATE_MIND_READ_OFFSET offsetof(WIN_STATE, mindRead)
#define WINDOW_STATE                  ((WIN_STATE *)WindowStateWork[0])
// A sprite row with no pictures, for which The Broken Seal makes no sprite; here the blank sprite.
#define SPRITE_NO_IMAGE               SPRITE_BLANK
// The puddle sprite's animation of the still ice pillar (The Broken Seal's sprite_ids.h).
#define PUDDLE_ANIMATION_PILLAR       5
// An examine cue that finds a Mimic (The Broken Seal's scene_tables.h); the engine makes these
// containers (fdBook1SceneItemGetRows).
#define FIND_MIMIC                    0x00500000
#include "battle/battle.h"
// Tables and variables their scenes use before defining them.
extern SCENE_ENTRANCE SceneFallbackEntrances[];
extern Uint16         LogRoomsACorneredTicks;

// Goma Cave to Kolima Forest.
#define PerData                           PerWork.data
#define ScreenTransitionStateWork         (RamHeapSlots->screenTransition)
#define fdScreenTransitionStartHeldWindow fdScreenTransitionStartWindowHeld
#define RamMapGridMetatileBuffer          RamMapMetatileBuffer
#define MapGridMetatileBuffer             RamMapMetatileBuffer
#define RamMetatileTiles                  RamMapBlocks
#define MAPGRID_METATILE_TILES_ID_MASK    0x00000fff
#define MAPGRID_ROW_SHIFT                 7
// The Broken Seal's actor slots: its scenes' loops over the placed actors stop at its own count.
#define ACTOR_ID_COUNT                    66
// The three scripts a scene's own effect spawner picks from (The Broken Seal's field_effect.h).
typedef struct EFFECT_DURATION_SCRIPTS
{
    const Sint32 *script[3];
} EFFECT_DURATION_SCRIPTS;

// Bilibin Cave, Imil, Fuchin Falls, Mercury Lighthouse and Fuchin Temple.
#define EXIT_METATILE_BEHAVIOR_OFFSET       50
#define FACING_NEAREST_EIGHTH(facing)       (((facing) + TRIG_TURN / 16) & 0xe000)
#define PSYNERGY_SCRIPT_PLAYS_CAST          0x400
#define PUDDLE_ANIMATION_PUDDLE             1
#define PUDDLE_ANIMATION_FREEZE             2
#define PUDDLE_ANIMATION_LOW_ICE            3
#define PUDDLE_ANIMATION_MELT               6
// The leader's bathing pose, by The Broken Seal's number for it.
#define ANIM_LEADER_BATHE                   18
#define syFieldActorJumpDownLedge           fdActorJumpDownLedge
#define syImportActorSetPos                 fdActorSetPosFX
#define MAPGRID_METATILES                   ((MAP_METATILE *)RamMapMetatileBuffer)
Sint32 scActorFindNearestFloatingPlatform(void);
// A heap slot's block, by the slot's place in HEAP_SLOTS.
#define HEAP_SLOT_BLOCK(n)                  (*(void **)((Uint8 *)RamHeapSlots + (n)))
// The Broken Seal's scene slots, in slots no code of The Lost Age's allocates or reads.
#define HEAP_SLOT_MERCURY_LIGHTHOUSE_LIGHTS offsetof(HEAP_SLOTS, unusedAfterLineScroll)

// Mogall Forest to Venus Lighthouse.
#include "window/screens.h"
#define TREASURE_SPOT_FIRST_ID     100
#define EXAMINE_CHEST_FACING(facing) (EXAMINE_CUE(EXAMINE_CHEST) | CUE_FLAG_FACING | (facing))
#define PARTICLE_ANIMATION_SHRINK           1
#define PARTICLE_ANIMATION_GROW_AND_FLICKER 6
#define ANIM_LEADER_FALL           36
#define OBJ_Y_RANGE                256
// Values that differ by language (The Broken Seal's tbs_edition.h).
#if LANGUAGE == LANGUAGE_GERMAN || LANGUAGE == LANGUAGE_SPANISH || LANGUAGE == LANGUAGE_FRENCH     \
    || LANGUAGE == LANGUAGE_ITALIAN
#    define DOCKS_COINS_WINDOW_X     18
#    define DOCKS_COINS_WINDOW_WIDTH 12
#    define DOCKS_COINS_X            32
#else
#    define DOCKS_COINS_WINDOW_X     19
#    define DOCKS_COINS_WINDOW_WIDTH 11
#    define DOCKS_COINS_X            (LANGUAGE == LANGUAGE_JAPANESE ? 0 : 24)
#endif
#define LUNPA_RETURN_TRANSITION_VARIANT                                                            \
    (LANGUAGE == LANGUAGE_JAPANESE ? WINDOW_TRANSITION_LEADER : WINDOW_TRANSITION_BARS)
// Lalivero, Iodem's farewell: The Broken Seal's German, Spanish, French and Italian editions clear
// his leftover move target before he steps out of his door and walk him to a fixed point; the
// Japanese and English ones walk him 16 pixels from wherever that target left him, which can put
// him on the roof. Book 1 takes the later editions' fix in every language.
#define IODEM_DOOR_WALK_RESET      1
// A store through a table declared const (The Broken Seal's field/script.h).
#define STORE_CONST(place)         (*(__typeof__(((void)0, (place))) *)&(place))
// Climbing: the leader's mode on a climbable wall is The Lost Age's LEADER_MOVEMENT_KEYS (its 1 is
// the World Map's walking); the wall keeps The Broken Seal's behavior number, which the metatile
// translators turn into the climb bit.
#define LEADER_MOVEMENT_CLIMB      LEADER_MOVEMENT_KEYS
#define METATILE_BEHAVIOR_CLIMB    253
#define PARTICLE_ANIMATION_FLICKER 7
#define CLOAK_END                  (ACT_PACKED | ABILITY_CLOAK)
#define ANIM_LEADER_CROUCH         35
// Isaac tossing a coin, by The Broken Seal's number: his sheet keeps that animation at 29 in The
// Lost Age too, whose ANIM_LEADER_TOSS (39) is Felix's sheet's and on Isaac's is another pose.
#define B1_ANIM_LEADER_TOSS        29
#define REVEAL_TICKS               600
#define DMA_CNT_H_INDEX            5
#if LANGUAGE == LANGUAGE_GERMAN || LANGUAGE == LANGUAGE_SPANISH || LANGUAGE == LANGUAGE_FRENCH     \
    || LANGUAGE == LANGUAGE_ITALIAN
#    define COLOSSO_PALETTE_BYTES  192
#else
#    define COLOSSO_PALETTE_BYTES  160
#endif
#define ActorSystemStateWork       (RamHeapSlots->actorSystem)
// A recorded path's follower in Colosso (The Broken Seal's field/field.h).
typedef struct PATH_RECORDER
{
    Sint16 mode;
    Sint16 mirror;
    Sint16 actorId;
    Uint16 pathIndex;
    Sint16 still;
} PATH_RECORDER;
extern SCENE_ENTRANCE KalayFallbackEntrances[];
extern Sint32         ShipRoomsShakeTimer;

#define syFieldActorLaunchFromLeader     scFieldActorLaunchFromLeader
#define syFieldActorSetDestinationOffset fdActorSetDestinationOffsetById
#define syPsynergyCancel                 fdPsynergyStopMindReadWave
#define syMathDivideUnsigned(value, divisor) ((Sint32)((Uint32)(value) / (Uint32)(divisor)))
#define FIELD_PSYNERGY(unit, abilityId)  ((unit) << 10 | (abilityId))
// Sets the scene's cue table (The Broken Seal's fdScriptSetCues).
#define fdScriptSetCues(table)           (FieldStateWork->cues = (void *)(table))
// Waits until a DMA channel's transfer is done (The Broken Seal's system.h).
static inline void syDMAWait(DMA_REGISTERS volatile *channel)
{
    while ((channel->control & DMA_BUSY) != 0)
    {
    }
}

// The heat's shimmer: the line scroll's wave, by The Lost Age's name.
#define fdLineScrollStartWave fdLineScrollInitWave
// Lamakan Desert's heat gauge: its tiles and palette, linked into the overlay, and a page of the
// screen transition's window edges (The Broken Seal's graphics/display_transition.h).
extern Uint8        HeatGaugeTiles[];
extern const Uint16 HeatGaugePalette[16];
typedef struct B1_WINDOW_LINE
{
    Uint16 win0; // for WIN0H
    Uint16 win1; // for WIN1H
} B1_WINDOW_LINE;
typedef struct WINDOW_BUFFER
{
    Uint8          windowInOut[4];
    B1_WINDOW_LINE lines[DISPLAY_HEIGHT];
} WINDOW_BUFFER;

// Tolbi's games, Colosso, Venus Lighthouse and the Battle Arena.
// A socket or switch of Venus Lighthouse, by its metatile (The Broken Seal's field/field.h).
typedef struct SWITCH_METATILE
{
    Uint32 x; // 16-pixel map metatiles
    Uint32 z; // 16-pixel map metatiles
} SWITCH_METATILE;
// Colosso's race, in a heap slot no code of The Lost Age's allocates or reads.
#define HEAP_SLOT_COLOSSO_RACE offsetof(HEAP_SLOTS, unusedAfterBattleMsg)
#define ColossoState           (*(Uint8 **)&HEAP_SLOT_BLOCK(HEAP_SLOT_COLOSSO_RACE))
// Colosso's gauge, linked into its overlays, and its resources (b1_world.h).
extern Uint16 ColossoGaugePalette[];
#include "b1_world.h"
#define RESOURCE_LETTERING             RESOURCE_B1_LETTERING
#define RESOURCE_AZART_OPPONENT_PATH   RESOURCE_B1_AZART_OPPONENT_PATH
#define RESOURCE_SATRAGE_OPPONENT_PATH RESOURCE_B1_SATRAGE_OPPONENT_PATH
#define RESOURCE_NAVAMPA_OPPONENT_PATH RESOURCE_B1_NAVAMPA_OPPONENT_PATH

#define fdMapGridRedraw                  fdMapGridCenterOnFollowedPoint
#define mnFieldMessageDecodeRawUnbounded mnMessageDecodeRawUnbounded
#define fdActorSnapshot                  fdActorTableSnapshot
Sint32 mnColossoMenuChoose(Sint32 unused);

// The debug rooms: the items The Broken Seal's item room offers (its debug/debug.h).
#define DEBUG_ITEM_COUNT 270
#define syFieldUnitAddHp gmUnitAddHp
// The item both games have at this number (26), by The Broken Seal's name for it.
#define ITEM_KUSANAGI    ITEM_MASAMUNE

// The map screen's marker tiles (The Broken Seal's field/script_commands.h) and the first tile of
// the still picture (its field/perspective.h).
typedef enum MAP_SCREEN_MARKER_TILE
{
    MAP_SCREEN_MARKER_PARTY,
    MAP_SCREEN_MARKER_AREA,
    MAP_SCREEN_MARKER_LIGHTHOUSE,
    MAP_SCREEN_MARKER_NEAREST
} MAP_SCREEN_MARKER_TILE;
#define WORLD_MAP_STILL_FIRST_TILE 424
// The map screen: Book 1's World Map scene leaves its own (The Broken Seal's) for the engine to
// open, in a heap slot no code of The Lost Age's allocates or reads (book1/world.h).
#include "book1/world.h"

// A scene's start. A Book 1 scene's own scInit runs under another name, and this one after it
// starts the map's blend script again from its top. The Broken Seal's scenes set the blend
// registers as they start (a lighthouse's glow, the ground mask), and there the map's script then
// puts its own blend back at once; in this engine the script has already passed its first
// command when the scene starts, and the scene's setting would stay until the script came round
// again, the better part of a second in which a see-through layer shows solid.
// (Declared without its parameters: Tolbi's takes one it does not use.)
//
// Before it, the map's tileset animations, held since the map was loaded (MAP_ANIMATION_HELD,
// fdMapGridLoad), are let go: as in The Broken Seal, none has moved when the scene starts, and one
// the scene pauses as it starts (Babi's Palace's doors, which it opens by playing them) keeps the
// tileset's own picture.
Sint32 scB1SceneInit();
Sint32 scInit(void)
{
    Sint32     result;
    MAP_STATE *map = RamHeapSlots->mapGrid;

    if (map != NULL)
    {
        Uint32 channel;

        for (channel = 0; channel < sizeof(map->animation) / sizeof(map->animation[0]); channel++)
        {
            if (map->animation[channel].paused == MAP_ANIMATION_HELD)
                map->animation[channel].paused = 0;
        }
    }
    result = scB1SceneInit(0);
    map    = RamHeapSlots->mapGrid;
    if (map != NULL && FieldStateWork->mode != ACTOR_SYSTEM_WORLD_MAP && map->blend.script != NULL)
    {
        map->blend.cursor = map->blend.script;
        map->blend.delay  = 0;
    }
    return result;
}
#define scInit scB1SceneInit

// The playtest chest (book1/playtest.h): what Sol Sanctum's Herb chest holds.
#include "book1/playtest.h"
#if GS_PLAYTEST
#define BOOK1_SOL_SANCTUM_HERB_CHEST ITEM_SPIRIT_GLOVES_UNUSED
#else
#define BOOK1_SOL_SANCTUM_HERB_CHEST ITEM_HERB
#endif

// Stand-ins for what Book 1 does not have yet (docs/book1/GAPS.md).
// The Broken Seal's mark for a battle a script starts, a battle type The Lost Age has no name for:
// it keeps The Broken Seal's number, which nothing in this engine tests.
#define BATTLE_TYPE_SCRIPTED 3
// An examine cue that finds a Psynergy Stone: The Lost Age's engine does nothing for it.
#define FIND_PSYNERGY_STONE 0x00300000
// The ground mask, which hides what of an actor stands behind raised ground (The Broken Seal's
// field_mode_ground_mask.c): The Lost Age kept the code, unused, as its fade overlay. Starting it
// sets a brightening blend at full strength, which The Broken Seal's screen transition then takes
// back to none as the scene fades in; this engine's leaves it, and the whole screen turns white,
// so the strength is set to none here.
#include "field/ground_mask.h"
#define GroundMaskStateWork ((GROUND_MASK_STATE *)RamHeapSlots->groundMask)
static inline void fdEffectStartGroundMask(void *object)
{
    fdEffectStartFadeOverlay(object);
    IO_WRITE16(0, &REG_BLDY);
}

#endif // BOOK1_PRELUDE_H
