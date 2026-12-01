// Book 1's fdEffectSpawn: The Lost Age's copy of the effect spawner (field/field_effect_spawn.c,
// the twin of The Broken Seal's EFFECT_SPAWN), which each of its field overlays compiles for
// itself, as The Broken Seal's scenes do theirs. The prelude names it fdEffectSpawn. It creates
// the effect as a script does (scFieldActorCreate) and sets its sprite's flags and priority
// through this engine's functions; the update function it gives an effect is The Lost Age's
// fdEffectUpdateMotionScaleAndSpin, compiled here as well, which moves, grows and spins the
// effect as The Broken Seal's scFieldEffectUpdateMotionScaleAndSpin does.
//
// Two things differ from The Broken Seal's spawner: an effect's sprite priority is fixed at the
// leader's (ACTOR_PRIORITY_AUTOMATIC cleared) even without EFFECT_USE_PRIORITY, and the leader is
// MainRoutineStateWork.leaderActorId's actor rather than actor 0.
//
// tools/gs-book1/port_scenes.py copies this file to games/book1/src/scene/shared/, where the
// scenes include it; the paths below are from there.

#include "field/field_effect.h"

// The Broken Seal's default effect sprite, Book 1's own row, rather than The Lost Age's.
#undef EFFECT_DEFAULT_TYPE
#define EFFECT_DEFAULT_TYPE SPRITE_DUST_PUFF

// The Lost Age's own routine of this name, which its spawner calls (the prelude gives the name to
// the scenes' copy).
#undef scSetActorSpritePriority
#define scSetActorSpritePriority scB1EngineSetActorSpritePriority
#include "../../../../tla/src/scene/shared/actor_set_sprite_priority.c"

#include "../../../../tla/src/field/field_effect_move.c"

#define EFFECT_SET_MODE   fdActorSelectAnimation
#define EFFECT_SET_SCRIPT fdActorStartScript
#define EFFECT_SPRITE_PRIORITY
#include "../../../../tla/src/scene/shared/field_effect_spawn.c"
#undef scSetActorSpritePriority
#define scSetActorSpritePriority scB1SetActorSpritePriority
