// The version of the SDK's flash library and the chips IdentifyFlash knows.

#include "types.h"
#include "sdk/flash_data.h"
#include "sdk/bigsave.h"

#if GS_BIGSAVE
#include "sdk/flash.h"

// The test of the larger chip: the name the SDK's library for the 128 KB chip carries, which is
// how an emulator that looks through the ROM for a save type (VBA-M: the first of "EEPROM_",
// "SRAM_", "FLASH1M_", "FLASH512_" or "FLASH" at an address that divides by 4) knows to give
// the game 128 KB. The 64 KB library's name is not in the ROM beside it.
const char Flash_Version[] __attribute__((aligned(4))) = "FLASH1M_V103";

// The 128 KB chips, by the ids emulators answer with: the Macronix chip's functions and times (the
// commands are the same), the sectors 0 to 15 of whichever bank is chosen.
#define FLASH_CHIP_128K(name, chipId)                                                              \
    const struct FlashSetupInfo name = {                                                           \
        .program     = ProgramFlashSector,                                                         \
        .eraseChip   = EraseFlashChip,                                                             \
        .eraseSector = EraseFlashSector,                                                           \
        .wait        = WaitForFlashWrite,                                                          \
        .maxTime     = (u16 *)Flash_MaxTimeMacronix,                                               \
        .type        = {.romSize = FLASH_SIZE_128K,                                                \
                        .sector  = {.size = 4096, .shift = 12, .count = 16, .top = 0},             \
                        .wait    = {3, 1},                                                         \
                        .id      = {.joined = (chipId)}},                                          \
    }
extern const u16 Flash_MaxTimeMacronix[];
FLASH_CHIP_128K(Flash_ChipSanyo128, FLASH_ID_SANYO_128K);
FLASH_CHIP_128K(Flash_ChipMacronix128, FLASH_ID_MACRONIX_128K);
#else
// The flash functions' name and version, kept in the ROM; nothing reads it.
const char                         Flash_Version[] = "FLASH_V123";
#endif

// The chips IdentifyFlash tries, in order; the last, with id 0, ends the list.
const struct FlashSetupInfo *const Flash_Chips[]   = {
    &Flash_ChipSst,
    &Flash_ChipAtmel,
    &Flash_ChipMacronix,
    &Flash_ChipPanasonic,
#if GS_BIGSAVE
    &Flash_ChipSanyo128,
    &Flash_ChipMacronix128,
#endif
    &Flash_ChipDefault,
};
