<!-- Read out of Golden Sun: Fallen Star (VanishMantle's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Fallen & Risen Star pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Fallen Star (VanishMantle) vs clean Golden Sun (E): code changes

## Summary
- Fallen Star has almost no code changes. 215,890 bytes differ in the first 8 MB, and exactly ONE function differs: `mnDjinnMenuRunPreview`, 5 bytes at 0x080adb2c.
- There is no new code anywhere. No BL was changed, no literal in a code pool was changed, and no new routine exists in padding.
- All 96 scene overlays unpack byte-identical to the clean ROM (checked with a Python port of the tagged-LZ decoder). 32 were only repacked by the editor and 11 of those moved. So there are no script/overlay code changes either.
- The 87 bytes beyond 8 MB are ASCII at file offset 0xfffd80-0xfffdd6: "The 9999 HP and PP patch was created by Salanewt in 2012, thank you for using my patch!". Everything else past 8 MB is zero (file is 16,776,663 bytes).
- The 5 changed code bytes (`9c 20 80 01 0f`) look like that patch landing on the wrong code: `movs r0,#0x9c; lsls r0,#6` builds 0x2700, and a following `adds r0,#0xf` would give 9999. UNCONFIRMED that this is the patch's origin. In this ROM it does not raise any cap; it only breaks a colour check in the Djinn trade preview.
- Data changes that are mine to report (not on the excluded list):
  - `ItemRareItemStockIndex`: 23 items given Artifact stock slots 100-122.
  - `BattleSprites`: 35 rows changed (sprite and/or palette only).
  - `ResourceDirectoryTable`: 12 rows repointed (11 moved overlays, plus row 0).
  - `TextMessageBanks`: 7 bank data pointers moved.
- Every other changed byte is one of: an excluded data table, live text, a repacked overlay, the editor's free-space list, or stale bytes in areas that list marks free. All 215,890 bytes are attributed.
- Row 0 of the resource directory (was `RomStart`) now points at 0x08039310, an editor-written free-space list. It is data, not code.
- One thing for whoever has the Djinn table: the last 8 bytes of `DjinnDefinitionTable` (0x89624-0x8962b) were overwritten with stale text bytes.
- Nothing needs re-implementing in C beyond (optionally) the one-line Djinn preview change, which is almost certainly an accident.

## 1. Changed symbols

### Functions (1)
| Symbol | Address | Size | Differing bytes |
|---|---|---|---|
| mnDjinnMenuRunPreview | 0x080ad6d4 | 0xc20 | 5 (0x080adb2c-0x080adb30) |

### Data, mine
| Symbol | Address | Size | Differing bytes |
|---|---|---|---|
| ItemRareItemStockIndex | 0x0807b490 | 0x200 | 23 |
| BattleSprites | 0x080c7420 | 0x560 | 57 |
| ResourceDirectoryTable | 0x08320000 | 0xfa0 | 31 |
| TextMessageBanks | 0x080736b8 | 0x150 | 19 |

### Data, excluded (byte counts only)
| Symbol | Address | Differing bytes |
|---|---|---|
| ItemDefinitionTable | 0x0807b6a8 | 1272 |
| AbilityDefinitions | 0x0807ee58 | 785 |
| EnemyDefinitions | 0x08080ec8 | 2299 |
| ClassDefinitionTable | 0x08084b1c | 59 |
| DjinnDefinitionTable | 0x0808926c | 8 (all in its last 8 bytes, 0x89624-0x8962b; see section 7) |
| CharacterDefinitionTable | 0x080844ec | 8 |
| CharacterLevelExpTable | 0x0807a830 | 301 |
| SummonDefinitionTable | 0x08084a9c | 8 |
| ShopStockTable | 0x080b41ac | 0 |
| EnemyElementPresetTable | 0x08088e38 | 0 |
| Formations | 0x080c5c38 | 70 |
| AbilityBattleEffects | 0x080c2da0 | 145 |
| Text region 0x0803842c-0x080736b8 (TextMessageContexts) | | 10519, but this region now also holds 2 moved overlays and the free list (section 5) |

### Overlays (symbols starting "Overlay"): raw byte differences by clean address range
These counts are by clean symbol range. The hack re-laid this area, so a range can hold another overlay's bytes or text. Unpacked content is identical for all 96 (section 4).

Title 880, FileScreen 4302, WorldMap 13124, ValePrologue 11088, Vale 14825, ValePlaza 7261, SolSanctumLunaSolRooms 5226, SolSanctumStatue 5099, Vault 4643, LogRoomsA 11173, StoneRooms 484, VaultRevisit 3549, GomaCavePond 228, GomaCavePillar 3636, Imil 6271, ImilFuchinFalls 5924, MercuryLighthouseEntrance 7536, TolbiGames 4518, Suhalla 814, TimberRoomsA 1798, SuhallaGate 1687, TunnelRuins 8813, TimberRoomsBc 3211, VenusLighthouse 15968, VenusLighthouseAerie 13707, BattleArena 4104, TestScenes 258, MenuTest 1744.

### Padding after a symbol (clean bytes all zero), attributed by nm to the preceding symbol
| nm attributed it to | Range (ROM offset) | Bytes | What it really is |
|---|---|---|---|
| MapsTail | 0x1404c-0x14d60 | 3323 | OverlayTimberRoomsBc, moved (resource 967) |
| WindowSpritePointerTiles | 0x7396c-0x76604 | 11324 | OverlayLogRoomsA, moved (resource 899) |
| DjinnDefinitionTable pad | 0x8962c-0x8a000 | 2487 | stale text bytes; free per editor list |
| MapScreenAreaMarkers | 0xa0284-0xa0cdd | 2621 | text bank 1 data (live) |
| DjinnFiguresSpriteIds | 0xaf314-0xaffee | 3259 | OverlayLalivero, moved (resource 966) |
| InnPricesPerGuest | 0xb4ac4-0xb4f13 | 1252 incl. tail | text bank 4 data (live); 0xb4f13-0xb4ffd is a stale copy of the free list |
| BlitterImmediatePowers | 0xef054-0xeffd3 | 3925 | OverlayLemurianShip, moved (resource 970) |
| CreditsFont | 0xf1a64-0xf2000 | 1420 | stale text bytes; free per editor list |
| TitlePaletteFadeChannelCurveContrast | 0xf3ab0-0xf3e7b | 1236 incl. tail | text bank 6 data (live); tail to 0xf3ffd stale |
| LuckyDiceRowDepths | 0xf5428-0xf5fa5 | 2991 incl. tail | text bank 5 data (live); tail to 0xf5ff2 stale |
| LuckyWheelsTitleLetterWidths | 0xf8740-0xf8ffb | 2206 | stale older copy of text bank 1 data; free per editor list |
| SongSeUnusedSparklingLettering | 0x184698-0x184ff4 | 2366 | stale older copy of text bank 1 data; free per editor list |

None of these is Thumb code (section 6).

## 2. mnDjinnMenuRunPreview (0x080ad6d4), the only changed function

Clean, 0x080adb1a:
```
80adb1a: 465c       mov  r4, fp
80adb1c: 2c00       cmp  r4, #0
80adb1e: d14c       bne  0x80adbba          ; not a trade: skip
80adb20: 25bd       movs r5, #189
80adb22: 006d       lsls r5, r5, #1         ; 0x17a
80adb24: 444d       add  r5, r9             ; &menu->pairEntries[1]
80adb26: 882a       ldrh r2, [r5, #0]
80adb28: 4643       mov  r3, r8             ; DJINN_ENTRY_IS_SET
80adb2a: 4013       ands r3, r2
80adb2c: 2b00       cmp  r3, #0
80adb2e: d103       bne  0x80adb38
80adb30: 2002       movs r0, #2             ; TEXT_COLOR_RED
80adb32: f767 fac1  bl   0x80150b8          ; mnTextSetColorStub
80adb36: 882a       ldrh r2, [r5, #0]
```
Hack (bytes `00 2b 03 d1 02` became `9c 20 80 01 0f`):
```
80adb2c: 209c       movs r0, #156
80adb2e: 0180       lsls r0, r0, #6         ; r0 = 0x2700, then discarded
80adb30: 200f       movs r0, #15            ; TEXT_COLOR_WHITE / normal
80adb32: f767 fac1  bl   0x80150b8          ; mnTextSetColorStub, now unconditional
80adb36: 882a       ldrh r2, [r5, #0]
```
Original C, `games/tbs/src/menu/menu_djinn_preview.c` lines 243-248:
```c
if (mode == DJINN_COMPARE_TRADE)
{
    if ((menu->pairEntries[1] & DJINN_ENTRY_IS_SET) == 0)
    {
        mnTextSetColorStub(TEXT_COLOR_RED);
    }
    mnTextDrawMessageAsTilesStub(... pairEntries[1] ... , menu->helpWindow, 48, 16);
```
Hack as C:
```c
if (mode == DJINN_COMPARE_TRADE)
{
    mnTextSetColorStub(15);   /* always; the IS_SET test is gone */
    mnTextDrawMessageAsTilesStub(... pairEntries[1] ... , menu->helpWindow, 48, 16);
```
Effect: in the trade preview, the second Djinni's name is always drawn in the normal colour, never red when it is on standby. The first Djinni's check (lines 227-230) is untouched.

Origin: `movs r0,#0x9c; lsls r0,#6; adds r0,#0xf` is the usual way to build 9999 (0x270f). Five of those six bytes are what was written; the sixth byte here is still the original 0x20, which makes the last instruction `movs r0,#15` instead of `adds r0,#15`. That the "9999 HP and PP" patch was built for a different ROM and landed here by accident is UNCONFIRMED (I did not have the patch file). What is confirmed: no other code byte in the first 8 MB differs, so no HP/PP cap was changed in code in this ROM.

## 3. Data tables that are mine

### ItemRareItemStockIndex (0x0807b490), `games/tbs/src/game/rare_item_stock.c:8`
Read by `gmItemAdjustRareItemStock` (`games/tbs/src/game/game_inventory.c:464-471`): the value is the item's `RareItemStock` slot plus one, 0 for none. Clean values run 1-99. `RARE_ITEM_STOCK_COUNT` is 128 (`games/tbs/include/game/game.h:98`), so the new values 100-122 are valid slots 99-121 and need no code change. All 23 were 0 in the clean ROM. Only item 230 has a name in `item_ids.h` (ITEM_DRAGONS_EYE); the rest are spare ids there, which the hack's ItemDefinitionTable presumably fills (not mine).

| Item id | New value | Item id | New value |
|---|---|---|---|
| 12 | 119 | 179 | 109 |
| 28 | 121 | 197 | 108 |
| 39 | 120 | 208 | 104 |
| 51 | 122 | 209 | 105 |
| 114 | 115 | 210 | 106 |
| 115 | 116 | 211 | 107 |
| 116 | 117 | 230 | 110 |
| 117 | 118 | 253 | 103 |
| 174 | 111 | 254 | 102 |
| 175 | 112 | 260 | 100 |
| 176 | 113 | 261 | 101 |
| 177 | 114 | | |

### BattleSprites (0x080c7420), `games/tbs/src/battle/battle_sprites.c:10`, struct in `games/tbs/include/battle/battle_sprites.h:12`
8-byte rows by unit id. Only `animation` (u16) and `palette` (bits 1-4 of byte 3) change; no other field changes in any row. Enemy names below are the enum at unit id (unit 8 = ENEMY_NONE = first enum value); my first pass printed names shifted by 8, so the names are left out here and the unit id is authoritative.

| Unit id | Clean row | Hack row | animation | palette |
|---|---|---|---|---|
| 8 | 0000000000000000 | e001000600000000 | 0 -> 480 | 0 -> 3 |
| 10 | c501470000000000 | d401470400000000 | 453 -> 468 | 0 -> 2 |
| 30 | e601022800000000 | e601022600000000 | | 4 -> 3 |
| 31 | e601022000000000 | e601022200000000 | | 0 -> 1 |
| 54 | d401a10800000000 | e201a10800000000 | 468 -> 482 | |
| 61 | c201a42600000000 | e201a42600000000 | 450 -> 482 | |
| 79 | d101a02400000000 | d101a02800000000 | | 2 -> 4 |
| 85 | ae01602600000000 | ae01602a00000000 | | 3 -> 5 |
| 86 | d201002020000000 | df01002220000000 | 466 -> 479 | 0 -> 1 |
| 88 | d201002620000000 | 2e01002020000000 | 466 -> 302 | 3 -> 0 |
| 94 | a501002400000000 | b101002400000000 | 421 -> 433 | |
| 98 | 98010a2040000000 | e2010a2840000000 | 408 -> 482 | 0 -> 4 |
| 100 | 98010a2840000000 | 2f010a2840000000 | 408 -> 303 | |
| 103 | 9301002400000000 | 2c01002000000000 | 403 -> 300 | 2 -> 0 |
| 105 | c001c02000000000 | fe01c02000000000 | 448 -> 510 | |
| 106 | c001c02a00000000 | c001c02400000000 | | 5 -> 2 |
| 109 | cb01e10820000000 | d201e10020000000 | 459 -> 466 | 4 -> 0 |
| 110 | 9b01a42000000000 | b301a42400000000 | 411 -> 435 | 0 -> 2 |
| 111 | 9b01a42400000000 | 9b01a42600000000 | | 2 -> 3 |
| 112 | 9b01a42600000000 | 2d01a42000000000 | 411 -> 301 | 3 -> 0 |
| 117 | 9101022000000000 | ad01022a00000000 | 401 -> 429 | 0 -> 5 |
| 118 | 0000000000000000 | df01000600000000 | 0 -> 479 | 0 -> 3 |
| 119 | 0000000000000000 | de01000200000000 | 0 -> 478 | 0 -> 1 |
| 120 | 0000000000000000 | e001000a00000000 | 0 -> 480 | 0 -> 5 |
| 128 | ad01a02a00000000 | ad01a02600000000 | | 5 -> 3 |
| 129 | ad01a02200000000 | b401a02400000000 | 429 -> 436 | 1 -> 2 |
| 140 | d8010a2420000000 | e3010a2a20000000 | 472 -> 483 | 2 -> 5 |
| 142 | da01a0262a000000 | 3101a0242a000000 | 474 -> 305 | 3 -> 2 |
| 143 | da01a02a2a000000 | 2f01a0202a000000 | 474 -> 303 | 5 -> 0 |
| 146 | d701a42800000000 | d701a42600000000 | | 4 -> 3 |
| 150 | d901c00020000000 | d901c00620000000 | | 0 -> 3 |
| 152 | d901c00020000000 | d901c00820000000 | | 0 -> 4 |
| 153 | d901c00020000000 | d901c00420000000 | | 0 -> 2 |
| 155 | d901c00020000000 | d901c00420000000 | | 0 -> 2 |
| 157 | d901c00020000000 | b201c00220000000 | 473 -> 434 | 0 -> 1 |

Animation ids 300-305 and 510 are sprite numbers outside the clean enemy range (401-483); whether the hack adds sprite art at those ids is for whoever has graphics. Units 8 and 118-120 were all-zero rows in the clean ROM.

### ResourceDirectoryTable (0x08320000), `games/tbs/src/system/resource_directory.s`
| Row | Clean | Hack | Meaning |
|---|---|---|---|
| 0 | 08000000 (RomStart) | 08039310 | editor free-space list (section 5) |
| 882 OverlayValePrologue | 0877dd1c | 0877dc34 | repacked, moved |
| 883 OverlayVale | 08780898 | 0878082a | repacked, moved |
| 899 OverlayLogRoomsA | 08794ac0 | 0807396c | repacked, moved to padding |
| 901 OverlayVaultRevisit | 08797990 | 0879798c | repacked, moved |
| 904 OverlayGomaCavePond | 08799998 | 0803a0b6 | moved into old text area |
| 965 OverlayBabiLighthouse | 087ef4f4 | 08794ac0 | moved to old LogRoomsA place |
| 966 OverlayLalivero | 087f148c | 080af314 | moved to padding |
| 967 OverlayTimberRoomsBc | 087f21b8 | 0801404c | moved to padding |
| 970 OverlayLemurianShip | 087fa4ec | 080ef054 | moved to padding |
| 972 OverlayTestScenes | 087fc618 | 08799998 | moved to old GomaCavePond place |
| 973 OverlayIncreaseItemAndLevel | 087fc720 | 0803961a | moved into old text area |

Nothing in `games/tbs/src` reads row 0 by number that I found (grep for `ResourceDirectoryTable[0]` / `syResourceGetTableEntry(0)` returned nothing); that it is never read at run time is UNCONFIRMED.

### TextMessageBanks (0x080736b8)
Entries are pairs (data pointer, 256-byte length-table pointer). Only data pointers moved; the length tables stay in place and their contents changed. Text content is not mine.

| Bank | Clean data | Hack data | Hack size |
|---|---|---|---|
| 0 | 08038434 | 087969ec | 2827 |
| 1 | 08038d07 | 080a0284 | 2649 |
| 2 | 0803961a | 08038434 | 1666 |
| 3 | 08039d10 | 08038d07 | 1545 |
| 4 | 0803a2e7 | 080b4ac4 | 1103 |
| 5 | 0803a77a | 080f5428 | 2941 |
| 6 | 0803b28e | 080f3ab0 | 971 |

Banks 7 and up keep their addresses.

## 4. Overlays: all 96 unpack identical
Resource rows 879-974 were unpacked from both ROMs at each ROM's own pointer (tagged LZ, general form tag 0 and palette form tag 1, ported from `tools/shared/lz.c`). The decoder's consumed length matches the clean symbol sizes exactly (for example OverlayValePrologue 11132 bytes = 0x780898 - 0x77dd1c). Result: 96 of 96 identical after unpacking.

32 overlays have different packed bytes; in the hack all 32 use tag 0, where the clean ROM used tag 1 for some. Those are: Title, FileScreen, WorldMap, ValePrologue, Vale, ValePlaza, SolSanctumLunaSolRooms, SolSanctumStatue, Vault, LogRoomsA, StoneRooms, VaultRevisit, GomaCavePond, GomaCavePillar, Imil, ImilFuchinFalls, MercuryLighthouseEntrance, TolbiGames, Suhalla, TimberRoomsA, SuhallaGate, TunnelRuins, BabiLighthouse, Lalivero, TimberRoomsBc, VenusLighthouse, VenusLighthouseAerie, LemurianShip, BattleArena, TestScenes, IncreaseItemAndLevel, MenuTest.

So the hack's editor re-saved these scenes without any net change. A port needs nothing from them.

## 5. The editor's free-space list (resource row 0 -> 0x08039310)
0x39310-0x394ac: 51 pairs of (address, byte count) sorted by count, ended by the word 0x7fffffff. Address top byte is 0x08 or 0x18; the meaning of the 0x10 flag is UNCONFIRMED (it is set on every entry whose clean bytes were non-zero, and on some zero-padding entries the editor had already used once). Examples: (0x187795e2, 4) is the 4 bytes saved by repacking OverlayTitle; the last entry (0x087fd4bc, 0x01802b44) runs to 0x0a000000, i.e. the editor treats the cart as 32 MB.

Stale older copies of the same list sit at 0x7f6d29-0x7f6e5d, 0x7fc618-0x7fc71c and 0xb4f13-0xb4ffd. These are why changed "pointers" into padding show up inside overlay ranges; they are not live.

## 6. Is any changed run code? No.
Accounting for all 215,890 differing bytes:

| Bytes | What |
|---|---|
| 178,265 | live repacked overlays (unpack identical) |
| 18,211 | areas the editor's list marks free: stale text, stale overlay tails, stale list copies |
| 13,638 | live text bank data |
| 4,431 | item/ability/enemy/character/summon/class tables |
| 409 | live free-space list |
| 301 | CharacterLevelExpTable |
| 291 | text bank length tables |
| 145 | AbilityBattleEffects |
| 70 | Formations |
| 57 | BattleSprites |
| 31 | ResourceDirectoryTable |
| 23 | ItemRareItemStockIndex |
| 13 | 0xb4ff0-0xb4ffd, tail of a stale list copy |
| 5 | mnDjinnMenuRunPreview |

Why none of the 64+ byte runs can be code:
- No BL and no code literal changed anywhere, and overlays unpack identical, so nothing can branch to new code.
- The only changed aligned words that hold ROM pointers are in ResourceDirectoryTable, TextMessageBanks and the free-list copies (plus chance matches inside packed data).
- BL-pair test on each run not otherwise identified: 0 BL-shaped pairs land on a known function start in any of them (0x39d10, 0x3a2e7, 0x3a77a, 0x8962c, 0xf1a64, 0xf8740, 0x184698, 0x780742, 0x7f220a, 0x7f6d29, 0x7fc618, and the padding tails). Control: the clean `mnDjinnMenuRunPreview` has 129 BL pairs, 128 landing on function starts.
- The stale runs at 0xf8740 and 0x184698 start with the same bytes as live text bank 1 (`5a b8 33 ae c1 32 46 14 2b ba 8e 62`); 0x39d10 holds an older copy of bank 4's data.

## 7. Notes for the owners of excluded data
- DjinnDefinitionTable: its only 8 differing bytes are its last 8 (0x89624-0x8962b), now `5a b8 33 ae c1 32 46 14`, the start of a stale text blob that runs on to 0x8a000. The editor's list has a free entry starting at 0x89624, 8 bytes before the table's end in the decomp. This looks like editor damage to the last row, not an intended edit (UNCONFIRMED).
- ShopStockTable and EnemyElementPresetTable are unchanged.
- The area 0x7ef446-0x7f2f11 (old BabiLighthouse, Lalivero, TimberRoomsBc) and 0x7fa4ec-0x7fb4a5, 0x7fc618-0x7fcd1d are free in the hack and hold stale bytes.

## Files
- Scripts: (working files, not kept)/ (diff.py, runs.py, tabs.py, lz.py, ovl2.py, free.py, fin.py)
- Symbol list with counts: (working files, not kept)/symdiff.txt
- This report: (working files, not kept)/report.md
