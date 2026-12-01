#ifndef ALCHEMY_BOOK1_CLASSES_H
#define ALCHEMY_BOOK1_CLASSES_H

// Book 1's classes: The Broken Seal's class table and the names only it has.

#include "game/class_djinn.h"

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

#endif // ALCHEMY_BOOK1_CLASSES_H
