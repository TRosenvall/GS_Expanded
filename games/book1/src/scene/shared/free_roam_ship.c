// The Free Roam pack's ship: The Lost Age's ship on Book 1's World Map (docs/packs.md, "The Free
// Roam pack"). It lies moored by the beach west of Vale (FREE_ROAM_SHIP_X, book1/world.h), and the
// party boards it, sails it, lands from it and flies it as The Lost Age's party does.
//
// The moving is the engine's own (field_pad_movement.c: SC_WORLD_SAIL and SC_WORLD_FLY). What is
// here is the scene's part of it, which The Lost Age keeps in its own World Map scene
// (games/tla/src/scene/world_map.c) and which is brought over function by function under the same
// names: boarding, going ashore, taking off, coming down, the ship's looks in flight and the
// Psynergy gauge. Left out: the ship's deck and cabins, the mooring at Atteka Inlet, the cannon,
// the pond and every story moment.
//
// The engine takes the first placed actor for the ship while MainRoutineStateWork.ownerOverride is
// set (fdGetPartyActor, fdPartyGetLeaderActor, fdScriptEnd, fdActorResetForLeader). In Book 1's
// World Map that actor is the Venus Djinni, so with the pack on the two change places: the ship
// takes the first row of WorldMapActorPlacements and the Djinni the row of a signpost nothing uses
// (scFreeRoamShipTakeFirstRow, ACTOR_VENUS_DJINNI).
//
// Aboard, none of Book 1's cues may answer: a step cue is raised for the ship as for a party on
// foot, and the ship would fly into Flint's lesson or over an exit's ground into a town. So the
// scene's cues are FreeRoamAboardCues while the party is aboard and WorldMapCues on foot.

#include "macros.h"
#include "field/call.h"
#include "field/field_sprite.h"
#include "field/map.h"
#include "scene/ship_flight.h"
#include "scene/staff_credit.h"

// The ship, the first placed actor.
enum
{
    ACTOR_SHIP = ACTOR_FIRST_PLACED
};

// A block's terrain byte: the party may step ashore from the open sea here (The Lost Age's World
// Map scene has the same).
#define WORLD_MAP_BLOCK_LANDING (1 << 6)

// The file has the ship: the pack is on and the map is The Lost Age's.
#define FREE_ROAM_SHIP          (BOOK1_PACK_WORLD_SHOWN && (MainRoutineStateWork.packs[0] & GS_PACK_FREE_ROAM))

// The ship stands in the first row of the placements in use (scGetActorPlacements): not so on the
// story's own arrivals, which have other actors there.
static Sint32 FreeRoamShipPlaced;

extern Sint32 WorldMapAlignToMapScript[];
void          scActorSetFlightMode(ACTOR *actor, Sint32 mode);
void          scShipTakeFlight(void);
void          scGaugeUpdate(void);
void          scGaugeInit(void);
void          scGaugeEnd(void);
static void   scWorldMapBoardShip(void);
static void   scWorldMapLeaveShip(void);
static void   scWorldMapSetUpFlyingShip(void);
static void   scWorldMapSetUpShip(void);

// The Psynergy gauge's state (shared/world_map_gauge.c). Its two buffers of tiles, the eight it
// shows and the twelve it draws them from, are taken from the heap while the ship flies: the
// overlay must end before the world's metatiles (0x02010000) and has no room to keep them.
Sint16 GaugeShown;
Sint16 GaugeVram;
Sint16 GaugeCountdown;
Uint32 GaugeSprite[3];
static Uint8 (*GaugeTileBuffer)[32];
#define GaugeTiles       GaugeTileBuffer
#define GaugeSourceTiles (GaugeTileBuffer + 8)

// A on the deep sea with no shore to land on. The engine has the sea ahead examined there, which
// in The Lost Age is the pond the party gazes into; with no cue for it the party would be told it
// "checked on the ground". Here A opens the field menu, as it does on the rest of the sea.
static void scWorldMapOpenMenuAtSea(void)
{
    FieldStateWork->fieldMenu = 1;
}

// The cues while the party is aboard: going ashore, taking off and coming down, which the ship's
// pad movement raises, and the deep sea examined.
static CUE FreeRoamAboardCues[] = {
    { CUE_RAISED, WORLD_MAP_RAISED_LEAVE_SHIP, CONDITION_ALWAYS, SCRIPT_REF(scWorldMapLeaveShip) },
    { CUE_RAISED, WORLD_MAP_RAISED_TAKE_OFF, CONDITION_ALWAYS,
      SCRIPT_REF(scWorldMapSetUpFlyingShip) },
    { CUE_RAISED, WORLD_MAP_RAISED_LAND, CONDITION_ALWAYS, SCRIPT_REF(scWorldMapSetUpShip) },
    { CUE_EXAMINE, CUE_SUBJECT_OWN_EFFECT | SHIP_SEA_EXAMINE_CODE, CONDITION_ALWAYS,
      SCRIPT_REF(scWorldMapOpenMenuAtSea) },
    { CUE_TABLE_END },
};

// The colour modes the ship's glow steps through, one every other tick, and the step.
static Uint32 WorldMapGlowColorModes[] = {
    SPRITE_COLOR_NORMAL,
    SPRITE_COLOR_BLUE_TINT,
    SPRITE_COLOR_NORMAL,
    SPRITE_COLOR_GREY,
};
static Sint32 WorldMapGlowColorStep;

// The ticks a ship's spark rises for.
#define SPARK_RISE_TICKS 32

// A spark's rise (WorldMapSparkScript): rises a pixel a tick over the actor it watches, growing and
// shrinking again over SPARK_RISE_TICKS; returns 0 when done.
static Bool scWorldMapRiseFromAnchor(ACTOR *actor)
{
    ACTOR *parent = (ACTOR *)actor->watchedActor;
    Sint32 step   = ++actor->timer;
    FIXED  scale;

    if (step >= SPARK_RISE_TICKS)
        return FALSE;
    scale           = syMulFX(sySin(step * (DEGtoANG(180) / SPARK_RISE_TICKS)), toFIXED(5) / 4);
    actor->scaleX   = scale;
    actor->scaleY   = scale;
    actor->x.fixed  = parent->x.fixed;
    actor->y.fixed += toFIXED(1);
    actor->z.fixed  = parent->z.fixed;
    return TRUE;
}

#undef SPARK_RISE_TICKS

static Sint32 WorldMapSparkScript[] = {
    SC_CALL((Sint32)scWorldMapRiseFromAnchor),
    SC_RELEASE,
};

// A particle of the ship's trail: it lasts 39 ticks, is put back at x and z 0, and is gone.
static Uint32 WorldMapParticleScript[] = {
    SC_WAIT(39),
    SC_SET(SW_X, 0),
    SC_SET(SW_Z, 0),
    SC_WAIT(1),
    SC_RELEASE,
};

// Spawns a pair of rising sparks at the actor.
void scWorldMapSpawnSparkPair(ACTOR *actor)
{
    ACTOR     *spark;
    SPR       *sprite;
    Sint32     i;

    for (i = 0; i < 2; i++)
    {
        spark =
            scFieldActorCreate(SPRITE_GOLDEN_RINGS, actor->x.fixed, actor->y.fixed, actor->z.fixed);
        if (spark == NULL)
            continue;
        spark->groundHeight = actor->groundHeight;
        sprite              = spark->sprite;
        fdActorStartScript(spark, WorldMapSparkScript);
        spark->motionFlags  = 0;
        spark->timer        = 0;
        spark->watchedActor = (union FIELD_OBJECT *)actor;
        // The first in front of the ship, the second on the ship's layer behind it.
        if (i != 0)
            spark->layer = 1;
        if (sprite != NULL)
        {
            fdSpriteStartAnimation(sprite, 2 - i);
            sprite->flags = 0;
            if (i == 0)
                ((FIELD_SPR *)sprite)->priority = 1;
        }
    }
}

// Spawns a particle at a random spot near the actor.
void scWorldMapSpawnParticle(ACTOR *actor)
{
    Sint32     pos[3];
    FIXED      spread;
    ACTOR     *particle;
    SPR       *sprite;

    SET_VECTOR(pos, actor->x.fixed, actor->y.fixed + toFIXED(2), actor->z.fixed);
    spread = syRandom();
    scFieldVectorAddPolarOffsetFX(spread * 20, syRandom(), pos);
    particle = scFieldActorCreate(SPRITE_GLINT, pos[0], pos[1], pos[2]);
    if (particle != NULL)
    {
        particle->groundHeight = actor->groundHeight;
        sprite                 = particle->sprite;
        fdActorStartScript(particle, WorldMapParticleScript);
        fdSpriteStartAnimation(sprite, 2);
        particle->gravity = toFIXED(1) / 128;
        particle->scaleX  = toFIXED(4) / 5;
        particle->scaleY  = toFIXED(4) / 5;
        if (sprite != NULL)
            sprite->flags = 0;
    }
}

// The ship's flicker and its sparks while it powers up (SHIP_POWERING_UP).
static void scWorldMapFlashPoweringUp(ACTOR *actor)
{
    if ((TickCount & 2) != 0)
        fdActorSetSpriteColorMode(actor, SPRITE_COLOR_WHITE);
    else
        fdActorSetSpriteColorMode(actor, SPRITE_COLOR_NORMAL);
    if ((TickCount & 15) == 0)
        scWorldMapSpawnSparkPair(actor);
}

// The ship's glow and its trail in flight (SHIP_IN_FLIGHT): the colour changes every other tick,
// and a particle trails it every fourth.
static void scWorldMapGlowInFlight(ACTOR *actor)
{
    if (TickCount & 1)
    {
        fdActorSetSpriteColorMode(actor, WorldMapGlowColorModes[WorldMapGlowColorStep]);
        WorldMapGlowColorStep = (WorldMapGlowColorStep + 1) & 3;
    }
    if (!(TickCount & 3))
        scWorldMapSpawnParticle(actor);
}

// Gives the ship the look of its state in flight: plain once landed, flickering white as it powers
// up, glowing once it flies.
void scActorSetFlightMode(ACTOR *actor, Sint32 mode)
{
    if (mode == SHIP_LANDED)
    {
        actor->update = 0;
        fdActorSetSpriteColorMode(actor, SPRITE_COLOR_NORMAL);
        fdScriptPlaySound(SOUND_FADE_OUT_ACTION_SE);
    }
    else if (mode == SHIP_POWERING_UP)
    {
        actor->update = (OBJECT_UPDATE)scWorldMapFlashPoweringUp;
    }
    else
    {
        actor->update = (OBJECT_UPDATE)scWorldMapGlowInFlight;
        fdScriptPlaySound(SE_TAKE_FLIGHT);
    }
}

// The Lost Age's own: the ship powers up and takes flight, and the Psynergy gauge.
#include "../../../../tla/src/scene/shared/ship_take_flight.c"
#include "../../../../tla/src/scene/shared/world_map_gauge.c"

// When the ship takes to the air over the World Map, "Hover" is shown while it rises, and the PP
// gauge appears, since flying uses the party's PP.
static void scWorldMapSetUpFlyingShip(void)
{
    FIELD_STATE *state = RamHeapSlots->fieldState;
    ACTOR       *leader;

    MainRoutineStateWork.movementMode = LEADER_MOVEMENT_FLYING_SHIP;
    if (fdScriptGetFlag(FLAG_SHIP_HOVERING))
    {
        fdWorldMapFreeze();
        mnMessageArgumentPush(ABILITY_HOVER, MESSAGE_ARGUMENT_ABILITY);
        // "Hover"
        mnMessageShowCentered((Sint32)MsgCastAbilityName, 4);
    }
    if ((leader = fdActorGet(scFieldPartyGetLeaderActor())) != NULL)
        fdActorStartMovementModeScript(leader);
    scShipTakeFlight();
    if (fdScriptGetFlag(FLAG_SHIP_HOVERING))
        state->climbing = 0;
    else
        state->climbing = 1;
    if (fdScriptGetFlag(FLAG_SHIP_HOVERING))
    {
        mnMessageCloseFinishedWindows();
        fdWorldMapReloadPendingAreaGraphics();
    }
    if (GaugeTileBuffer == NULL)
        GaugeTileBuffer = syHeapAllocateEWRAM((8 + 12) * 32);
    scGaugeInit();
    state->fieldMenu = 0;
    state->pauseMenu = 0;
    state->aButton   = 0;
    state->encounter = 0;
    state->psynergy  = 0;
}

// The ship sails the map again, out of flight: the PP gauge goes, and a party with no PP left at
// all gives the leader 1 back.
static void scWorldMapSetUpShip(void)
{
    Sint32 count;
    Sint32 pp;
    Sint32 i;

    MainRoutineStateWork.movementMode = LEADER_MOVEMENT_SHIP;
    scActorSetFlightMode(fdActorGetById(fdPartyGetLeaderActor()), SHIP_LANDED);
    scGaugeEnd();
    syHeapRelease(GaugeTileBuffer);
    GaugeTileBuffer = NULL;
    fdActorSetSpriteFlags(fdActorGet(ACTOR_SHIP), 0);
    count = gmPartyCountMembers();
    pp    = 0;
    for (i = 0; i < count; i++)
        pp += gmUnitGet(MainRoutineStateWork.party[i])->pp;
    if (pp == 0)
        gmUnitAddPp(MainRoutineStateWork.leaderActorId, 1);
}

// The leader jumps aboard the ship when it is the actor ahead of them or under 16 pixels away.
static void scWorldMapBoardShip(void)
{
    FIELD_STATE *state = RamHeapSlots->fieldState;
    ACTOR       *leader;
    ACTOR       *ship;
    Sint32       ahead, dx, dz, distanceSquared;

    if (!FreeRoamShipPlaced || syGameFlagGet(FLAG_SHIP_CAN_SAIL) == 0)
        return;
    ahead           = fdFindNearbyTalkTarget(MainRoutineStateWork.leaderActorId);
    leader          = fdActorGet(MainRoutineStateWork.leaderActorId);
    ship            = fdActorGet(ACTOR_SHIP);
    dx              = FIXEDtoINT(leader->x.fixed - ship->x.fixed);
    dz              = FIXEDtoINT(leader->z.fixed - ship->z.fixed);
    distanceSquared = dx * dx + dz * dz;
    if (ahead != ACTOR_SHIP && distanceSquared > 255)
        return;
    fdScriptStart();
    scFieldScriptEndLastingPsynergy(0);
    MainRoutineStateWork.movementMode  = LEADER_MOVEMENT_SHIP;
    MainRoutineStateWork.ownerOverride = 1;
    fdScriptSetFlag(FLAG_SAILING);
    MainRoutineStateWork.shipX      = ship->x.fixed;
    MainRoutineStateWork.shipZ      = ship->z.fixed;
    MainRoutineStateWork.shipFacing = ship->facing;
    fdScriptPlaySound(SOUND_FADE_OUT_BGM);
    fdActorSelectAnimation(leader, ANIM_LEADER_SPRING);
    sySynch(6);
    fdScriptPlaySound(SE_JUMP);
    fdActorSetSpriteFlags(leader, 0);
    fdActorSelectAnimation(leader, ANIM_LEADER_LEAP);
    leader->speedLimit   = toFIXED(3);
    leader->acceleration = toFIXED(2);
    leader->velocityY    = toFIXED(4);
    leader->groundHeight = toFIXED(4);
    fdActorStartIdle(leader);
    scFieldActorSetMoveTargetFX(leader, ship->x.fixed, 0, ship->z.fixed);
    scFieldActorWaitForMove(leader);
    fdActorSelectAnimation(leader, ANIM_LEADER_SPRING);
    sySynch(6);
    leader->groundHeight = 0;
    fdActorSetPos(MainRoutineStateWork.leaderActorId, 0, 0);
    fdChooseMusic();
    gmPlayMusic();
    // Aboard, the ship's cues alone answer.
    fdScriptSetCues(FreeRoamAboardCues);
    fdScriptEnd();
    state->aButton = 0;
    state->stepCue = 0;
    scFieldWorldMapStartZoom(toFIXED(1), 30);
}

// The leader jumps ashore from the ship, where the shore ahead lets them land.
static void scWorldMapLeaveShip(void)
{
    ACTOR            *leader   = fdActorGetById(MainRoutineStateWork.leaderActorId);
    ACTOR            *ship     = fdActorGetById(ACTOR_SHIP);
    FIELD_STATE      *state    = RamHeapSlots->fieldState;
    Sint32            metatile = fdWorldMapGetCollision((WORLD_POS *)&ship->x.fixed);
    FIXED             pos[3];
    Sint32            shore = 0;
    Sint32            blocked;
    WORLD_MAP_BLOCK  *block;
    WORLD_MAP_BLOCKS *blocks = (WORLD_MAP_BLOCKS *)MetatileTiles;
    Uint8             flags;

    pos[0] = ship->x.fixed;
    pos[1] = ship->y.fixed;
    pos[2] = ship->z.fixed;
    syVectorAddPolarOffset(toFIXED(24), ship->facing, pos);
    blocked = 0;
    block =
        &blocks
             ->blocks[(pos[0] / toFIXED(WORLD_MAP_METATILE_PIXELS) & WORLD_MAP_VIEW_METATILES - 1)
                      + (pos[2] / toFIXED(WORLD_MAP_METATILE_PIXELS) & WORLD_MAP_VIEW_METATILES - 1)
                            * WORLD_MAP_VIEW_METATILES];
    if (metatile > WORLD_MAP_COLLISION_WALKABLE_LAST)
    {
        blocked = 1;
    }
    else
    {
        // Collisions 1 to 3, the open sea, short of WORLD_MAP_COLLISION_SEA_LAST.
        if ((Uint32)(metatile - WORLD_MAP_COLLISION_SEA_FIRST) <= 2)
            shore = 1;
        if ((block->terrain & WORLD_MAP_BLOCK_LANDING) == 0 && shore != 0)
        {
            blocked = 1;
        }
        else
        {
            pos[0]  += toFIXED(6);
            blocked |= fdWorldMapIsWalkable(ship, (WORLD_POS *)pos);
            pos[0]  += -toFIXED(12);
            blocked |= fdWorldMapIsWalkable(ship, (WORLD_POS *)pos);
            pos[0]  += toFIXED(6);
            pos[1]  += toFIXED(6);
            blocked |= fdWorldMapIsWalkable(ship, (WORLD_POS *)pos);
            pos[1]  += -toFIXED(12);
            blocked |= fdWorldMapIsWalkable(ship, (WORLD_POS *)pos);
            pos[1]  += toFIXED(6);
            blocked |= fdWorldMapIsWalkable(ship, (WORLD_POS *)pos);
        }
    }
    if (blocked == 0)
    {
        fdScriptPlaySound(SOUND_FADE_OUT_BGM);
        fdScriptStart();
        scFieldScriptEndLastingPsynergy(0);
        scFieldWorldMapStartZoom(toFIXED(1), 10);
        MainRoutineStateWork.movementMode  = LEADER_MOVEMENT_WORLD_MAP;
        MainRoutineStateWork.ownerOverride = 0;
        fdScriptClearFlag(FLAG_SAILING);
        MainRoutineStateWork.shipX      = ship->x.fixed;
        MainRoutineStateWork.shipZ      = ship->z.fixed;
        MainRoutineStateWork.shipFacing = ship->facing;
        flags                           = leader->motionFlags;
        leader->x.fixed                 = ship->x.fixed;
        leader->y.fixed                 = toFIXED(4);
        leader->z.fixed                 = ship->z.fixed;
        leader->motionFlags             = 0;
        fdActorSetSpriteFlags(leader, 0);
        fdActorSelectAnimation(leader, ANIM_LEADER_SPRING);
        sySynch(6);
        fdScriptPlaySound(SE_JUMP);
        fdActorSelectAnimation(leader, ANIM_LEADER_LEAP);
        leader->speedLimit   = toFIXED(3);
        leader->acceleration = toFIXED(2);
        leader->velocityY    = toFIXED(4);
        leader->motionFlags  = flags;
        fdActorStartIdle(leader);
        scFieldActorSetMoveTargetFX(leader, pos[0], 0, pos[2]);
        scFieldActorWaitForMove(leader);
        fdActorSelectAnimation(leader, ANIM_LEADER_SPRING);
        sySynch(6);
        // Ashore, Book 1's cues answer again.
        fdScriptSetCues(WorldMapCues);
        fdScriptEnd();
        fdChooseMusic();
        gmPlayMusic();
        state->aButton = 0;
    }
}

// The cues the scene starts with (scGetCues): the ship's own aboard, else Book 1's with the
// boarding before them. The Venus Djinni's talk cue follows him to the row he moved to.
static const CUE *scFreeRoamShipGetCues(void)
{
    CUE *cue;

    VenusDjinniActor = ACTOR_SPARE_SIGNPOST;
    for (cue = WorldMapCues; cue->control != CUE_TABLE_END; cue++)
    {
        if (cue->control == CUE_TALK && cue->subject == ACTOR_VENUS_DJINNI_ROW)
            cue->subject = ACTOR_SPARE_SIGNPOST;
    }
    if (MainRoutineStateWork.ownerOverride != 0)
        return FreeRoamAboardCues;
    return WorldMapCues;
}

// Puts the ship in the first row of WorldMapActorPlacements and the Venus Djinni, whose row that
// is, in the spare signpost's. A file from before the ship is given it here: it sails and flies,
// and lies at its mooring.
static void scFreeRoamShipTakeFirstRow(void)
{
    ACTOR_PLACE *first = &WorldMapActorPlacements[0];
    ACTOR_PLACE *spare = &WorldMapActorPlacements[ACTOR_SPARE_SIGNPOST - ACTOR_FIRST_PLACED];

    syGameFlagSet(FLAG_SHIP_CAN_SAIL);
    syGameFlagSet(FLAG_SHIP_FLIES);
    *spare            = *first;
    first->sprite     = SPRITE_WINGED_SHIP_FLYING_SMALL;
    first->condition  = CONDITION_ALWAYS;
    first->behavior   = (Sint32)WorldMapAlignToMapScript;
    first->x          = toFIXED(FREE_ROAM_SHIP_X);
    first->z          = toFIXED(FREE_ROAM_SHIP_Z);
    first->facing     = FREE_ROAM_SHIP_FACING;
    first->talkFacing = TALK_FACING_KEEP;
    FreeRoamShipPlaced = 1;
}

// As the scene starts (scB1WorldMapInit): the ship is put where the party left it, and a party
// aboard sees the map from further off, as The Lost Age's scInit has it.
static void scFreeRoamShipInit(void)
{
    if (!FreeRoamShipPlaced)
        return;
    if (syGameFlagGet(FLAG_KEEP_PARTY_POSITION) == 0 && MainRoutineStateWork.ownerOverride == 0
        && MainRoutineStateWork.shipX != 0)
    {
        ACTOR *ship     = fdActorGetById(ACTOR_SHIP);

        ship->x.fixed   = MainRoutineStateWork.shipX;
        ship->z.fixed   = MainRoutineStateWork.shipZ;
        ship->facing    = MainRoutineStateWork.shipFacing;
        ship->timer     = 0;
        ship->userValue = 0;
    }
    if (MainRoutineStateWork.ownerOverride != 0)
        scFieldWorldMapStartZoom(toFIXED(1), 1);
}
