// The field engine: running a scene until the party leaves it, and its entrance. Part of
// field_engine.c.

#include "sound/stubs.h"

extern Uint8 MapGridMetatileBuffer[];

// UB: declared returning Sint32; the definition (main_routine.c) returns Sint16.
#if FIX_FUNCTION_SIGNATURES
Sint16 gmFieldGetSceneAttributes(Sint32 scene);
#else
Sint32 gmFieldGetSceneAttributes(Sint32 scene);
#endif
Bool fdLeaderStepOntoRope(void);
Bool fdLeaderStepOffRope(void);
Bool fdLeaderStepOntoTightrope(void);
Bool fdLeaderStepOffTightrope(void);

// The two nibbles of a scene's attributes (gmFieldGetSceneAttributes).
#define NIBBLE_LOW(value)      ((value) & 15)
#define NIBBLE_HIGH(value)     (((value) >> 4) & 15)
// The hazard count's limit each scene starts with, in steps on hazard metatiles: the hazard deals
// its damage each time the count reaches it.
#define HAZARD_LIMIT_DEFAULT   16
// A Teleport destination's map screen marker (WORLD_MAP_PLACE.markers' high nibble): 1 for a place
// the party walks to; 2 for Lemuria's, which it reaches aboard the ship.
#define PLACE_MARKER_ON_FOOT   (1 << 4)
#define PLACE_MARKER_ABOARD    (2 << 4)
// The sprite VRAM blocks the Pause menu needs free, or the field's sprites stop drawing while it
// runs.
#define PAUSE_MENU_VRAM_BLOCKS 136
// A map entrance stream's row: the entrance, its x and z, and its flags byte.
#define MAP_ENTRANCE_ROW_BYTES 6

// The field engine: runs the current scene, which the party entered by entrance, until it leaves;
// returns the exit kind it left by, for gmTakeExit, or EXIT_KEEP_DESTINATION when the next scene is
// already in MainRoutineStateWork: a random battle, a party that fell outside battle, Retreat or a
// script's destination.
#if GS_EXPANDED
#include "field/seam.h"
#include "book1/map_edits.h"
// The Quality of Life pack's L and R on a local map.
//
// R is the front party member's field Psynergy: a tap casts the one that member used last; held, R
// shows a wheel of their icons. L turns the party: a tap turns the order of the four who fight by
// one; held, L shows a wheel of the four themselves. A wheel is a ring round the leader, as the
// ring of lights in Altmiller Cave is: the one chosen stands at the top, Left and Right (or Up and
// Down) turn the ring, a box at the foot of the screen names the one chosen, and letting go of the
// button takes it.
//
// fdCheckConfiguredKeys asks for either with a number no Psynergy has (FD_QOL_WHEEL_REQUEST,
// FD_QOL_PARTY_REQUEST) in place of a Psynergy, and fdEngineRun answers it.
extern Uint8 MsgAbilityName[];
// Ticks a button is held before its wheel shows: a third of a second, which a tap on a touch
// screen's button (often 8 to 15 ticks) stays under.
#    define QOL_WHEEL_HOLD_TICKS 20
// A wheel let go within this many ticks of showing, nothing on it having been turned, is a tap
// all the same.
#    define QOL_WHEEL_TAP_TICKS  12
// The most a wheel shows.
#    define QOL_WHEEL_MAX        12
// The ring's radius, and how far above the leader's feet its centre is, in pixels.
#    define QOL_WHEEL_RADIUS     30
#    define QOL_WHEEL_RADIUS_WIDE 42
// The party's wheel was left for the map editor.
#    define QOL_WHEEL_EDITOR     (-2)
#    define QOL_WHEEL_RISE       22
// How far the party ring's members are raised and set south to be drawn in front of the map.
#    define QOL_WHEEL_LIFT       120
// How much of the way to the one chosen the ring turns each tick: a quarter.
#    define QOL_WHEEL_EASE       4

// A sprite as syOAMAddSpriteAtDepthClamped takes it: the queue's link, then the OAM attributes.
typedef struct QOL_SPR
{
    void  *link;
    Uint16 y           : 8;
    Uint16 affine      : 2;
    Uint16 mode        : 2;
    Uint16 mosaic      : 1;
    Uint16 colors      : 1;
    Uint16 shape       : 2;
    Uint16 x           : 9;
    Uint16 affineIndex : 5;
    Uint16 size        : 2;
    Uint16 tile        : 10;
    Uint16 priority    : 2;
    Uint16 palette     : 4;
    Uint16 unused;
} QOL_SPR;

// The field Psynergy kind (FIELD_PSY) each character used last by the wheel, kept in bytes of the
// game's state no code names (five after the party, three after the window's brightness).
static Uint8 *fdQolLastPsynergy(Sint32 unitId)
{
    if (unitId < 5)
        return &MainRoutineStateWork.unusedAfterParty[unitId];
    return &MainRoutineStateWork.unusedAfterBrightness[unitId - 5];
}

// When a script sees the leader as himself.
//
// A script that starts as a scene arrives, before the player has walked in it, is the story's: the
// leader is himself from its start. One that starts while the player walks may be only a movement
// (a hop over a gap, a ladder, a push), which the front member should make as himself; so there the
// change waits for the script's first message (fdQolScriptSpeaks) and a script with none never
// changes him.
//
// Both are kept in two spare bytes of the scene's state (the engine has no variables of its own):
// the player has had the controls since the scene arrived, and a script is running that has not
// yet shown the leader as himself.
#define fdQolPlayerWalked (FieldStateWork->unusedAfterFastForward[0])
#define fdQolSelfWaits    (FieldStateWork->unusedAfterFastForward[1])
// A third: a script has shown the leader as himself. A fourth and fifth are fdQolLeaderAnimation's:
// the leader shows as himself for want of the front member's pictures, and it is at work.
#define fdQolIsSelf       (FieldStateWork->unusedAfterFastForward[2])
#define fdQolFellBack     (FieldStateWork->unusedAfterFastForward[3])
#define fdQolAtWork       (FieldStateWork->unusedAfterFastForward[4])

void fdQolSceneArrives(void)
{
    if (FieldStateWork == NULL)
        return;
    fdQolPlayerWalked = 0;
    fdQolSelfWaits    = 0;
    fdQolIsSelf       = 0;
    fdQolFellBack     = 0;
    fdQolAtWork       = 0;
}

void fdQolPlayerControls(void)
{
    if (FieldStateWork == NULL)
        return;
    fdQolPlayerWalked = 1;
}

// Whether an actor other than the leader shows the front member's picture.
static Sint32 fdQolFrontMemberStandsBy(void)
{
    Sint32 front = MainRoutineStateWork.party[0];
    ACTOR *leader = fdActorLookup(MainRoutineStateWork.leaderActorId);
    Sint32 id;

    if (front > PIERS || front == MainRoutineStateWork.leaderActorId)
        return 0;
    for (id = 0; id < FIELD_ACTOR_COUNT; id++)
    {
        ACTOR *actor = FieldStateWork->actors[id];

        if (actor != NULL && actor != leader
            && fdActorGetSpriteId(actor) == fdPartyGetCharacterSprite(front))
            return 1;
    }
    return 0;
}

void fdQolScriptStarts(void)
{
    if (FieldStateWork == NULL)
    {
        fdQolShowLeaderAs(0);
        return;
    }
    // The leader stays the front member until the script's first message. A script that only
    // moves him (a push, a hop, a fall through a floor into the next room, a lift) then never
    // changes him. But where the front member is in the scene as himself (a cutscene with the
    // party standing by), the leader is himself from the start, or there would be two of the
    // one; one who comes into the scene later in the script is seen by fdQolLeaderAnimation.
    if (!fdQolFrontMemberStandsBy())
        fdQolSelfWaits = 1;
    else
    {
        fdQolIsSelf = 1;
        fdQolShowLeaderAs(0);
    }
}

void fdQolScriptSpeaks(void)
{
    if (FieldStateWork == NULL)
        return;
    if (fdQolSelfWaits)
    {
        fdQolSelfWaits = 0;
        fdQolIsSelf    = 1;
        fdQolShowLeaderAs(0);
    }
}

void fdQolScriptEnds(void)
{
    if (FieldStateWork == NULL)
    {
        fdQolShowLeaderAs(1);
        return;
    }
    fdQolSelfWaits = 0;
    fdQolIsSelf    = 0;
    fdQolFellBack  = 0;
    fdQolShowLeaderAs(1);
}

// The poses only a leader's sprite sheet is sure to have: climbing (ANIM_LEADER_CLIMB to
// ANIM_LEADER_SWING), tumbling in water (which in Book 1 is bathing in a Mercury Lighthouse pool,
// its ANIM_LEADER_BATHE) and crossing a rope. The other six's sheets fill the ones they lack with
// another pose's pictures (sprite/<name>.animations.tsv gives two animations the same script), so
// Mia went up a ladder standing side-on. Which of them each member has, a bit an animation:
// (The poses a sheet was given since, in the sprite editor, and that tools/gs-maps/
// save_sprites.py built into it, are in qol_baked_poses.inc, which that tool writes.)
#include "qol_baked_poses.inc"
static const Uint32 QolLeaderPoses[PIERS + 1] = {
    [ISAAC] = ~0u,
    [GARET] = 1 << ANIM_LEADER_CLIMB | 1 << ANIM_LEADER_CLIMB_OVER_TOP | 1 << ANIM_LEADER_CLING
              | 1 << ANIM_LEADER_CLIMB_DOWN_FROM_TOP | 1 << ANIM_LEADER_CLIMB_EAST | QOL_BAKED_POSES_GARET,
    [IVAN]  = QOL_BAKED_POSES_IVAN,
    [MIA]   = QOL_BAKED_POSES_MIA,
    [FELIX] = ~0u,
    [JENNA] = 1 << ANIM_LEADER_CLIMB | 1 << ANIM_LEADER_CLIMB_OVER_TOP | 1 << ANIM_LEADER_CLING
              | 1 << ANIM_LEADER_CLIMB_DOWN_FROM_TOP | QOL_BAKED_POSES_JENNA,
    [SHEBA] = QOL_BAKED_POSES_SHEBA,
    [PIERS] = QOL_BAKED_POSES_PIERS,
};

// Whether a front member's sheet has a leader's pose: by the table, or in the editor build
// because the sprite editor gave it the animation (book1/map_edits.h, "Added animations").
static Sint32 fdQolHasPose(Sint32 front, Sint32 animation)
{
    if (QolLeaderPoses[front] >> animation & 1)
        return 1;
#if GS_BIGSAVE
    if (MAP_ANIMS_AT->count != 0 && syMapAnimScript(fdPartyGetCharacterSprite(front), animation) != NULL)
        return 1;
#endif
    return 0;
}

// Called as any sprite starts an animation. When it is the leader's, shown as a front member whose
// sheet lacks the pose, he is shown as himself for it, and stays so until he next stands, walks
// or runs, so that one climb is not made as two people.
void fdQolLeaderAnimation(SPR *sprite, Sint32 animation)
{
    Sint32 leaderId = MainRoutineStateWork.leaderActorId;
    Sint32 front    = MainRoutineStateWork.party[0];
    // Pushing too: the other six's ANIM_PUSH is their walk slowed down, with no leaning into it.
    // (Walking into someone who gives way is the same animation and is left as the front member's:
    // fdQolLeaderShoves.)
    Sint32 pose     = (animation >= ANIM_LEADER_CLIMB && animation <= ANIM_LEADER_SWING)
                      || animation == ANIM_PUSH
                      || animation == ANIM_LEADER_TUMBLE_IN_WATER
                      || animation == ANIM_LEADER_CROSS_ROPE;
    ACTOR *leader;

    if (!(MainRoutineStateWork.packs[0] & GS_PACK_QUALITY_OF_LIFE) || FieldStateWork == NULL)
        return;
    if (fdQolAtWork)
        return;
    // A script has not yet shown the leader as himself, and the front member comes into the
    // scene as himself (the party stepping out from behind the leader): the leader is himself
    // from here.
    if (fdQolSelfWaits && fdQolFrontMemberStandsBy())
    {
        fdQolSelfWaits = 0;
        fdQolIsSelf    = 1;
        fdQolFellBack  = 0;
        fdQolAtWork    = 1;
        fdQolShowLeaderAs(0);
        fdQolAtWork = 0;
        return;
    }
    if (!pose && !fdQolFellBack)
        return;
    if (leaderId > PIERS || MainRoutineStateWork.ownerOverride != 0)
        return;
    leader = fdActorLookup(leaderId);
    if (leader == NULL || leader->sprite != sprite)
        return;
    if (pose)
    {
        if (front > PIERS || front == leaderId || fdQolHasPose(front, animation)
            || fdActorGetSpriteId(leader) != fdPartyGetCharacterSprite(front))
            return;
        fdQolAtWork = 1;
        fdQolShowLeaderAs(0);
        fdQolAtWork   = 0;
        fdQolFellBack = 1;
    }
    else if (animation < ANIM_LEADER_CLIMB)
    {
        fdQolFellBack = 0;
        if (!fdQolIsSelf)
        {
            fdQolAtWork = 1;
            fdQolShowLeaderAs(1);
            fdQolAtWork = 0;
        }
    }
}

// The leader's idle while he stands (ANIM_LEADER_LOOK_AROUND) is drawn only on Isaac's and Felix's
// sheets. The other six's give that number to something of their own: Sheba's is her lying on the
// ground, Mia's a held pose, Piers's a shake of the head. Shown as one of them, the leader stands
// with ANIM_STAND, which every sheet has.
Sint32 fdQolLeaderIdle(SPR *sprite, Sint32 animation)
{
    Sint32 leaderId = MainRoutineStateWork.leaderActorId;
    Sint32 front    = MainRoutineStateWork.party[0];
    ACTOR *leader;

    if (animation != ANIM_LEADER_LOOK_AROUND || FieldStateWork == NULL
        || !(MainRoutineStateWork.packs[0] & GS_PACK_QUALITY_OF_LIFE))
        return animation;
    if (leaderId > PIERS || front > PIERS || front == ISAAC || front == FELIX
        || fdQolHasPose(front, ANIM_LEADER_LOOK_AROUND))
        return animation;
    leader = fdActorLookup(leaderId);
    if (leader == NULL || leader->sprite != sprite
        || fdActorGetSpriteId(leader) != fdPartyGetCharacterSprite(front))
        return animation;
    return ANIM_STAND;
}

// The leader walks into an actor that gives way (a townsperson on a walk): ANIM_PUSH, but not a
// push to turn into the leader for, or the front member would change every time someone was in the
// way.
void fdQolLeaderShoves(ACTOR *actor)
{
    if (FieldStateWork == NULL)
    {
        fdActorSelectAnimationStub(actor, ANIM_PUSH);
        return;
    }
    fdQolAtWork++;
    fdActorSelectAnimationStub(actor, ANIM_PUSH);
    fdQolAtWork--;
}

// The leader is drawn as whoever is in front of the party.
//
// The leader's actor stays the story's own (Isaac's or Felix's): only the picture it shows
// changes, so every scene that moves the leader by name still moves the right actor. While a script
// runs the leader shows as himself (front 0, from fdScriptStart), and as the front member again
// when it ends (front 1, from fdScriptEnd and as a scene starts).
void fdQolShowLeaderAs(Sint32 front)
{
    Sint32 leaderId = MainRoutineStateWork.leaderActorId;
    Sint32 shownAs  = leaderId;
    ACTOR *leader;
    Sint32 current;
    Sint32 unit;

    if (!(MainRoutineStateWork.packs[0] & GS_PACK_QUALITY_OF_LIFE) && front != 0)
        return;
    if (leaderId > PIERS || MainRoutineStateWork.ownerOverride != 0)
        return;
    if (front != 0 && gmPartyCountMembersStub() > 1 && MainRoutineStateWork.party[0] <= PIERS)
        shownAs = MainRoutineStateWork.party[0];
    leader = fdActorLookup(leaderId);
    if (leader == NULL)
        return;
    // Only a leader who shows as one of the eight is changed: not the ship, nor a scene's own
    // picture for him.
    current = fdActorGetSpriteId(leader);
    for (unit = ISAAC; unit <= PIERS; unit++)
    {
        if (current == fdPartyGetCharacterSprite(unit))
            break;
    }
    if (unit > PIERS || current == fdPartyGetCharacterSprite(shownAs))
        return;
    // Changing the picture sets the sprite's scale back to its sheet's, full size. On the World
    // Map the leader is drawn at half size, and at full size he reached the place he had just
    // left and went straight back in (Goma Cave, with Mia in front). The eight's sheets are all
    // one size, so the scale he had is his scale still.
    {
        FIXED scale = ((PLACED_SPR *)leader->sprite)->scale;

        fdActorSetFirstSpriteAnimation(leader, fdPartyGetCharacterSprite(shownAs));
        ((PLACED_SPR *)leader->sprite)->scale = scale;
    }
    // Changing the picture leaves the sprite with none shown until an animation starts. While the
    // player walks, the next step starts one; in a scene the leader may stand a long while, and
    // without this he was a shadow with nobody over it (the Tolbi-bound ship's scenes, with Garet
    // in front). The sprite starts nothing when asked for the animation it remembers as its last,
    // which a leader standing still would be, so that memory is cleared first.
    ((SPR *)leader->sprite)->lastNo = -1;
    fdActorSelectAnimationStub(leader, ANIM_STAND);
}

// Draws a quarter of a ring into sprite tiles, the lower right one, its centre at the picture's top
// left corner: white where a point lies inside the ellipse of half-axes (outerX, outerY) and
// outside that of (innerX, innerY). The picture is 64 by 64 pixels of 16 colours, eight rows of
// eight tiles. Returns its first tile, with its VRAM cache entry in *slot.
static Sint32 fdQolRingBuild(Sint32 outerX, Sint32 outerY, Sint32 innerX, Sint32 innerY, Sint32 *slot)
{
    Uint8 *tiles = syHeapAllocate(64 * TILE_SIZE_4BPP);
    Sint32 x;
    Sint32 y;
    Sint32 tile;

    DMA_FILL32(0, tiles, 64 * TILE_SIZE_4BPP);
    for (y = 0; y < 64; y++)
    {
        for (x = 0; x < 64; x++)
        {
            if (x * x * outerY * outerY + y * y * outerX * outerX <= outerX * outerX * outerY * outerY
                && x * x * innerY * innerY + y * y * innerX * innerX
                       > innerX * innerX * innerY * innerY)
            {
                // Colour 15 of the windows' sprite palette is white.
                tiles[((y >> 3) * 8 + (x >> 3)) * TILE_SIZE_4BPP + (y & 7) * 4 + ((x & 7) >> 1)] |=
                    15 << ((x & 1) * 4);
            }
        }
    }
    *slot = syVRAMCacheFindFreeEntry();
    tile  = syVRAMCacheLoad(*slot, 64 * TILE_SIZE_4BPP, tiles);
    syHeapRelease(tiles);
    return tile;
}

// Draws the ring whose quarter fdQolRingBuild made, centred on (x, y) of the screen: the quarter
// four times, flipped across and down. It is drawn part see-through (the sprites' semi-transparent
// mode), at the given depth slot and priority: a sprite of a higher priority number is behind
// one of a lower, whatever their slots.
static void fdQolRingDraw(
    QOL_SPR *quarters, Sint32 tile, Sint32 x, Sint32 y, Sint32 depth, Sint32 priority)
{
    Sint32 i;

    for (i = 0; i < 4; i++)
    {
        QOL_SPR *quarter = &quarters[i];

        *(Uint32 *)&quarter->link       = 0;
        *(Uint32 *)(&quarter->link + 1) = 0;
        *(Uint32 *)(&quarter->link + 2) = 0;
        quarter->tile                   = tile;
        quarter->mode                   = OBJ_MODE_SEMI_TRANSPARENT;
        quarter->shape                  = OBJ_SHAPE_SQUARE;
        quarter->size                   = 3; // 64 by 64
        // Bits 3 and 4 of the field flip a sprite across and down.
        quarter->affineIndex            = ((i & 1) ? 8 : 0) | ((i & 2) ? 16 : 0);
        quarter->x                      = x - ((i & 1) ? 64 : 0);
        quarter->y                      = y - ((i & 2) ? 64 : 0);
        quarter->priority               = priority;
        syOAMAddSpriteAtDepthClamped(quarter, depth);
    }
}

// Runs a wheel of `count` things while `keys` is held, starting on `chosen`. `party` is 1 for the
// wheel of the party's members (drawn as the characters themselves, standing in a ring round the
// leader) and 0 for a wheel of Psynergy (`list`'s abilities, drawn as their icons). Returns the
// one chosen, or -1 when the button was let go before the wheel showed or just after, nothing
// turned (a tap). The party's wheel
// returns QOL_WHEEL_EDITOR when SELECT is pressed while its button is held, shown yet or not, in
// a Free Roam file on a Book 1 map: the caller opens the map editor (hold L, press SELECT), which
// the wheel would otherwise keep from ever seeing the SELECT.
static Sint32 fdQolWheelRun(Sint32 keys, Sint32 party, const Uint16 *list, Sint32 count, Sint32 chosen)
{
    ACTOR  *leader = fdActorLookup(MainRoutineStateWork.leaderActorId);
    ACTOR  *actors[QOL_WHEEL_MAX];
    QOL_SPR sprites[QOL_WHEEL_MAX];
    QOL_SPR ring[4];
    Sint32  slots[QOL_WHEEL_MAX];
    Sint32  ringSlot   = 0;
    Sint32  ringTile   = 0;
    Sint32  blendTaken = 0;
    Uint16  savedBlend = 0;
    Uint8   leaderShown = 0;
    WINDOW *box    = NULL;
    Sint32  held   = 0;
    Sint32  shown  = 0;
    Sint32  named  = -1;
    // The ring's turn, in 16.16 places round it: it eases towards `chosen`.
    FIXED   turn   = toFIXED(chosen);
    // The ring's radius: wider for a party of more than five, whose members would stand on one
    // another's feet in the smaller ring (the band's quarter is 64 pixels, so 54 at most).
    Sint32  radius = party != 0 && count > 5 ? QOL_WHEEL_RADIUS_WIDE : QOL_WHEEL_RADIUS;
    Sint32  editor = 0;
    Sint32  turned = 0; // a direction was pressed
    Sint32  open   = 0; // ticks the wheel has shown
    Sint32  i;

    if (count > QOL_WHEEL_MAX)
        count = QOL_WHEEL_MAX;
    fdLeaderStopMoving();
    while (PerWork.data & keys)
    {
        if (party != 0 && (PerWork.push & MainRoutineStateWork.selectKeys) && GS_FREE_ROAM
            && MainRoutineStateWork.book == BOOK_1)
        {
            editor = 1;
            break;
        }
        if (held < QOL_WHEEL_HOLD_TICKS)
        {
            held++;
            sySynch(1);
            continue;
        }
        if (shown == 0)
        {
            shown = 1;
            for (i = 0; i < count; i++)
            {
                if (party != 0)
                {
                    actors[i] = fdActorCreateStub(
                        fdPartyGetCharacterSprite(MainRoutineStateWork.party[i]),
                        leader->x.fixed,
                        leader->y.fixed,
                        leader->z.fixed);
                    if (actors[i] != NULL)
                    {
                        actors[i]->collisionFlags = 0;
                        actors[i]->motionFlags    = ACTOR_FLOATS;
                    }
                }
                else
                {
                    Sint32 tile;

                    mnAbilityBuildIconTilesStub(list[i], 1, &slots[i], &tile, 0);
                    *(Uint32 *)&sprites[i].link       = 0;
                    *(Uint32 *)(&sprites[i].link + 1) = 0;
                    *(Uint32 *)(&sprites[i].link + 2) = 0;
                    sprites[i].tile   = tile;
                    sprites[i].shape  = OBJ_SHAPE_SQUARE;
                    sprites[i].size   = 1; // 16 by 16
                }
            }
            // The name's box is at the foot of the screen, or at its head when the ring would
            // reach it there: the ring is drawn in front of everything, the box too.
            {
                struct VECTOR3 at;

                at.x = leader->x.fixed;
                at.y = leader->y.fixed;
                at.z = leader->z.fixed;
                fdCameraWorldToScreen(&at);
                box = mnWindowCreateStub(
                    8, at.z / toFIXED(1) + radius * 2 / 3 + 6 > 16 * 8 ? 1 : 16, 14, 3, WINDOW_FLAG_INSTANT);
            }
            // The ring itself, a band of white drawn a fifth see-through: under the icons, or on
            // the ground under the party, flattened as the view is.
            if (party != 0)
                ringTile = fdQolRingBuild(radius + 9,
                                          (radius + 9) * 2 / 3,
                                          radius - 9,
                                          (radius - 9) * 2 / 3,
                                          &ringSlot);
            else
                ringTile = fdQolRingBuild(QOL_WHEEL_RADIUS + 10,
                                          QOL_WHEEL_RADIUS + 10,
                                          QOL_WHEEL_RADIUS - 10,
                                          QOL_WHEEL_RADIUS - 10,
                                          &ringSlot);
            // Where the map blends nothing, the ring's own blend is set for as long as it shows
            // (13 parts of the ring to 3 of what lies behind); a map with a blend of its own
            // keeps it, and the ring is as see-through as that makes it.
            if (REG_BLDCNT == 0)
            {
                blendTaken = 1;
                savedBlend = REG_BLDALPHA;
                IO_WRITE16(BLDCNT_TGT2_ALL, &REG_BLDCNT);
                IO_WRITE16(BLEND_ALPHA(13, 3), &REG_BLDALPHA);
            }
            // The leader stands aside for the party's ring: whoever he shows as is on it.
            if (party != 0)
            {
                leaderShown               = leader->spriteStorageKind;
                leader->spriteStorageKind = ACTOR_SPRITE_NONE;
            }
        }
        open++;
        if (PerWork.repeat & (KEY_LEFT | KEY_UP | KEY_RIGHT | KEY_DOWN))
            turned = 1;
        if (PerWork.repeat & (KEY_LEFT | KEY_UP))
        {
            chosen = chosen == 0 ? count - 1 : chosen - 1;
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
        }
        else if (PerWork.repeat & (KEY_RIGHT | KEY_DOWN))
        {
            chosen = chosen == count - 1 ? 0 : chosen + 1;
            sySoundPlayStub(SE_MENU_CURSOR_MOVE);
        }
        if (named != chosen)
        {
            named = chosen;
            mnWindowSpritePrepareForRedrawStub(box);
            if (party != 0)
                mnTextDrawStringAtOffsetStub(
                    gmUnitGet(MainRoutineStateWork.party[chosen])->name, (Sint32)box, 4, 0);
            else
                mnTextDrawMessageStub((Sint32)MsgAbilityName + list[chosen], (Sint32)box, 4, 0);
        }
        // The ring turns the short way round to the one chosen.
        {
            FIXED gap = toFIXED(chosen) - turn;

            if (gap > toFIXED(count) / 2)
                gap -= toFIXED(count);
            if (gap < -toFIXED(count) / 2)
                gap += toFIXED(count);
            turn += gap / QOL_WHEEL_EASE;
            if (gap > -toFIXED(1) / 16 && gap < toFIXED(1) / 16)
                turn = toFIXED(chosen);
            if (turn < 0)
                turn += toFIXED(count);
            if (turn >= toFIXED(count))
                turn -= toFIXED(count);
        }
        {
            struct VECTOR3 at;

            at.x = leader->x.fixed;
            at.y = leader->y.fixed;
            at.z = leader->z.fixed;
            fdCameraWorldToScreen(&at);
            if (party != 0)
                // In front of every layer of the map and everything standing on it, and behind
                // the party standing in the ring, whose slots are the last before the windows'.
                fdQolRingDraw(
                    ring, ringTile, at.x / toFIXED(1), at.z / toFIXED(1) - 4, OAM_DEPTH_WINDOW - 4, 0);
            else
                fdQolRingDraw(ring,
                              ringTile,
                              at.x / toFIXED(1),
                              at.z / toFIXED(1) - QOL_WHEEL_RISE,
                              OAM_DEPTH_WINDOW,
                              0);
        }
        for (i = 0; i < count; i++)
        {
            // A place's angle: a quarter turn back (the top) for the one the ring has turned to,
            // the rest evenly round from it.
            Sint32 angle = (Sint32)(((toFIXED(i) - turn) / count) * TRIG_TURN / toFIXED(1))
                         - TRIG_TURN / 4;
            Sint32 dx    = radius * syCos(angle) / toFIXED(1);
            Sint32 dy    = radius * sySin(angle) / toFIXED(1);

            if (party != 0)
            {
                // The party stands in a ring on the ground round the leader, flattened as the
                // view is; the one chosen is the one in front, nearest the screen.
                if (actors[i] != NULL)
                {
                    // A sprite's place in front of or behind the others is its height and its
                    // distance down the screen added together. Raised and set as far south, a
                    // member is drawn where it would stand but in front of everything on the
                    // map, the ring's band too, which is in front of everything else: a pillar
                    // standing in the ring used to be drawn over the band. (A shadow would fall
                    // where the member "really" is, so they have none.)
                    actors[i]->x.fixed = leader->x.fixed - toFIXED(dx);
                    actors[i]->y.fixed = leader->y.fixed + toFIXED(QOL_WHEEL_LIFT);
                    actors[i]->z.fixed =
                        leader->z.fixed - toFIXED(dy) * 2 / 3 + toFIXED(QOL_WHEEL_LIFT);
                    fdActorSetSpriteFlagsStub(actors[i], 0);
                    // In front of every layer of the map: a wall or a roof drawn over the
                    // ground would cover the ring's members.
                    if ((actors[i]->spriteStorageKind & ACTOR_SPRITE_KIND_MASK) == ACTOR_SPRITE_ONE
                        && actors[i]->sprite != NULL)
                        ((PLACED_SPR *)actors[i]->sprite)->priority = 0;
                }
            }
            else
            {
                struct VECTOR3 at;

                at.x = leader->x.fixed;
                at.y = leader->y.fixed;
                at.z = leader->z.fixed;
                fdCameraWorldToScreen(&at);
                sprites[i].x = (at.x / toFIXED(1)) + dx - 8;
                sprites[i].y = (at.z / toFIXED(1)) - QOL_WHEEL_RISE + dy - 8;
                syOAMAddSpriteAtDepthClamped(&sprites[i], OAM_DEPTH_WINDOW + 1);
            }
        }
        sySynch(1);
    }
    if (shown == 0)
        return editor != 0 ? QOL_WHEEL_EDITOR : -1;
    for (i = 0; i < count; i++)
    {
        if (party != 0)
        {
            if (actors[i] != NULL)
                fdActorRelease(actors[i]);
        }
        else
        {
            syVRAMCacheFreeEntry(slots[i]);
        }
    }
    syVRAMCacheFreeEntry(ringSlot);
    if (blendTaken != 0)
    {
        IO_WRITE16(0, &REG_BLDCNT);
        IO_WRITE16(savedBlend, &REG_BLDALPHA);
    }
    if (party != 0)
        leader->spriteStorageKind = leaderShown;
    mnWindowCloseStub(box, 2);
    sySynch(1);
    if (editor != 0)
        return QOL_WHEEL_EDITOR;
    // Let go as soon as it showed: a tap that was a little slow.
    if (turned == 0 && open < QOL_WHEEL_TAP_TICKS)
        return -1;
    return chosen;
}

void fdQolRotateParty(void)
{
    Sint32 count = gmPartyCountMembersStub();
    Sint32 chosen;
    Sint32 first;
    Sint32 i;

    // Everyone the party has, up to all eight: the order turns as a whole, so those behind the
    // four who fight come forward in turn (the fighting four are the first four of the order,
    // as Status's rearranging has it).
    if (count > 8)
        count = 8;
    if (count < 2)
        return;
    chosen = fdQolWheelRun(MainRoutineStateWork.firstShortcutKeys, 1, NULL, count, 0);
    // SELECT with L held: the map editor, the order as it was (the ring's members are gone by
    // now, so the editor's picture of the actors has none of them).
    if (chosen == QOL_WHEEL_EDITOR)
    {
        fdLocalMapEditorOpen();
        return;
    }
    // A tap turns the order by one.
    if (chosen == -1)
        chosen = 1;
    if (chosen == 0)
        return;
    while (chosen-- > 0)
    {
        first = MainRoutineStateWork.party[0];
        for (i = 0; i < count - 1; i++)
            MainRoutineStateWork.party[i] = MainRoutineStateWork.party[i + 1];
        MainRoutineStateWork.party[count - 1] = first;
    }
    sySoundPlayStub(SE_MENU_CURSOR_MOVE);
    fdQolShowLeaderAs(1);
}

Uint32 fdQolChoosePsynergy(void)
{
    Sint32 unitId = MainRoutineStateWork.party[0];
    UNIT  *unit   = gmUnitGet(unitId);
    Uint16 list[PSYNERGY_SLOTS];
    Sint32 count  = 0;
    Sint32 chosen = 0;
    Sint32 picked;
    Sint32 i;

    for (i = 0; i < PSYNERGY_SLOTS; i++)
    {
        Sint32 ability = ABILITY_ID(unit->psynergy[i].encodedAction);

        if (unit->psynergy[i].encodedAction != 0
            && gmAbilityGetDefinitionStub(ability)->fieldPsynergy != 0)
        {
            if (gmAbilityGetDefinitionStub(ability)->fieldPsynergy == *fdQolLastPsynergy(unitId))
                chosen = count;
            list[count++] = ability;
        }
    }
    if (count == 0)
        return 0;
    if (count > QOL_WHEEL_MAX)
        count = QOL_WHEEL_MAX;
    picked = fdQolWheelRun(MainRoutineStateWork.secondShortcutKeys, 0, list, count, chosen);
    // A tap casts the one used last.
    if (picked != -1)
        chosen = picked;
    *fdQolLastPsynergy(unitId) = gmAbilityGetDefinitionStub(list[chosen])->fieldPsynergy;
    return (unitId << ACT_UNIT_SHIFT) | list[chosen];
}
#endif

Sint32 fdEngineRun(void)
{
    FIELD_STATE        *state;
    MAIN_ROUTINE_STATE *party;
    ACTOR              *leader;
    FIELD_UNIT         *unit;
    Sint32              result;
    Sint32              arrivalState;
    Sint32             *leaderId;
    Sint32             *steps;
    Sint16             *entrance;
    Uint16             *layer;
    Sint8              *pending;
    Sint32              code;
    Sint32              mode;
    Uint32              value;
    Sint32              talk;
    Sint32              packed;

    // Set up the scene.
    state = syHeapSlotAllocateEWRAM(HEAP_SLOT_FIELD, sizeof(FIELD_STATE));
    syWordsClearEntry(state, sizeof(FIELD_STATE));
    syGameFlagClear(FLAG_IN_BATTLE);
    MainRoutineStateWork.returnScene         = MainRoutineStateWork.next;
    MainRoutineStateWork.returnEntrance      = MainRoutineStateWork.entrance;
    MainRoutineStateWork.afterBattleScene    = -1;
    MainRoutineStateWork.afterBattleEntrance = -1;
    MainRoutineStateWork.defeatScene         = -1;
    MainRoutineStateWork.defeatEntrance      = -1;
    MainRoutineStateWork.onUpperLevel        = 0;
    syInitEvent();
    fdDjinnResolvePending(0);
    if (MainRoutineStateWork.mapId == SCENE_CLEAR)
    {
        fdWorldMapInitPerspectiveStub();
        MainRoutineStateWork.perspectiveMap = 1;
        mode                                = ACTOR_SYSTEM_WORLD_MAP;
        fdEncounterSelectMapZones(FALSE);
    }
    else
    {
#if GS_EXPANDED
        // A Free Roam file entering a joined place takes the joined map, and the scene its own
        // view of it (field/seam.h).
        fdSeamChooseMap();
        fdMapGridLoadMapStub(MainRoutineStateWork.mapId);
        // And the map's edits made in the game are laid over it (book1/map_edits.h).
        fdLocalEditsApply();
        fdSeamMapLoaded();
#else
        fdMapGridLoadMapStub(MainRoutineStateWork.mapId);
#endif
        mode = ACTOR_SYSTEM_MAP;
        fdEncounterSelectMapZones(TRUE);
    }
    state->mode = mode;
    if (!syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
        TouchCopiesWork.count = 0;
    else
        fdTileCopiesRestore();
    mnWindowSystemInitFieldStub();
    fdActorSystemInitStub(mode);
    fdClearRequests();
#if GS_EXPANDED
    fdFreeRoamTakeFinds();
#endif
    state->cues = (const void *)SCENE_ENTRIES->cues();
    fdApplyEntrance();
#if GS_EXPANDED
    fdSeamSetCamera();
#endif
    fdActorResetForLeader((Sint32)SCENE_ENTRIES->placements());
    fdPlaceTreasureSpots();
    if (syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
        fdActorRestore();
    if (MainRoutineStateWork.pendingDjinni != 0)
        fdDjinnRestoreActorAfterBattle();
    state->queuedSound = -1;
    if (mode == ACTOR_SYSTEM_WORLD_MAP)
    {
        fdWorldMapUpdateCurrentTileBlockStub();
        fdWorldMapLoadGraphicsStub(MainRoutineStateWork.x, MainRoutineStateWork.z);
    }
    else
    {
        fdMapApplySetFlagEditsStub();
        SCENE_ENTRIES->prepareMap();
        fdMapGridCenterOnFollowedPointStub();
    }
    // XXX (no evidence): what flag 0x11f means; every scene start clears it, The Broken Seal's does
    // not, and nothing in either game's code, tables, debug flag lists or cleared ranges of flags
    // sets or reads it.
    syGameFlagClear(0x11f);
    fdPaletteFadeInit();
    fdPaletteFadeSetTarget(PALETTE_TINT_NONE, 0);
    // The default fade is from the backdrop colour over 16 ticks; the scene's initialization may
    // choose another.
    state->transition           = SCENE_TRANSITION(TRANSITION_BACKDROP_FADE, 0);
    state->transitionFrame      = MAP_TRANSITION_TICKS;
    state->transitionActive     = 0;
    // fdUpdateWalking scales the leader's speed by this (16.16) into the distance counted towards
    // PP, Djinn recovery and poison: toFIXED(1) / 160 counts each of them on by one about every 160
    // pixels walked.
    state->walkingDistanceScale = toFIXED(1) / 160;
    state->walkingDistance      = 0;
    if (MainRoutineStateWork.sceneType == SCENE_TYPE_TOWN)
    {
        state->walkingDistanceScale = 0;
        syGameFlagSet(FLAG_RETREAT_BLOCKED);
    }
    state->prevMetatile = MapGridMetatileBuffer;
    // A fresh entry (not a return from battle) resets the hazard count to its defaults (damage 1
    // every HAZARD_LIMIT_DEFAULT steps), the stopped actor and Cloak.
    if (!syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
    {
        fdSetRestartPoint();
        MainRoutineStateWork.hazardLimit  = HAZARD_LIMIT_DEFAULT;
        MainRoutineStateWork.hazardMode   = HAZARD_COUNT_ON_METATILES;
        MainRoutineStateWork.hazardDamage = 1;
        MainRoutineStateWork.haltedActor  = -1;
        MainRoutineStateWork.cloaked      = 0;
    }
    fdPsynergyResumeCloakCheck();
    value                     = gmFieldGetSceneAttributes(MainRoutineStateWork.next);
    state->sceneAttributeHigh = NIBBLE_HIGH(value);
    state->sceneAttributeLow  = NIBBLE_LOW(value);

    if (MainRoutineStateWork.teleportState == TELEPORT_ARRIVING)
    {
        fdActorGetById(fdPartyGetLeaderActor())->scaleX = 0;
        fdActorSetSpriteFlagsStub(fdActorGetById(fdPartyGetLeaderActor()), 0);
    }
    fdUpdateHoverReady();
#if GS_EXPANDED
    // The developers' tools (DebugMode: the scene selector on Start and B, the flag editor on
    // Select and B, walking through walls on L and the rest) are on in a file started from the
    // File Screen's Debug and off in every other.
    DebugMode = MainRoutineStateWork.debugFile;
    // The Quality of Life pack: the leader arrives showing as the party's front member.
    fdQolSceneArrives();
    fdQolShowLeaderAs(1);
#endif
    sySynch(2);
#if GS_EXPANDED
    // The Broken Seal starts a scene with no tick run since its actors were made, and its scenes
    // count on it: one that holds a wandering person still for its opening (Kalay Docks' man, by
    // `paused`) finds him standing. After this engine's two ticks he had already begun a step and
    // was held walking in place. A Book 1 scene's wanderers are put back as they were made:
    // standing at their places, their wander not yet begun.
    if (MainRoutineStateWork.book == BOOK_1 && mode != ACTOR_SYSTEM_WORLD_MAP)
    {
        Sint32 id;

        for (id = ACTOR_FIRST_PLACED; id < FIELD_TREASURE_ACTOR; id++)
        {
            ACTOR       *placed = state->actors[id];
            ACTOR_PLACE *row    = (ACTOR_PLACE *)fdFindActorPlacement(id);

            if (placed == NULL || row == NULL)
                continue;
            if (row->behavior < MOVEMENT_TYPE_WANDER || row->behavior > MOVEMENT_TYPE_WANDER_CLOSE)
                continue;
            placed->x.fixed   = toFIXED(placed->homeX);
            placed->z.fixed   = toFIXED(placed->homeZ);
            placed->velocityX = 0;
            placed->velocityZ = 0;
            placed->targetX   = ACTOR_NO_TARGET;
            placed->targetY   = ACTOR_NO_TARGET;
            placed->targetZ   = ACTOR_NO_TARGET;
            fdActorSetMovementType(placed, row->behavior);
            fdActorSelectAnimationStub(placed, ANIM_STAND);
        }
    }
#endif
    SCENE_ENTRIES->initialize();
    // The scene's initialization may already have taken an exit.
    code = state->exit;
    if (code != 0)
    {
        result      = code;
        state->exit = 0;
        goto done;
    }
    syGameFlagClear(FLAG_KEEP_PARTY_POSITION);
    // Fade in, show the area name and give what was left pending.
    if (fdCountRequests() == 0)
    {
        value = state->transitionActive;
        if (value == 0)
        {
            // XXX: why a Teleport arrival holds 6584 bytes of the battle effect's slot through its
            // two 20-tick pauses. No state of that size is known (Teleport's own take 7824), and
            // what the scene's events take from the heap in those ticks is freed with it
            // (syHeapSlotRelease). A trace of HEAP_SLOTS.nextIwram through a Teleport chosen on the
            // map screen, which no render here stages, would settle it.
            if (MainRoutineStateWork.teleportState == TELEPORT_CHOSEN)
            {
                syHeapSlotAllocate(HEAP_SLOT_BATTLE_EFFECT, 6584);
                sySynch(20);
                syHeapSlotRelease(HEAP_SLOT_BATTLE_EFFECT);
            }
            fdScreenTransitionStart(state->transition, state->transitionFrame);
            state->transitionActive = 1;
            if (MainRoutineStateWork.teleportState == TELEPORT_CHOSEN)
            {
                syHeapSlotAllocate(HEAP_SLOT_BATTLE_EFFECT, 6584);
                sySynch(20);
                syHeapSlotRelease(HEAP_SLOT_BATTLE_EFFECT);
            }
            PLTT_BACKDROP = 0;
            // An arrival the last scene asked for (fdEntrancePlayArrival) plays through the fade;
            // with none, wait out half of it.
            if (!fdEntrancePlayArrival())
                sySynch((state->transitionFrame + 1) / 2);
        }
        arrivalState = MainRoutineStateWork.teleportState;
        if (arrivalState == TELEPORT_CHOSEN)
        {
            MainRoutineStateWork.teleportState = TELEPORT_ARRIVING;
            fdTeleportPlaySparksAndFade();
            if (MainRoutineStateWork.teleportScene != SCENE_WORLD_MAP)
                MainRoutineStateWork.ownerOverride = 0;
            else if ((value = fdFlagEntriesGetValue(MainRoutineStateWork.teleportEntrance))
                     & PLACE_MARKER_ON_FOOT)
                MainRoutineStateWork.ownerOverride = 0;
            else if (value & PLACE_MARKER_ABOARD)
                MainRoutineStateWork.ownerOverride = 1;
            fdScriptSetDestination(MainRoutineStateWork.teleportScene,
                                   MainRoutineStateWork.teleportEntrance);
        }
        else if (arrivalState == TELEPORT_ARRIVING)
        {
            MainRoutineStateWork.teleportState = TELEPORT_NONE;
            fdTeleportPlayWhirl();
        }
        if (syGameFlagGet(FLAG_SHOW_AREA_NAME))
        {
            syGameFlagClear(FLAG_SHOW_AREA_NAME);
            mnAreaNameWindowShowStub(MainRoutineStateWork.next);
        }
        if (MainRoutineStateWork.pendingDjinni != 0)
        {
            // UB: called with a second argument (1) its definition does not take.
#if FIX_FUNCTION_SIGNATURES
            fdDjinnResolvePending(MainRoutineStateWork.pendingDjinni);
#else
            ((void (*)(Sint32, Sint32))fdDjinnResolvePending)(MainRoutineStateWork.pendingDjinni,
                                                              1);
#endif
            MainRoutineStateWork.pendingDjinni = 0;
        }
        if (MainRoutineStateWork.pendingItem != 0)
        {
            fdWorldMapFreeze();
            if (fdPartyCheckItemLimit(MainRoutineStateWork.pendingItem) == 0)
            {
                fdPartyInventoryGiveItem(MainRoutineStateWork.pendingItem, 0);
            }
            fdWorldMapReloadPendingAreaGraphics();
            MainRoutineStateWork.pendingItem = 0;
        }
    }

    party    = &MainRoutineStateWork;
    leaderId = &MainRoutineStateWork.leaderActorId;
    steps    = &MainRoutineStateWork.encounterSteps;
    entrance = &MainRoutineStateWork.entrance;
    layer    = &MainRoutineStateWork.layer;
    for (;;)
    {
        // Note where the leader is, for the requests to use.
        syGameFlagSet(FLAG_FIELD_HANDLING_REQUESTS);
        leader = fdGetPartyActor();
        fdActorStartIdleStub(leader);
        SET_POSITION(party, leader->x.fixed, 0, leader->z.fixed);
        party->heading = leader->facing;
        *layer         = leader->layer;
        // Handle the pending requests, most urgent first.
        while (fdCountRequests() != 0)
        {
            if (state->exit != 0)
            {
                result      = state->exit;
                state->exit = 0;
                goto done;
            }
            if (state->raisedCue != 0)
            {
                state->busy = 1;
                if (state->raisedCue == FIELD_RAISED_CUE_PARTY_FELL)
                {
                    // Characters fell to poison or hazardous ground.
                    fdLeaderStopMoving();
                    fdWorldMapFreeze();
                    for (value = 0; value < state->fallenCount; value++)
                    {
                        fdActorSelectAnimationStub(leader, ANIM_LEADER_LEAN_BACK);
                        mnMessageArgumentPushStub(state->fallenOwners[value],
                                                  MESSAGE_ARGUMENT_ACTOR);
                        mnFieldMessageShowStub((Sint32)MsgFieldStrengthExhausted,
                                               FIELD_MESSAGE_ZOOM);
                    }
                    if (state->survivorCount == 0)
                    {
                        // The whole party fell: back to the restart point with 1 HP.
                        if (*leaderId == ACTOR_FELIX)
                            fdActorSelectAnimationStub(leader, ANIM_LEADER_FALL_ON_FACE);
                        else
                            fdActorSelectAnimationStub(leader, ANIM_COLLAPSE);
                        sySoundPlayStub(MUS_DEFEATED);
                        mnFieldMessageShowStub((Sint32)MsgFieldPartyAnnihilated,
                                               FIELD_MESSAGE_ZOOM);
                        unit     = gmUnitGet(*leaderId);
                        unit->hp = 1;
                        UNIT_UPDATE_GAUGES(unit);
                        {
                            Sint32 restartScene = party->restartScene;
                            Sint32 restartEntrance;

                            party->next     = restartScene;
                            restartEntrance = party->restartEntrance;
                            *entrance       = restartEntrance;
                            fdWorldMapSetReturnLeavingScene((Sint16)restartScene,
                                                            (Sint16)restartEntrance);
                        }
                        result = EXIT_KEEP_DESTINATION;
                        fdWorldMapReloadPendingAreaGraphics();
                        goto done;
                    }
                    fdWorldMapReloadPendingAreaGraphics();
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_TELEPORT)
                {
                    fdLeaderStopMoving();
                    fdMapScreenShow(MAP_SCREEN_TELEPORT);
                    if (MainRoutineStateWork.teleportScene != -1)
                        MainRoutineStateWork.teleportState = TELEPORT_CHOSEN;
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_MAP_SCREEN)
                {
                    fdLeaderStopMoving();
                    // Shown once, to look: fdMapScreenShow always returns 0, so the mode is never
                    // flipped to Teleport's.
                    value = MAP_SCREEN_LOOK;
                    while (fdMapScreenShow(value))
                        value ^= 1;
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_WORLD_MAP_ZOOM)
                {
                    fdLeaderStopMoving();
                    fdWorldMapZoomOutWhileLHeld();
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_ROPE_ON)
                {
                    if (state->heldKeys == PerWork.data)
                    {
                        fdLeaderStepOntoRope();
                        state->fieldMenu = 0;
                        state->pauseMenu = 0;
                        state->aButton   = 0;
                        state->encounter = 0;
                        state->psynergy  = 0;
                    }
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_ROPE_OFF)
                {
                    if (state->heldKeys == PerWork.data)
                    {
                        fdLeaderStepOffRope();
                        state->fieldMenu = 0;
                        state->pauseMenu = 0;
                        state->aButton   = 0;
                        state->encounter = 0;
                        state->psynergy  = 0;
                    }
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_TIGHTROPE_ON)
                {
                    if (state->heldKeys == PerWork.data)
                    {
                        fdLeaderStepOntoTightrope();
                        state->fieldMenu = 0;
                        state->pauseMenu = 0;
                        state->aButton   = 0;
                        state->encounter = 0;
                        state->psynergy  = 0;
                    }
                }
                else if (state->raisedCue == FIELD_RAISED_CUE_TIGHTROPE_OFF)
                {
                    if (state->heldKeys == PerWork.data)
                    {
                        fdLeaderStepOffTightrope();
                        state->fieldMenu = 0;
                        state->pauseMenu = 0;
                        state->aButton   = 0;
                        state->encounter = 0;
                        state->psynergy  = 0;
                    }
                }
                else
                {
                    fdRunRaisedCue(state->raisedCue);
                }
                state->busy      = 0;
                state->raisedCue = 0;
            }
            else if (state->stepCue != 0)
            {
                state->busy = 1;
                fdRunStepCueOrExit(state->stepCue);
                state->busy    = 0;
                state->stepCue = 0;
            }
            else if (state->pushMetatile != 0)
            {
                fdRunPushMetatile(state->pushMetatile);
                state->pushMetatile = 0;
            }
            else if (state->encounter != 0)
            {
                // A random encounter: save the actors and go to the battle.
                fdLeaderStopMoving();
                fdActorTableSnapshot();
                party->returnMusic = -1;
                party->next        = ENGINE_BATTLE;
                *entrance          = state->encounter;
                state->exit        = EXIT_KEEP_DESTINATION;
                fdStartEncounterTransition(state->encounter);
                state->encounterBias = 0;
                state->encounter     = 0;
                *steps               = 0;
            }
            else if (state->aButton != 0)
            {
                // Talk to the actor ahead, or examine the metatile ahead, or open the field menu if
                // neither has a script.
                mnAreaNameWindowHideStub();
                talk = 0;
                if (MainRoutineStateWork.ownerOverride == 0)
                    value = fdFindNearbyTalkTarget(*leaderId);
                else
                    value = fdFindNearbyTalkTarget(ACTOR_FIRST_PLACED);
                if (value != -1)
                {
                    talk = 1;
                    if ((Sint32)value <= FIELD_TREASURE_ACTOR - 1)
                        talk = fdFindActorTalkCue(value) != 0;
                }
                if (talk)
                {
                    state->talk      = value | FIELD_TALK_REQUEST;
                    state->fieldMenu = 0;
                }
                else if ((talk = fdActorGetCueMetatileAheadOfCurrent()) != 0)
                {
                    state->examineMetatile = talk;
                    state->fieldMenu       = 0;
                }
                else
                {
                    state->fieldMenu = 1;
                }
                state->aButton = 0;
            }
#if GS_EXPANDED
            // A Free Roam file on one of Book 1's local maps: SELECT with L held opens the map
            // editor instead of the menu (book1/map_edits.h).
            else if (state->fieldMenu != 0 && (PerWork.data & KEY_L) && fdLocalMapEditorOpen())
            {
                state->fieldMenu = 0;
            }
#endif
            else if (state->fieldMenu != 0)
            {
                // The field menu (B + Select in debug mode opens the flag editor).
                mnAreaNameWindowHideStub();
                fdLeaderStopMoving();
                sySoundPlayStub(SE_MENU_CURSOR_MOVE);
                fdWorldMapFreeze();
                syGameFlagSet(FLAG_MENU_OPEN);
                if (DebugMode && (PerWork.data & KEY_B) != 0 && ((PerWork.data & KEY_SELECT) != 0))
                {
                    mnDebugFlagEditorRunStub();
                }
                else if (syGameFlagGet(FLAG_MENUS_RAISE_CUE))
                {
                    state->raisedCue = FIELD_RAISED_CUE_MENUS;
                }
                else
                {
                    state->effectTimerRunning = 0;
                    mnFieldMenuRunStub();
                    state->effectTimerRunning = 1;
                    fdUpdateHoverReady();
                }
                fdWorldMapReloadPendingAreaGraphics();
                syGameFlagClear(FLAG_MENU_OPEN);
                gmFlagRefreshLureCapStub();
                state->fieldMenu = 0;
            }
            else if (state->talk != 0)
            {
                fdWorldMapFreeze();
                fdTalkToActor(state->talk & (FIELD_TALK_REQUEST - 1));
                fdWorldMapReloadPendingAreaGraphics();
                state->talk = 0;
            }
            else if (state->examineMetatile != 0)
            {
                fdWorldMapFreeze();
                fdExamineMetatile(state->examineMetatile);
                fdWorldMapReloadPendingAreaGraphics();
                state->examineMetatile = 0;
            }
#if GS_EXPANDED
            else if (state->psynergy == FD_QOL_PARTY_REQUEST)
            {
                fdQolRotateParty();
                state->psynergy = 0;
            }
            else if (state->psynergy == FD_QOL_WHEEL_REQUEST
                     && (state->psynergy = fdQolChoosePsynergy()) == 0)
            {
                // The front member has no field Psynergy: nothing is cast.
            }
#endif
            else if (state->psynergy != 0)
            {
                packed = state->psynergy & ACT_PACKED;
                mnAreaNameWindowHideStub();
                if (packed == 0)
                {
                    fdWorldMapFreeze();
                    if (TICK_WAIT_BEFORE_PSYNERGY)
                        sySynch(1);
                }
                fdUsePsynergy(state->psynergy);
                if (packed == 0)
                    fdWorldMapReloadPendingAreaGraphics();
                state->psynergy = 0;
            }
            else if (state->item != 0)
            {
                fdWorldMapFreeze();
                fdUseItem(state->item, state->itemSlot);
                fdWorldMapReloadPendingAreaGraphics();
                state->item = 0;
            }
            else if (state->pauseMenu != 0)
            {
                // The Pause menu (in debug mode, B opens the scene select and L the palette
                // editor).
                sySoundPlayStub(SE_MENU_CURSOR_MOVE);
                fdLeaderStopMoving();
                fdWorldMapFreeze();
                syGameFlagSet(FLAG_MENU_OPEN);
                if (*(volatile Uint8 *)&DebugMode && (PerWork.data & KEY_B))
                {
                    mnDebugSceneSelectRunStub();
                }
                else if (*(volatile Uint8 *)&DebugMode && (PerWork.data & KEY_L))
                {
                    fdPaletteEditorRun();
                }
                else if (syGameFlagGet(FLAG_MENUS_RAISE_CUE))
                {
                    state->raisedCue = FIELD_RAISED_CUE_MENUS;
                }
                else
                {
                    fdScriptEndAllLastingPsynergy();
                    mnAreaNameWindowHideStub();
                    party->returnMusic = sySoundGetCurrentBGMStub();
                    if (!syGameFlagGet(FLAG_IN_BATTLE_ARENA))
                    {
                        // With fewer than PAUSE_MENU_VRAM_BLOCKS of the sprite VRAM blocks free,
                        // sprite drawing stays suspended while the menu runs, and a tick passes so
                        // that the field's sprites give their VRAM back before it opens.
                        ACTOR_SYSTEM_STATE *system     = RamHeapSlots->actorSystem;
                        Uint8              *owner      = VramCacheBlockOwners;
                        Sint32              freeBlocks = 0;
                        Sint32              n;

                        for (n = 0; n < VRAM_BLOCK_COUNT; n++)
                        {
                            if (*owner++ == VRAM_BLOCK_OWNER_FREE)
                                freeBlocks++;
                        }
                        if (freeBlocks - PAUSE_MENU_VRAM_BLOCKS < 0)
                        {
                            system->suspended = 1;
                            sySynch(1);
                        }
                        mnPauseMenuRunStub(0);
                        system->suspended = 0;
                    }
                    else
                    {
                        // "The Pause Menu is not available now."
                        mnFieldMessageShowStub((Sint32)MsgFieldPauseUnavailable,
                                               FIELD_MESSAGE_ZOOM);
                    }
                }
                fdWorldMapReloadPendingAreaGraphics();
                syGameFlagClear(FLAG_MENU_OPEN);
                state->pauseMenu = 0;
            }
        }
        // Hand the leader back to the player, with the control order for how the party moves, and
        // run the walking update until the next request.
        syGameFlagClear(FLAG_FIELD_HANDLING_REQUESTS);
        if ((leader = fdGetPartyActor()) != NULL)
            fdActorStartMovementModeScriptStub(leader);
        pending = &MainRoutineStateWork.sandActive;
        do
        {
            sySynch(1);
#if GS_EXPANDED
            // A joined map: the scene is handed over as the leader crosses a seam.
            if (fdSeamUpdate())
                break;
#endif
            leader = fdGetPartyActor();
            if (DebugMode == 0 || !syGameFlagGet(FLAG_DEBUG_STEPS_OFF))
            {
                if (*pending == 0 || (leader->timer == 0 && *(Sint16 *)&leader->userValue == 0))
                    fdUpdateWalking(
                        leader->layer, leader->x.fixed, leader->y.fixed, leader->z.fixed);
            }
        } while (fdCountRequests() == 0);
    }

done:
    if (state->transitionActive != 0)
    {
        fdScreenTransitionFinish(state->transition, state->transitionFrame);
        state->transitionActive = 0;
        sySynch(state->transitionFrame);
    }
    sySynch(1);
    syHeapSlotRelease(HEAP_SLOT_FIELD);
    return result;
}

// Returns the metatile behavior of the map metatile 16 pixels ahead of the party leader when there
// is something to search there: a fixed search spot (METATILE_BEHAVIOR_JAR to
// METATILE_BEHAVIOR_WELL) whose ground is level with the leader or up to 16 pixels above it, or a
// behavior the scene has an examine cue for; aboard the ship on the World Map,
// SHIP_SEA_EXAMINE_CODE before sea of collision 3. Returns 0 otherwise.
Sint32 fdActorGetCueMetatileAheadOfCurrent(void)
{
    FIELD_STATE     *state;
    MAP_STATE       *map;
    ACTOR           *leader;
    POLAR_OFFSET_POS probePosition;
    MAP_METATILE    *metatile;
    Sint32           behavior;
    Sint32           groundHeight;
    Sint32           result;

    result = 0;
    leader = fdGetPartyActor();
    state  = FieldStateWork;
    map    = RamHeapSlots->mapGrid;
    if (leader != 0)
    {
        probePosition.vector.x = leader->x.fixed;
        probePosition.vector.y = leader->y.fixed;
        probePosition.vector.z = leader->z.fixed;
        {
            Sint32 *position = probePosition.coordinates;

            syVectorAddPolarOffset(toFIXED(16), leader->facing, position);
        }
        // World Map metatiles are 32 pixels square, 32 to a row; map metatiles 16 pixels square,
        // MAPGRID_SIZE to a row.
        if (state->mode == ACTOR_SYSTEM_WORLD_MAP)
        {
            Sint32 x, z;

            x        = probePosition.vector.x;
            z        = probePosition.vector.z;
            metatile = &((MAP_METATILE *)RamMapBlocks)[((x / toFIXED(WORLD_MAP_METATILE_PIXELS))
                                                        & (WORLD_MAP_VIEW_METATILES - 1))
                                                       + (((z / toFIXED(WORLD_MAP_METATILE_PIXELS))
                                                           & (WORLD_MAP_VIEW_METATILES - 1))
                                                          * WORLD_MAP_VIEW_METATILES)];
        }
        else
        {
            Sint32 x, z;

            metatile  = map->layers[0].metatiles;
            x         = probePosition.vector.x;
            z         = probePosition.vector.z;
            metatile += (x / toFIXED(MAPGRID_METATILE_PIXELS))
                      + (z / toFIXED(MAPGRID_METATILE_PIXELS)) * MAPGRID_SIZE;
        }
        behavior = metatile->collisionCode;
        if (behavior >= METATILE_BEHAVIOR_JAR && behavior <= METATILE_BEHAVIOR_WELL)
        {
            groundHeight = fdMapGridGetTerrainHeightStub(
                leader->layer, probePosition.vector.x, probePosition.vector.z);
#if GS_EXPANDED
            // The Broken Seal searches a spot whose ground is up to 64 pixels above the leader,
            // and its maps stand their jars, boxes and barrels higher than 16: with The Lost
            // Age's reach the ones that hold nothing could not be searched.
            if (groundHeight >= leader->y.fixed
                && groundHeight
                       <= leader->y.fixed
                              + (MainRoutineStateWork.book == BOOK_1 ? toFIXED(64) : toFIXED(16)))
#else
            if (groundHeight >= leader->y.fixed && groundHeight <= leader->y.fixed + toFIXED(16))
#endif
            {
                result = behavior;
            }
        }
        else if (fdFindCue(CUE_EXAMINE, behavior) != 0)
        {
            result = behavior;
#if GS_EXPANDED
            // A chest's spot in a Free Roam file, where no chest stands.
            if (fdFreeRoamChestCue(fdFindCue(CUE_EXAMINE, behavior)))
                result = 0;
#endif
        }
        if (result == 0 && state->mode == ACTOR_SYSTEM_WORLD_MAP)
        {
            if (MainRoutineStateWork.ownerOverride != 0
                && fdWorldMapGetCollisionStub(probePosition.coordinates) == 3)
                result = SHIP_SEA_EXAMINE_CODE;
        }
    }
    return result;
}

// Places the party at the entrance it came in by, from the scene's entrance rows, unless it keeps
// its position, and sets the map's scroll bounds, at least a screen (240 x 160 pixels) wide and
// tall. With findEntrance it looks the entrance up and returns 0 when there is none; without, it
// takes the scene's first row.
Bool fdPlaceAtEntranceRow(Sint32 findEntrance)
{
    MAP_STATE            *map           = RamHeapSlots->mapGrid;
    Sint32                entrance      = MainRoutineStateWork.entrance;
    const SCENE_ENTRANCE *entranceEntry = SCENE_ENTRIES->entrances();
    Bool                  foundEntrance = FALSE;
    Sint32                left;

    if (findEntrance)
    {
        for (; entranceEntry->entrance != -1; entranceEntry++)
        {
            if (entranceEntry->entrance == entrance
                && (entranceEntry->requiredFlag == -1
                    || syGameFlagGet(entranceEntry->requiredFlag)))
            {
                foundEntrance = TRUE;
                break;
            }
        }
        if (!foundEntrance)
            return FALSE;
    }

    // Camera bounds apply even when returning to a saved party position.
    if (!syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
    {
        SET_POSITION(&MainRoutineStateWork,
                     toFIXED(entranceEntry->x),
                     toFIXED(entranceEntry->y),
                     toFIXED(entranceEntry->z));
        MainRoutineStateWork.heading = entranceEntry->facing;
        MainRoutineStateWork.layer   = 0;
    }

    left = entranceEntry->cameraLeft;
    if (left != -1)
        map->minX = toFIXED(left);
    if (entranceEntry->cameraTop != -1)
        map->minZ = toFIXED(entranceEntry->cameraTop);
    if (entranceEntry->cameraRight != -1)
        map->maxX = toFIXED(entranceEntry->cameraRight);
    if (entranceEntry->cameraBottom != -1)
        map->maxZ = toFIXED(entranceEntry->cameraBottom);

    if (map->minX + toFIXED(DISPLAY_WIDTH) > map->maxX)
        map->minX = map->maxX - toFIXED(DISPLAY_WIDTH);
    if (map->minZ + toFIXED(DISPLAY_HEIGHT) > map->maxZ)
        map->minZ = map->maxZ - toFIXED(DISPLAY_HEIGHT);
    return TRUE;
}

// A map entrance's flags byte: the party's facing in sixteenths of a turn, then whether it stands 8
// pixels up and whether the camera keeps the bounds it has.
#define MAP_ENTRANCE_FACING_MASK 15
#define MAP_ENTRANCE_RAISED      (1 << 4)
#define MAP_ENTRANCE_KEEP_BOUNDS (1 << 5)

// Reads the map's entrance stream (MapScene) for the current entrance, places the party there
// unless FLAG_KEEP_PARTY_POSITION keeps it, then sets the camera bounds from the first box that
// holds it.
Bool fdPlaceAtEntrance(void)
{
    MAP_STATE          *map   = RamHeapSlots->mapGrid;
    MAIN_ROUTINE_STATE *state = &MainRoutineStateWork;
    FIXED               xFixed;
    Uint8              *cursor = MapScene;
    Sint32             *angle;
    Uint16             *layer;
    Sint32              entrance = state->entrance;
    Sint32              height;
    Sint32              x;
    Sint32              z;
    FIXED               zFixed;
    Sint32              base;
    Sint32              flags;
    Sint32              left;
    Sint32              top;
    Sint32              bottom;
    Sint32              right;
    Sint32              leftEdge, topEdge, rightEdge, bottomEdge;

    cursor = MapScene + (Uint16)fdStreamReadU16(&cursor);
    angle  = &MainRoutineStateWork.heading;
    layer  = &MainRoutineStateWork.layer;
    for (;; cursor += MAP_ENTRANCE_ROW_BYTES)
    {
        if (*(Sint8 *)cursor == -1)
        {
            *angle = FACING_SOUTH;
            {
                Uint32 cleared = 0;

                *layer         = cleared;
            }
            return FALSE;
        }
        if (*(Sint8 *)cursor == entrance)
        {
            cursor++;
            x      = fdStreamReadS16(&cursor);
            z      = fdStreamReadS16(&cursor);
            xFixed = toFIXED(x);
            zFixed = toFIXED(z);
            height = FIXEDtoINT(fdMapGridGetTerrainHeightStub(0, xFixed, zFixed));
            flags  = *cursor;
            base   = (Sint32)MapScene;
            if (!syGameFlagGet(FLAG_KEEP_PARTY_POSITION))
            {
                MainRoutineStateWork.x = xFixed;
                MainRoutineStateWork.z = zFixed;
                *angle                 = (flags & MAP_ENTRANCE_FACING_MASK) * (TRIG_TURN / 16);
                *layer                 = 0;
                if (flags & MAP_ENTRANCE_RAISED)
                    MainRoutineStateWork.y = toFIXED(8);
            }
            if (flags & MAP_ENTRANCE_KEEP_BOUNDS)
                return TRUE;

            cursor = MapSceneBoundsOffset;
            cursor = (Uint8 *)((Uint16)fdStreamReadU16(&cursor) + base);
            while (*(Sint8 *)cursor != -1)
            {
                {
                    left     = *(Sint8 *)cursor;
                    leftEdge = left * MAPGRID_METATILE_PIXELS;
                    cursor++;
                    top     = *(Sint8 *)cursor;
                    topEdge = top * MAPGRID_METATILE_PIXELS;
                    cursor++;
                    right     = *(Sint8 *)cursor;
                    rightEdge = right * MAPGRID_METATILE_PIXELS;
                    cursor++;
                    bottom     = *(Sint8 *)cursor;
                    bottomEdge = bottom * MAPGRID_METATILE_PIXELS;
                    cursor++;
                    if (x >= leftEdge && x <= rightEdge && z - height >= topEdge
                        && z - height <= bottomEdge)
                    {
                        map->minX = FIELD_METATILE_ORIGIN(left);
                        map->minZ = FIELD_METATILE_ORIGIN(top);
                        map->maxX = FIELD_METATILE_ORIGIN(right);
                        map->maxZ = FIELD_METATILE_ORIGIN(bottom);
                        if (map->minX + toFIXED(DISPLAY_WIDTH) > map->maxX)
                            map->minX = map->maxX - toFIXED(DISPLAY_WIDTH);
                        if (map->minZ + toFIXED(DISPLAY_HEIGHT) > map->maxZ)
                            map->minZ = map->maxZ - toFIXED(DISPLAY_HEIGHT);
                        break;
                    }
                }
            }
            return TRUE;
        }
    }
}

// Reads a little-endian halfword at *cursor and moves the cursor past it.
Uint32 fdStreamReadU16(Uint8 **cursor)
{
    Uint32 low  = *(*cursor)++;
    Uint32 high = *(*cursor)++;

    return low | (high << 8);
}

// Reads a signed little-endian halfword at *cursor and moves the cursor past it.
Sint16 fdStreamReadS16(Uint8 **cursor)
{
    Uint32 value;

    value  = *(*cursor)++;
    value |= *(*cursor)++ << 8;
    return value;
}

// Places the party where it enters: by the scene's entrance row for MainRoutineStateWork.entrance,
// else on a map by the map's own entrance stream (fdPlaceAtEntrance), else by the scene's first
// entrance row.
void fdApplyEntrance(void)
{
    FIELD_STATE *state = RamHeapSlots->fieldState;
    Sint32       done;

    done = fdPlaceAtEntranceRow(TRUE);
    if (state->mode == ACTOR_SYSTEM_MAP && done == 0)
        done = fdPlaceAtEntrance();
    if (done == 0)
        fdPlaceAtEntranceRow(FALSE);
}

#undef NIBBLE_LOW
#undef NIBBLE_HIGH
#undef HAZARD_LIMIT_DEFAULT
#undef PLACE_MARKER_ON_FOOT
#undef PLACE_MARKER_ABOARD
#undef PAUSE_MENU_VRAM_BLOCKS
#undef MAP_ENTRANCE_FACING_MASK
#undef MAP_ENTRANCE_RAISED
#undef MAP_ENTRANCE_KEEP_BOUNDS
#undef MAP_ENTRANCE_ROW_BYTES
