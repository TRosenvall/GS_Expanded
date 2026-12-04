#ifndef ALCHEMY_BOOK1_CLASSES_H
#define ALCHEMY_BOOK1_CLASSES_H

// Book 1's classes: The Broken Seal's class table and the names only it has.

#include "game/character.h"

// The Broken Seal's series for the classes a character holds whatever its Djinn, where The Lost Age
// has nothing.
#define CLASS_SERIES_FIXED 11

// The classes of CLASS_SERIES_FIXED, the last rows of The Broken Seal's table.
enum Book1FixedClass
{
    CLASS_ISAAC_CHILD = 200, // Isaac in the prologue
    CLASS_GARET_CHILD,       // Garet in the prologue
    CLASS_FLAME_USER,        // Jenna, whatever her Djinn
    BOOK1_CLASS_COUNT
};

// The abilities only The Broken Seal names (tools/gs-book1/gen_battle.py).
#include "ability_ids.h"
#include "b1_ability_ids.h"

extern const CLASS_DEFINITION Book1ClassDefinitionTable[];

// The Reloaded pack (GS_PACK_RELOADED): Golden Sun Reloaded's tables for Book 1, Caledor's work,
// written by tools/gs-packs/reloaded.py in the layouts of Book 1's own and kept as words
// (reloaded_tables.inc, in tables.c). A Book 1 file with the pack on reads these.
extern const Uint32 ReloadedBook1ClassWords[];
extern const Uint32 ReloadedBook1CharacterWords[];
#define BOOK1_CLASS_TABLE                                                                          \
    ((MainRoutineStateWork.packs[0] & GS_PACK_RELOADED)                                            \
         ? (const CLASS_DEFINITION *)ReloadedBook1ClassWords                                       \
         : Book1ClassDefinitionTable)

#endif // ALCHEMY_BOOK1_CLASSES_H
