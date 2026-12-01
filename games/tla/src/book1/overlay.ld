/* Book 1's overlays: The Broken Seal's scenes on The Lost Age's engine, which
   only the expanded build links. ld_script.ld includes this file after
   overlay.ld. The overlays themselves are listed in games/book1/src/overlay.ld,
   which tools/gs-book1/port_scenes.py writes and the build reads the overlays'
   names from, as it reads The Lost Age's from overlay.ld. */
#define BOOK1_OVERLAY(source) \
SECTIONS \
{ \
    .text 0x2008000 : \
    { \
        */games/tla/src/scene/entry.o(.text) \
        */source.o(.text) \
        */imports.o(.text) \
        */source.o(.data) \
    } \
    .bss : \
    { \
        */source.o(.bss COMMON) \
    } \
    /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.note*) } \
}
/* An overlay with a part in an object of its own, The Broken Seal's
   SCENE_AND: a list of packed pictures (.rodata), which The Broken Seal links
   after the overlay's code and import table and before its .data. */
#define BOOK1_OVERLAY_AND(source, part) \
SECTIONS \
{ \
    .text 0x2008000 : \
    { \
        */games/tla/src/scene/entry.o(.text) \
        */source.o(.text) \
        */imports.o(.text) \
        */part.o(.rodata) \
        */source.o(.data) \
    } \
    .bss : \
    { \
        */source.o(.bss COMMON) \
    } \
    /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.note*) } \
}

#include "../../../book1/src/overlay.ld"
