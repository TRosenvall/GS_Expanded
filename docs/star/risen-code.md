<!-- Read out of Golden Sun: Risen Star (VanishMantle's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Fallen & Risen Star pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun: Risen Star (VanishMantle) - code changes read against the clean TLA ROM

## Summary
- 268,950 bytes differ, all attributed to 51 nm symbols. Only 6 are functions (138 bytes); the main-ROM code changes are few and small.
- Code changes: (1) character HP/PP cap 1999 -> 9999 (gmUnitCalculate; Salanewt's patch, credit string at 0x08fffd80); (2) curse (grimReaper) countdown 7 -> 4 turns (btAbilityApplyToTarget); (3) gmClassDetermine: Jenna/Piers special series removed, characters 4..7 (Felix, Jenna, Sheba, Piers) get series + 20, and five class items 443..447 give series 15..19 (was three: 443, 444, 445 -> 15, 16, 17); (4) new game: starting Psynergy read from a table (Jenna gains Move, Piers loses Douse); (5) loading a file also sets BattleRandomSeed = play time; (6) BattleEffectHandlers[47] (kind 48, was NULL) = new stub btEffectRunHealingMotes(args, 10).
- btObjectMake: jump table turned into a value table with the SAME eight sprite ids: no behaviour change.
- Hazards: gmMainRoutineStateInitDefaults skips `movs r2,#163` (same editor patch as in Reloaded), so five field writes go through a stale r2 (consequence UNCONFIRMED); gmClassDetermine's patch zeroed the `b 0x80b0262` after "class found", so the search loop runs a second time with the levels pointer = 4 (harmless by my reading, UNCONFIRMED, not run).
- The five big blobs are NOT main-ROM code: three are relocated compressed overlays (ResourceDirectoryTable points to them), one is text banks plus a relocated overlay, one is stale freed text data. See section 3.
- IMPORTANT for whoever has the overlays: six overlays were moved, so a diff by their own symbol misses them (AirsRockInside, Alhafra, Kibombo, GabombaStatueChamber, TaopoSwamp, IzumoRooms). OverlayTitle and OverlayClear (code overlays) also changed.
- No new RAM is used except BattleRandomSeed (existing). No new byte tables are read by main-ROM code except the starting-Psynergy list at 0x08ed269e.

Tools in (working files, not kept)/: difffn.py (symbol diff, output diff.txt), runs.py (changed runs), dd.sh / dis.sh (disassembly diff), w.py (word diff), ptrs.py (new pointers into padding), free.py (editor free-space table). C paths are under games/tla/.

## 1. Symbol diff (bytes differing)
Functions: mnSaveChooseAndLoadFile 4, gmUnitCalculate 4 (3 instructions), gmMainRoutineStateInitDefaults 41, gmClassDetermine 53, btObjectMake 35, btAbilityApplyToTarget 1.
Data analysed here: BattleEffectHandlers 4, InnPricesPerGuest 8 (new stub in tail padding at 0x0810d200), ItemRareItemCounters 66, BattleSprites 75, ResourceDirectoryTable 19, TextMessageBanks 32 (pointers only), DjinnDefinitionTable tail padding (text bank + stub, part of its 3854), OverlayShopTest 152 (= new code 0x08fb8000..43 and a credit string 0x08fffd80..d6 in the ROM's zero tail), WindowFixedTileBlocks 11109, FieldPsynergyUnusedRows 16303, StatusScreenStatusIcons 9439, IrisConeMesh 23869, LuckyWheelsTitleLetterWidths 13991 (kinds in section 3).
Only listed (excluded): TextMessageContexts 24041 (text; also holds the editor's free-space table at 0x08067448), CharacterLevelExpTable 2134, ItemDefinitionTable 2470, AbilityDefinitions 1515, EnemyDefinitions 6175, CharacterDefinitionTable 29, SummonDefinitionTable 25, ClassDefinitionTable 3692, DjinnDefinitionTable 3854 (table changes only up to 0x080c6f68; 0x080c70b6.. is padding use, section 3), SceneEncounterRules 16, ShopStockTable 31, AbilityBattleEffects 294, Formations 187.
Overlays (bytes differing inside the ORIGINAL symbol range): OverlayTitle 893, OverlayClear 7145, OverlayWorldMap 15433, OverlayVenusLighthouseEntrance 6537, OverlayVenusLighthouse 4224, OverlayDaila 2308, OverlayDailaRooms 2702 (tail 0x08ed269e..c1 is the starting-Psynergy table, section 2.3), OverlayShrineOfTheSeaGod 8735, OverlayDehkanPlateau 11060, OverlayKibombo 5327 (range now holds Alhafra), OverlayGabombaStatue 15928, OverlayGabombaStatueChamber 4439, OverlayGabombaCatacombs 2496, OverlayTaopoSwamp 7714 (range now holds text bank 8), OverlayAquaRock 7823, OverlayAquaRockInside 12729, OverlayIzumoRooms 4298 (range now holds text banks 2 and 7), OverlayProx 11455, OverlayMarsLighthouseEntrance 14954, OverlayTreasureIsle 3082.
Not in the diff but changed by relocation (pointer moved, old bytes left in place): OverlayAirsRockInside, OverlayAlhafra.

## 2. Functions

### 2.1 gmUnitCalculate (0x080ad3f8), src/game/game_units.c:494-502
```
clean 80adb2c: movs r0,#218 ; lsls r0,r0,#3 ; adds r0,#255      ; 1999
hack  80adb2c: movs r0,#156 ; lsls r0,r0,#6 ; adds r0,#15       ; 9999
      80adb32: adds r1,r0,#0                                    ; hpLimit = ppLimit
```
Reached by `ldrb r3,[unit+0x129]; cmp r3,#0; bne 80adb2c` (classId != CLASS_NONE). Original C: `hpLimit = ppLimit = UNIT_CHARACTER_HP_MAX;` (include/game/character.h:83, 1999). Hack: `hpLimit = ppLimit = 9999;` for characters. The enemy arm (16383 / 9999) is unchanged. No other 1999 in the main ROM was changed (menus, item code etc. are byte-identical). The string at 0x08fffd80 reads "The 9999 HP and PP patch was created by Salanewt in 2012, thank you for using my patch!" (data only, nothing points to it).

### 2.2 btAbilityApplyToTarget (0x08120454), src/battle/battle_ability.c:1756-1761
```
8122250: add r5,r8 (unit+0x141) ; ldrb r3,[r5] ; cmp ,#0 ; bne ...
812225a: ldr r1,=... ; movs r0,#4 ; bl 0x8120360
8122262: movs r3,#7 -> movs r3,#4 ; strb r3,[r5]
```
Original: `target->grimReaper = CURSE_TURNS;` (7, battle_ability.c:13). Hack: `target->grimReaper = 4;` for ABILITY_EFFECT_CURSE and CURSE_THREE_ROLLS. (Same single change Reloaded made.)

### 2.3 gmMainRoutineStateInitDefaults (0x080addf0), src/game/game_units.c:752-760
The nine gmUnitLearnPsynergy calls at 0x080adf02..49 are replaced:
```
80adf02: push {r7} ; movs r5,#0 ; ldr r6,=0x08ed269e ; r7 = 0xffff
80adf0e: ldrh r1,[r6] ; adds r6,#2 ; cmp r1,r7 ; beq 80adf1e
80adf16: adds r0,r5,#0 ; bl 0x80af6f4 (gmUnitLearnPsynergy) ; b 80adf0e
80adf1e: adds r5,#1 ; cmp r5,#8 ; blt 80adf0e ; pop {r7} ; b 0x80adf4c
80adf28: .word 0x08ed269e          (0x80adf2c..49 are now dead code)
```
Table 0x08ed269e (u16 lists, one per character 0..7, each ended by 0xffff; sits after the recompressed OverlayDailaRooms, ends 0x08ed26c1):
`8c 00 95 00 ff ff | 8c 00 ff ff | 8d 00 90 00 ff ff | ff ff | 95 00 8c 00 ff ff | 8c 00 ff ff | 8d 00 ff ff | ff ff` (+ one spare ff ff).
```c
static const Uint16 start[] = { /*ISAAC*/0x8c,0x95,0xffff, /*GARET*/0x8c,0xffff, /*IVAN*/0x8d,0x90,0xffff, /*MIA*/0xffff,
                                /*FELIX*/0x95,0x8c,0xffff, /*JENNA*/0x8c,0xffff, /*SHEBA*/0x8d,0xffff, /*PIERS*/0xffff };
for (c = 0, p = start; c < 8; c++) for (; *p != 0xffff; p++) gmUnitLearnPsynergy(c, *p);  /* p++ past each 0xffff */
```
By the original C's names 0x8c = ABILITY_MOVE, 0x95 = RETREAT, 0x8d = MIND_READ, 0x90 = REVEAL. Against the original: Jenna now starts with Move; Piers no longer gets Douse (0x21); the rest is the same set (order within a character differs). Coins stay 200 (`movs r3,#200` unchanged).
Hazard (same as Reloaded section 9): the exit `b 0x80adf4c` lands one instruction past `movs r2,#163` (0x80adf4a). The following code does `lsls r2,r2,#2` and writes through r2: [state+0x28c] = 0 (transferredCoins), strh [+0x2bc] = 0 (forgeItem), strb [+0x274] = 0 (weirdAnswers), strb [+0x22c] = 1 and strb [+0x22b] = 1 (by struct order msgSpeed and unusedAfterSpeech; `speech` at +0x22a is written through r1 and is fine). With r2 stale (left by gmUnitLearnPsynergy(SHEBA, 0x8d) -> gmUnitRefreshPsynergy -> gmUnitUpdateClass -> 0x080b0084) these five writes go elsewhere; the three zero fields are zero already from the DMA fill, so the visible effect would be msgSpeed 0 instead of MESSAGE_SPEED_NORMAL. UNCONFIRMED (r2's value not traced, not run). r5/r6 are clobbered by the loop but both are reloaded (0x80adf68, 0x80adf7c) before use. In C keep the original assignments.

### 2.4 gmClassDetermine (0x080b0144), src/game/game_classes.c:266-276
Clean 0x080b01bc..f7 (after `series = ClassSeriesByElements[primary][second]` in r6; r7 = character, r8 = item):
```
80b01bc: cmp r6,#2 ; bne ; cmp r7,#5 ; bne ; movs r6,#13          ; GUARD && JENNA -> FLAME_USER
80b01c8: cmp r6,#6 ; bne ; cmp r7,#7 ; bne ; movs r6,#14          ; WATER_SEER && PIERS -> MARINER
80b01d2: r3 = 444 ; cmp r8,r3 ; movs r6,#16                        ; ITEM_TRAINERS_WHIP -> TAMER
80b01de: r1 = 443 ; cmp r8,r1 ; movs r6,#15                        ; ITEM_MYSTERIOUS_CARD -> PIERROT
80b01ee: r2 = 445 ; cmp r8,r2 ; movs r6,#17                        ; ITEM_TOMEGATHERICON -> DARK_MAGE
```
Hack:
```
80b01bc: cmp r7,#4 ; blt 80b01d2 ; adds r6,#20 ; b 80b01d2
80b01d2: ldr r3,=0x08fb8001 ; bx r3
8fb8000: r1 = 188+255 (443) ; cmp r8,r1 ; bne ; movs r6,#15 ; b 8fb803a
8fb800c: 444 -> movs r6,#16 ; 8fb8018: 445 -> #17 ; 8fb8024: 446 -> #18 ; 8fb8030: 447 -> #19
8fb803a: ldr r3,=0x080b01f9 ; bx r3        (back to the search loop at 0x80b01f8)
```
```c
series = ClassSeriesByElements[primary][second];          /* table itself unchanged */
if (character >= FELIX) series += 20;                     /* FELIX, JENNA, SHEBA, PIERS (ids 4..7) */
if      (item == 443) series = 15;                        /* same as original */
else if (item == 444) series = 16;                        /* same */
else if (item == 445) series = 17;                        /* same */
else if (item == 446) series = 18;                        /* NEW */
else if (item == 447) series = 19;                        /* NEW */
```
The Jenna -> 13 and Piers -> 14 lines are gone (the item series are not offset by 20). The class search loop is unchanged; ClassDefinitionTable's series numbers (someone else's) must be read with this rule.
Side effect: clean 0x80b01ea is `mov fp,r4 ; b 0x80b0262` (the `result = i; break;` reached by `beq 0x80b01ea` at 0x80b0252). The hack zeroed 0x80b01ec..f7, so after `mov fp,r4` execution falls through nops into 0x80b01f8 and the loop starts again with `mov ip,r5` where r5 is now 4 (j), not the levels array: it compares `*(Sint32 *)4`, 8, ... (BIOS addresses) with the requirements. BIOS reads from outside the BIOS return an opcode word with the top bit set (negative), so `blt` fails every candidate and the first result stands. UNCONFIRMED (reasoned, not run); an emulator returning other values there could pick a lower class. In C just `break`.

### 2.5 mnSaveChooseAndLoadFile (0x08043774), src/window/screens_save.c:689
```
80437c6: ldr r3,=0x02000240 ; ldr r1,=0x0300117c ; ldr r2,[r3,#4] ; str r2,[r1]     ; PlayTimeTicks = state.playTime
clean 80437ce: movs r1,#128 ; lsls r1,r1,#2
hack  80437ce: bl 0x80c7fee
80c7fee: ldr r1,=0x020054c8 ; str r2,[r1] ; movs r1,#128 ; lsls r1,r1,#2 ; bx lr   (literal at 0x80c7ff8)
```
0x020054c8 = BattleRandomSeed (src/system/ewram.s:35; gmBattleRandom at 0x080b0378 reads it). New behaviour, after line 689:
```c
PlayTimeTicks = MainRoutineStateWork.playTime;
*(Uint32 *)&BattleRandomSeed = MainRoutineStateWork.playTime;   /* NEW: battle RNG seeded from play time on load */
```
An unused duplicate of the same 14-byte routine sits at 0x080c70b6 (literal 0x080c70c0); nothing calls it.

### 2.6 btObjectMake (0x0811a7ac), src/battle/battle_placement.c:82-93 - no behaviour change
`ldr r3,[r3,r2]; mov pc,r3` -> `ldr r1,[r3,r2]; b 0x811a882`, and the eight jump-table words at 0x0811a834 become values 0x1ea, 0x1ef, 0x1f4, 0x1f8, 0x1fc, 0x201, 0x205, 0x209. The clean cases load exactly these (490, 240+255, 250*2, 252*2, 254*2, 129*2+255, 131*2+255, 133*2+255) for ids 0..7; the default (id > 7 -> 0x811a87c, 513) is untouched. The case bodies 0x0811a854..77 are now dead. (The party sprite ids are now patchable data; BattleSprites rows reuse these ids, section 4.)

### 2.7 BattleEffectHandlers[47] and the stub at 0x0810d200 (src/battle_effect/battle_effect_table.c:537)
0x08197b5c: 0 -> 0x0810d201. Index 47 = effect kind 48, which has no name in include/battle_effect/battle_effect_ids.h (47 UNUSED_IMPAIR, 49 DRAGON_CLOUD) and was NULL.
```
810d200: push {lr} ; movs r1,#10 ; bl 0x814ef44 (btEffectRunHealingMotes) ; pop {pc}
```
`static void btEffectRunKind48(BATTLE_EFFECT_PARM *args) { btEffectRunHealingMotes(args, HEALING_MODE_ETHER /*10*/); }` (src/battle_effect/battle_effect_healing.c:30-45). Same stub at the same address as in Reloaded. Which ability uses kind 48 is in AbilityBattleEffects (not mine).

## 3. The large changed runs (all were zero padding in the clean ROM)
Evidence: ResourceDirectoryTable (0x08680000) word changes, TextMessageBanks (0x080a9f54) pointer changes, and the editor's free-space table. ResourceDirectoryTable[0] changed 0x08000000 -> 0x08067448, which is a list of (address, size) pairs ended by 0x7fffffff naming every unused block (addresses with bit 28 set = freed, holds leftovers); stale copies of that list lie in several places (0x08061450, 0x08107e5e, 0x08ec96ca...). UNCONFIRMED that the game never reads resource 0 as data (no changed code does).
ResourceDirectoryTable changes: [1636] 0x08eec044 (OverlayAirsRockInside) -> 0x080f3ecc; [1637] 0x08ef0198 (OverlayAlhafra) -> 0x08efab30; [1648] 0x08efab30 (OverlayKibombo) -> 0x081b48d0; [1650] 0x08f022dc (OverlayGabombaStatueChamber) -> 0x08f021be; [1656] 0x08f095d0 (OverlayTaopoSwamp) -> 0x0819a1a8; [1661] 0x08f121f4 (OverlayIzumoRooms) -> 0x080ab82f.
TextMessageBanks data pointers (even words; the 256-byte length tables keep their addresses): bank 0 -> 0x080aa3e0, 1 -> 0x080c70c4, 2 -> 0x08f121f4, 3 -> 0x08060c38, 4 -> 0x08066d6f, 5 -> 0x080ac9a1, 6 -> 0x08063506, 7 -> 0x08f12c11, 8 -> 0x08f095d0, 9 -> 0x080615e4, 10 -> 0x08062caf, 11 -> 0x08064342, 12 -> 0x0806598a; banks 13.. unmoved.
- IrisConeMesh run 0x0819a1a8..0x0819ff60: relocated compressed overlay 1656 (TaopoSwamp). Free from 0x0819ff61. Not main-ROM code; no changed BL or literal points into it.
- FieldPsynergyUnusedRows run 0x080f3ecc..0x080f7f04: relocated compressed overlay 1636 (AirsRockInside). Free from 0x080f7f05.
- LuckyWheelsTitleLetterWidths run 0x081b48d0..0x081b7feb: relocated compressed overlay 1648 (Kibombo). Free from 0x081b7fec.
- WindowFixedTileBlocks run 0x080aa3e0..0x080acffd: text bank 0 at 0x080aa3e0..0x080aaf26; 0x080aaf27..0x080ab82e freed leftovers (old text copies); compressed overlay 1661 (IzumoRooms) at 0x080ab82f..0x080ac9a0; text bank 5 at 0x080ac9a1..0x080acf76; rest freed.
- StatusScreenStatusIcons run 0x08105a5c..0x08107ff9: wholly listed as freed (0x18105a5c, size 0x25a4). Its bytes are stale copies of text bank data (0x08105a5c.. equals live bank 8 at 0x08f095d0..; 0x08107000.. equals bank 2 at 0x08f12286..) and an old copy of the free-space table at 0x08107e5e. Nothing points to it. Not code.
- DjinnDefinitionTable tail: 0x080c70b6..c3 unused duplicate of the seed stub; text bank 1 at 0x080c70c4..0x080c7f82; freed leftovers to 0x080c7fed; the live stub 0x080c7fee..fb (section 2.5).
- Old overlay places reused: 0x08efab30.. = Alhafra (to 0x08efc041, rest freed); 0x08efe290.. GabombaStatue recompressed shorter, GabombaStatueChamber follows at 0x08f021be; 0x08f095d0.. = text bank 8 (to 0x08f0a03d, rest freed); 0x08f121f4.. = text banks 2 and 7 (to 0x08f13242).
Whether the bytes at those overlay addresses decompress to valid overlays was not checked (overlays are excluded); the classification rests on the directory pointers and the free-space table. Note the editor counts 0x0810cf3c..0x08118000 and 0x08f9efe8.. as free, so the hand-made stubs at 0x0810d200 and 0x08fb8000 live in space the editor could reuse.

## 4. Small data tables (values only)
- ItemRareItemCounters (Uint16[512], src/game/rare_item_stock.c:19; value = counter number + 1, read by gmItemAdjustRareItemStock, game_inventory.c:525; ITEM_COUNTER_COUNT is 300 so the new numbers are valid): cleared (-> 0): items 191..195 (were 0x4e..0x52), 429..437 (were 0xef..0xf7). New: item 447 0x104, 446 0x105, 211 0x106, 212 0x107, 218 0x108, 219 0x109, 253 0x10a, 254 0x10b, 260 0x10c, 261 0x10d, 230 0x10e, 114 0x10f, 115 0x110, 116 0x111, 117 0x112, 12 0x113, 39 0x114, 28 0x115, 51 0x116, 87 0x117, 14 0x118, 13 0x119, 40 0x11a, 41 0x11b, 42 0x11c, 442 0x11d (all were 0).
- BattleSprites (8-byte rows by unit id, include/battle/battle_sprites.h:40; `anim` = Uint16 animation, `pal` = bits 4..1 of byte 3; row number = (address - 0x08130d0c)/8; rows 0..7 are the party's, so enemy id = row - 8 by the file's comment, UNCONFIRMED): 20: anim 258>1ea; 21: anim 258>1fc; 33: anim 25b>1f8; 34: anim 25b>209; 48: anim 25a>1ef; 49: anim 25a>201; 60: anim 259>1f4; 62: anim 259>205; 65: anim 259>23f pal 0>1; 67: anim 000>1fc pal 0>3; 68: pal 0>2; 70: anim 23a>27a pal 0>3; 76: pal 5>2; 79: pal 5>2; 82: anim 23e>234; 90: pal 3>5; 91: pal 0>3; 92: pal 0>4; 93: pal 0>2; 94: pal 0>1; 96: pal 0>3; 97: anim 231>239 pal 0>2; 103: pal 0>2; 109: anim 241>279 pal 0>1; 116: anim 000>234 pal 0>3; 190: pal 5>3; 192: anim 20e>215 pal 1>0; 196: anim 212>239 pal 4>2; 221: pal 0>2; 291: pal 3>5; 299: anim 26c>27a pal 0>1; 302: pal 0>2; 312: anim 250>1f8 pal 1>4; 336: pal 0>2; 337: anim 274>201 pal 3>2; 340: pal 0>1; 347: pal 0>3; 348: pal 0>2; 350: pal 1>5; 351: pal 4>3; 352: anim 279>23f pal 0>3; 354: pal 0>2; 355: anim 27a>238 pal 0>2; 356: pal 0>2; 357: pal 0>1; 358: anim 000>223 pal 0>2; 364: anim 273>21a pal 0>1; 366: anim 273>21a pal 0>5; 367: anim 273>21a pal 0>3. Several rows now use the eight party battle sprites (0x1ea Isaac, 0x1ef Garet, 0x1f4 Ivan, 0x1f8 Mia, 0x1fc Felix, 0x201 Jenna, 0x205 Sheba, 0x209 Piers, per section 2.6): enemies drawn as party members. Only bytes 0..3 of a row change.

## 5. What was NOT found (differences from Reloaded)
gmBattleGetEffectBaseSuccessRate, gmBattleRollEffectSuccess, gmUnitLevelUp, gmDjinnGetRecoveryTable, btAIChooseAction, the stat-stage and class-multiplier code, the icon pointer tables and every battle-effect routine are byte-identical to the clean ROM. Any other rule change in this hack is in the data tables, the text, or the (compressed) overlays.
