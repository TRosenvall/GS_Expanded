<!-- Read out of Golden Sun: Risen Star (VanishMantle's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Fallen & Risen Star pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun: Risen Star (VanishMantle) vs clean TLA (EN): data and scene changes

Clean = out/tla-en/tla-en.gba, hack = the hack's ROM (both 16 MB). 268,950 bytes differ in 1,122 runs (gaps of 16 or fewer equal bytes merged); 137 runs are 64 bytes or longer. Read-only work; scripts and outputs in scratchpad agentI/ (runs_all.txt, runs64.txt, text_changes.tsv, text_dump.txt, overlays.txt, tables.txt, formations.txt, world.txt; ovl/ holds every decompressed overlay pair).

## Summary
1. NO scene overlay changed. All 22 overlays whose ROM bytes differ decompress to byte-identical images (only recompressed by the editor, 6 of them moved). One exception in form only: TaopoSwamp now decompresses to 32768 bytes; the first 13812 equal the clean overlay, the rest is a copy of the hack ROM's own bytes 0xf1f98-0xf69a3 (editor garbage, unreferenced).
2. No icon, no world map block, no graphics, map or sound changed: 0x1c0000-0x680000 and 0x682000-0xec3878 are identical; ItemIcons/PsynergyIcons tables and pictures identical; FieldPerspectiveDataA identical.
3. The five big "symbol" runs are relocated data in linker fill, not those symbols: IrisConeMesh = TaopoSwamp overlay stream; FieldPsynergyUnusedRows = AirsRockInside overlay stream; LuckyWheelsTitleLetterWidths = Kibombo overlay stream; WindowFixedTileBlocks = text bank 0 + stale text + IzumoRooms overlay stream + text bank 5; StatusScreenStatusIcons = stale text (old copies of banks 8, 0, 2, 6), listed free by the editor. "DjinnDefinitionTable" = text bank 1 in the fill after the table (the table itself is identical).
4. Text: 637 of 12,463 messages differ: item descriptions 189, ability names 144, ability descriptions 92, class names 84, item names 58, enemy names 57, Djinn names 8, Djinn descriptions 0, other 5, dialogue 0. Banks 0-12 were re-encoded (all 13 moved) and 10 bytes of bank 14 edited in place (message 3613); models and contexts identical, every length table stays in place.
5. Big tables (rows changed): items 329/461, abilities 378/734, enemies 260/380, classes 185/244, characters 8/8 (start level and starting items only).
6. Small tables changed: CharacterLevelExpTable (all 8 curves), SummonDefinitionTable (17 rows), AbilityBattleEffects (150), BattleSprites (49 rows), Formations (50), ItemRareItemCounters (40), ShopStockTable (4 rows), SceneEncounterRules (16), BattleEffectHandlers (1), ResourceDirectoryTable (7 entries).
7. Identical: DjinnDefinitionTable, EnemyElementPresetTable, ForgeRecipes, BattleUnitWeaponKinds, SceneItems (no chest changed), WorldMapEncounterRules, EncounterZones, ClassSeriesByElements, InnPricesPerGuest.
8. The game's "content" is done by re-pointing random-encounter rules: Anemos Inner Sanctum rooms and Gabomba Catacombs now roll boss formations (Wraith and Ex bosses, Shades, named trios) written over the formations of zones 19-21 and 95-101; Shrine of the Sea God rooms were moved off those zones. Other scenes that still use those zones (Treasure Isle Gale, Yampi Desert Cave, Islet Cave, two Shrine rooms) get the bosses too.
9. All 8 characters start at level 50; the EXP table is 1 at every level except level 50 -> 51 = 120001 (and Isaac's level 55 -> 56 = 0).
10. Code (small, listed for completeness): HP/PP cap 1999 -> 9999 (Salanewt's patch, credit string at 0xfffd80); class series +20 for Felix/Jenna/Sheba/Piers and five class items 443-447 (routine at 0xfb8000); starting Psynergy read from a list at 0xed269e; battle RNG reseeded from play time on load; one effect handler stub at 0x10d200; one constant 7 -> 4 in btAbilityApplyToTarget; btObjectMake's sprite switch turned into a table with the same values.

## 1. All changed runs of 64 bytes or more (137), by owner symbol
| symbol the map gives | runs | bytes | what it really is |
|---|---|---|---|
| TextMessageContexts (0x60c38-0x67448) | 16 | 24353 | TEXT: the old places of banks 0-12, now holding banks 3, 9, 10, 6, 11, 12, 4 and stale older payloads; length tables edited in place |
| TextMessageBanks 0xa9f54 | 1 | 98 | payload pointers of banks 0-12 |
| WindowFixedTileBlocks+4 = `*fill*` 0xaa3e0-0xad000 | 1 | 11294 | bank 0 (0xaa3e0-0xaaf27); stale text 0xaaf27-0xab82f (old bank 12 / bank 8 bytes, listed free); IzumoRooms overlay stream 0xab82f-0xac9a1; bank 5 (0xac9a1-0xacf77); stale 0xacf77-0xad000 |
| CharacterLevelExpTable 0xb12cc | 1 | 3163 | table edit (section 4) |
| ItemDefinitionTable | 38 | 4951 | record edits (329 rows) |
| AbilityDefinitions | 13 | 3395 | record edits (378 rows) |
| SummonDefinitionTable 0xc15a0 (runs into ClassDefinitionTable+7) | 1 | 92 | summon costs + class row 0 |
| ClassDefinitionTable | 26 | 6933 | record edits (185 rows) |
| DjinnDefinitionTable+0x506 = `*fill*` 0xc70b6-0xc7ffc | 1 | 3910 | 14-byte code stub at 0xc70b6 (unused copy); TEXT bank 1 0xc70c4-0xc7f83; stale 0xc7f83-0xc7fee; the live stub at 0xc7fee (called from mnSaveChooseAndLoadFile). Table itself identical |
| FieldPsynergyUnusedRows+0x291 = `*fill*` 0xf3ecc-0xf8000 | 1 | 16439 | AirsRockInside overlay stream (directory entry 1636), 0xf3ecc-0xf7f05 |
| StatusScreenStatusIcons+0xc = `*fill*` 0x105a5c-0x108000 | 1 | 9630 | stale TEXT: earlier copies of banks 8, 0, 2, 6 (matched piece by piece against the live payloads). The editor's free list has 0x18105a5c/9636. Nothing points here |
| AbilityBattleEffects | 2 | 215 | table edits |
| Formations | 6 | 792 | table edits |
| BattleSprites | 1 | 89 | table edits |
| IrisConeMesh+0x49 = `*fill*` 0x19a1a8-0x1a0000 | 1 | 23991 | TaopoSwamp overlay stream (entry 1656), 0x19a1a8-0x19ff61, 23993 bytes because it packs 32768 bytes (see section 3) |
| LuckyWheelsTitleLetterWidths+0xb = `*fill*` 0x1b48d0-0x1b8000 | 1 | 14106 | Kibombo overlay stream (entry 1648), 0x1b48d0-0x1b7fec |
| OverlayTitle, Clear, WorldMap, VenusLighthouseEntrance, VenusLighthouse, Daila, DailaRooms, ShrineOfTheSeaGod, DehkanPlateau, GabombaStatue, GabombaCatacombs, AquaRock, AquaRockInside, Prox, MarsLighthouseEntrance, TreasureIsle | 21 | - | the same overlay recompressed in place (section 3) |
| OverlayGabombaStatue run 0xefe467 runs on into OverlayGabombaStatueChamber | (1) | 20446 | GabombaStatue recompressed, then GabombaStatueChamber's stream moved down to 0xf021be |
| OverlayKibombo 0xefab36 | 1 | 5388 | Alhafra's overlay stream moved here (entry 1637), 0xefab30-0xefc042 |
| OverlayTaopoSwamp 0xf095d0 | 1 | 7754 | TEXT bank 8 (0xf095d0-0xf0a03e), then stale text (old bank 0), listed free |
| OverlayIzumoRooms 0xf121f4 | 1 | 4324 | TEXT banks 2 (0xf121f4-0xf12c11) and 7 (0xf12c11-0xf13243), then stale text |
| OverlayShopTest 0xfb8000, 0xfffd80 | 2 | 155 | free space past the game's end (clean: zeros from 0xf79648): class-item routine (68 bytes) and the ASCII string "The 9999 HP and PP patch was created by Salanewt in 2012, thank you for using my patch!" |

Evidence for the fills: tla-en.map symbols end before each run and the clean ROM is zero there; each stream is reached from ResourceDirectoryTable (0x680000) and decompresses to the named overlay; each text bank is reached from TextMessageBanks.

ResourceDirectoryTable changes: [0] 0x08000000 -> 0x08067448 = the editor's free-space list (53 (address, size) pairs sorted by size, ended ffffff7f; high byte 0x18 = space the editor freed, 0x08 = never used; it sits right after bank 4's new payload). [1636] AirsRockInside 0x08eec044 -> 0x080f3ecc; [1637] Alhafra 0x08ef0198 -> 0x08efab30; [1648] Kibombo 0x08efab30 -> 0x081b48d0; [1650] GabombaStatueChamber 0x08f022dc -> 0x08f021be; [1656] TaopoSwamp 0x08f095d0 -> 0x0819a1a8; [1661] IzumoRooms 0x08f121f4 -> 0x080ab82f. Old AirsRockInside (0xeec044, 22092 bytes) and old Alhafra bytes are left as they were.

Runs under 64 bytes that matter:
- EnemyDefinitions: 435 small runs, 6175 bytes (260 rows).
- CharacterDefinitionTable 8 runs; ItemRareItemCounters 11; ShopStockTable 4; SceneEncounterRules 3; BattleSprites 23; AbilityBattleEffects 31; Formations 20; BattleEffectHandlers 1; ResourceDirectoryTable 5.
- Code: mnSaveChooseAndLoadFile+0x5a (4), gmUnitCalculate+0x734 (4), gmMainRoutineStateInitDefaults+0x112 (41), gmClassDetermine+0x78 (53), btObjectMake+0x82 (35), btAbilityApplyToTarget+0x1e0e (1), 0x10d201 (8, in fill after InnPricesPerGuest), plus the 0xed269e list (inside DailaRooms' freed tail).

Code changes as pseudo-C (not the subject, but they touch data):
- gmUnitCalculate 0xadb2c: `movs r0,#218; lsls #3; adds #255` (1999) -> `movs r0,#156; lsls #6; adds #15` (9999): the HP cap. Only this one 4-byte site differs in the function, so the PP cap is UNCONFIRMED (the patch's name says HP and PP).
- gmClassDetermine 0xb01bc: clean `if (series==GUARD && character==JENNA) series=FLAME_USER; else if (series==WATER_SEER && character==PIERS) series=MARINER; if (item==444) series=16; else if (item==443) series=15; else if (item==445) series=17;` -> hack `if (character >= FELIX) series += 20;` then jump to 0x08fb8001: `if (item==443) series=15; else if (item==444) series=16; else if (item==445) series=17; else if (item==446) series=18; else if (item==447) series=19;` and back to 0x080b01f9 (the class search). So Isaac/Garet/Ivan/Mia use series 1-12 and Felix/Jenna/Sheba/Piers series 21-32; items 446 White Stone and 447 All Stone are new class items. ClassSeriesByElements is unchanged.
- gmMainRoutineStateInitDefaults 0xadf02: the fixed gmUnitLearnPsynergy calls became `for (ch=0; ch<8; ch++) while ((a = *list++) != 0xffff) gmUnitLearnPsynergy(ch, a);` with list = 0x08ed269e: Isaac Move, Retreat; Garet Move; Ivan Mind Read, Reveal; Mia none; Felix Retreat, Move; Jenna Move; Sheba Mind Read; Piers none (Piers loses Douse). Which clean calls beyond the first six were replaced was not read (UNCONFIRMED).
- mnSaveChooseAndLoadFile 0x437ce: `bl 0x080c7fee`; stub: `BattleRandomSeed = r2 (= MainRoutineStateWork.playTime, just stored to PlayTimeTicks); r1 = 0x200; return`. Loading a file reseeds the battle RNG from play time.
- btObjectMake 0x11a82e: the switch on the character became a table lookup {490, 495, 500, 504, 508, 513, 517, 521} = SPRITE_BATTLE_ISAAC..PIERS in character order: the same values as the clean switch; no behaviour change seen.
- btAbilityApplyToTarget 0x122262: `movs r3,#7` -> `movs r3,#4`. Meaning UNCONFIRMED.
- 0x10d200: `push {lr}; movs r1,#10; bl 0x0814ef44; pop {pc}`; BattleEffectHandlers[47] (0x197b5c) NULL -> 0x0810d201. Same stub as in Reloaded (there called effect 48).

## 2. Text
Layout as in clean: TextMessageModels 0x5f914, TextMessageContexts 0x60c30, 49 banks, TextMessageBanks 0xa9f54. Models and contexts identical. Decoder (agentE textdec.py) reproduces en.po for the clean ROM but 12 rendering quirks.

| bank | clean payload | hack payload | size clean -> hack |
|---|---|---|---|
| 0 | 0x060c38 | 0x0aa3e0 (fill after TextMessageBanks) | 2220 -> 2887 |
| 1 | 0x0615e4 | 0x0c70c4 (fill after DjinnDefinitionTable) | 2983 -> 3775 |
| 2 | 0x06228b | 0xf121f4 (IzumoRooms' old place) | 2340 -> 2589 |
| 3 | 0x062caf | 0x060c38 (bank 0's) | 1879 -> 1989 |
| 4 | 0x063506 | 0x066d6f (bank 12's) | 1733 -> 1753 |
| 5 | 0x063ccb | 0x0ac9a1 (same fill as bank 0) | 1399 -> 1494 |
| 6 | 0x064342 | 0x063506 (bank 4's) | 1202 -> 1487 |
| 7 | 0x0648f4 | 0xf12c11 (after bank 2) | 1409 -> 1586 |
| 8 | 0x064f75 | 0xf095d0 (TaopoSwamp's old place) | 2325 -> 2670 |
| 9 | 0x06598a | 0x0615e4 (bank 1's) | 2358 -> 2854 |
| 10 | 0x0663c0 | 0x062caf (bank 3's) | 1376 -> 1683 |
| 11 | 0x066a20 | 0x064342 (bank 6's) | 591 -> 1039 |
| 12 | 0x066d6f | 0x06598a (bank 9's) | 2284 -> 2355 |
Bank 14: 10 bytes re-encoded in place at 0x686df (message 3613, same length). Banks 13 and 15-48: payloads and length tables identical. No dialogue bank was touched.

637 messages differ. TSV: agentI/text_changes.tsv (message, msgctxt name if not just "message", group, index in group, old, new); plain dump in agentI/text_dump.txt.

| group | changed |
|---|---|
| item descriptions (146-606) | 189 |
| item names (607-1067) | 58 |
| enemy names (1068-1446) | 57 |
| ability names (1447-2180 without Djinn) | 144 |
| Djinn names (1747-1826) | 8 |
| ability descriptions (2181-2914 without Djinn) | 92 |
| Djinn descriptions (2481-2560) | 0 |
| class names (2915-3159) | 84 |
| other | 5 |
| dialogue (4500+) | 0 |

Other (5): 29 MsgSaving "Saving..." -> "Risen Star"; 32 MsgDoNotTurnThePower -> "Playing Version  1 . 0009"; 33 "off until process finishes." -> "- Vanish Mantle"; 3212 MsgActorCastsDjinni "... draws a {ability}!" -> "... casts {ability}!"; 3613 "PP are maxed out!" -> "PP is maxed out!".

Item names (item: old -> new): 7 Fire Brand -> Masamune; 12 ? -> Sun Crest; 13 ? -> Pyre Form; 14 ? -> Iris Band; 15 Machete -> Kunai; 26 Masamune -> Bizen Boat; 28 ? -> Forming Edge; 39 ? -> Cinder; 40 ? -> Aero Form; 41 ? -> Aqua Form; 42 ? -> Terra Form; 51 ? -> Ice Cap; 66-69 ? -> Risen Venus / Mars / Jupiter / Mercury; 82 Dragon Scales -> Dragon Skin; 87 ? -> Vanish Mantle; 114-117 ? -> Fallen Venus / Mars / Jupiter / Mercury; 123 Dragon Shield -> Basilisk Shield; 124 Earth Shield -> Dragon Scales; 134 Aura Gloves -> Eidolon Brace (with a line break in it); 170 Mythril Circlet -> Grand Circlet; 174-177 ? -> Genji Shield / Helmet / Armor / Gauntlet; 179 ? -> Bone Anchor; 187 Antidote -> Psy Shard; 188 Elixir -> Water of Life; 189 Water of Life -> Water of Aleph; 197 ? -> Psyphon Plume; 211 ? -> Burst Ring; 212 ? -> Mizu Ring; 218 ? -> Taika Ring; 219 ? -> Gravity Ring; 236 Sacred Feather -> Sacred Water; 249 ? -> Life Pinion; 253 ? -> Vortex Ring; 254 ? -> Tidal Ring; 255 ? -> Turtle Boots; 259 Turtle Boots -> Atlanta's Leaf; 260 ? -> Glaive Ring; 261 ? -> Phoenix Ring; 266 Unicorn Ring -> Ivy Ring; 272 Huge Sword -> Buster Sword; 392 Psychic Circlet -> Mythril Circlet; 405 Knight's Greave -> Knight's Greaves; 406 Silver Greave -> Silver Greaves; 442 ? -> Psynergy Bomb; 443 Mysterious Card -> Replica; 444 Trainer's Whip -> Aura Gem; 445 Tomegathericon -> Sol Monograph; 446 ? -> White Stone; 447 ? -> All Stone. (Several dropped their article_class code; see TSV.)

Item descriptions (189): mostly weapon lines given an effect, e.g. 1-4 "Long Sword" -> "Long Sword: Shatter Chance, 15/20/30/40"; 16-19 "Light Blade: Rending Edge Chance, ..."; 31 "Axe: Numbing Strike Chance, 15"; 7 "Unleashes Purgatory" -> "Unleashes Draw Out"; 12 "Long Sword: Unleashes Solar"; 13 "Formless: Unleashes Meteor"; 14 "Band: Said to bring forth Iris". Full list in the TSV.

Enemy names (row: old -> new): 4 Venus Djinni -> Demi Venus; 11 -> Ven Djinni; 12, 13 -> Venus Shade; 21 Mercury Djinni -> Demi Mercury; 22 -> Mer Djinni; 25, 26 -> Mercury Shade; 34 Mars Djinni -> Demi Mars; 36, 37 -> Ma Djinni; 40, 41 -> Mars Shade; 50 Jupiter Djinni -> Demi Jupiter; 52, 54 -> Jupiter Shade; 57 -> Raiden; 59 ? -> Rise; 60 Ruffian -> Brute; 61 Ruffian 2 -> Ruffian; 62 Ruffian 3 -> Raziel; 68 Crazy Gorilla -> Chestbeater Ex; 71 Sand Scorpion -> King Scorpion Ex; 74 Champa 2 -> Briggs Ex; 75 Champa 3 -> Sea Fighter Ex; 82 Pyrodra -> Aqua Hydra Ex; 88 Serpent 6 -> Serpent Ex; 89 Serpent 7 -> ?; 95 Poseidon 3 -> Poseidon Ex; 96 Moapa -> Moapa Ex; 99 Knight -> Knight Ex; 101 Knight 3 -> Zodiac; 108 ? -> Kyouzan; 181 Fire Bird -> Grand Phoenix; 182 Wonder Bird -> Royal Phoenix; 184 Cruel Dragon -> Isutodoragon; 188 Fire Dragon -> Avimander Ex; 283 Killer Ape -> Wraith Ape; 291 Salamander -> Luna; 294 Manticore -> Wraith Core; 297 Kobold -> Knight Goblin; 304 Wild Gryphon -> Teruko; 328 Toadonpa -> Toadonpa Ex; 329 Poison Toad -> Alice; 332 Hydros Statue -> Wraith Statue; 339 Tret -> Wraith Tret; 340 Kraken -> Wraith Kraken; 342 Storm Lizard -> Wraith Lizard; 344 Mystery Man -> Agatio Ex; 346 Saturos -> Wraith Saturos; 347 Mystery Woman -> Karst Ex; 348 Menardi -> Wraith Menardi; 349 Fusion Dragon -> Wraith Dragon; 350 Deadbeard -> Deadbeard Ex; 356 Mimic -> Replica; 358 Mimic -> Mimic Ex; 359 Mimic -> Mimic Ex Plus. NOTE: the hack reuses ordinary enemy rows (Salamander, Wild Gryphon, Poison Toad, Killer Ape, Manticore, Kobold, Pyrodra, Crazy Gorilla, Sand Scorpion, Ruffian...) for its bosses and then edits the formations that used them (section 4).

Ability names, new where clean had "?": 18 Earth Glaves, 19 Sand Blades, 20 Grand Saber, 21 Prism Light, 22 Heat Vein, 23 Psy Storm, 42 Rift, 43 Rending Shadow, 44 Dragon Arte, 81 Solar Ray, 82 Cure, 83 Cura, 84 Curaga, 85 Raise, 86 Regen, 130 Astral Line, 131 Pirate Brand, 132 Air Render, 158 Healing Zeal, 159 Cool Zeal, 208 Gather Burst, 209 Noburu Taika, 239 Protect, 240 Shell, 241 Esuna, 242 Detox, 243 Holy, 244 Burst Edge, 245 Shatter, 246 Numbing Strike, 247 Ruin, 248 Rending Edge, 249 Psyphon, 266 Psy Shard, 271 Water of Aleph, 272 Draw Out, 273 Psyphon Feather, 274 Sacred Water, 275 Psy Shard, 276 Ni Mizu Hebi, 277 Burning Brand, 278 Illusion Flame, 279 Seething Cloud, 280 Acid Flames, 281 Counter Flares, 282 Phoenix Soul, 283 Earth Glaive, 284 Haste, 285 Aqua Rift, 286 Void Vortex, 287 Spirit Surge, 288 Ember Wraith, 289 Terra Wraith, 290 Fulmination, 291 Living Water, 292 Ether Flames, 293 Legacy, 294 Zero Degree, 295 Singe, 296 Breeze Bite, 297 Solar, 387 Calamity, 395 Fissure, 405 Curse Pyre, 413 Mourning Blade, 414 Perish Blade, 415 Soul Void, 416 Jimen Ora, 417 Flame Brand, 418 Heizubasuto, 419 Focus Freeze, 447 Delta, 448 Void Lightning, 449 Hikariuzu, 519 Valkyrie, 532 Gravitation, 533 Supersonic Gale, 534 R - Cannon, 545-548 Stone / Aqua / Ember / Aero Strike, 562 Monadoburst, 563 Spiral Flare, 564 Indignation, 580-583 Eagle / Fox / Bear / Snake Drive, 598 Soul Grasp, 628 Life Tap, 637 Dragon Rage, 638 Surf, 639 Icarus, 652-655 Stone / Aqua / Ember / Aero Flow, 656-659 Stone / Aqua / Ember / Aero Void.
Renames: 114 Taint -> Poison; 115 Poison -> Venom; 117 Confuse -> Cutlass Fury; 118 Charm -> Cross Aura; 119 Paralyze -> Drive Aura; 128 Regenerate -> Aegis Aura; 129 Reflect -> Ward Aura; 155 Ma???? -> Gravity Well; 157 A?? -> Zeal; 203 Diamond Berg -> Diamondberg; 256 Antidote -> Frostbite Pinion; 257 Elixir -> Reverse; 267 Smoke Bomb -> Cleansing; 268 Sleep Bomb -> Mercury Rush; 420 Fire Breath -> Killing Strike; 421 Fire Breath -> Solar Flash; 423 Water Breath -> Ashe Flames; 424 Water Breath -> Phoenix Ashe; 426 Ice Breath -> Sacred Ashe; 427 Ice Breath -> Heat Field; 428 Ice Breath -> Alpha; 429 Dark Breath -> Doom; 431 Acid Breath -> Life Render; 433 Storm Breath -> Black Feathers; 435 Sonic Wave -> ?; 442 Wing Beat -> Beta; 443 Wing Flutter -> Gamma; 445 Evil Blessing -> Evil Breath; 494 Worms -> Cutlass; 506 Total Defense -> Prism Veil; 590 Flame Card -> Strike Aura; 591 Thunder Card -> Gait Aura; 592 Bramble Card -> Nature Aura; 593 Frost Card -> Aerate Aura; 594 Baffle Card -> Void Aura; 595 Sword Card -> Giga Impact; 596 Sleep Card -> Limit Aura; 597 Death Card -> Vanishaga; 635 Poison Flow -> Megabuster; 636 Fire Puppet -> Zero Saber; 682 Rising Dragon -> Raging Dragon; 723 Guard Aura -> Wall.
Djinn names (the two unused slots of each element): 318 Earth18 -> Ice Vortex; 319 Earth19 -> Dream Flare; 338 Water18 -> Heaven's Brand; 339 Water19 -> Grand Gale; 358 Fire18 -> Arcana; 359 Fire19 -> Magna; 378 Wind18 -> Fortuna; 379 Wind19 -> Divina. These are used as abilities (they have battle effects, section 4); DjinnDefinitionTable rows 18, 19 are still zero.
Ability descriptions (92): new lines for the new abilities (e.g. 19 "Throw Venus endowed shuriken", 20 "Summon amethyst swords from the sky.", 82-84 "White Magick that soothes injuries") and number edits (87 "Restore 50 HP to the whole party." -> "80"). Full list in the TSV.

Class names (class row: new name; all were "?" unless said): 15-19 Brawler, Gladiator, Baron, Lord, Slayer; 25-29 Wind Seer, Astrologist, Soothsayer, Prophetess, Spellbinder; 45-49 Swordsman, Defender, Cavalier, Guardian, Protector; 55-59 Swordsman, Defender, Cavalier, Luminier, Radiant; 63-65 Dragoon, Templar, Paladin; 75-79 Apprentice, Illusionist, Enchanter, Conjurer, War Adept; 85-89 Page, Illusionist, Enchanter, Conjurer, War Adept; 93-95 Ninja, Disciple, Master; 105-109 and 115-119 Seer, Diviner, Shaman, Druid, Oracle; 123-125 Medium, Conjurer, Dark Mage; 135-139 Pilgrim, Wanderer, Ascetic, Water Monk, Guru; 145-149 Pilgrim, Wanderer, Ascetic, Fire Monk, Guru; 154-159 Brute, Ruffian, Savage, Barbarian, Berserker, Chaos Lord; 166-168 Ranger, Bard, Warlock; 172-174 Samurai, Ronin, Hermit; 175-179 Elder, Scholar, Savant, Sage, Wizard; 188-189 White Mage, Pure Mage; 192-194 Priest, Universalist, Priest 2; 220 Pierrot -> Replicator; 230 Tamer -> Orabureika; 240 Dark Mage -> Summoner. The hack fills the unused second half of each ten-row class block: these are the classes of the +20 series (Felix's party) and of the two new class items.

## 3. Scene overlays
Method: ovl.py (tag 0 bit-stream LZ, tag 1 flag-byte LZ, BL filter undone); for every overlay below its output from the CLEAN ROM is byte-identical to out/tla-en/overlays/<name>.bin, so the decoder is proved. Hack streams were found through ResourceDirectoryTable. Table: agentI/overlays.txt; images in agentI/ovl/.

| overlay (dir entry) | clean offset, tag, packed size | hack offset, tag, packed size | unpacked | bytes differing |
|---|---|---|---|---|
| Title (1609) | 0xec3878, 0, 1165 | same, 0, 1160 | 1702 | 0 |
| Clear (1610) | 0xec3d08, 0, 7438 | same, 0, 7374 | 10058 | 0 |
| WorldMap (1611) | 0xec5a18, 0, 15854 | same, 0, 15538 | 27624 | 0 |
| VenusLighthouseEntrance (1613) | 0xecc5f8, 1, 6633 | same, 0, 6570 | 12368 | 0 |
| VenusLighthouse (1614) | 0xecdfe4, 0, 4533 | same, 0, 4444 | 9644 | 0 |
| Daila (1617) | 0xed11c4, 0, 2508 | same, 0, 2465 | 6416 | 0 |
| DailaRooms (1618) | 0xed1b90, 0, 2868 | same, 0, 2830 | 7396 | 0 |
| ShrineOfTheSeaGod (1620) | 0xed58fc, 0, 9405 | same, 0, 9229 | 18968 | 0 |
| DehkanPlateau (1621) | 0xed7dbc, 0, 11688 | same, 0, 11453 | 22136 | 0 |
| AirsRockInside (1636) | 0xeec044, 0, 16724 | **0xf3ecc**, 0, 16441 | 29660 | 0 |
| Alhafra (1637) | 0xef0198, 1, 5368 | **0xefab30**, 1, 5394 | 15336 | 0 |
| Kibombo (1648) | 0xefab30, 1, 14173 | **0x1b48d0**, 0, 14108 | 31044 | 0 |
| GabombaStatue (1649) | 0xefe290, 0, 16460 | same, 0, 16174 | 28616 | 0 |
| GabombaStatueChamber (1650) | 0xf022dc, 0, 4839 | **0xf021be**, 0, 4743 | 9532 | 0 |
| GabombaCatacombs (1651) | 0xf035c4, 0, 2663 | same, 0, 2614 | 6016 | 0 |
| TaopoSwamp (1656) | 0xf095d0, 0, 7916 | **0x19a1a8**, 0, 23993 | 13812 -> **32768** | 0 in the first 13812 |
| AquaRock (1659) | 0xf0cea8, 0, 8157 | same, 0, 8034 | 13390 | 0 |
| AquaRockInside (1660) | 0xf0ee88, 0, 13162 | same, 0, 12957 | 21356 | 0 |
| IzumoRooms (1661) | 0xf121f4, 1, 4449 | **0xab82f**, 1, 4466 | 13328 | 0 |
| Prox (1704) | 0xf5b8b8, 1, 11621 | same, 0, 11495 | 25252 | 0 |
| MarsLighthouseEntrance (1706) | 0xf5f390, 0, 15366 | same, 0, 15096 | 26744 | 0 |
| TreasureIsle (1711) | 0xf6fa04, 0, 3456 | same, 0, 3397 | 6824 | 0 |

So no chest, Djinni, boss formation, script constant, code or text number changed in any scene (cmp on every pair in agentI/ovl/). The scan found two overlays not in the brief's list: AirsRockInside and Alhafra (their old ROM bytes are untouched, so no "Overlay" symbol showed them; only the directory moved). OverlayKibombo's, OverlayTaopoSwamp's and OverlayIzumoRooms' old places now hold Alhafra, text bank 8, and text banks 2 + 7.

TaopoSwamp: the stream at 0x19a1a8 unpacks to 32768 bytes. 0-13811 = the clean overlay exactly. 13812-32767 = the hack ROM's bytes 0xf1f98-0xf69a3 exactly (the tail of the tables before ActorIdleScript, FieldDefaultPlacements, SceneItems, ScreenTransitionShapes ... and the first bytes of the moved AirsRockInside stream): the editor packed a full 32 KB buffer whose rest held ROM bytes. Nothing in the unchanged overlay points past its own end, so it has no effect on the scene; it does mean 19 KB more is written to RAM after 0x0200b5f4 when the scene loads (whether that area is otherwise in use at that moment was not checked: UNCONFIRMED). For a port: ignore it.

OverlayShopTest: its 2714 bytes are unchanged. Past the game's end (0xf79648+, zeros in clean): 0xfb8000-0xfb8043 the class-item routine (section 1) and 0xfffd80-0xfffdd6 the patch credit string. Nothing else: no icons, no tables.

The 0xed269e list (Psynergy learnt at a new game) lies in the 38 bytes freed at the end of DailaRooms' shorter stream, before KandoreanTemple (0xed26c4, unchanged).

## 4. Small tables (full lists in agentI/tables.txt and formations.txt)

Identical in both ROMs: DjinnDefinitionTable, EnemyElementPresetTable, ElementPowerResistCurve, ForgeRecipes, BattleUnitWeaponKinds, SceneItems, WorldMapEncounterRules, WorldMapShipEncounterRules area, EncounterZones, ClassSeriesByElements, InnPricesPerGuest, ItemIcons and PsynergyIcons (tables and pictures, not moved, not grown), FieldPerspectiveDataA (no world map cell changed).

### CharacterDefinitionTable (0xc0f4c, 180-byte rows): growth curves and element bonuses identical
- startingLevel: Isaac, Garet, Ivan, Mia 28 -> 50; Felix, Jenna, Sheba 5 -> 50; Piers 18 -> 50.
- starting items: Isaac Great Sword(4) -> Sun Crest(12), Knight's Shield(121) -> Basilisk Shield(123), + Glaive Ring(260), Fallen Venus(114). Garet Great Axe(33) -> Cinder(39), Knight's Shield -> Dragon Scales(124), + Dragon's Eye(230), Phoenix Ring(261), Fallen Mars(115). Ivan Master Rapier(19) -> Forming Edge(28), + Atlanta's Leaf(259), Vortex Ring(253), Fallen Jupiter(116). Mia War Mace(46) -> Ice Cap(51), + Tidal Ring(254), Fallen Mercury(117). Jenna + Psy Crystal(186). Felix, Sheba, Piers unchanged (Piers' 187/188 are only renamed).

### CharacterLevelExpTable (0xb12c8, 8 x 99 u32, cumulative EXP to reach level index+1)
Every character: entry 0 = 0 (as clean), entries 1-98 = 1, except entry 50 (level 50 -> 51) = 120001; Isaac also has entry 55 = 0. 784 of 792 entries changed. With the level-50 start this reads as "one more level-up at 120001 EXP, after which every later threshold (1) is already met"; how the level-up loop treats that was not traced (UNCONFIRMED).

### SummonDefinitionTable (0xc150c, 8-byte rows): Djinn needed (Venus/Mercury/Mars/Jupiter)
Cybele 3 -> 4 Venus; Neptune 3 -> 4 Mercury; Tiamat 3 -> 4 Mars; Procne 3 -> 4 Jupiter; Judgment / Boreas / Meteor / Thor 4 -> 7; Flora 1V+2J -> 2V+2J; Moloch 2Me+1J -> 2Me+2J; Haures 3V+2Ma -> 4V+4Ma; Eclipse 2Me+3J -> 4Me+4J; Daedalus 3V+4Ma -> 5V+5Ma; Azul 3V+4Me -> 5V+5Me; Catastrophe 3Ma+5J -> 5Ma+5J; Charon 8V+2J -> 6V+6J; Iris 4Me+9Ma -> 6/6/6/6. (17 rows; the 2-Djinn tier and Zagan, Megaera, Ulysses unchanged.) The same run sets ClassDefinitionTable row 0's first bytes (class table, not dumped).

### ShopStockTable (0x10c3f4, 32 rows x 33 s16)
- row 2 (type 2 armor): artifacts + 447 All Stone, 446 White Stone.
- rows 3 and 6 (type 0 item shops): + 236 Sacred Water (was Sacred Feather), 188 Water of Life (was Elixir).
- row 31 (type 3): items Herb, Nut, Vial, Mist Potion, Antidote, Elixir, Sacred Feather -> 429 Tear Stone, 430 Star Dust, 431 Sylph Feather, 432 Dragon Skin, 433 Salamander Tail, 434 Golem Core, 435 Mythril Silver, 436 Dark Matter, 437 Orihalcon, 191 Power Bread, 192 Cookie, 193 Apple, 194 Hard Nut, 195 Mint; artifacts unchanged. Which scene uses row 31 was not looked up (UNCONFIRMED).

### ItemRareItemCounters (0xb1f40, u16 per item)
- cleared (now unlimited stock): 191-195 Power Bread, Cookie, Apple, Hard Nut, Mint (78-82 -> 0); 429-437 the nine forge materials (239-247 -> 0).
- new counters: 447 -> 260, 446 -> 261, 211 -> 262, 212 -> 263, 218 -> 264, 219 -> 265, 253 -> 266, 254 -> 267, 260 -> 268, 261 -> 269, 230 Dragon's Eye -> 270, 114-117 -> 271-274, 12 -> 275, 39 -> 276, 28 -> 277, 51 -> 278, 87 -> 279, 14 -> 280, 13 -> 281, 40-42 -> 282-284, 442 -> 285. (40 entries.) Clean counters stop at 247, so 260-285 are new slots: whether the save's rare-stock bit array is long enough is UNCONFIRMED.

### AbilityBattleEffects (0x128c50, u32 per ability): 150 entries changed
All the newly named abilities got an animation (was 0), and renamed ones a new one. Examples (effect id, variant = value >> 12): 18 Earth Glaves 0 -> 0x1140 (320, 1); 82/83/84 Cure/Cura/Curaga -> 0x16 / 0x1016 / 0x2016 (22); 85 Raise -> 0xd1; 33 Douse 0x9 -> 0x401d2; 115 Venom 0x20 -> 0x2020; 117 Cutlass Fury 0x1021 -> 0x1aa; 256 Frostbite Pinion 0x18 -> 0x4092; 318 Ice Vortex 0 -> 0x801d6; 339 Grand Gale 0 -> 0x42014; 420 Killing Strike 0x80190 -> 0x213d; 429 Doom 0x80193 -> 0x28. Full list in tables.txt.

### BattleSprites (0x130d0c, 8-byte rows, row = enemy row + 8): 49 rows changed
Palette and/or animation only. Animation changes: Venus Shades (rows 12, 13) 600 -> 490 / 508 (Isaac's and Felix's battle sprites); Mercury Shades (25, 26) 603 -> 504 / 521 (Mia, Piers); Mars Shades (40, 41) 602 -> 495 / 513 (Garet, Jenna); Jupiter Shades (52, 54) 601 -> 500 / 517 (Ivan, Sheba); 57 Raiden 601 -> 575 pal 1; 59 Rise 0 -> 508 pal 3; 62 Raziel 570 -> 634 pal 3; 74 Briggs Ex 574 -> 564; 89 561 -> 569 pal 2; 101 Zodiac 577 -> 633 pal 1; 108 Kyouzan 0 -> 564 pal 3; 184 Isutodoragon 526 -> 533 pal 0; 188 Avimander Ex 530 -> 569 pal 2; 291 Luna 620 -> 634 pal 1; 304 Teruko 592 -> 504 pal 4; 329 Alice 628 -> 513 pal 2; 344 Agatio Ex 633 -> 575 pal 3; 347 Karst Ex 634 -> 568 pal 2; 350 Deadbeard Ex 0 -> 547 pal 2; 356, 358, 359 Replica / Mimic Ex / Mimic Ex Plus 627 -> 538 pal 1 / 5 / 3. Palette only: 60, 68, 71, 82, 83-86, 88, 95, 182, 213, 283, 294, 328, 332, 339, 340, 342, 343, 346, 348, 349. No sprite or palette DATA was added, so these reuse existing sprites/palettes.

### Formations (0x12ce7c, 24-byte rows): 50 rows changed (49 members, 36 counts, 14 layout). Full list: agentI/formations.txt
Two kinds:
(a) fix-ups because an enemy row was taken for a boss: 51 Ruffian(60) x3 -> Ruffian 2 (61) x3; 69-71, 117, 120 Moapa(96)/Knight(99) -> rows 97/100 (the real Moapa fight now uses the next rows; 96 and 99 are "Ex"); 374, 376, 524 Salamander(291) -> Earth Lizard(292); 568 Wild Gryphon(304) -> Gryphon(303).
(b) random-encounter formations overwritten with bosses:
- 261 Wild Wolf x1-2 -> Wraith Tret; 262 -> Wraith Saturos + Wraith Menardi (layout 1); 263 -> Wraith Ape; 264 -> Wraith Statue; 265 -> Wraith Core; 266 -> Wraith Kraken; 267 -> Wraith Lizard; 268 -> Wraith Dragon.
- 591 -> Isutodoragon; 592 -> Toadonpa Ex; 593 -> Tempest Lizard; 594 -> Deadbeard Ex; 595 -> Demi Venus + Demi Mercury; 596 -> Demi Mars + Demi Jupiter; 597 -> Bandit + Thief x2 (layout 2); 598 -> Briggs Ex + Sea Fighter Ex (layout 2).
- 601/602 -> Venus Shade (12 / 13) + Demi Venus x2; 603/604 Mercury Shade + Demi Mercury x2; 605/606 Mars Shade + Demi Mars x2; 607/608 Jupiter Shade + Demi Jupiter x2 (all layout 2).
- 611 -> Zodiac + Kyouzan; 612 -> Raziel + Raiden + Rise (layout 2); 613 -> Alice + Luna + Teruko; 614 Royal Phoenix x1-2 -> x2; 615-618 -> the two Shades of each element together.
- 621 -> Chestbeater Ex x3; 622 -> King Scorpion Ex; 623 -> Avimander Ex (layout 2); 624 -> Aqua Hydra Ex; 625 -> Serpent Ex; 626 -> Poseidon Ex; 627 -> Moapa Ex + Knight Ex x2 (layout 2); 628 -> Agatio Ex + Karst Ex.
EncounterZones (unchanged) maps them: 261-268 = zones 19, 20, 21; 591-598 = zone 95; 601-608 = zones 96, 97; 611-618 = zones 98, 99; 621-628 = zones 100, 101.

### SceneEncounterRules (0xee6d4, 8-byte rows: scene, entrance, flag, ground zone, second zone): 16 rows
- rules 10-16, Shrine of the Sea God (scenes 25 Crossroads x4, 26 Footprints, 27 Breath, 29 BrokenBridges): zone 19 or 20 -> 18 (taken off the boss zones).
- rules 83-87, Gabomba Catacombs (scenes 126 Teleporters, 127 Mud, 128 HiddenWall, 129 Tomegathericon, 130 Stream): zone 49 / 50 -> 19 (the Wraith bosses).
- rule 215, scene 305 AnemosInnerSanctumBoulder: zone 100 -> 95. Rule 216, scene 306 AnemosInnerSanctumCrackedFloor entrance 1: 100 -> 97; rule 217, same scene entrance 2: 100 -> 98; rule 218, same scene otherwise: 101 -> 19.
Not changed but affected, because their zones' formations were overwritten: rule 17 ShrineOfTheSeaGodIsland (second zone 20), 18 ShrineOfTheSeaGodLadders (21), 199-204 Yampi Desert Cave (96, 97), 208 TreasureIsleGale (95), 213 IsletCaveCorridors (98/99), 214 AnemosInnerSanctumElevator (100), 219 AnemosInnerSanctumMimicStones (101). Whether that is intended is UNCONFIRMED. Zone rates/levels are unchanged (19: rate 50; 95, 97: 45; 98: 15; 100/101: 35).

### Others
- BattleEffectHandlers[47] NULL -> 0x0810d201 (stub above).
- ResourceDirectoryTable: 7 entries (section 1).
- Icons: none changed, none added; both pointer tables in place with 371 and 260 entries.
- World map blocks: none changed.

## Not done / limits
- Item, ability, enemy, class rows were only counted, as asked. Changed rows: items 1-25, 27-28, 31-51, 55-69, 75-85, 87, 89-98, 103-124, 127-134, 136-142, 145-152, 156-164, 166-171, 174-177, 179-183, 187-189, 191-195, 197, 211-212, 217-219, 226-227, 230, 236, 249-261, 266, 268, 272-283, 285-293, 295-303, 305-311, 313-324, 326, 328-336, 338-345, 347-351, 353-359, 361-365, 368-372, 374-380, 382-388, 390-396, 398-401, 403-415, 429-437, 442-447. Enemies: 260 rows between 4 and 378. Classes: 0-5, 10-34, 40-65, 70-73, 75-83, 85-95, 100-103, 105-113, 115-121, 123-125, 130-143, 145-152, 154-168, 170, 172-185, 188-194, 200-204, 210-214, 220-223, 230-233, 240-243. Abilities (378): 3-89, 114-115, 117-119, 123-124, 128-132, 155, 157-161, 164-169, 171-177, 179-190, 192-198, 200-203, 208-209, 239-251, 256-257, 259, 266-268, 271-297, 302, 305, 312-313, 318-319, 326, 330, 333, 338-339, 344-345, 348, 352, 358-359, 364, 366, 369-371, 378-401, 404-431, 433-435, 439, 441-449, 452, 462, 467, 472, 477, 480-481, 494, 506, 514-517, 519, 532-534, 545-548, 558, 562-564, 568, 573, 580-583, 590-598, 601, 628, 632-646, 648-649, 651-659, 663-666, 669, 672-676, 679-688, 692, 708, 713, 715, 717-719, 721, 723-724, 726-727, 731-732.
- UNCONFIRMED items are marked in place: PP cap, the 7 -> 4 constant, level-up behaviour with the new EXP table, rare-item counter slots 260-285, shop row 31's scene, RAM effect of TaopoSwamp's 32 KB image, which clean gmUnitLearnPsynergy calls were dropped.
