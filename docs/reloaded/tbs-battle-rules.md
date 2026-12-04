<!-- Read out of Golden Sun Reloaded (Caledor's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Reloaded pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun Reloaded: battle and status rule changes

Clean ROM: `the clean English Golden Sun ROM`
Hack: `the Golden Sun Reloaded ROM`
C paths are under `games/tbs/`.
Scripts used (same folder as this report): `difffn.py` (changed bytes per nm symbol), `runs.py`, `bls.py` (changed BLs), `dd.sh A B` (disassembly diff), `dis.sh`, `tbl.py` (rate tables), `jt.py`.

UNIT offsets used below (from `include/battle/battle_unit.h`, worked out by hand and checked against the unchanged code): level 0x0f, hpMax 0x34, ppMax 0x36, hp 0x38, pp 0x3a, attack 0x3c, defense 0x3e, agility 0x40, luck 0x42, **unused[0] 0x46**, classId 0x129, attackTurns 0x132, defenseTurns 0x134, resistanceTurns 0x136, resistanceStage 0x137, delusion 0x138, confusion 0x139, charm 0x13a, stun 0x13b, sleep 0x13c, psySeal 0x13d, haunt 0x140, grimReaper 0x141.
CLASS_DEFINITION is 0x54 bytes; offset 0x53 is `weakEffects[3]` ("0 in every row and not read" in the original).

## 0. Map of new code and data

| Address | What | Called from |
|---|---|---|
| 0x08079d7c..d97 | new `gmBattleGetEffectBaseSuccessRate` (table lookup) | gmBattleRollEffectSuccess 0x0807a036 |
| 0x08079d9c..dc5 | class "Psynergy damage taken %" scaler | btAbilityApplyToTarget 0x080bc326 |
| 0x08079dd2..de9 | `a/b - c/b` helper | gmUnitLevelUp x6 (other agent's function) |
| 0x08079e00..e11 | delusion check for unleash | gmEquipmentRollUnleash 0x08079d20 (branch) |
| 0x08079e18..e27 | battle turn counter reset | btUnitCollect 0x080b5a14 |
| 0x08079e28..e39 | battle turn counter increment | btProcessTurnEnd 0x080bf67a |
| 0x08079e40..e69 + masks at 0x08079e7c | summon gating by turn | gmDjinnGetRecoveryTable 0x08077340 |
| 0x080bc338..357 | Djinni sheet resource by element (inside btAbilityApplyToTarget's old jump table) | btEffectRunDjinnBeams 0x080cf340, btEffectRunStatBoost 0x080d9334 |
| 0x080bc360..375 | summon max-HP percent table (22 bytes) | btAbilityApplyToTarget |
| 0x080bcce8..d37 | new revive code and a trampoline (over old REVIVE_HALF/DEW cases) | btAbilityApplyToTarget |
| 0x080c7a00..a0b | `r3 = (s8)(r3 * 3)` (in BattleSprites padding) | gmUnitCalculate 0x0807792e (other agent's) |
| 0x087fff30 (96 bytes), 0x087fff90 (96 bytes) | effect base rate tables A and B | literals at 0x08079e98, 0x08079d98 |
| 0x087ffe00 | jump table into gmUnitCalculate (literal at 0x080776f0) | other agent's |
| 0x087fda00, 0x087ff000.. | icon graphics (pointed to from ItemIcons / PsynergyIcons) | data |
| 0x0807396c, 0x080af314, 0x080b4ac4, 0x080f5428, 0x080f8740 | relocated text banks (TextMessageBanks pointers at 0x736b8..0x73740 now point here) | data |

New RAM: `0x02006000` (u32, unlabelled EWRAM between FlashSavedIme 0x02004c2c and OverlayArea 0x02008000; UNCONFIRMED that nothing else uses it) = battle turn counter. `0x02000248` = `MainRoutineStateWork.unused[4]` (a saved word) = sticky summon mask. `0x020306f0` (u16 inside EwramHeap) read by 0x080bc338; UNCONFIRMED what it is, see section 10.

---

## 1. gmBattleGetEffectBaseSuccessRate (0x08079d7c), wholly replaced

Original: `src/game/game_battle_arithmetic.c:186-218`, a switch returning the base percent, negative for a fixed chance.

Hack:
```
8079d7e: ldr r2,=0x087fff30      ; table A
8079d80: movs r7,#0x42 / ldrb r7,[r7,r6]   ; r6 = caller's `unit` (the TARGET) -> target->luck
8079d84: cmp r7,#40 / bcc +1 / ldr r2,=0x087fff90   ; luck >= 40 -> table B
8079d8a: ldrb r0,[r0,r2]
8079d8c: cmp r0,#151 / bcc ret   ; < 151: return it (adjustable rate)
8079d90: subs r0,#151 / b 8079e92 (negs r0) ; >= 151: return -(v-151) (fixed rate)
```
It reads r6 and clobbers r7 of its only caller (gmBattleRollEffectSuccess, where r6 = `unit` = the target and r7 is overwritten with the result straight after). In C it needs the target as a parameter:
```c
static const Uint8 EffectRateNormal[96]; // 0x087fff30
static const Uint8 EffectRateBoss[96];   // 0x087fff90
Sint32 gmBattleGetEffectBaseSuccessRate(Sint32 effectId, const UNIT *target)
{
    const Uint8 *t = target->luck >= 40 ? EffectRateBoss : EffectRateNormal;
    Sint32 v = t[effectId];          // no bounds check
    return v < 151 ? v : -(v - 151); // 0xfb = fixed 100, 0x97 = fixed 0
}
```
Raw tables (index = effect id):
```
A 7fff30: fb fb fb fb fb fb fb fb 4b 7d fb fb 4b 7d fb fb  4b 7d 2d 28 46 32 28 3c 2d 37 3c 14 3c fb 28 fb
          fb fb 1e 5a 5a 5a 5a 46 fb 00 fb 00 fb fb fb fb  fb fb fb fb fb 73 05 fb fb fb 82 fb fb fb fb fb
          fb fb fb 64 fb fb fb fb fb fb fb 64 fb fb fb fb  64 fb 28 82 fb 64 fb fb fb fb fb fb 00 00 00 00
B 7fff90: fb fb fb fb fb fb fb fb 4b 7d fb fb 4b 7d fb fb  4b 7d 97 97 46 32 97 97 97 37 97 97 97 fb 97 fb
          fb fb 97 5a 5a 5a 5a 97 fb 97 fb 97 fb fb fb fb  fb fb fb fb fb 73 97 fb fb fb 82 fb fb fb fb fb
          fb fb fb 64 fb fb fb fb fb fb fb 64 fb fb fb fb  64 fb 97 82 fb 64 fb fb fb fb fb fb 00 00 00 00
```
Decoded entries that differ from the original (orig / A, target luck < 40 / B, luck >= 40); negative = fixed:

| id | original name | orig | A | B |
|---|---|---|---|---|
| 8 | ATTACK_DOWN_SHARPLY | 60 | 75 | 75 |
| 9 | ATTACK_DOWN | 60 | 125 | 125 |
| 12 | DEFENSE_DOWN_SHARPLY | 70 | 75 | 75 |
| 13 | DEFENSE_DOWN | 70 | 125 | 125 |
| 16 | RESISTANCE_DOWN_SHARPLY | 75 | 75 | 75 |
| 17 | RESISTANCE_DOWN | 75 | 125 | 125 |
| 18 | POISON | 55 | 45 | never |
| 19 | VENOM | 55 | 40 | never |
| 20 | DELUSION | 65 | 70 | 70 |
| 21 | CONFUSION | 35 | 50 | 50 |
| 22 | CHARM | 30 | 40 | never |
| 23 | STUN | 40 | 60 | never |
| 24 | SLEEP | 45 | 45 | never |
| 25 | SEAL | 55 | 55 | 55 |
| 26 | HAUNT | 25 | 60 | never |
| 27 | INSTANT_DEATH | 20 | 20 | never |
| 28 | CURSE | 60 | 60 | never |
| 30 | REFLECT | -100 | 40 | never |
| 31 | DRAIN_HP | 65 | -100 | -100 |
| 32 | DRAIN_PP | 60 | -100 | -100 |
| 34 | LEAVE_ONE_HP | 35 | 30 | never |
| 35 | HALVE_DEFENSE | 50 | 90 | 90 |
| 36, 37, 38 | CRITICAL_1_IN_64/32/16 | -100 | 90 | 90 |
| 39 | CRITICAL_1_IN_8 | -100 | 70 | never |
| 41, 43 | DOUBLE/TRIPLE_BLOW_RARE | -100 | never (0x00) | never |
| 53 | GROUND | -100 | 115 | 115 |
| 54 | CHALLENGE | -100 | 5 | never |
| 56 | REVIVE_HALF | -60 | -100 | -100 |
| 57 | DEW | -90 | -100 | -100 |
| 58 | AGILITY_DOWN | -100 | 130 | 130 |
| 67 | SEAL_2_TURNS | -100 | 100 | 100 |
| 75, 80, 85 | (no such effect in TBS) | - | 100 | 100 |
| 82 | (none) | - | 40 | never |
| 83 | (none) | - | 130 | 130 |

All other ids 0..91 are 0xfb (fixed 100) in both. "never" = score 0, which fails because of the `>=` to `>` change in section 2. Ids above 69 look like The Lost Age's numbering (UNCONFIRMED; no TBS ability effect switch reaches them: btAbilityApplyToTarget still stops at 69).

## 2. gmBattleRollEffectSuccess (0x08079f10)

Original `game_battle_arithmetic.c:334-343`:
```c
difference = gmUnitGetElementLevel(caster, element) - gmUnitGetElementLevel(target, element) - (unit->luck >> 1);
score += difference * 3;
```
and line 357: `if (score * successScale / 100 >= (Sint32)gmBattleRandomPercent()) return 1;`

Hack:
```
807a040: adds r0,r5,#0            ; caster id
807a044: bl 0x8077394             ; gmUnitGet(caster)  (was gmUnitGetElementLevel)
807a048: ldrb r1,[r0,#15] / lsrs r1,r1,#2      ; caster->level >> 2
807a04c: r3 = unit->luck (r6+0x42) ; 807a054: lsrs r3,r3,#1
807a052/6: r5 = r1 - r3 ; 807a058: r3 = r5*3
807a05c: movs r1,#70 / ldrb r1,[r0,r1] / adds r3,r3,r1   ; + caster->unused[0] (offset 0x46)
807a066: adds r7,r7,r3
...
807a09e: bgt (was bge)
```
```c
if (score > 0) {
    UNIT *casterUnit = gmUnitGet(caster);
    score += ((casterUnit->level >> 2) - (unit->luck >> 1)) * 3 + casterUnit->unused[0];
    if (gmBattleAbilityIsWeakToEffect(unit, effectId)) score += 25;   // unchanged
} else score = -score;
...
if (score * successScale / 100 > (Sint32)gmBattleRandomPercent()) return 1;   // strictly greater
```
Element levels no longer matter. **Byte 0x46 of the caster's UNIT is a flat bonus, in percentage points, to the chance of every adjustable effect it casts** (this is the only read of 0x46 in the functions I covered). The weakness bonus, the three tries for SEAL_2_TURNS and the pre-checks are unchanged. Base 0 no longer has a 1% chance.

## 3. btAbilityApplyToTarget (0x080bbb0c), `src/battle/battle_ability.c`

Registers: r7 = target, [sp+0x48] = actor, [sp+0x4c] = ability, [sp+0x40] = abilityId, [sp+0x24] = hit, [sp+0x10] = savedTarget, sl = targetId.

### 3a. Guard reduction (macro REDUCE_BY_GUARD, lines 68-79)
- Attack case (line 393), 0x080bbfd4: `lsls r0,r5,#1; guard==1 ? r1=4 : r1=6; bl __divsi3`. So `amount = amount*2 / (guard == DEFEND_NORMAL ? 4 : 6)`: Defend still halves, **Total Defense divides by 3** (was 10).
- The four other uses change only the divisor `movs r1,#10` to `movs r1,#3`: 0x080bc0ee (PP damage, line 447), 0x080bc276 (the unreachable `case -1`, line 514), 0x080bc3fe (damage/summon, line 596), 0x080bc5d6 (effect damage, line 672).
```c
if (guard == DEFEND_NORMAL) damage /= 2; else damage /= 3;
```

### 3b. Power of damage abilities (lines 546-579), 0x080bc2f2..0x080bc32a
Original: `power = ability->power; if (plan->command == COMMAND_SUMMON) power += target->hpMax * {3,6,9,12 by summon tier} / 100;`
Hack:
```
80bc2f2: ldrb r3,[r1,#1]      ; ability->flags        (was plan->command)
80bc2f4: ldrh r5,[r1,#10]     ; power
80bc2f6: cmp r3,#0x88 / bne 80bc316
80bc2fa: r0 = abilityId; if (r0 >= 402) -> 80bc316; if (r0 < 380) -> 80bc316
80bc30c: r0 -= 380; ldr r1,=0x080bc360; ldrb r0,[r1,r0]; str r0,[sp,#8]; b 80bc37a   ; old "power += hpMax*pct/100"
80bc316: ldr r1,[sp,#0x48]; movs r2,#0x36; ldrh r1,[r1,r2]     ; actor->ppMax
80bc31c: lsrs r2,r1,#3; adds r5,r2,r5         ; power += ppMax >> 3
80bc320: muls r1,r5; lsrs r1,r1,#10; adds r5,r1,r5   ; power += (ppMax * power) >> 10
80bc326: bl 0x8079d9c ; b 80bc38c
```
Table 0x080bc360: `02 04 06 08 00 00 | 02 04 06 08 00 00 | 02 04 06 08 00 00 | 02 04 06 08` (ability ids 380..401: Venus/Ramses/Cybele/Judgment, two unused, and so on).

Routine 0x08079d9c (keeps r0-r3; in r7 = target, r5 = power; out r5):
```
8079d9e: r0=0x02000500, r1=0x02000e14; if (r7 < r0 || r7 > r1) return   ; target is not one of CharacterUnits[0..7]
8079daa: r1 = 0x129; ldrb r0,[r7,r1]; bl gmClassGetDefinition
8079db6: movs r2,#0x53; ldrb r0,[r0,r2]; muls r0,r5; movs r1,#100; bl __divsi3; r5 = r0
```
```c
power = ability->power;
if (ability->flags == 0x88 /* battle-only | ABILITY_FORMULA_SUMMON */ && abilityId >= 380 && abilityId < 402) {
    static const Uint8 pct[22] = {2,4,6,8,0,0, 2,4,6,8,0,0, 2,4,6,8,0,0, 2,4,6,8};
    power += target->hpMax * pct[abilityId - ABILITY_VENUS] / 100;   // was 3/6/9/12; also fixes the uninitialised default
} else {
    Uint32 ppMax = (Uint16)actor->ppMax;
    power += ppMax >> 3;
    power += (ppMax * power) >> 10;
    if (target >= &CharacterUnits[0] && target <= &CharacterUnits[7])   // a party character is hit
        power = power * gmClassGetDefinition(target->classId)->weakEffects[3] / 100;
}
```
This block serves ABILITY_FORMULA_DAMAGE, ENEMY_DAMAGE and SUMMON only. So non-summon Psynergy/enemy damage grows with the **caster's max PP**, and party members take it scaled by a **per-class percent in CLASS_DEFINITION byte 0x53**. Values of that byte in the hack's class table: 85 (classes 180-185, 190-193), 90 (20-24, 30-34, 100-104, 110-114, 120-122, 140-144), 95 (130-134), 100 (0, 40-44, 60-62, 80-84, 202), 105 (1-5, 10-14, 50-54, 70-74, 90-92, 150-152, 172-173, 200-201), 110 (160-165, 170-171), 0 in the 107 other rows (clean ROM: 0 everywhere). A summon is now recognised by flags and id, not by `plan->command`.

### 3c. ABILITY_FORMULA_EFFECT with REVIVE (line 660-664), 0x080bc51e
Original: `if (hit != 0) { if (ability->power == 0) break; ...damage... }`.
Hack: 0x080bc520 `b 0x80bcd0a`, then
```
80bcd0a: hit == 0 -> bx 0x080bc64e (old "no effect" path)
80bcd12: ldrb r3,[ability,#3]; cmp r3,#5 -> bx 0x080bc666 (break, no damage)
         else bx 0x080bc526 (old path)
```
```c
case ABILITY_FORMULA_EFFECT:
    if (hit != 0) {
        if (ability->effect == ABILITY_EFFECT_REVIVE) break;   // its power is now the revive amount, see 3e
        if (ability->power == 0) break;
        ...
```

### 3d. Effect switch (line 706): jump table at 0x080bc6b0, index = effect - 3
Handlers are unchanged code unless noted; only the table entries moved:

| effect id (original name) | old handler | new handler = behaves as |
|---|---|---|
| 8 ATTACK_DOWN_SHARPLY | 0x80bcad8 (-2) | 0x80bca8e ATTACK_DOWN (-1 stage) |
| 12 DEFENSE_DOWN_SHARPLY | 0x80bcbfc | 0x80bcbb2 DEFENSE_DOWN (-1) |
| 16 RESISTANCE_DOWN_SHARPLY | 0x80bcdde | 0x80bcd8c RESISTANCE_DOWN (-1) |
| 21 CONFUSION | 0x80bcf20 | 0x80bcf10 DELUSION |
| 22 CHARM | 0x80bcf32 | 0x80bcf42 STUN |
| 30 REFLECT | 0x80bcff4 | 0x80bd1fa HAUNT |
| 36 CRITICAL_1_IN_64 | none (0x80bd2c0) | 0x80bcad8: Attack -2 stages |
| 37 CRITICAL_1_IN_32 | none | 0x80bcbfc: Defense -2 |
| 38 CRITICAL_1_IN_16 | none | 0x80bcdde: Resistance -2 |
| 39 CRITICAL_1_IN_8 | none | 0x80bced8: POISON |
| 40 CRITICAL_1_IN_4 | none | 0x80bcef4: VENOM |
| 41 DOUBLE_BLOW_RARE | none | 0x80bcf42: STUN |
| 43 TRIPLE_BLOW_RARE | none | 0x80bd1fa: HAUNT |
| 54 CHALLENGE | 0x80bd24e | 0x80bcfa4: INSTANT_DEATH |
| 56 REVIVE_HALF | 0x80bccf4 | 0x80bccd6: REVIVE |
| 57 DEW | 0x80bcd16 | 0x80bccd6: REVIVE |

Consequences: nothing sets confusion, charm, reflect or challenge any more through this function (the old confusion handler at 0x080bcf20 is overwritten by `b 0x80bcf30`). Ids 36-41 and 43 keep their critical / multi-blow rolls in btActionRunBuild (`battle_action.c:621-668`, unchanged) and additionally apply the status above when `hit` is rolled with the section 1 rates (41 and 43 have rate 0, so their stun/haunt never lands; 40 has fixed 100). UNCONFIRMED: whether the hack's ability table actually gives these ids to abilities (that table is someone else's).

### 3e. Revive (lines 950-972), 0x080bcce8
Original: REVIVE `hp = hpMax`; REVIVE_HALF `hpMax / 2`; DEW `hpMax * 8 / 10`.
```
80bcce8: ldr r4,[sp,#0x4c]; ldrh r3,[r4,#10]   ; ability->power
80bccec: ldrh r0,[r7,#0x34]; muls r0,r3         ; hpMax * power
80bccf0: r1 = 0x3e<<4 + 8 = 1000; bl __divsi3
80bccfa: ldrh r1,[r7,#0x34]; cmp r0,r1; bcs -> hp = hpMax
80bcd00: adds r0,#1; strh r0,[r7,#0x38]
```
```c
case ABILITY_EFFECT_REVIVE: case ABILITY_EFFECT_REVIVE_HALF: case ABILITY_EFFECT_DEW:
    if (target->hp != 0) break;
    PUSH_MESSAGE(MsgRevived);
    hp = (Uint16)target->hpMax * ability->power / 1000;         // power is in tenths of a percent
    target->hp = hp < (Uint16)target->hpMax ? hp + 1 : target->hpMax;
    gmUnitRecalculateGaugesStub(targetId);
```
(With section 1, REVIVE_HALF and DEW also always succeed now.)

### 3f. Durations
The shared tail `0x80bcfea/0x80bcfee: movs r3,#7; strb r3,[r2]` is unchanged, but a new tail at 0x080bcf28 (`lsls r0,r0,#1; adds r2,r7,r0; movs r3,#5; strb r3,[r2]; b 0x80bd2c0`) is used by three handlers:
- 0x080bcbb0 (effect 6, Attack +2 stages): `attackTurns = 5` (was 7)
- 0x080bccd4 (effect 10, Defense +2): `defenseTurns = 5`
- 0x080bced6 (effect 14, Resistance +2): `resistanceTurns = 5`
The +1 and the lowering effects keep 7. (Note the header's names for 6/7, 10/11, 14/15 look swapped against the code: 6, 10, 14 are the two-stage ones in both ROMs.)
- 0x080bd21e CURSE (line 1210): `grimReaper = 4` (was CURSE_TURNS 7).
- 0x080bcf9c SEAL_2_TURNS (line 1070): `psySeal |= 7` (was `|= PSY_SEAL_LUFF` 16), so Luff now sets the same bits as Bind.

### 3g. Small constants
- 0x080bc9e8 EMBER (line 841): `ppMax * 7 / 70` (was `/ 100`), i.e. 10% of max PP.
- 0x080bcdc8, 0x080bce1a, 0x080bce6e, 0x080bcec2 (lines 985-1017): shown Resistance change `stages * 15` (`lsls #2; lsls #2; subs`) instead of `* 20`. RESISTANCE_PER_STAGE is 15 (the same change is in mnBattleStatusScreenRun, section 9, and presumably gmUnitCalculate).
- 0x080bd33e haunt backlash (line 1282): `(gmBattleRandomStub() & 0xff) <= 102` (103/256, about 40%) instead of `(rand & 3) == 0`:
  `80bd33e: movs r3,#255; ands r0,r3; cmp r0,#102; bgt skip`.

## 4. gmEquipmentRollUnleash (0x08079d1c)
Original `game_battle_arithmetic.c:158-181`. Hack: 0x08079d20 `b 0x8079e00`:
```
8079e00: r5 = unit + 0x138; ldrb r3,[r5]; cmp r3,#0; bgt -> 0x8079d6a (movs r0,#1: return ABILITY_ATTACK)
8079e0c: adds r5,r0,#0; b 0x8079d22 (original flow)
```
```c
if (unit->delusion != 0) return ABILITY_ATTACK;   // a deluded unit never unleashes; first test, before classId
```

## 5. gmBattleCalculateRecovery (0x08079c5c)
`game_battle_arithmetic.c:106`: 0x08079c66 `movs r1,#0` to `#1`:
```c
gmBattleGetElementMultiplier((elementPower - HEALING_BASE_POWER) * 2, 1)   // halve = 1: the element bonus to healing is halved
```

## 6. Turn counter and summon gating
- btUnitCollect (0x080b5a14, `battle_setup.c:122`, called once from btRun `battle_run.c:146`): BL to 0x08079e18: `*(u32*)0x02006000 = 0;` then the two displaced instructions (`r0 = r7; r5 = *r3`).
- btProcessTurnEnd (0x080bf67a, `battle_turn_end.c:263`): BL to 0x08079e28: `(*(u32*)0x02006000)++;` then the displaced `mov r7,fp; mov r6,sl`.
- gmDjinnGetRecoveryTable (0x08077340, `game_units.c:75`): the return is replaced by a BL to 0x08079e40, which runs on every call, for either side, and keeps r0:
```
8079e42: r0=&0x0200024c (holdings.summonMask); r1=*r0
8079e46: r3=&0x02000248; r2=*r3 | r1; *r3=r2
8079e4e: r4=*(u32*)0x02006000; r1=r4<<2; if (r1 > 8) r1 = 8
8079e5a: r3 = ((u32*)0x08079e7c)[r1/4] & r2 ; *r0 = r3      ; masks 0x000000ff, 0x00000fff, 0x0000ffff
8079e62: pop {r0-r4}; pop {r1}; bx r1
```
```c
static const Uint32 SummonTurnMask[3] = {0x00ff, 0x0fff, 0xffff};
DJINN_RECOVERY_TABLE *gmDjinnGetRecoveryTable(Sint32 enemySide) {
    DJINN_RECOVERY_TABLE *table = ...as before...;
    Uint32 turn = BattleTurnCounter;                     // 0x02006000
    *(Uint32 *)MainRoutineStateWork.unused |= MainRoutineStateWork.holdings.summonMask;
    MainRoutineStateWork.holdings.summonMask =
        *(Uint32 *)MainRoutineStateWork.unused & SummonTurnMask[turn > 2 ? 2 : turn];
    return table;
}
```
Effect: summons 0-7 (one- and two-Djinn) on the battle's first turn, 8-11 from the second, 12-15 from the third (SummonDefinitionTable order is Venus, Mercury, Mars, Jupiter, Ramses...; the 4-per-tier layout of the rest is UNCONFIRMED, I read only the first five rows). Side effects to decide on when re-implementing: the saved word only ever gains bits (nothing in the ROM clears 0x02000248; btSummonUpdateAvailability writes a fresh mask and the next call ORs it back in), and the counter keeps its last battle's value outside battle.

## 7. Turn-end rolls (`src/battle/battle_turn_end.c`)
btUnitRollCounterEarlyEnd (0x080bf208, line 23-35). Original threshold `(unit->luck * 3 - turns * 5 + bias) * 655`.
```
80bf21a: ldrb r2,[r3]        ; luck
80bf21c: ldrb r0,[r0,#15]; lsrs r0,r0,#1   ; level >> 1
80bf220: r3 = turns*5; r2 -= r3; 80bf228: subs r2,r2,r0; adds r5,r2,r6
```
```c
threshold = (unit->luck - (unit->level >> 1) - turns * 5 + bias) * (65536 / 100);
```
Bias constants (EARLY_END_BIAS): Attack stage 0x080bf292 30 to 10; Defense stage 0x080bf2f6 20 to 5; Resistance stage 0x080bf35a 20 to 5; stun 0x080bf464 40 to 50; sleep 0x080bf4aa 50 to 40; Bind's seal 0x080bf504 30 to 40. Delusion, confusion, charm unchanged.

## 8. btActionRunBuild (0x080beed6)
`battle_action.c:601`: `cmp r0,#152` to `#179`: CHANCE_DELUDED_MISS 153 to 180 (a deluded attacker misses 180 times in 256).

## 9. Menus
- mnAbilityApplyToTargets (0x080a9f10, `src/menu/menu_use.c:66`):
  - 0x080aa066: `bl syRandom16Below` replaced by `movs r0,#0; b 0x80aa086`: `randomAdjust = 0` (line 165-171), stat items give exactly their power.
  - effect jump table (base 0x080aa18c, index effect-1): entries 55 and 56 (REVIVE_HALF, DEW) now point to REVIVE's 0x080aa314.
  - 0x080aa31c REVIVE (line 303-311): same formula as 3e with r6 = `amount` (ability->power): `hp = hpMax*amount/1000; target->hp = hp < hpMax ? hp + 1 : hpMax;` then recalc, `changed = 1`, message as before. The old REVIVE_HALF/DEW bodies (0x080aa33e..0x080aa389) are zero-filled.
- mnItemMenuDrawItemDetails (0x080a4924, `menu_item.c:2302`): jump table (base 0x080a4a24) entries 23 (EQUIP_EFFECT_ADD_UNLEASH_CHANCE, was name only at 0x80a4b7a) and 24 (EQUIP_EFFECT_ADD_COUNTERSTRIKE_RATE, was nothing at 0x80a4b94) now go to 0x080a4a94, the "name at x 0, then `mnItemMenuDrawStat(amount, 3, window, 64, row*8)`" case used by ADD_HP etc. Kind 24 is presumably the effect that feeds UNIT byte 0x46 (UNCONFIRMED here; gmUnitCalculate is the other agent's).
- mnBattleStatusScreenRun (0x08023c48, `screens_battle_status*.c:725`): `helpValue = unit->resistanceStage * 15` (was `* RESISTANCE_PER_STAGE` 20).
- Layout only (constants passed to window/text calls; no rule change):
  - mnBattleDjinnMenuShowChangePreview (0x08022b44): six label draws x 0 to 4 (0x8022c54..c9c); value columns 5 to 7, 6 to 8 (0x8022cbc..d4a, luck 5 to 8); new-value columns 11 to 13, 12 to 14 (0x8022fce..0x80230ea); change arrow x 80 to 98 (six sites 0x8022ff0..0x8023108); window width 19 to 20 (0x8022d60, 0x8022f4e).
  - mnBattleItemMenuRun 0x0802525a: window x 15 to 14, width 15 to 16.
  - mnBattleCollectPartyCommands: window x 11 to 13 (0x8027606, 0x8027c04, 0x8027cde), 8 to 9 (0x8027764), 9 to 10 and width 15 to 17 (0x8027e98/9c); literals 0x40 to 0x50 (0x8027654, 0x8027c54, 0x8027d30), 0x28 to 0x30 (0x80277ac), 0x60 to 0x58 (0x8027db0), 0x30 to 0x38 (0x8027ee0).
  - mnStatusScreenShowDjinnList 0x080a78f6 and mnDjinnMenuDrawElementList 0x080ab1ae: width 28 to 29; mnDjinnMenuDrawStatPreview 0x080ad200: 13 to 14.

## 10. Battle effects and sprites (cosmetic)
- Routine 0x080bc338: `r0 = 147; v = *(u16*)0x020306f0; if (v==3) r0 = 143; else if (v==2) r0 = 141; else if (v==1) r0 = 145;` i.e. the Venus (0x93), Mercury (0x91), Mars (0x8d), Jupiter (0x8f) Djinn sheet resource by element 0..3. UNCONFIRMED: that 0x020306f0 holds the acting Djinni's/ability's element (it is a fixed address inside EwramHeap, not named in the decomp).
- btEffectRunDjinnBeams (0x080cf340, `battle_effect_djinn_beams.c:88-91`): `element == VENUS ? Venus sheet : Mercury sheet` replaced by the routine above.
- btEffectRunStatBoost (0x080d9330, `battle_effect_stat_change.c:197-`): `if ((Sint32)mode <= 2) id = routine(); else if (mode == 4) id = Jupiter sheet (0x8f); else id = Pink burst (0xbb)`. Original: mode 0 or 1 Mars sheet, 2 or 4 Jupiter, else Pink burst. The palette choice just above this is unchanged.
- btEffectRunTitanBlade 0x080e9c68: literal 0xc4 to 0xc0, the argument of the call at 0x080e9b7c (`bl 0x80e46f0`, taken when the tick > 56); now the same value as the literal at 0x080e9c64. UNCONFIRMED what 0x80e46f0 is (I did not name it).
- btObjectMake (0x080b6fc4, `battle_placement.c:44-52`): the switch's jump table is replaced by a value table at the same address: `sprite = (unit->id <= 5) ? ((const Uint32[]){300,301,302,303,304,305})[unit->id] : 300;` Only id 4 changes (300 to 304). Two more words 306, 307 follow but cannot be indexed.
- Data: BattleSprites row 55 byte 3 0x06 to 0x02 (palette 3 to 1); AbilityBattleEffects rows 23, 81-83, 115, 125, 126, 130-132, 208, 220, 221, 251-255, 266, 269-271, 326, 413-416, 418, 419, 447-449, 460 changed (values in `symdiff`-style listing: run `tbl.py`-like dump; e.g. [23] 0 to 0x2018, [460] 0x13e to 0x14c); ItemRareItemStockIndex bytes 0x7b4eb = 0x65, 0x7b555 = 0x64; ResourceDirectoryTable[0] 0x08000000 to 0x080f5ea9 (UNCONFIRMED purpose); world map tiles 0x4142f1..0x414388.

## 11. Helpers used by the other agent's functions (for reference)
- 0x08079dd2: `r0 = __udivsi3(r0, r1) - __udivsi3(r2, r1)`, called six times from gmUnitLevelUp in place of `__udivsi3`.
- 0x080c7a00: `r3 = (Sint8)(r3 * 3)`; at 0x0807792c gmUnitCalculate becomes `(stage * 3 + 16) * stat >> 4` (was `(stage + 8) * stat >> 3`).

## 12. Coverage
`difffn.py` attributes every changed byte in 0x0..0xf0000 to an nm symbol; everything outside the excluded tables and the two excluded functions is listed above. Nothing else in the code area changed. The changed bytes under the data symbols PsynergyIcons/"PsynergyIconsEnd" (0x2fbc5.., 0x30057..), WindowSpritePointerTiles, DjinnFiguresSpriteIds, InnPricesPerGuest, LuckyDiceRowDepths, LuckyWheelsTitleLetterWidths are icon graphics and the relocated text banks sitting in what was zero padding, not code.

