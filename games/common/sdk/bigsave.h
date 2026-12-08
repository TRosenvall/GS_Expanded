// The editor build (docs/bigsave-test.md): 1 builds a ROM that declares the 128 KB flash chip and
// keeps the map editors' edits in its second bank (book1/map_edits.h, "The editor build"), 0 the
// game as it is. It is 0 unless the build is run as `make gs-en GS_BIGSAVE=1`
// (tools/gs-book1/cut_playtest.py --bigsave).
#ifndef SDK_BIGSAVE_H
#define SDK_BIGSAVE_H
#ifndef GS_BIGSAVE
#define GS_BIGSAVE 0
#endif
// The 128 KB chips' ids as ReadFlashId returns them (the device's above the maker's): Sanyo's,
// which mGBA and VBA-M answer with, and Macronix's.
#define FLASH_ID_SANYO_128K    (0x13 << 8 | 0x62)
#define FLASH_ID_MACRONIX_128K (0x09 << 8 | 0xc2)
#define FLASH_SIZE_128K        131072
// Chooses the bank (0 or 1, 64 KB each) that the sectors 0 to 15 name, after the two unlock writes.
#define FLASH_COMMAND_BANK     0xB0
#endif
