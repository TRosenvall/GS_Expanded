<!-- Read out of Golden Sun: The Lost Age Reloaded (Caledor's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Reloaded pack's Book 2 half is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun: The Lost Age Reloaded - code changes read against the clean ROM

## Summary
- 81 nm symbols differ (178,419 bytes); every changed byte is attributed. 40 are functions; the rest are data, of which the excluded tables, text, icons and overlays are only listed.
- Most of the Book 1 hack's rules are here unchanged: the two effect-rate tables (byte-identical to TBS's), the level/luck/equipment formula and strict `>` in gmBattleRollEffectSuccess, unused[0] (UNIT+0x46) fed by equipment kind 24, Defense stage x3/16, Resistance 15 a stage, class multipliers /20, element caps 255, fixed level-up gains, revive by ability power/1000, healing's element bonus halved, deluded units never unleash, deluded miss 180/256, turn-end biases, haunt backlash 103/256, curse 4 turns, +2 stage boosts 5 turns, Luff = Bind's bits, Ember 10%, turn counter and summon gating.
- DIFFERENT from TBS: (1) guard: only Shade in the Psynergy/summon damage case changes (x2/6, was x2/5); Total Defense stays /10 everywhere and the attack case is untouched. (2) summon/max-HP bonus comes from a 0x2d5-byte table by ability id at 0x08fb0000 (new percents for all 29 summons, Star Mine, Meteor Blow, Cruel Ruin), keeps the 10000 cap, and the class "damage taken" percent is applied to every power, summons included. (3) summon gating has 7 steps (turn 0..6) over 29 summons. (4) effect 40 raises Attack 4 stages (not Venom). (5) Bind's early-end bias is NOT changed (stays 30). (6) no `randomAdjust = 0` change in mnAbilityApplyToTargets. (7) luck >= 40 immunity switch in gmBattleRollEffectSuccess is disabled (table B replaces it).
- NEW in TLA: effects 73 (Balm) -> Revive, 75 (Dazzle) -> a broken jump (see 6d), 80 -> Defense down, 85 -> Resistance down; Aroma PP/8, Ether PP*7/20; gmClassDetermine rebuilt (per-character series = (character+2)*10 + table value, with remaps); new game: 500 coins and a table of starting Psynergy; Poseidon and Dullahan take one enemy definition per action of the turn (Dullahan's form cycling removed); Psynergy icon pointer table moved (0x08fff800, count 0xffff); cosmetic battle-effect palette changes.
- btObjectMake: jump table turned into a value table with the SAME eight sprite ids: no behaviour change.
- mnSaveChooseAndLoadFile (0x08043774): 0 bytes differ in this ROM. BattleEffectHandlers: 8 bytes (3 entries).
- Hazards found (UNCONFIRMED consequences): the turn counter 0x02006000 lies inside SoundInfoWork (0x02005850, 4016 bytes; offset 0x7b0); gmMainRoutineStateInitDefaults skips `movs r2,#163`, so five field writes use a stale r2; effect 75's table entry is the odd address 0x081219ef, mid-handler.

Tools (same folder as this report): difffn.py (symbol diff), runs.py, dd.sh (disassembly diff), dis.sh, w.py, bls.py (changed BLs). C paths are under games/tla/.
UNIT offsets seen in the code: level 0x0f, hpMax 0x34, ppMax 0x36, hp 0x38, pp 0x3a, attack 0x3c, luck 0x42, unused[0] 0x46, classId 0x129, defendLevel 0x12b, poison 0x131, attackTurns 0x132, attackStage 0x133, defenseTurns 0x134, resistanceTurns 0x136, delusion 0x138, psySeal 0x13d. sizeof(UNIT) = 0x14c. CLASS_DEFINITION is 0x54 bytes; byte 0x53 = weakEffects[3].

## 1. Symbol diff
Functions (bytes changed): mnIconCountPsynergyIcons 14, mnIconBuildAbilityIconTiles 3, mnBattleDjinnMenuShowChangePreview 27, mnBattleStatusScreenRun 4, mnBattleDjinnMenuRun 3, mnBattleItemMenuRun 2, mnBattleCollectPartyCommands 13, gmDjinnGetRecoveryTable 4, gmUnitCalculate 137, gmMainRoutineStateInitDefaults 47, gmUnitLevelUp 127, gmClassDetermine 21, gmBattleCalculateRecovery 1, gmEquipmentRollUnleash 2, gmBattleGetEffectBaseSuccessRate 387 (the symbol's range also holds new routines 0x080b057e..0x080b06a0), gmBattleRollEffectSuccess 26, mnItemMenuDrawItemDetailsWithCount 4, mnStatusScreenShowDjinnList 1, mnStatusScreenShowEquipmentRow 8, mnStatusScreenDrawEquipmentPage 2, mnItemMenuDrawEquippedItemNames 4, mnAbilityApplyToTargets 107, mnDjinnMenuDrawPage 1, mnDjinnMenuDrawStatPreview 1, btUnitCollect 4, btObjectMake 35, btAbilityApplyToTarget 522, btAIChooseAction 59, btActionRunBuild 1, btUnitRollCounterEarlyEnd 9, btUnitCountDownAttackStage 1, ...DefenseStage 1, ...ResistanceStage 1, btUnitCountDownStun 1, btUnitCountDownSleep 1, btProcessTurnEnd 4, btEffectRunHealingMotes 9, btEffectRunStatBoost 10, btEffectRunStatReduction 20, btEffectRunDreamtide 2.
Data analysed here: ClassSeriesByElements 14, ItemRareItemCounters 14, SceneEncounterRules 1, WorldMapEncounterRules 2, SceneItems 28, ForgeRecipes 1, BattleUnitWeaponKinds 35, BattleSprites 9, BattleEffectHandlers 8, SpriteAnimationMetadata 2, SpriteBattleMermanAnimations 1, ResourceDirectoryTable 3, InnPricesPerGuest 8 (= new code at 0x0810d200 in its tail padding).
Data only listed (excluded or text/graphics): ItemIcons 24 (8 pointers to 0x08fa0000..), ItemIconsEnd 164, PsynergyIcons 1038, PsynergyIconsEnd 197, TextMessageContexts 67659, TextMessageBanks 40 (16 pointers), CharacterLevelExpTable 215, ItemDefinitionTable 1451, AbilityDefinitions 1327, EnemyDefinitions 4959, CharacterDefinitionTable 298, SummonDefinitionTable 3, ClassDefinitionTable 9004, EnemyElementPresetTable 323, DjinnDefinitionTable 4401, ShopStockTable 193, AbilityBattleEffects 134, Formations 927, StatusScreenStatusIcons 9345 / TitlePaletteFadeChannelCurveContrast 14246 / LuckyWheelsTitleLetterWidths 14040 (relocated text banks in what was zero padding: TextMessageBanks now points to 0x08105a5c, 0x081a883c, 0x081ab3b0, 0x081b48d0, 0x081b68fe; UNCONFIRMED that those runs hold nothing but text, but no changed BL or literal points into them), FieldPerspectiveDataA 612 (0x088f8b6c..0x088f8c89, 0x0890c70d..0x0890c956; not read), OverlayWorldMap, OverlayKandoreanTemple, OverlayYampiDesert, OverlayGabombaCatacombs, OverlayShopTest (its tail 0x08fa0006.., 0x08fa4002.., 0x08fb017c.., 0x08fb8b00.., 0x08fff800.. is new data in zero padding, see section 2).

## 2. Map of new code and data
| Address | What | Used from |
|---|---|---|
| 0x080b0514..2d | new gmBattleGetEffectBaseSuccessRate | gmBattleRollEffectSuccess |
| 0x080b057e..c1 | class series by character | gmClassDetermine 0x080b01bc (branch) |
| 0x080b05c4..d5 | delusion test for unleash | gmEquipmentRollUnleash 0x080b04c0 (branch) |
| 0x080b05e4..f3 | turn counter reset | btUnitCollect 0x08118c70 (bl) |
| 0x080b05f4..605 | turn counter increment | btProcessTurnEnd 0x08124e22 (bl) |
| 0x080b060c..31, masks at 0x080b0648 (7 words) | summon gating | gmDjinnGetRecoveryTable 0x080ad358 (bl) |
| 0x080ad596..a3, 0x080ad5d0..db | kind-24 case and unused[0] reset (inside gmUnitCalculate's old jump table) | gmUnitCalculate |
| 0x08120fe6..fd | `a/b - c/b` | gmUnitLevelUp x6 |
| 0x08121000..0b | `r3 = (s8)(r3*3)` | gmUnitCalculate 0x080ad8f8 |
| 0x08121010..31 | Djinn sheet resource by element | btEffectRunHealingMotes, StatBoost, StatReduction |
| 0x08121090..9f | effect 40 handler (Attack +4 stages) | effect jump table |
| 0x081210ba..105 | PP scaling + class percent | btAbilityApplyToTarget 0x08120fbc |
| 0x08121cac..d07 | revive formula and FORMULA_EFFECT trampoline | btAbilityApplyToTarget |
| 0x0810d200..09 | `btEffectRunHealingMotes(args, 10)` | BattleEffectHandlers[47] |
| 0x08f03ffa (34 bytes) | starting Psynergy lists | gmMainRoutineStateInitDefaults |
| 0x08fb0000 (index 0..0x2d4) | max-HP percent by ability id | btAbilityApplyToTarget |
| 0x08fb8b00 (27 words) | gmUnitCalculate's equipment jump table | literal 0x080ad8a8 |
| 0x08fff800 (269 words) | Psynergy icon pointers | mnIconBuildAbilityIconTiles literal 0x0803da74 |
| 0x08ffff30, 0x08ffff90 (96 bytes each) | effect rate tables A and B | literals 0x080b0530/34 |
| 0x08fa0000.., 0x08fa4000.. | icon graphics | ItemIcons, table 0x08fff800 |
New RAM: 0x02006000 (u32) battle turn counter - inside SoundInfoWork per src/system/ewram.s:50 (`ram SoundInfoWork, 4016` at 0x02005850), offset 0x7b0; UNCONFIRMED whether the sound mixer writes there. 0x02000248 = MainRoutineStateWork.unused[4] (saved): sticky summon mask. 0x02030718 (u16 in EwramHeap) read by 0x08121010; UNCONFIRMED what it is (TBS's routine read 0x020306f0).

## 3. Stat code (game_units.c, game_levels.c) - all SAME as tbs-stat-code.md
### gmUnitCalculate (0x080ad3f8), game_units.c:155
- 0x080ad414 `b 0x80ad5d0`: `movs r0,#70; adds r3,r7,r0; movs r0,#0; strb r0,[r3]; movs r0,#16; b 0x80ad416` -> `unit->unused[0] = 0;` at the start. SAME (item 1).
- Jump table moved to 0x08fb8b00 (literal 0x080ad8a8); 26 of 27 entries equal; [24] 0x080ad6b4 -> 0x080ad596: `movs r2,#70; adds r1,r7,r2; ldrb r3,[r1]; ldr r2,[r6,#84]; adds r3,r3,r2; strb r3,[r1]; b 0x80ad6b4` -> `case EQUIP_EFFECT_ADD_COUNTERSTRIKE_RATE: unit->unused[0] += stats->amount;` (original: nothing for 24). SAME (item 2).
- 0x080ad768..b8 six `movs r1,#10` -> `#20`: class multipliers `stat * cls->x / 20`. SAME (item 4).
- 0x080ad8f6: `ldr r2,[r6,#12]; bl 0x8121000 (r3 = (s8)(stage*3)); adds r3,#16; muls r3,r2; ...; asrs r3,r3,#4` -> `defense = defense * (defenseStage*3 + 16) / 16` (line 413 was `(stage + 8) / 8`). Attack (406) and Agility (414) unchanged. SAME (item 3).
- 0x080ad960 `lsls r2,r3,#4; subs r2,r2,r3; nop` -> `resistance += resistanceStage * 15` (line 425, was 20). SAME.
- 0x080ada7e, 82, 86, 0x080adaa2, 0x080adab4: 200 -> 255 (element power/resistance caps). SAME (item 5).
### gmUnitLevelUp (0x080af91c), game_levels.c:432-450 - SAME
Six sites (0x080afa20, a4c, a78, aa4, ad0, afc): `mov r1,sl; ldrb r0,[r1,#15]; subs r2,r0,#1; movs r1,#20; cmp r0,#20; bge +1; subs r1,#1; muls r0,r7; muls r2,r7; bl 0x8120fe6`. 0x08120fe6: `r0 = __divsi3(r0,r1) - __divsi3(r2,r1)` (signed here).
```c
parts = unit->level < 20 ? 19 : 20;            // unit->level is already the new level (line 386)
gain  = level * diff / parts - (level - 1) * diff / parts;   // diff = growth[band+1] - growth[band]; no syRandomBelow
```

## 4. game_battle_arithmetic.c
### gmBattleGetEffectBaseSuccessRate (0x080b0514), lines 196-233 - SAME as TBS section 1; tables byte-identical
```
80b0516: ldr r2,=0x08ffff30 ; 80b0518: movs r7,#66 / ldrb r7,[r7,r6]   ; target->luck (r6 = caller's unit)
80b051c: cmp r7,#40 / bcc / ldr r2,=0x08ffff90
80b0522: ldrb r0,[r0,r2] ; cmp r0,#151 ; bcc ret ; subs r0,#151 ; b 80b069e (negs r0; pop {pc})
```
```c
v = (target->luck >= 40 ? TableB : TableA)[effectId];  return v < 151 ? v : -(v - 151);
```
A 08ffff30: fb fb fb fb fb fb fb fb 4b 7d fb fb 4b 7d fb fb 4b 7d 2d 28 46 32 28 3c 2d 37 3c 14 3c fb 28 fb / fb fb 1e 5a 5a 5a 5a 46 fb 00 fb 00 fb fb fb fb fb fb fb fb fb 73 05 fb fb fb 82 fb fb fb fb fb / fb fb fb 64 fb fb fb fb fb fb fb 64 fb fb fb fb 64 fb 28 82 fb 64 fb fb fb fb fb fb 00 00 00 00
B 08ffff90: fb fb fb fb fb fb fb fb 4b 7d fb fb 4b 7d fb fb 4b 7d 97 97 46 32 97 97 97 37 97 97 97 fb 97 fb / fb fb 97 5a 5a 5a 5a 97 fb 97 fb 97 fb fb fb fb fb fb fb fb fb 73 97 fb fb fb 82 fb fb fb fb fb / fb fb fb 64 fb fb fb fb fb fb fb 64 fb fb fb fb 64 fb 97 82 fb 64 fb fb fb fb fb fb 00 00 00 00
Ids 0..69 decode exactly as the TBS table. TLA-only ids (original -> A / B): 73 BALM -70 fixed -> fixed 100 / fixed 100; 75 DAZZLE fixed 100 -> 100 adjustable / 100; 80 CURSE_THREE_ROLLS 60 -> 100 / 100; 82 BLOW_AWAY 40 -> 40 / never; 83 ULYSSES 50 -> 130 / 130; 85 STUN_THREE_ROLLS 40 -> 100 / 100; all other ids 70..91 fixed 100 (unchanged).
### gmBattleRollEffectSuccess (0x080b075c), lines 317-474
- 0x080b08ca `cmp r3,#39` -> `cmp r3,#255` (then `bhi`): the `if (*luck >= LUCK_IMMUNITY) switch ... return 0` of lines 391-405 never runs. Not listed in the TBS document; table B does that job (note CURSE_THREE_ROLLS, id 80, is 100 in B, so it now works on luck >= 40).
- 0x080b0a0c..26: `bl gmUnitGet(caster); ldrb r1,[r0,#15]; lsrs r1,#2; r3 = *luck >> 1; r5 = r1 - r3; r3 = r5*3; movs r1,#70; ldrb r1,[r0,r1]; adds r3,r3,r1; ... adds r7,r7,r3` replaces lines 437-439. SAME as TBS section 2:
  `score += ((casterUnit->level >> 2) - (unit->luck >> 1)) * 3 + casterUnit->unused[0];`
- 0x080b0a78 `bge` -> `bgt`: line 468 `>=` becomes `>`. SAME.
### gmEquipmentRollUnleash (0x080b04bc), line 163 - SAME as TBS section 4
0x080b04c0 `b 0x80b05c4`: `r5 = owner + 0x138; ldrb r3,[r5]; cmp r3,#0; bgt -> 0x80b0510 (return ABILITY_ATTACK); else r5 = r0; b 0x80b04c2`. `if (owner->delusion != 0) return ABILITY_ATTACK;` first.
### gmBattleCalculateRecovery (0x080b0408), line 106 - SAME as TBS section 5
0x080b0412 `movs r1,#0` -> `#1`: `gmBattleGetElementMultiplier((elementPower - HEALING_BASE_POWER) * 2, 1)`.

## 5. Turn counter and summon gating - same mechanism as TBS section 6, different masks
- btUnitCollect (battle_setup.c:118) 0x08118c70 `bl 0x80b05e4`: `*(u32*)0x02006000 = 0;` then the displaced `lsls r3,r3,#18; adds r0,r7,#0`.
- btProcessTurnEnd (battle_turn_end.c:508) 0x08124e22 `bl 0x80b05f4`: `(*(u32*)0x02006000)++;` then `mov r7,fp; mov r6,sl`.
- gmDjinnGetRecoveryTable (game_units.c:78-83) 0x080ad358: `pop {pc}` -> `bl 0x80b060c`, which keeps r0 and returns to the original caller:
```
80b060e: r0=&0x0200024c; r1=*r0 ; 80b0612: r3=&0x02000248; r2=*r3|r1; *r3=r2
80b061a: r4=*(u32*)0x02006000; r1=r4<<2; if (r1 > 24) r1 = 24 (bls) ; 80b0626: r3 = *(0x080b0648 + r1) & r2; *r0 = r3
```
```c
static const Uint32 SummonTurnMask[7] = {0x000300ff, 0x000f0fff, 0x001fffff, 0x007fffff, 0x07ffffff, 0x0fffffff, 0x1fffffff};
*(Uint32 *)MainRoutineStateWork.unused |= MainRoutineStateWork.summonMask;          // 0x02000248, saved, only gains bits
MainRoutineStateWork.summonMask = *(Uint32 *)MainRoutineStateWork.unused & SummonTurnMask[turn > 6 ? 6 : turn];
```
Runs on every call, for either side. By summon id (include/game/game.h:126): turn 0: 0-7 (the 1- and 2-Djinn four) + 16 Zagan, 17 Megaera; turn 1: + 8-11 (Cybele..Procne), 18 Flora, 19 Moloch; turn 2: + 12-15 (Judgment..Thor), 20 Ulysses; turn 3: + 21 Haures, 22 Eclipse; turn 4: + 23 Coatlicue, 24 Daedalus, 25 Azul, 26 Catastrophe; turn 5: + 27 Charon; turn 6 on: + 28 Iris.

## 6. btAbilityApplyToTarget (0x08120454), src/battle/battle_ability.c:198
Registers: r8 = target, [sp+0x50] = actor, [sp+0x54] = ability, fp = abilityId, [sp+0x28] = hit, [sp+0x14] = savedTarget, sl = targetId.
### 6a. Power of DAMAGE / ENEMY_DAMAGE / SUMMON abilities (lines 805-887) - DIFFERENT from TBS 3b
Original: only when `abilityId` is Meteor Blow / Star Mine / Cruel Ruin or `plan->command` is SUMMON or DAEDALUS, a switch on abilityId gives maxHpPercent and `power += min(target->hpMax, 10000) * maxHpPercent / 100`.
```
8120fb2: ldr r2,[sp,#84] ; 8120fb4: ldrh r7,[r2,#10]      ; power
8120fb6: ldr r4,=0x08fb0000 ; mov r2,fp ; ldrb r2,[r2,r4] ; b 81210ba
81210ba: cmp r2,#0 ; bne 81210ce
81210be: ldr r4,[sp,#80] ; movs r3,#54 ; ldrh r1,[r4,r3]  ; actor->ppMax
81210c4: lsrs r3,r1,#3 ; adds r7,r3,r7 ; muls r1,r7 ; lsrs r1,r1,#10 ; adds r7,r1,r7
81210ce: push {r0-r3}; r0=0x02000520; r1=0x02000e34; if (r8 < r0 || r8 > r1) skip
81210dc: ldrb r0,[r8+0x129] ; bl gmClassGetDefinition ; movs r2,#83 ; ldrb r0,[r0,r2] ; muls r0,r7 ; movs r1,#100 ; bl __divsi3 ; r7 = r0
81210f8: pop {r0-r3} ; b 8121106      ; unchanged: value = min(hpMax, 10000); power += value * r2 / 100
```
```c
power = ability->power;
pct = ReloadedMaxHpPercent[abilityId];                  // Uint8 table at 0x08fb0000, no bounds check
if (pct == 0) { Uint32 ppMax = (Uint16)actor->ppMax; power += ppMax >> 3; power += (ppMax * power) >> 10; }
if (target >= &CharacterUnits[0] && target <= &CharacterUnits[7])       // 0x02000520..0x02000e34
    power = power * gmClassGetDefinition(target->classId)->weakEffects[3] / 100;   // also for summons (TBS: not)
value = target->hpMax; if (value > 10000) value = 10000;
power += value * pct / 100;                              // regardless of plan->command
```
Non-zero table entries (id: percent, original in brackets): 380 Venus 2 (3), 381 Ramses 4 (6), 382 Cybele 6 (9), 383 Judgment 8 (12), 384 Zagan 4 (6), 385 Haures 11 (15), 386 Charon 19 (30), 388 Mercury 2, 389 Nereid 4, 390 Neptune 6, 391 Boreas 8, 392 Moloch 6 (9), 394 Azul 17 (21), 396 Mars 2, 397 Kirin 4, 398 Tiamat 6, 399 Meteor 8, 400 Megaera 4 (6), 401 Ulysses 8 (12), 402 Daedalus 6 (7), 403 Daedalus Strike 10 (15), 404 Iris 25 (40), 406 Jupiter 2, 407 Atalanta 4, 408 Procne 6, 409 Thor 8, 410 Flora 6 (9), 411 Eclipse 11 (15), 412 Catastrophe 17 (24), 673 Star Mine 6 (30), 683 Meteor Blow 10 (35), 724 Cruel Ruin 20 (40). Coatlicue 393 and every other id: 0 (so they get the PP scaling). Raw: 0x08fb017c: 02 04 06 08 04 0b 13 00 02 04 06 08 06 00 11 00 02 04 06 08 04 08 06 0a 19 00 02 04 06 08 06 0b 11; [0x2a1]=06, [0x2ab]=0a, [0x2d4]=14.
Class byte 0x53 in the hack's ClassDefinitionTable (244 rows): 0 in 46 rows, 80 x5, 85 x24, 90 x40, 95 x15, 100 x44, 105 x53, 110 x17 (clean: 0 everywhere). A row with 0 makes a party member take 0 base power (that table is someone else's).
### 6b. Guard (macro REDUCE_BY_GUARD, lines 168-180) - DIFFERENT from TBS 3a
Only one byte: 0x0812119a `movs r1,#5` -> `#6`, in the damage case (line 904; it follows `adds r5,r5,(rand&3)` at 0x0812117a):
`8121194: cmp r3,#2; bne; lsls r0,r5,#1; movs r1,#6` -> for DEFEND_SHIELD `damage = damage * 2 / 6` (was `* 2 / 5`). DEFEND_NORMAL (/2) and Total Defense (`movs r1,#10` at 0x081211a0) are unchanged, and the attack (619), PP-damage (687, 764) and effect (1007) uses are unchanged.
### 6c. ABILITY_FORMULA_EFFECT (lines 990-1007) - TBS 3c, extended
0x08121314 `ldr r4,=0x08121cd3; bx r4`:
```
8121cd2: ldr r4,[sp,#40]; cmp r4,#0; beq -> bx 0x08121469 (old hit == 0 path)
8121cda: ldr r4,[sp,#84]; ldrb r3,[r4,#3]; if r3 == 5 || 56 || 57 || 73 -> bx 0x08121481 (break); else bx 0x0812131d (old path)
```
`if (hit) { if (effect == REVIVE || REVIVE_HALF || DEW || BALM) break; if (ability->power == 0) break; ... }` (TBS: REVIVE only).
### 6d. Effect switch (line 1064): jump table 0x08121510, index = effect - 3
| effect | old handler | new handler = behaves as | vs TBS 3d |
|---|---|---|---|
| 8 ATTACK_DOWN_SHARPLY | 0x8121a36 | 0x81219e4 ATTACK_DOWN (-1) | same |
| 12 DEFENSE_DOWN_SHARPLY | 0x8121b7e | 0x8121b2c DEFENSE_DOWN | same |
| 16 RESISTANCE_DOWN_SHARPLY | 0x8121dac | 0x8121d50 RESISTANCE_DOWN | same |
| 21 CONFUSION | 0x8121f12 | 0x8121f00 DELUSION | same |
| 22 CHARM | 0x8121f24 | 0x8121f36 STUN | same |
| 30 REFLECT | 0x8122042 | 0x812223e HAUNT | same |
| 36 CRITICAL_1_IN_64 | none (0x81223ba) | 0x8121a36 Attack -2 | same |
| 37 CRITICAL_1_IN_32 | none | 0x8121b7e Defense -2 | same |
| 38 CRITICAL_1_IN_16 | none | 0x8121dac Resistance -2 | same |
| 39 CRITICAL_1_IN_8 | none | 0x8121ec4 POISON | same |
| 40 CRITICAL_1_IN_4 | none | 0x8121090 new: Attack +4 stages | DIFFERENT (TBS: Venom) |
| 41 DOUBLE_BLOW_RARE | none | 0x8121f36 STUN | same |
| 43 TRIPLE_BLOW_RARE | none | 0x812223e HAUNT | same |
| 54 CHALLENGE | 0x8122290 | 0x8121fa2 INSTANT_DEATH | same |
| 56 REVIVE_HALF, 57 DEW | 0x8121cb6, 0x8121ce4 | 0x8121c98 REVIVE | same |
| 73 BALM | 0x8121d0a | 0x8121c98 REVIVE | new |
| 75 DAZZLE | 0x8121f00 (delusion) | 0x081219ef (odd) | new, see below |
| 80 CURSE_THREE_ROLLS | 0x812224c (curse) | 0x8121b2c DEFENSE_DOWN | new |
| 85 STUN_THREE_ROLLS | 0x8121f36 (stun) | 0x8121d50 RESISTANCE_DOWN | new |
Effect 40: `8121090: r2 = &target->attackStage (0x133); ldrb r3,[r2]; movs r5,#4; adds r3,#4; ldr r0,=0x08121ae6; mov pc,r0` joins ATTACK_UP_SHARPLY after its `adds r3,#2`: `attackStage += 4` (clamped to 4), messages as that case, `attackTurns = 5`. Its roll is fixed 100 (table) and the critical roll of battle_action.c stays.
Effect 75: the dispatch is `ldr r2,=table; lsls r3,#2; ldr r3,[r3,r2]; mov pc,r3` (0x08121504..0c), so execution lands at 0x081219ee, inside ATTACK_DOWN after it loaded `r2 = &attackStage; r3 = *r2`. There r2 = the table's ROM address and r3 = 0x081219ef, so the `strb` goes to ROM (no effect), then the handler's tail runs: gmUnitCalculateStub(target), the "Attack drops by (old - new)" messages with a difference of 0, `attackTurns = 7`. Probably meant 0x081219e4 (plain Attack down) - UNCONFIRMED; as built the stage does not change. Effects 75/80/85 keep their base 100 adjustable rate; 80 and 85 keep their three tries.
### 6e. Revive (lines 1411-1450) - SAME as TBS 3e, plus Balm
```
8121cac: ldr r4,[sp,#84]; ldrh r3,[r4,#10]; ldrh r0,[r8,#52]; muls r0,r3; r1 = 62<<4 + 8 = 1000; bl __divsi3
8121cc2: ldrh r1,[r8,#52]; cmp r0,r1; bcs -> hp = hpMax; else adds r0,#1; strh r0,[r8,#56]; b 8121fe4
```
`hp = (Uint16)hpMax * ability->power / 1000; target->hp = hp < hpMax ? hp + 1 : hpMax;` for REVIVE, REVIVE_HALF (was hpMax/2), DEW (hpMax*8/10), BALM (hpMax*6/10). Rates for all four are fixed 100.
### 6f. Durations and constants
- 0x08121b26 (ATTACK_UP_SHARPLY, line 1371) `attackTurns = 5`; 0x08121c94 (DEFENSE_UP_SHARPLY, 1407) `defenseTurns = 5`; 0x08121ec0 (RESISTANCE_UP_SHARPLY, 1506) `resistanceTurns = 5` (were 7). SAME as TBS 3f. The other stat effects keep 7.
- 0x08122262 CURSE (line 1708): `grimReaper = 4` (was 7). SAME.
- 0x08121f9e SEAL_2_TURNS (line 1560): `psySeal |= 7` (was 16). SAME.
- 0x08121d90, 0x08121dec, 0x08121e4a, 0x08121ea8 (lines 1465-1504): shown Resistance change `stages * 15` (`lsls #2; lsls #2; subs`), was `* 20`. SAME as TBS 3g.
- PP restores (lines 1267-1296): 0x08121906 AROMA `ppMax / 8` (was `/ 10`) NEW; 0x0812191e ETHER `ppMax * 7 / 20` (was `* 3 / 10`; `lsls r0,r3,#3; subs r0,r0,r3; movs r1,#20`) NEW; 0x08121934 EMBER `ppMax * 7 / 70` (was `/ 100`) SAME as TBS 3g.
- 0x0812248c haunt backlash (line 1826): `movs r3,#255; ands r0,r3; cmp r0,#102; bgt skip` -> `(gmBattleRandomStub() & 0xff) <= 102`, was `(rand & 3) == 0`. SAME.

## 7. Turn end and attack rolls
- btUnitRollCounterEarlyEnd (0x08124810, battle_turn_end.c:30): `ldrb r2,[unit+0x42]; ldrb r0,[r0,#15]; lsrs r0,r0,#1; r3 = turns*5; r2 -= r3; subs r2,r2,r0; adds r5,r2,r6` -> `threshold = (luck - (level >> 1) - turns * 5 + bias) * 655` (was `luck * 3 - turns * 5 + bias`). SAME as TBS section 7.
- Biases: 0x0812489a Attack stage 30 -> 10; 0x081248fa Defense 20 -> 5; 0x0812495a Resistance 20 -> 5; 0x08124a4e stun 40 -> 50; 0x08124a8a sleep 50 -> 40. SAME. btUnitCountDownPsynergySeal is NOT changed (Bind stays 30; TBS made it 40).
- btActionRunBuild (0x08124414, battle_action.c:76/635): `cmp r0,#152` -> `#179`: CHANCE_DELUDED_MISS 153 -> 180. SAME as TBS section 8.

## 8. gmClassDetermine (0x080b0144), game_classes.c:146 - NEW
Original lines 226-230 (`Jenna: GUARD -> FLAME_USER; Piers: WATER_SEER -> MARINER`, 0x080b01bc..d1) are replaced by `b 0x80b057e` (r6 = ClassSeriesByElements[primary][second], r7 = character):
```
80b057e: cmp r7,#6; bne 80b058a; cmp r6,#3; beq 80b0594; movs r7,#2; b 80b0594
80b058a: cmp r7,#4; bne 80b0594; cmp r6,#0; beq 80b0594; movs r7,#0
80b0594: adds r7,#2; movs r3,#10; muls r7,r3; adds r6,r6,r7
80b059c: 36->24, 39->27, 35->25, 54->47, 56->49, 58->48 (six cmp/bne/movs in that order) ; b 80b01d2
```
```c
Sint32 who = character;
if (who == SHEBA /*6*/ && series != 3) who = IVAN;   /*2*/
else if (who == FELIX /*4*/ && series != 0) who = ISAAC; /*0*/
series += (who + 2) * 10;
if (series == 36) series = 24;  if (series == 39) series = 27;  if (series == 35) series = 25;
if (series == 54) series = 47;  if (series == 56) series = 49;  if (series == 58) series = 48;
```
The item overrides that follow (Trainer's Whip 16, Mysterious Card 15, Tomegathericon 17) and the search of ClassDefinitionTable by `series` are unchanged; the series numbers in the hack's class table must match (not my table).
ClassSeriesByElements (0x080c6604, Sint32[4][4], row = strongest element, column = second) is now, rows Venus/Mercury/Mars/Jupiter: {0,4,5,7}, {4,1,6,8}, {5,6,2,9}, {7,8,9,3} (was {1,3,4,5},{8,6,9,10},{4,3,2,5},{8,10,9,7}).

## 9. gmMainRoutineStateInitDefaults (0x080addf0), game_units.c:694 - NEW
- Lines 728-736 (nine gmUnitLearnPsynergy calls, 0x080adf02..49) replaced by a loop:
```
80adf02: push {r7}; movs r5,#0; ldr r6,=0x08f03ffa; r7 = 0xffff
80adf0e: ldrh r1,[r6]; adds r6,#2; cmp r1,r7; beq 80adf1e; adds r0,r5,#0; bl gmUnitLearnPsynergy; b 80adf0e
80adf1e: adds r5,#1; cmp r5,#8; blt 80adf0e; pop {r7}; b 80adf4c
```
Table 0x08f03ffa (u16 lists, one per character 0..7, each ended by 0xffff): `8c 00 95 00 ff ff | 8c 00 ff ff | 8d 00 90 00 ff ff | ff ff | 95 00 8c 00 ff ff | ff ff | 8d 00 ff ff | 18 00 ff ff`. Isaac: 0x8c (Move), 0x95 (Retreat); Garet: 0x8c; Ivan: 0x8d (Mind Read), 0x90 (Reveal); Mia: none; Felix: 0x95, 0x8c; Jenna: none; Sheba: 0x8d; Piers: 0x18 (was 0x21 Douse). Only Piers's ability and the order within a character change. (Ability names for 0x8c/0x8d/0x90/0x95/0x21 are from the original C; 0x18's name not looked up.)
- 0x080adf4c `movs r3,#200` -> `ldr r3,=0x1f4` (literal 0x080adfa0, which held 1; 0x080adf68 becomes `movs r5,#1`): NEW_GAME_COINS 200 -> 500.
- Hazard: the loop exits to 0x080adf4c, one instruction past `movs r2,#163` (0x080adf4a). The following writes address through r2 (`lsls r2,r2,#2`, then +0x30, -0x48, -0x48, -1): transferredCoins = 0, forgeItem = 0, a byte = r8 (0), and two bytes = 1 at state+0x22c and +0x22b (by struct order msgSpeed and unusedAfterSpeech; speech at +0x22a is written through r1 and is fine). With r2 left over from gmUnitLearnPsynergy(PIERS, 0x18) (last set in gmUnitCalculateBaseElements as table + level*4, a ROM address by my reading) the writes miss the state, so a new game would start with msgSpeed 0 instead of MESSAGE_SPEED_NORMAL (1). UNCONFIRMED (not run). In C keep the original assignments.

## 10. btAIChooseAction (0x08122514), battle_enemy_ai.c:20 - NEW
- Poseidon, lines 87-92, 0x0812258a: `cmp r1,#1; beq; b skip; movs r0,#102` -> `movs r0,#101; adds r0,r1,r0` then `bl gmEnemyGetDefinitionStub`:
  `enemy = gmEnemyGetDefinitionStub(ENEMY_POSEIDON + request->turnAction);` for every action (0: 101 Poseidon itself, 1: 102, 2: 103 ENEMY_POSEIDON_3), was only `turnAction == 1 -> 102`.
- Dullahan (enemy 218), lines 137-142, 0x08122686: the random form and BattleAIDullahanForms lookup are replaced by the same code the multi-action bosses use:
```
8122686: r3 = 0x03000000; ldrsh r1,[r7,#14] (turnAction); ldr r3,[r3,#36]; r8 = r3 + r1*4 + 0x86c   ; selectionMemory = &AI_BATTLE->aiStates[turnAction]
812269e: cmp r1,#2 -> movs r0,#220; cmp r1,#1 -> movs r0,#219; else skip ; bl gmEnemyGetDefinitionStub
```
```c
else if (unit->enemyId == ENEMY_DULLAHAN) {
    selectionMemory = &AI_BATTLE->aiStates[request->turnAction];
    if (request->turnAction == 2) enemy = gmEnemyGetDefinitionStub(ENEMY_DULLAHAN_C);
    else if (request->turnAction == 1) enemy = gmEnemyGetDefinitionStub(ENEMY_DULLAHAN_B);
}
```
- 0x08122bd2 `bne` -> `b`: lines 376-377 (`form = (form + 1) % 3`) never run.

## 11. btObjectMake (0x0811a7ac), battle_placement.c:82-92 - no behaviour change
0x0811a82e `ldr r3,[r3,r2]; mov pc,r3` -> `ldr r1,[r3,r2]; b 0x811a882`, and the eight jump-table words at 0x0811a834 become values 490, 495, 500, 504, 508, 513, 517, 521. The original cases gave exactly these (0xf5*2, 0xf0+0xff, 0xfa*2, 0xfc*2, 0xfe*2, 0x81*2+0xff, 0x83*2+0xff, 0x85*2+0xff); ids above 7 still take 513. (TBS's version changed id 4; here nothing changes.)

## 12. Menus
- mnAbilityApplyToTargets (0x081007f8, src/menu/menu_use.c:58): effect jump table entries for 56 REVIVE_HALF (0x08100b64: 0x8100c32) and 57 DEW (0x08100b68: 0x8100c4c) -> 0x8100c08 (REVIVE). REVIVE (lines 304-311) at 0x08100c10: `ldrh r0,[r5,#52]; muls r0,r6; r1 = 1000; bl __divsi3; ldrh r1,[r5,#52]; cmp r0,r1; bcs -> hp = hpMax; else hp = r0 + 1` with r6 = amount (ability->power): same formula as 6e; then gmUnitRecalculateGaugesStub, changed = 1, message 12 (13 when the target was not down), as before. Old REVIVE_HALF (hpMax/2) and DEW (hpMax*7/10) bodies zero-filled. SAME as TBS section 9, but the `randomAdjust = 0` patch of TBS is absent here. BALM (73) is not in this function's diff.
- mnItemMenuDrawItemDetailsWithCount (0x080fb8b8): jump table at 0x080fb9bc, entries 23 (EQUIP_EFFECT_ADD_UNLEASH_CHANCE, was 0x80fbb06 name only) and 24 (ADD_COUNTERSTRIKE_RATE, was 0x80fbb20 nothing) -> 0x80fba2c, the "name, then amount" case of kinds 1-6 and 26. SAME as TBS section 9.
- mnBattleStatusScreenRun 0x080483d2: `lsls r3,r2,#4; subs r3,r3,r2` -> `resistanceStage * 15` (was 20). SAME.
- mnIconCountPsynergyIcons (0x0803d4d0): returns the literal 0xffff (was `(PsynergyIconsEnd - PsynergyIcons) / 4` = 260). mnIconBuildAbilityIconTiles literal 0x0803da74: PsynergyIcons 0x08054a14 -> 0x08fff800 (269 pointers, 0x08fff800..0x08fffc33; most into the old icon data 0x08054e28.., 19 into 0x08fa....). The old pointer table's bytes are overwritten.
- Layout only (constants to mnWindowCreate / text draws; no rule change), same kind as TBS section 9:
  - mnBattleDjinnMenuShowChangePreview: 0x0804651e window arg 20 -> 21; six label x 0 -> 4 (0x080465ec..0x08046634); value columns 5 -> 7 and 6 -> 8 (0x08046654..0x080466e2); divider width 19 -> 20 (0x080466f8, 0x080468f2); new-value columns 11 -> 13, 12 -> 14 (0x0804697c..0x08046a98); arrow x 80 -> 98 (six sites 0x0804699e..0x08046ab6).
  - mnBattleDjinnMenuRun: 0x080486f6 width 10 -> 9, 0x080486fa x 20 -> 21; 0x08048a88 mnTextDrawNumberAtOffset digits 2 -> 1.
  - mnBattleItemMenuRun 0x08049a88 x 15 -> 14, 0x08049a8e width 15 -> 16.
  - mnBattleCollectPartyCommands: window x 11 -> 13 (0x0804c21a, 0x0804c80a, 0x0804c8e4), 8 -> 9 (0x0804c376), 9 -> 10 and width 16 -> 17 (0x0804caa4/a0); literals 0x40 -> 0x50 (0x0804c274, 0x0804c85c, 0x0804c938), 0x28 -> 0x30 (0x0804c3c0), 0x8c -> 0x90 (0x0804c7bc), 0x60 -> 0x58 (0x0804c9bc), 0x30 -> 0x38 (0x0804caf0).
  - mnStatusScreenShowDjinnList 0x080fe714 and mnDjinnMenuDrawPage 0x08101b2c: width 28 -> 29; mnDjinnMenuDrawStatPreview 0x08103998: 13 -> 14.
  - mnStatusScreenShowEquipmentRow: 0x08100024, 0x081000a8, 0x081000c0 arg 9 -> 12; 0x08100026, 0x08100080, 0x08100092, 0x081000a4, 0x081000bc arg 2 -> 1 (call 0x080f9224, not named by me). mnStatusScreenDrawEquipmentPage 0x081001e6, 0x081001f8: x 72 -> 80. mnItemMenuDrawEquippedItemNames 0x08100598, a8, b8, c8: x 16 -> 8.

## 13. Battle effects (cosmetic)
- Routine 0x08121010: `r0 = 342; v = *(u16*)0x02030718; if (v == 3) r0 = 338; else if (v == 2) r0 = 336; else if (v == 1) r0 = 340;` = the Venus (0x156), Mercury (0x154), Mars (0x150), Jupiter (0x152) Djinn sheet resource for element 0..3. Same idea as TBS section 10. UNCONFIRMED that 0x02030718 holds the acting ability's element.
- btEffectRunHealingMotes (0x0814f0ac, battle_effect_healing.c:263-273): `if (mode <= 10) resource = routine(); else if (mode == 11 /*AURA*/) ORANGE_PALETTE_B (0x148); else BLAST_SHEET (0x184)`. Original: BREATH/ETHER Jupiter sheet; PSY_CRYSTAL/AURA/REVERSE_STAR orange; else blast. So CURE (2), PSY_CRYSTAL (6), SALT (7), BREATH (9), ETHER (10) take the element's sheet, and REVERSE_STAR (13) now takes the blast sheet (0x0814f0c0 `bne` -> `b`). The first branch (PLY, WISH, CURE_POISON, RESTORE, TONIC, SPRING, EDDY: ice sheets) is unchanged.
- New handler 0x0810d200: `btEffectRunHealingMotes(args, 10)`; BattleEffectHandlers[47] (effect kind 48, unused, was NULL) points to it.
- BattleEffectHandlers[33] (kind 34 UNUSED_ORBITING_SPIRALS): btEffectRunUnusedOrbitingSpirals -> 0x0813e114 btEffectRunBladeRain (no Thumb bit; the call is `mov lr,r3; bl-suffix`, so it works). [220] (kind 221 STEAM): btEffectRunSteam (mode 11) -> 0x0814fa2d btEffectRunUnusedStatBoost (mode 7 STAT_BOOST_UNUSED).
- btEffectRunStatBoost (0x0814fc78, battle_effect_stat_change.c:279-280): `if (mode == STAT_BOOST_IMPACT) palette = routine();` (was the Mars sheet); the rest of the chain unchanged. 0x0814fe48 `bne` -> `b`: line 351-352 (IRON's step to the grey palette every 4th frame) removed.
- btEffectRunStatReduction (0x08150544, lines 670-677): both arms now `bl 0x8121010`: `palette = routine();` for every mode (was pink burst 0x17f for modes 0 and 2, glow orb 0x17b for 1 and 3).
- btEffectRunDreamtide (0x0816aed6, battle_effect_undead_sword.c:392): `movs r1,#0` -> `ldr r1,[r0,#24]`: `btEffectRunWaterSheet(args, args->variant)`.

## 14. Small data tables (values only)
- BattleUnitWeaponKinds (u16 = item | kind << 9): entry for item 15 (kind 1) removed, item 51 (kind 3) added; kinds changed: item 273 0 -> 1, 296 2 -> 4, 319 and 320 4 -> 5.
- ItemRareItemCounters (u16 per item): items 12, 51, 66, 91, 197, 352, 373 get 0x105, 0x10a, 0x106, 0x108, 0x104, 0x107, 0x109 (were 0). The original values are "counter + 1" below 0x100; what bit 8 means was not checked (UNCONFIRMED).
- BattleSprites bytes: 0x08130f9c 3e>1d, 0x08130fa4 3e>1d, 0x08130fa7 20>28, 0x08131167 22>28, 0x081311af 28>20, 0x08131314 0e>15, 0x08131317 48>40, 0x0813135f 28>22, 0x0813175f 20>2a.
- SceneEncounterRules 0x080eec72 5b>4d; WorldMapEncounterRules 0x080eef22 4e>5b, 0x080eef2a 4f>5b; ForgeRecipes 0x0810ce78 34>37; SpriteAnimationMetadata 0x08302a46 0x0100>0x00a8; SpriteBattleMermanAnimations 0x08306878 f8>f2; ResourceDirectoryTable[0] 0x08000000 -> 0x08062002 (UNCONFIRMED purpose; TBS had the same kind of change).
- SceneItems (28 bytes, item ids in chests): 0x080f23d2 b3>b4, 0x080f23e6 0x01b4>0x0007, 0x080f2762 ad>ae, 0x080f2846 ad>ae, 0x080f2986 37>2f, 0x080f2a56 a1>a3, 0x080f2a6e ae>af, 0x080f2a96 ae>b0, 0x080f2ad2 0x00b6>0x01b2, 0x080f2ada b5>b3, 0x080f2af6 0x00f0>0x01b2, 0x080f2bc6 a6>37, 0x080f2bce ae>b0, 0x080f2bee 0x0007>0x01b4, 0x080f2c8a 24>20, 0x080f2d0a b2>b3, 0x080f2d1e b4>b3, 0x080f2da2 b0>b2, 0x080f2db6 b5>24, 0x080f2e16 0x00bc>0x0134, 0x080f2e7e a8>ad, 0x080f2e86 0x01a3>0x00e5 (field meanings not decoded).

## 15. Coverage
bls.py lists every BL whose bytes changed in 0x0803d000..0x08198000 outside the excluded tables; all targets are the routines above or existing functions. Nothing differs below 0x0803d4d0. Not done: reading the relocated text-bank runs for hidden code, FieldPerspectiveDataA's two runs, and running the ROM to confirm the three hazards.
