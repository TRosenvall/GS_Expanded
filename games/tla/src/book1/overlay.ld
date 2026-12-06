/* Book 1's overlays: The Broken Seal's scenes on The Lost Age's engine, which
   only the expanded build links. ld_script.ld includes this file after
   overlay.ld. The overlays themselves are listed in games/book1/src/overlay.ld,
   which tools/gs-book1/port_scenes.py writes and the build reads the overlays'
   names from, as it reads The Lost Age's from overlay.ld. */
/* An overlay and what it keeps in memory must end before the map's metatiles
   (RamMapMetatileBuffer, 0x02010000), which every map and the World Map load
   after it. Book 1's World Map with the Free Roam pack's ship went past and
   had its last tables overwritten, with nothing said. */
#define BOOK1_OVERLAY_FITS \
    ASSERT(. <= 0x02010000, "a Book 1 overlay runs into the map's metatiles at 0x02010000")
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
    BOOK1_OVERLAY_FITS \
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
    BOOK1_OVERLAY_FITS \
    /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.note*) } \
}

#include "../../../book1/src/overlay.ld"
