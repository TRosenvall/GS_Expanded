<!-- Read out of Golden Sun Reloaded (Caledor's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Reloaded pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun Reloaded: the stat calculation (gmUnitCalculate, 0x08077428 to 0x08077c10)

In the function r7 is the unit and r6 the stats being worked out.

1. **A new stat.** The byte at offset 70 of UNIT (`UNIT.unused[0]`, between `ppRegen` and `element`;
   no code of the clean ROM uses it) is set to 0 at the start, for every unit (hook at 0x080775fc).
2. **Equipment effect 24.** The switch's jump table was moved to ROM 0x7ffe00; 26 of its 27 entries
   are as before. Kind 24, `EQUIP_EFFECT_ADD_COUNTERSTRIKE_RATE`, now does
   `unit->unused[0] += stats->amount` in place of `unit->equipBonus[1] += ...`. Seven items carry
   kind 24 in the hack (50, 62, 83, 98, 162, 163, 268; amounts 8 or 10), none in the clean ROM.
   Kind 23 is unchanged. The byte's one reader is `gmBattleRollEffectSuccess`
   (tbs-battle-rules.md): it is added, as percentage points, to the chance of the statuses its
   wearer casts.
3. **Stages.** Defense: `defense * (defenseStage * 3 + 16) / 16` (was `(stage + 8) / 8`).
   Resistance: `+ resistanceStage * 15` (was 20). Attack and Agility are unchanged.
4. **Class multipliers** are divided by 20 (were 10), all six.
5. **Element caps**: the five 200s of the element loop are 255.
6. Nothing else in the function differs.

UNCONFIRMED: that no other code reads or writes the byte at offset 70 by some route the search for
`#70` and 0x46 did not catch.

`gmUnitLevelUp` (0x0807905c): each of the six gains is
`level * span / parts - (level - 1) * span / parts`, where `span` is the growth between the band's
two points, `level` the new level, and `parts` 20, or 19 below level 20; the random part is gone.
