// Jumping, climbing and stepping onto and off ropes and tightropes. Part of script_commands.c.

// Whether the ground at position stops a jump: anything but flat ground or a plain slope
// (TERRAIN_FLAT to TERRAIN_SLOPE_Y) on a field map; never on the world map or with no map.
Bool fdMapGridBlocksJump(ACTOR *actor, Sint32 *pos)
{
    MAP_STATE   *map   = RamHeapSlots->mapGrid;
    FIELD_STATE *event = RamHeapSlots->fieldState;

#if GS_EXPANDED
    // The Broken Seal has no such rule: its jumps land on ground of any shape (Altin Peak's ice
    // pillars and the ledges beside them are stepped and rounded shapes).
    if (MainRoutineStateWork.book == BOOK_1)
        return FALSE;
#endif
    if (map == 0 || event->mode == ACTOR_SYSTEM_WORLD_MAP
        || fdMapGridGetTerrainKindStub(actor->layer, pos[0], pos[2]) <= TERRAIN_SLOPE_Y)
        return FALSE;
    return TRUE;
}

// The middle pixel of the map metatile a whole pixel lies in.
#define METATILE_MIDDLE(pixels)                                                                    \
    (MAPGRID_METATILE_PIXELS / 2 + ((pixels) & MAPGRID_METATILE_PIXEL_MASK))

// The leader jumps two metatiles forward, over the metatile in front, when it faces a quarter turn,
// the map allows it (fdMapGridBlocksJump and the step check) or a platform actor
// (ACTOR_PRIORITY_PLATFORM) waits 16 pixels below the landing, and no solid actor stands there. A
// log underfoot (a SPRITE_LOG_WEST_EAST or SPRITE_LOG_NORTH_SOUTH under the party) dips 2 pixels
// with the leader. Each jump adds to the walking distance, and the leader keeps jumping while it
// lands on METATILE_BEHAVIOR_JUMP_FORWARD. Returns 0 after a jump, -1 when the leader cannot jump.
Sint32 fdTryJumpForward(void)
{
    ACTOR           *leader      = fdActorGetById(MainRoutineStateWork.leaderActorId);
    Sint32           result      = -1;
    Sint32           angle       = leader->facing;
    Uint8           *flags       = &leader->motionFlags;
    Uint8            saved       = *flags;
    FIELD_STATE     *state       = RamHeapSlots->fieldState;
    Sint16           spriteFlags = SPRITE_FLAG_SHADOW;
    FIELD_COORDINATE pos[3];
    ACTOR           *entry;
    ACTOR           *platform;
    Bool             canJump;
    Sint32           i;

    if (MainRoutineStateWork.movementMode == LEADER_MOVEMENT_KEYS)
        return result;
    if (MainRoutineStateWork.movementMode == LEADER_MOVEMENT_ROPE)
        return result;
    if ((angle + FACING_STEP) & DEGtoANG(45)) // not facing a quarter turn
        return result;
    angle = (angle + DEGtoANG(45)) & TRIG_TURN * 3 / 4;
again:
    // The middle of the tile in front, then of the tile beyond.
    pos[0].fixed = (leader->x.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    pos[1].fixed = leader->y.fixed;
    pos[2].fixed = (leader->z.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    syVectorAddPolarOffset(toFIXED(16), angle, &pos[0].fixed);
    if (fdMapGridCheckCollisionStub(leader, &pos[0].fixed) == 1)
        return -1;
    pos[0].fixed = (leader->x.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    pos[1].fixed = leader->y.fixed;
    pos[2].fixed = (leader->z.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    syVectorAddPolarOffset(toFIXED(32), angle, &pos[0].fixed);
    canJump = FALSE;
    if (fdMapGridBlocksJump(leader, &pos[0].fixed) == 0
        && fdMapGridCheckCollisionStub(leader, &pos[0].fixed) == 0)
        canJump = TRUE;

    // A platform 16 pixels below the landing makes it a jump spot.
    if (leader->priorityFlags & ACTOR_PRIORITY_WALKS_ON_PLATFORMS)
    {
        entry = RamHeapSlots->actors;
        for (i = 0; i < ACTOR_COUNT; i++, entry++)
        {
            Sint32 bound = toFIXED(8) - 1;
            FIXED  delta;
            FIXED  dy;

            if (entry->script == NULL)
                continue;
            if (!(entry->priorityFlags & ACTOR_PRIORITY_PLATFORM))
                continue;
            if (entry->arrivalAxis != 0)
                continue;
            if (entry == leader)
                continue;
            if (FIELD_METATILE(pos[0].fixed - entry->x.fixed + toFIXED(8)) != 0)
                continue;
            if (FIELD_METATILE(pos[2].fixed - entry->z.fixed + toFIXED(8)) != 0)
                continue;
            delta = pos[1].fixed - entry->y.fixed;
            dy    = delta - toFIXED(16);
            if (dy >= 0)
            {
                if (dy <= bound)
                    goto hit;
            }
            else
            {
                dy = toFIXED(16) - delta;
                if (dy <= bound)
                {
                hit:
                    canJump = TRUE;
                    break;
                }
            }
        }
    }

    // A solid object at the landing blocks it.
    entry = RamHeapSlots->actors;
#if GS_EXPANDED
    // The Broken Seal looks for no one at the landing: a stump or pillar floating in the water
    // (Gondowan Cave, Vault Cave) is a solid actor standing on the very metatile the leader hops to.
    for (i = MainRoutineStateWork.book == BOOK_1 ? ACTOR_COUNT : 0; i < ACTOR_COUNT; i++, entry++)
#else
    for (i = 0; i < ACTOR_COUNT; i++, entry++)
#endif
    {
        if (entry->script != NULL && !(entry->priorityFlags & ACTOR_PRIORITY_PLATFORM)
            && entry != leader && entry->collisionFlags != 0
            && FIELD_METATILE(pos[0].fixed - entry->x.fixed + toFIXED(8)) == 0
            && FIELD_METATILE(pos[2].fixed - entry->z.fixed + toFIXED(8)) == 0)
        {
            FIXED d = pos[1].fixed - entry->y.fixed;
            if (d >= 0)
            {
                if (d < toFIXED(8))
                    goto blocked;
            }
            else if (entry->y.fixed - pos[1].fixed < toFIXED(8))
            {
            blocked:
                canJump = FALSE;
                break;
            }
        }
    }

    if (canJump)
    {
        MAP_STATE *map;
        Uint8      attribute;

        // Crouch, then jump there.
        if (leader->spriteStorageKind == ACTOR_SPRITE_ONE)
            spriteFlags = ((SPR *)leader->sprite)->flags;
        fdScriptStart();
        fdActorSelectAnimationStub(leader, ANIM_LEADER_SPRING);
        sySynch(6);
        sySoundPlayStub(SE_JUMP);
        fdActorSelectAnimationStub(leader, ANIM_LEADER_LEAP);
        leader->speedLimit    = toFIXED(3);
        leader->acceleration  = toFIXED(2);
        leader->velocityY     = toFIXED(4);
        *flags               &= ACTOR_JUMP_KEEPS_MOTION;
        fdActorSetSpriteFlagsStub(leader, spriteFlags & (Uint8)~SPRITE_FLAG_SHADOW);
        fdActorMoveToAndWaitById(
            MainRoutineStateWork.leaderActorId, pos[0].part[0].integer, pos[2].part[0].integer);
        fdActorSelectAnimationStub(leader, ANIM_LEADER_SPRING);
        fdActorSetSpriteFlagsStub(leader, spriteFlags);

        map       = RamHeapSlots->mapGrid;
        attribute = map->groundEffects;
        if (attribute & GROUND_EFFECTS_WADING_MASK)
        {
            Sint32        metatileX = FIELD_METATILE(leader->x.fixed);
            Sint32        metatileZ = FIELD_METATILE(leader->z.fixed);
            MAP_METATILE *metatiles;

            if (map == NULL)
                metatiles = (MAP_METATILE *)MapGridMetatileBuffer;
            else
                metatiles = map->layers[leader->layer & 3].metatiles;
            metatiles += metatileX + metatileZ * MAPGRID_SIZE;
            if (metatiles->attributeB & MAP_METATILE_WATER)
                fdActorSpawnWaterSplashStub(leader, GROUND_EFFECTS_WADING(attribute));
        }

        // A log underfoot dips 2 pixels with the leader and comes back up.
        if (((platform = fdActorFindNearestFacingTarget(leader, SPRITE_LOG_WEST_EAST)) != NULL
             || (platform = fdActorFindNearestFacingTarget(leader, SPRITE_LOG_NORTH_SOUTH)) != NULL)
            && (platform->priorityFlags & ACTOR_PRIORITY_UNDERFOOT))
        {
            fdActorSelectAnimationStub(platform, 7);
            leader->y.fixed      -= toFIXED(1);
            leader->groundHeight -= toFIXED(1);
            sySynch(2);
            leader->y.fixed      -= toFIXED(1);
            leader->groundHeight -= toFIXED(1);
            sySynch(10);
            leader->y.fixed      += toFIXED(1);
            leader->groundHeight += toFIXED(1);
            sySynch(4);
            leader->y.fixed      += toFIXED(1);
            leader->groundHeight += toFIXED(1);
        }
        else
        {
            sySynch(6);
        }
        *flags = saved;
        fdScriptEnd();
        if (state != NULL)
            state->walkingDistance += syMulFX(state->walkingDistanceScale, toFIXED(32));
        if (fdMapGridGetMetatileBehaviorAtStub(leader->layer, pos[0].fixed, pos[2].fixed)
            == METATILE_BEHAVIOR_JUMP_FORWARD)
        {
            fdActorSelectAnimationStub(leader, ANIM_STAND);
            sySynch(6);
            goto again;
        }
        result = 0;
    }
    leader->timer     = 8;
    leader->userValue = 0;
    return result;
}

#if GS_EXPANDED
// Whether two metatiles of the map's first rows, index and index + step, have the same behavior as
// The Broken Seal counts it: a Book 1 map keeps some of its behaviors as attribute bits.
Sint32 fdSeamWholeGridOffset(void); // field/seam.h

Sint32 fdBook1SameBehavior(Sint32 index, Sint32 step)
{
    // (On a joined place the scene's own first cell is not the grid's: field/seam.h.)
    const MAP_METATILE *metatile =
        (const MAP_METATILE *)RamMapMetatileBuffer + fdSeamWholeGridOffset() + index;
    const MAP_METATILE *other    = metatile + step;
    Sint32              bits     = MAP_METATILE_SECOND_ZONE | MAP_METATILE_HAZARD | MAP_METATILE_LEDGE
                | MAP_METATILE_CLIMBABLE | MAP_METATILE_JUMP;

    return metatile->collisionCode == other->collisionCode
        && (metatile->attributeB & bits) == (other->attributeB & bits);
}
#endif

// Climbs down onto the wall below the leader, as The Broken Seal's fdClimbDown does, or lets go and
// falls when it cannot.
Sint32 fdClimbDown(void)
{
    ACTOR        *leader = fdActorGetById(MainRoutineStateWork.leaderActorId);
    MAP_STATE    *map    = RamHeapSlots->mapGrid;
    Sint32        gridX;
    Sint16        spriteFlags;
    MAP_METATILE *ground;
    Sint32        gridY;
    Sint32        gridZ;
    FIXED         position[3];

    spriteFlags = SPRITE_FLAG_SHADOW;
    gridX       = METATILE_MIDDLE(FIXEDtoINT(leader->x.fixed));
    gridY       = METATILE_MIDDLE(FIXEDtoINT(leader->y.fixed));
    gridZ       = METATILE_MIDDLE(FIXEDtoINT(leader->z.fixed));
    fdScriptStart();
    if (leader->spriteStorageKind == ACTOR_SPRITE_ONE)
        spriteFlags = ((SPR *)leader->sprite)->flags;
    if (MainRoutineStateWork.movementMode == LEADER_MOVEMENT_WALK)
    {
        ACTOR        *entry;
        MAP_METATILE *metatile;
        MAP_METATILE *south;
        Sint32        metatileX = gridX / 16;
        Sint32        metatileY = gridY / 16;
        Sint32        metatileZ = gridZ / 16;
        Sint32        radius;
        Sint32        i;

        ground   = &map->layers[leader->layer].metatiles[metatileX + metatileZ * MAPGRID_SIZE];
        metatile = ground;
        south    = metatile + MAPGRID_SIZE;
#if GS_EXPANDED
        // As in fdClimbUp: The Broken Seal's rule, with the metatile to the south.
        if (MainRoutineStateWork.book == BOOK_1
            && fdBook1SameBehavior(metatileX + metatileZ * MAPGRID_SIZE, MAPGRID_SIZE))
            goto book1Climbable;
#endif
        if (!(metatile->attributeB & MAP_METATILE_CLIMBABLE)
            || !(south->attributeB & MAP_METATILE_CLIMBABLE))
            goto failure;
        metatile = &map->layers[MAPGRID_LAYER_OVERHEAD]
                        .metatiles[metatileX + (metatileZ - metatileY) * MAPGRID_SIZE];
        south = metatile + MAPGRID_SIZE;
        if (south->collisionCode == METATILE_BEHAVIOR_WALL)
            goto failure;
        if (fdMapGridGetTerrainHeightStub(leader->layer, toFIXED(gridX), toFIXED(gridZ))
            <= fdMapGridGetTerrainHeightStub(leader->layer, toFIXED(gridX), INTtoFIXED(gridZ + 16)))
            goto failure;
#if GS_EXPANDED
    book1Climbable:
#endif
        position[0] = leader->x.fixed;
        position[1] = leader->y.fixed - toFIXED(16);
        position[2] = leader->z.fixed;
        if (fdMapGridIsWallAtStub(position) != 0)
            goto failure;
        radius      = leader->radius - 2;
        position[0] = leader->x.fixed;
        position[1] = leader->y.fixed - toFIXED(32);
        position[2] = leader->z.fixed + toFIXED(16);
        entry       = RamHeapSlots->actors;
#if GS_EXPANDED
        // The Broken Seal does not look for anyone in the way: its scenes stand people beside a
        // ladder's top (the warriors in the Tolbi-bound ship's cabin).
        if (MainRoutineStateWork.book == BOOK_1)
            entry = NULL;
        for (i = 0; entry != NULL && i < ACTOR_COUNT; i++, entry++)
#else
        for (i = 0; i < ACTOR_COUNT; i++, entry++)
#endif
        {
            if (entry->script != NULL && (entry->collisionFlags & ACTOR_SOLID) && entry != leader
                && fdCheckSpheresOverlapStub(&entry->x.fixed, radius, position, entry->radius - 2)
                       >= 0)
                goto failure;
        }

        // Step to the middle of the tile, face north and climb down a tile.
        fdActorMoveToAndWaitById(MainRoutineStateWork.leaderActorId, gridX, gridZ);
        leader->speedLimit = toFIXED(1);
        fdActorFaceDirectionById(MainRoutineStateWork.leaderActorId, FACING_NORTH, 0);
        fdActorWaitForScriptEndById(MainRoutineStateWork.leaderActorId);
        leader->steeringFlags  = ACTOR_FACES_MOTION;
        leader->motionFlags    = 0;
        spriteFlags           &= (Uint8)~SPRITE_FLAG_SHADOW;
        fdActorSetSpriteFlagsStub(leader, spriteFlags);
        fdActorSelectAnimationStub(leader, ANIM_LEADER_CLIMB_DOWN_FROM_TOP);
        fdActorSetMoveTargetStub(
            leader, toFIXED(gridX), leader->y.fixed - toFIXED(16), toFIXED(gridZ) + toFIXED(16));
        fdActorWaitForMoveById(MainRoutineStateWork.leaderActorId);
        MainRoutineStateWork.movementMode = LEADER_MOVEMENT_KEYS;
        leader->z.fixed                   = (leader->z.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    }
    else
    {
        // Let go of the wall and fall.
        fdActorSelectAnimationStub(leader, ANIM_LEADER_CLIMB);
        leader->motionFlags   = ACTOR_FOLLOWS_TERRAIN | ACTOR_FALLS;
        leader->velocityY     = toFIXED(4);
        leader->groundHeight  = leader->y.fixed;
        spriteFlags          |= SPRITE_FLAG_SHADOW;
        fdActorSetSpriteFlagsStub(leader, spriteFlags);
        fdScriptWait(6);
        MainRoutineStateWork.movementMode = LEADER_MOVEMENT_WALK;
        leader->steeringFlags             = ACTOR_FACES_MOTION;
        leader->facing                    = TRIG_TURN * 3 / 4;
        leader->timer                     = 0;
        leader->userValue                 = 0;
    }
    fdScriptEnd();
    return 0;

failure:
    fdScriptEnd();
    return -1;
}

// Climbs up the wall in front of the leader, as The Broken Seal's fdClimbUp does.
Sint32 fdClimbUp(void)
{
    ACTOR        *leader      = fdActorGetById(MainRoutineStateWork.leaderActorId);
    MAP_STATE    *map         = RamHeapSlots->mapGrid;
    Sint16        spriteFlags = SPRITE_FLAG_SHADOW;
    MAP_METATILE *ground;
    Sint32        gridX = METATILE_MIDDLE(FIXEDtoINT(leader->x.fixed));
    Sint32        gridY = MAPGRID_METATILE_PIXELS / 2
                 + (FIXEDtoINT(leader->y.fixed) & ~(MAPGRID_METATILE_PIXELS - 1));
    Sint32 gridZ = METATILE_MIDDLE(FIXEDtoINT(leader->z.fixed));
    FIXED  position[3];
    Sint32 result;

    fdScriptStart();
    if (leader->spriteStorageKind == ACTOR_SPRITE_ONE)
        spriteFlags = ((SPR *)leader->sprite)->flags;
    if (MainRoutineStateWork.movementMode == LEADER_MOVEMENT_WALK)
    {
        MAP_METATILE *metatile;
        MAP_METATILE *north;
        Sint32        metatileX = gridX >> 4;
        Sint32        metatileY = gridY >> 4;
        Sint32        metatileZ = gridZ >> 4;

        ground   = &map->layers[leader->layer].metatiles[metatileX + metatileZ * MAPGRID_SIZE];
        metatile = ground;
        north    = metatile - MAPGRID_SIZE;
#if GS_EXPANDED
        // The Broken Seal asks only that the metatile to the north has the same behavior, read
        // from the map's first rows whatever layer the leader walks on, and that the leader is not
        // in a wall. A scene may so start a climb where this game's rules see none: the
        // Tolbi-bound ship's mast, entered at the foot of its ladder.
        if (MainRoutineStateWork.book == BOOK_1
            && fdBook1SameBehavior(metatileX + metatileZ * MAPGRID_SIZE, -MAPGRID_SIZE))
            goto book1Climbable;
#endif
        if (!(metatile->attributeB & MAP_METATILE_CLIMBABLE)
            || !(north->attributeB & MAP_METATILE_CLIMBABLE))
            goto failure;
        metatile = &map->layers[MAPGRID_LAYER_OVERHEAD]
                        .metatiles[metatileX + (metatileZ - metatileY) * MAPGRID_SIZE];
        north = metatile - MAPGRID_SIZE;
        if (north->collisionCode == METATILE_BEHAVIOR_WALL)
            goto failure;
        if (fdMapGridGetTerrainHeightStub(leader->layer, toFIXED(gridX), toFIXED(gridZ))
            >= fdMapGridGetTerrainHeightStub(leader->layer, toFIXED(gridX), INTtoFIXED(gridZ - 16)))
            goto failure;
#if GS_EXPANDED
    book1Climbable:
#endif
        position[0] = leader->x.fixed;
        position[1] = leader->y.fixed;
        position[2] = leader->z.fixed;
        result      = fdMapGridIsWallAtStub(position);
        if (result != 0)
            goto failure;

        // Step to the middle of the tile, crouch, jump and grab the wall.
        leader->steeringFlags = result;
        fdActorMoveToAndWaitById(MainRoutineStateWork.leaderActorId, gridX, gridZ);
        fdActorSelectAnimationStub(leader, ANIM_LEADER_SPRING);
        sySynch(4);
        fdActorSelectAnimationStub(leader, ANIM_LEADER_LEAP);
        leader->velocityY = toFIXED(4);
        sySynch(4);
        leader->motionFlags  = result;
        spriteFlags         &= (Uint8)~SPRITE_FLAG_SHADOW;
        fdActorSetSpriteFlagsStub(leader, spriteFlags);
        leader->speedLimit = toFIXED(1);
        leader->velocityY  = result;
        fdActorSelectAnimationStub(leader, ANIM_LEADER_CLING);
        sySynch(4);
        MainRoutineStateWork.movementMode = LEADER_MOVEMENT_KEYS;
        leader->steeringFlags             = ACTOR_FACES_MOTION;
        sySynch(8);
        leader->z.fixed = (leader->z.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    }
    else
    {
        ACTOR *entry;
        Sint32 radius = leader->radius - 2;
        Sint32 i;

        position[0] = leader->x.fixed;
        position[1] = leader->y.fixed + toFIXED(16);
        position[2] = leader->z.fixed - toFIXED(16);
        i           = 0;
        entry       = RamHeapSlots->actors;
#if GS_EXPANDED
        // As in fdClimbDown: The Broken Seal climbs over the top whoever stands near it.
        if (MainRoutineStateWork.book == BOOK_1)
            entry = NULL;
        for (; entry != NULL && i < ACTOR_COUNT; i++, entry++)
#else
        for (; i < ACTOR_COUNT; i++, entry++)
#endif
        {
            if (entry->script != NULL && (entry->collisionFlags & ACTOR_SOLID) && entry != leader
                && fdCheckSpheresOverlapStub(&entry->x.fixed, radius, position, entry->radius - 2)
                       >= 0)
                goto failure;
        }

        // Climb over the top: up 8 pixels and a tile north.
        leader->motionFlags = 0;
        fdActorSelectAnimationStub(leader, ANIM_LEADER_CLIMB_OVER_TOP);
        fdActorSetMoveTargetStub(
            leader, toFIXED(gridX), leader->y.fixed + toFIXED(8), toFIXED(gridZ) - toFIXED(16));
        fdActorWaitForMoveById(MainRoutineStateWork.leaderActorId);
        leader->motionFlags   = ACTOR_FOLLOWS_TERRAIN | ACTOR_FALLS;
        leader->groundHeight  = leader->y.fixed;
        spriteFlags          |= SPRITE_FLAG_SHADOW;
        fdActorSetSpriteFlagsStub(leader, spriteFlags);
        fdScriptWait(4);
        MainRoutineStateWork.movementMode = LEADER_MOVEMENT_WALK;
        leader->steeringFlags             = ACTOR_FACES_MOTION;
        leader->timer                     = 0;
        leader->userValue                 = 0;
    }
    fdScriptEnd();
    return 0;

failure:
    fdScriptEnd();
    return -1;
}

// How near a rope or tightrope node must be for the leader to hop onto it, in pixels.
#define ROPE_NODE_REACH 32

// Returns the nearest crossable rope node within reach of position, or NULL.
ROPE_NODE *fdRopeFindNodeNear(Sint32 *position)
{
    ROPE_NODE *found;
    ROPE_NODE *result;
    ROPE_WORK *state;
    ROPE_NODE *node;
    Sint32     best;
    Sint32     i;

    found = NULL;
    state = ROPE_STATE;
    if (state == NULL)
    {
        result = NULL;
    }
    else
    {
        node = state->nodes;
        best = ROPE_NODE_DISTANCE_NONE;
        for (i = 0; i < ROPE_NODE_COUNT; i++, node++)
        {
            if (node->kind == ROPE_NODE_CROSSABLE)
            {
                // In pixels, squared.
                Sint32 dx       = (position[0] - node->x) >> 8;
                Sint32 dy       = (position[1] - node->y) >> 8;
                Sint32 dz       = (position[2] - node->z) >> 8;
                Sint32 distance = syMulFX(dx, dx) + syMulFX(dy, dy) + syMulFX(dz, dz);

                if (distance <= ROPE_NODE_REACH * ROPE_NODE_REACH && best > distance)
                {
                    best  = distance;
                    found = node;
                }
            }
        }
        result = found;
    }
    return result;
}

// Hops the leader onto the nearest crossable rope node, to cross the rope (LEADER_MOVEMENT_ROPE);
// returns 0 when none is in reach.
Bool fdLeaderStepOntoRope(void)
{
    ACTOR     *leader = fdActorLookup(MainRoutineStateWork.leaderActorId);
    SPR       *sprite = leader->sprite;
    ROPE_NODE *node   = fdRopeFindNodeNear(&leader->x.fixed);
    Uint8     *flags;

    FieldStateWork->blockedSteps = 0;
    if (node == NULL)
        return FALSE;
    sySoundPlayStub(SE_JUMP);
    leader->acceleration = toFIXED(1);
    leader->speedLimit   = toFIXED(2);
    leader->velocityY    = toFIXED(4);
    leader->watchedActor = (union FIELD_OBJECT *)node;
    fdActorSelectAnimationStub(leader, ANIM_WALK);
    fdActorSetMoveTargetStub(leader, node->x, node->y, node->z);
    fdActorWaitForMoveStub(leader);
    leader->timer                     = leader->motionFlags;
    flags                             = &leader->priorityFlags;
    leader->userValue                 = sprite->flags;
    leader->savedSpritePriority       = sprite->image.priority;
    leader->priorityFlags             = *flags & ~ACTOR_PRIORITY_AUTOMATIC;
    sprite->flags                     = 0;
    sprite->image.priority            = 1;
    MainRoutineStateWork.movementMode = LEADER_MOVEMENT_ROPE;
    return TRUE;
}

// Hops the leader off a tied rope a metatile in the direction the pad holds, when that metatile is
// open; returns 0 otherwise.
Bool fdLeaderStepOffRope(void)
{
    ACTOR *leader = fdActorLookup(MainRoutineStateWork.leaderActorId);
    SPR   *sprite = leader->sprite;
    FIXED  position[3];
    Uint32 angle;

    FieldStateWork->blockedSteps = 0;
    angle                        = RopeKeyHeadings[DPAD_INDEX(PerWork.data)];
    if (angle == DPAD_ANGLE_NONE)
        return FALSE;
    leader->x.fixed = (leader->x.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    leader->z.fixed = (leader->z.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    position[0]     = leader->x.fixed;
    position[1]     = leader->y.fixed;
    position[2]     = leader->z.fixed;
    syVectorAddPolarOffset(toFIXED(16), angle, position);
    leader->groundHeight = leader->y.fixed - toFIXED(8);
    if (fdMapGridGetTerrainKindAtStub(leader->layer, position[0], position[2])
        || fdMapGridCheckCollisionStub(leader, position))
        return FALSE;
    leader->facing         = angle;
    leader->priorityFlags |= ACTOR_PRIORITY_AUTOMATIC;
    leader->motionFlags    = leader->timer;
    leader->scaleX         = toFIXED(1);
    sprite->flags          = leader->userValue;
    sprite->rotation       = 0;
    sySoundPlayStub(SE_JUMP);
    leader->speedLimit   = toFIXED(2);
    leader->velocityY    = toFIXED(4);
    leader->acceleration = toFIXED(1);
    fdActorSelectAnimationStub(leader, ANIM_WALK);
    fdActorSetMoveTargetStub(leader, position[0], position[1], position[2]);
    fdActorWaitForMoveStub(leader);
    sprite->image.priority            = leader->savedSpritePriority;
    MainRoutineStateWork.movementMode = LEADER_MOVEMENT_WALK;
    return TRUE;
}

// Returns the nearest crossable tightrope node within reach of position, or NULL.
TIGHTROPE_NODE *fdTightropeFindNodeNear(Sint32 *position)
{
    TIGHTROPE_NODE *found;
    TIGHTROPE_NODE *result;
    TIGHTROPE_WORK *state;
    TIGHTROPE_NODE *node;
    Sint32          best;
    Sint32          i;

    found = NULL;
    state = TIGHTROPE_STATE;
    if (state == NULL)
    {
        result = NULL;
    }
    else
    {
        node = state->nodes;
        best = ROPE_NODE_DISTANCE_NONE;
        for (i = 0; i < ROPE_NODE_COUNT; i++, node++)
        {
            if (node->kind == ROPE_NODE_CROSSABLE)
            {
                // In pixels, squared.
                Sint32 dx       = (position[0] - node->x) >> 8;
                Sint32 dy       = (position[1] - node->y) >> 8;
                Sint32 dz       = (position[2] - node->z) >> 8;
                Sint32 distance = syMulFX(dx, dx) + syMulFX(dy, dy) + syMulFX(dz, dz);

                if (distance <= ROPE_NODE_REACH * ROPE_NODE_REACH && best > distance)
                {
                    best  = distance;
                    found = node;
                }
            }
        }
        result = found;
    }
    return result;
}

// Hops the leader onto the nearest crossable tightrope node (LEADER_MOVEMENT_TIGHTROPE); returns 0
// when none is in reach.
Bool fdLeaderStepOntoTightrope(void)
{
    MAIN_ROUTINE_STATE *state  = &MainRoutineStateWork;
    ACTOR              *leader = fdActorLookup(state->leaderActorId);
    SPR                *sprite = leader->sprite;
    TIGHTROPE_NODE     *node   = fdTightropeFindNodeNear(&leader->x.fixed);
    Uint8              *flags;

    FieldStateWork->blockedSteps = 0;
    if (node == NULL)
        return FALSE;
    sySoundPlayStub(SE_JUMP);
    leader->acceleration = toFIXED(1);
    leader->speedLimit   = toFIXED(2);
    leader->velocityY    = toFIXED(4);
    leader->watchedActor = (union FIELD_OBJECT *)node;
    fdActorSelectAnimationStub(leader, ANIM_WALK);
    fdActorSetMoveTargetStub(leader, node->x, node->y, node->z);
    fdActorWaitForMoveStub(leader);
    leader->timer               = leader->motionFlags;
    leader->userValue           = sprite->flags;
    leader->savedSpritePriority = sprite->image.priority;
    flags                       = &leader->priorityFlags;
    leader->priorityFlags       = *flags & ~ACTOR_PRIORITY_AUTOMATIC;
    sprite->flags               = 0;
    sprite->image.priority      = 1;
    state->movementMode         = LEADER_MOVEMENT_TIGHTROPE;
    return TRUE;
}

// Hops the leader off a tightrope a metatile in the direction the pad holds, when that metatile is
// open; returns 0 otherwise.
Bool fdLeaderStepOffTightrope(void)
{
    ACTOR *leader = fdActorLookup(MainRoutineStateWork.leaderActorId);
    SPR   *sprite = leader->sprite;
    FIXED  position[3];
    Uint32 angle;

    FieldStateWork->blockedSteps = 0;
    angle                        = RopeKeyHeadings[DPAD_INDEX(PerWork.data)];
    if (angle == DPAD_ANGLE_NONE)
        return FALSE;
    leader->x.fixed = (leader->x.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    leader->z.fixed = (leader->z.fixed & FIELD_METATILE_MASK) + toFIXED(8);
    position[0]     = leader->x.fixed;
    position[1]     = leader->y.fixed;
    position[2]     = leader->z.fixed;
    syVectorAddPolarOffset(toFIXED(16), angle, position);
    leader->groundHeight = leader->y.fixed - toFIXED(8);
    if (fdMapGridGetTerrainKindAtStub(leader->layer, position[0], position[2])
        || fdMapGridCheckCollisionStub(leader, position))
        return FALSE;
    leader->facing         = angle;
    leader->priorityFlags |= ACTOR_PRIORITY_AUTOMATIC;
    leader->motionFlags    = leader->timer;
    sprite->flags          = leader->userValue;
    sprite->rotation       = 0;
    sySoundPlayStub(SE_JUMP);
    leader->acceleration = toFIXED(1);
    leader->speedLimit   = toFIXED(2);
    leader->velocityY    = toFIXED(4);
    fdActorSelectAnimationStub(leader, ANIM_WALK);
    fdActorSetMoveTargetStub(leader, position[0], position[1], position[2]);
    fdActorWaitForMoveStub(leader);
    sprite->image.priority            = leader->savedSpritePriority;
    MainRoutineStateWork.movementMode = LEADER_MOVEMENT_WALK;
    return TRUE;
}
