// The Broken Seal's field/line_scroll.h: the line scroll's state is The Lost Age's own
// (field/field.h), in its heap slot.
#ifndef BOOK1_COMPAT_LINE_SCROLL_H
#define BOOK1_COMPAT_LINE_SCROLL_H
#include "field/field.h"
#define LineScroll               (*(LINE_SCROLL_STATE **)&RamHeapSlots->lineScroll)
#define LINE_SCROLL_WAVE_ENTRIES 256
#define LINE_SCROLL_WAVE_SCALE   256
#endif
