<!-- Read out of Golden Sun: The Lost Age Reloaded (Caledor's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Reloaded pack's Book 2 half is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun: The Lost Age Reloaded vs clean TLA (EN): data changes

Clean = out/tla-en/tla-en.gba, hack = "GS - TLA - Reloaded.gba" (both 16 MB). 178,419 bytes differ in 1,328 runs
(gaps of 16 or fewer equal bytes merged); 172 runs are 64 bytes or longer. Everything here was read out with scripts in
agentE/ (runs via agentC/map.py, banks.py, textdec.py, textdiff.py, ovl.py, ovldiff.py, world.py, icons.py, tables.py).
ROMs were only read (python3 -I, xxd, objdump -D). Files: runs_all.txt (every run with owning symbol), runs64.txt,
text_changes.tsv, icons.txt (pixel grids), world.txt (every changed world-map cell), tables.txt (all table rows),
formations.txt (all 257 changed formations).

## Summary
1. Most changed bytes are TEXT. 633 of 12,463 messages differ. The Huffman models and TextMessageContexts are
   untouched; 24 of 49 bank payloads were re-encoded, 16 of them moved (into older banks' places or into linker
   fill after DjinnDefinitionTable, StatusScreenStatusIcons, TitlePaletteFadeChannelCurveContrast,
   LuckyWheelsTitleLetterWidths); length tables edited in place; TextMessageBanks repointed.
2. Text counts: class names 208, item descriptions 151, ability names 87, item names 66, ability descriptions 48
   (+9 Djinn descriptions), dialogue 36 (mostly Hamma -> Hama, Cloud Brand -> Murakumo, typo fixes), enemy names 25,
   Djinn names 0, other 3 (item-detail labels).
3. Overlays: all four changed overlays decompress cleanly. KandoreanTemple and YampiDesert are BYTE-IDENTICAL after
   decompression (only recompressed). WorldMap differs in 4 bytes and GabombaCatacombs in 3: the Djinn Chill
   (world map, south of Naribwe) and Mud (Gabomba Catacombs) are swapped. OverlayShopTest itself is unchanged;
   the "changes in it" are in the zero space after the game's last byte (0xf79648+).
4. End-of-ROM additions (0xfa0000-0xffffeb): 23 new icon pictures (0xfa0000-0xfa0730, 0xfa4000-0xfa40e6), a per-ability
   byte table at 0xfb0000 (code support), a 27-entry jump table at 0xfb8b00 (gmUnitCalculate), the PsynergyIcons
   pointer table moved and grown from 260 to 269 entries at 0xfff800, and two effect success-rate byte tables at
   0xffff30 / 0xffff90.
5. Icons: item icons 80, 98, 152, 175, 366-369 repointed to new pictures; 214, 220, 233 redrawn in place. Psynergy
   icons 94, 112-115, 126-128, 170, 171 repointed; 110, 111, 179, 242 redrawn in place; 260-268 new. The old
   PsynergyIcons table (0x54a14, 1040 bytes) is zeroed; mnIconBuildAbilityIconTiles' literal points to 0x08fff800 and
   mnIconCountPsynergyIcons now returns 0xffff.
6. FieldPerspectiveDataA is the WORLD MAP block grid (map/world/blocks.blocks). 85 cells in two blocks had only their
   top byte (encounter region + landing/beach flags) changed: 49 cells at grid x390-398,y134-140 region 5 (or 7) -> 4,
   36 cells at x311-319,y275-279 region 0/11 -> 1.
7. Tables: Djinn stats 72 of 72 real rows changed; element presets 46 of 48; shop stock 30 of 32 rows; 257 of 660
   formations (all in 251-628); EXP curve of character 7 (Piers) wholly changed + one entry of character 5;
   3 summon costs; 91 AbilityBattleEffects; 7 BattleSprites rows; 33 BattleUnitWeaponKinds entries; 22 SceneItems
   contents; 7 rare-item counters; 1 forge recipe; 1 scene + 2 world encounter rules; 3 BattleEffectHandlers;
   1 sprite scale; 1 animation pointer; ResourceDirectoryTable[0] = editor free-list pointer.
8. Side effect to know: text bank 1 was written at 0xc6f68, 8 bytes BEFORE the end of DjinnDefinitionTable, so the last
   8 bytes of Djinn row 79 (unused Jupiter #19) now hold text.

## 1. All changed runs of 64 bytes or more (172), by owner
- mnBattleDjinnMenuShowChangePreview: 1 runs: 0x465ec(73)
- ItemIconsEnd: 1 runs: 0x5280c(64)
- PsynergyIcons: 1 runs: 0x54a14(1040)
- PsynergyIconsEnd: 2 runs: 0x568e3(123), 0x58b40(64)
- text bank payload / length table (in place or reused older bank place): 24 runs: 0x60c38(2213), 0x615c9(3042), 0x62242(2463), 0x62c1a(121), 0x62ca6(1862), 0x63457(111), 0x634f1(1742), 0x63ccb(1303), 0x6433a(1207), 0x648f4(1390), 0x64f75(2325), 0x65960(2409), 0x663c0(1281), 0x66a15(359), 0x66cd7(2523), 0x698a9(968), 0x6bb64(4670), 0x700ff(3495), 0x8d893(4049), 0x93166(3144), 0x9ee29(4157), 0xa0012(9696), 0xa4f9c(6656), 0xa6cba(7040)
- TextMessageBanks payload pointers repointed: 1 runs: 0xa9f54(99)
- gmUnitCalculate: 2 runs: 0xad594(108), 0xad768(81)
- gmBattleGetEffectBaseSuccessRate: 1 runs: 0xb0516(402)
- CharacterLevelExpTable: 1 runs: 0xb1da0(390)
- ItemDefinitionTable: 24 runs: 0xb2b78(90), 0xb2be8(98), 0xb2d88(114), 0xb2e0c(118), 0xb3194(73), 0xb33c2(104), 0xb3678(122), 0xb3a14(70), 0xb3b74(90), 0xb3f28(119), 0xb506c(129), 0xb57d0(202), 0xb58ac(78), 0xb5930(514), 0xb5bf0(246), 0xb5f08(266), 0xb6029(189), 0xb6170(202), 0xb6328(178), 0xb6404(99), 0xb65a8(90), 0xb66e0(86), 0xb67f8(70), 0xb69c8(222)
- AbilityDefinitions: 23 runs: 0xb7c41(458), 0xb7e39(349), 0xb7fae(158), 0xb8082(256), 0xb81ac(102), 0xb8374(1014), 0xb887e(97), 0xb8a3f(68), 0xb8c43(68), 0xb8d55(118), 0xb8dee(74), 0xb8e4e(73), 0xb8eae(98), 0xb8f6e(210), 0xb9052(245), 0xb9166(433), 0xb9442(349), 0xb95d1(370), 0xb9768(178), 0xb982b(560), 0xb9ae0(71), 0xb9b6e(97), 0xb9c16(301)
- CharacterDefinitionTable: 8 runs: 0xc0f9c(79), 0xc1050(79), 0xc1104(79), 0xc11b8(79), 0xc126c(87), 0xc1320(85), 0xc13d4(83), 0xc1488(87)
- ClassDefinitionTable: 27 runs: 0xc1716(65), 0xc176a(65), 0xc17be(93), 0xc183c(67), 0xc1890(315), 0xc19e0(1315), 0xc1f68(1755), 0xc2658(676), 0xc29a0(467), 0xc2b90(795), 0xc2ebc(67), 0xc2f10(1771), 0xc3618(676), 0xc3950(776), 0xc3cfc(760), 0xc4048(756), 0xc43e0(676), 0xc472b(757), 0xc4a74(756), 0xc4dbc(756), 0xc5104(1512), 0xc5784(520), 0xc5a30(579), 0xc5e24(327), 0xc61a8(67), 0xc61fc(190), 0xc64b4(397)
- EnemyElementPresetTable: 3 runs: 0xc66b9(400), 0xc6872(489), 0xc6a6c(151)
- DjinnDefinitionTable: 4 runs: 0xc6bb4(210), 0xc6ca4(209), 0xc6d94(209), 0xc6e84(210)
- TEXT moved into fill after DjinnDefinitionTable (banks 1, 11) + leftovers: 1 runs: 0xc6f68(4196)
- mnAbilityApplyToTargets: 1 runs: 0x100c0e(112)
- TEXT moved into fill after StatusScreenStatusIcons (bank 46) + leftovers: 1 runs: 0x105a5c(9357)
- btAbilityApplyToTarget: 2 runs: 0x120fb4(338), 0x121cac(136)
- Formations: 27 runs: 0x12e8d6(82), 0x12e9c4(141), 0x12ee7e(175), 0x12f153(74), 0x12f347(150), 0x12f440(141), 0x12f504(180), 0x12f66c(69), 0x12f72c(113), 0x12f7d4(76), 0x12f8f4(75), 0x12f9f8(68), 0x12faa4(147), 0x12fbd3(126), 0x12fc84(117), 0x12fd7e(159), 0x12fed3(73), 0x130044(189), 0x130134(184), 0x130224(189), 0x130314(99), 0x13038c(65), 0x130404(185), 0x1304f4(185), 0x1306de(175), 0x1307ce(127), 0x1308be(175)
- TEXT moved into fill after TitlePaletteFadeChannelCurveContrast (banks 34, 12) + leftovers: 1 runs: 0x1a883c(14274)
- TEXT moved into fill after LuckyWheelsTitleLetterWidths (banks 38, 2) + leftovers: 1 runs: 0x1b48d0(14072)
- FieldPerspectiveDataA: 2 runs: 0x8f8bf6(147), 0x90c70d(585)
- OverlayWorldMap: 1 runs: 0xec5aa9(15701)
- OverlayKandoreanTemple: 1 runs: 0xed26c4(12687)
- OverlayYampiDesert: 1 runs: 0xee51ed(12190)
- OverlayGabombaCatacombs: 1 runs: 0xf0362d(2543)
- OverlayShopTest: 9 runs: 0xfa0006(187), 0xfa00d2(305), 0xfa0214(1150), 0xfa06a2(143), 0xfa4002(142), 0xfa40a2(68), 0xfb8b00(108), 0xfff800(1076), 0xffff30(188)

What each is (evidence in the sections named):
| run(s) | clean ROM | hack |
|---|---|---|
| 0x060c38-0x0a8839 (24 runs) | text bank payloads and 256-byte length tables | TEXT: re-encoded payloads, some in other banks' old places; length tables edited (section 2) |
| 0x0a9f54 (99) + 3 small | TextMessageBanks | payload pointers of the 16 moved banks |
| 0x0c6f68 (4196) | last 8 bytes of DjinnDefinitionTable row 79, then `*fill*` 0xc6f70 (4240 zeros) | TEXT banks 1 (0xc6f68-0xc7bc0) and 11 (0xc7bc0-0xc7f7a); 0xc7f7a-0xc7fcc leftover bytes the editor lists as free |
| 0x105a5c (9357) | `*fill*` 0x105a5a (9638 zeros) after StatusScreenStatusIcons | TEXT bank 46 (0x105a5c-0x107d1b); 0x107d1b-0x107ee9 stale text (same bytes as bank 5's payload) |
| 0x1a883c (14274) | `*fill*` 0x1a883a (14278) after TitlePaletteFadeChannelCurveContrast | TEXT banks 34 (0x1a883c-0x1ab3b0) and 12 (0x1ab3b0-0x1abced); 0x1abced-0x1abffe leftover, listed free (content UNCONFIRMED, looks like old text) |
| 0x1b48d0 (14072) | `*fill*` 0x1b48ce (14130) after LuckyWheelsTitleLetterWidths | TEXT banks 38 (0x1b48d0-0x1b68fe) and 2 (0x1b68fe-0x1b725e); 0x1b725e-0x1b7fc8 leftover, listed free (UNCONFIRMED) |
| 0x05280c (64) | item icon picture data (after ItemIconsEnd) | item icon 233 redrawn in place (also 214 at 0x52304, 220 at 0x524a8: runs under 64) |
| 0x054a14 (1040) | PsynergyIcons pointer table (260 entries) | zeroed; table now at 0xfff800 |
| 0x0568e3 (123), 0x058b40 (64) | psynergy icon picture data | icons 110+111 and 242 redrawn in place (179 at 0x57a86 under 64) |
| 0x0b1da0 (390) | CharacterLevelExpTable entries 694-791 | character 7's EXP curve (section 4) |
| ItemDefinitionTable, AbilityDefinitions, EnemyDefinitions, CharacterDefinitionTable, ClassDefinitionTable | big tables | record edits (not dumped, as asked). Note the run at 0xc15e2 crosses from SummonDefinitionTable into ClassDefinitionTable row 0 (bytes 0x0a x6 -> 0x14 x6) |
| EnemyElementPresetTable (3), DjinnDefinitionTable (4), Formations (27) | tables | record edits (section 4) |
| 0x8f8bf6 (147), 0x90c70d (585) | FieldPerspectiveDataA | world-map blocks 280 and 563 recompressed, same sizes (section 4) |
| 0xec5aa9, 0xed26c4, 0xee51ed, 0xf0362d | OverlayWorldMap / KandoreanTemple / YampiDesert / GabombaCatacombs | recompressed streams (section 3) |
| 0xfa0006-0xfa0730 (4 runs), 0xfa4002, 0xfa40a2 | zeros past the end of the game (clean ROM is all 0 from 0xf79648) | 23 new icon pictures (section 4, icons) |
| 0xfb8b00 (108) | zeros | 27 Thumb code pointers 0x080ad597..0x080ad6b5 (all inside gmUnitCalculate); literal at 0x0ad8a8 points here: relocated/extended switch table. Code support. |
| 0xfff800 (1076) | zeros | PsynergyIcons pointer table, 269 entries; literal at 0x03da74 (mnIconBuildAbilityIconTiles) = 0x08fff800 |
| 0xffff30 (188) | zeros | two byte tables (94 + 92), literals at 0x0b0530 / 0x0b0534 in the rewritten gmBattleGetEffectBaseSuccessRate |
| code: mnBattleDjinnMenuShowChangePreview 0x465ec; gmUnitCalculate 0xad594, 0xad768; gmBattleGetEffectBaseSuccessRate 0xb0516 (402); mnAbilityApplyToTargets 0x100c0e; btAbilityApplyToTarget 0x120fb4 (338), 0x121cac | functions | code |

Smaller things outside the 64-byte list that are DATA or data-like:
- 0xfb0000 region (runs 0xfb017c, 0xfb02a1, 0xfb02d4): a byte table read as `ldrb r2,[fp + 0x08fb0000]` at 0x120fb6
  (literal at 0x120fc0) in btAbilityApplyToTarget; index looks like the ability id; when the byte is 0 an extra
  formula runs. Non-zero entries: 380 Venus=2, 381 Ramses=4, 382 Cybele=6, 383 Judgment=8, 384 Zagan=4, 385 Haures=11,
  386 Charon=19, 388 Mercury=2, 389 Nereid=4, 390 Neptune=6, 391 Boreas=8, 392 Moloch=6, 394 Azul=17, 396 Mars=2,
  397 Kirin=4, 398 Tiamat=6, 399 Meteor=8, 400 Megaera=4, 401 Ulysses=8, 402 Daedalus=6, 403 Daedalus=10, 404 Iris=25,
  406 Jupiter=2, 407 Atalanta=4, 408 Procne=6, 409 Thor=8, 410 Flora=6, 411 Eclipse=11, 412 Catastrophe=17,
  673 Star Mine=6, 683 Meteor Blow=10, 724 Cruel Ruin=20. Meaning (a per-summon percentage?) UNCONFIRMED.
- Success-rate tables (same scheme as the first game's hack: `cmp r7(=[r6+0x42]),#40` picks table B; value < 151
  returned as is, value >= 151 means minus (value-151); 251 = "-100" filler). Table A 0xffff30, index = effect id:
  8=75, 9=125, 12=75, 13=125, 16=75, 17=125, 18=45, 19=40, 20=70, 21=50, 22=40, 23=60, 24=45, 25=55, 26=60, 27=20,
  28=60, 30=40, 34=30, 35-38=90, 39=70, 41=0, 43=0, 53=115, 54=5, 58=130, 67=100, 75=100, 80=100, 82=40, 83=130,
  85=100, 92=0, 93=0; others 251. Table B 0xffff90 = A except entries 18, 19, 22, 23, 24, 26, 27, 28, 30, 34, 39, 41,
  43, 54, 82 = 151. Meaning of [r6+0x42] UNCONFIRMED.
- 0x10d200 (in `*fill*` after InnPricesPerGuest; InnPricesPerGuest itself identical): 5 Thumb instructions
  (push {lr}; movs r1,#10; bl 0x0814ef44; pop {pc}) = a new battle-effect handler; BattleEffectHandlers row for effect
  id 48 (was NULL) points to it.
- BattleEffectHandlers: effect 34: btEffectRunUnusedOrbitingSpirals -> btEffectRunBladeRain; effect 48: NULL ->
  0x0810d201 (above); effect 221: btEffectRunSteam -> btEffectRunUnusedStatBoost.
- ResourceDirectoryTable[0] (0x680000): 0x08000000 -> 0x08062002 = the text editor's free-space list, which sits right
  after bank 8's new payload (0x0615e4+2590). List = (address, size) pairs sorted by size, ended ff ff ff 7f; high
  byte 0x18 = inside text areas, 0x08 = other ROM. 45 entries, e.g. 0x0a883a/1, 0x06228b/2296 (bank 2's old place),
  0x089ad7/11120 (bank 34's old place), 0x0a46e2/8891 (bank 46's old place), the linker fills at 0x0aa3e0, 0x1a26f4,
  0x0f3ecc, 0x1ad394, 0x1ba320, 0x19a1a8, 0x131920, 0x2f9030, 0x030320, 0x017fbc, 0x10cf3c, 0x6322b4, and
  0xf9efe8 to 0x2000000. It also lists the tails freed by recompressing overlays: 0xec96ca/308 (WorldMap),
  0xed5853/166 (KandoreanTemple), 0xee818b/171 (YampiDesert), 0xf0401c/15 (GabombaCatacombs). Whether the game reads
  directory entry 0 is UNCONFIRMED. NOTE the list calls 0x10cf3c+ and 0xf9efe8+ free although the hack's own code
  (0x10d200) and tables (0xfa0000+) live there.
- SpriteAnimationMetadata row 541 (BATTLE_BLUE_CRAB): scale 256 -> 168 (0x302a46).
- SpriteBattleMermanAnimations[3]: 0x08317ff8 -> 0x08317ff2 (now the same script as animation 2) (0x306878).

## 2. Text
Layout (clean): TextMessageModels 0x5f914, TextMessageContexts 0x60c30 (8 bytes), 49 banks of 256 messages (payload
then 256-byte length table), TextMessageBanks 0xa9f54 (49 pairs). Models and contexts identical in the hack. Decoder
(textdec.py, the first game's with TLA's addresses) reproduces en.po for all 12,463 clean messages except 12 rendering
quirks ({line_break} written out, Shift-JIS debug strings).

| bank | clean payload | hack payload | size clean -> hack |
|---|---|---|---|
| 0 | 0x060c38 | 0x06598a (bank 9's old place) | 2220 -> 2301 |
| 1 | 0x0615e4 | **0x0c6f68** (fill after Djinn table) | 2983 -> 3160 |
| 2 | 0x06228b | **0x1b68fe** (fill after LuckyWheelsTitleLetterWidths) | 2340 -> 2400 |
| 3 | 0x062caf | 0x060c38 (bank 0's) | 1879 -> 1918 |
| 4 | 0x063506 | 0x064f75 (bank 8's) | 1733 -> 1736 |
| 5 | 0x063ccb | 0x062caf (bank 3's) | 1399 -> 1481 |
| 6 | 0x064342 | 0x0663c0 (bank 10's) | 1202 -> 1281 |
| 7 | 0x0648f4 | 0x063506 (bank 4's) | 1409 -> 1542 |
| 8 | 0x064f75 | 0x0615e4 (bank 1's) | 2325 -> 2590 |
| 9 | 0x06598a | 0x093166 (bank 38's) | 2358 -> 2457 |
| 10 | 0x0663c0 | 0x0648f4 (bank 7's) | 1376 -> 1390 |
| 11 | 0x066a20 | **0x0c7bc0** (fill after Djinn table) | 591 -> 954 |
| 12 | 0x066d6f | **0x1ab3b0** (fill after TitlePaletteFadeChannelCurveContrast) | 2284 -> 2365 |
| 34 | 0x089ad7 | **0x1a883c** (same fill) | 11120 -> 11124 |
| 38 | 0x093166 | **0x1b48d0** (fill after LuckyWheelsTitleLetterWidths) | 8237 -> 8238 |
| 46 | 0x0a46e2 | **0x105a5c** (fill after StatusScreenStatusIcons) | 8891 -> 8895 |
| 16, 19, 22, 35, 43, 44, 47 | in place | in place, shorter | 1788->1779, 5268->5260, 4560->4558, 8479->8474, 8215->8206, 9850->9847, 7582->7581 |
All other banks: identical and unmoved. Every length table stays where it was.

**633 messages differ.** TSV: agentE/text_changes.tsv (message, msgctxt name if not just "message", group, index in
group, old, new). Group bases from out/tla-en/text/msg_ids.h: MsgItemDescription 146, MsgItemName 607, MsgEnemyName
1068 (index = enemy table row), MsgAbilityName 1447 (MsgDjinnName 1747 = ability 300), MsgAbilityDescription 2181
(MsgDjinnEffect 2481), MsgClassName 2915, battle/other text from 3160; I count messages from 4500 as dialogue.

| group | changed |
|---|---|
| item descriptions (146-606) | 151 |
| item names (607-1067) | 66 |
| enemy names (1068-1446) | 25 |
| ability names (1447-2180, without Djinn) | 87 |
| Djinn names (1747-1826) | 0 |
| ability descriptions (2181-2914, without Djinn) | 48 |
| Djinn descriptions (2481-2560) | 9 |
| class names (2915-3159) | 208 |
| other: 4226 'Increases Criticals' -> 'Criticals', 4227 'Counterstrike rate' -> 'Ailments', 4228 'Curse is removable' -> 'Nullifies curse' | 3 |
| dialogue | 36 |

Item names (item: old -> new; article_class changes alone are in the TSV): 12 ? -> Caladbolg; 35 Giant Axe -> Gigant
Axe; 51 ? -> Alecto's Mace; 59 Psynergy Rod -> Psychic Rod; 66 ? -> Ker's Weight; 98 Ninja Garb -> Black Garb;
106 China Dress -> Cheongsam; 113 Oracle's Robe -> Princess' Robe; 122 Mirrored Shield -> Mirror Shield; 132 Spirit
Gloves -> Mystery Gloves; 152 Adept's Helm -> Ceres' Helm; 158 Mail Cap -> Chain Hood; 160 Ninja Hood -> Black Hood;
161 Lucky Cap -> Ninja Headband; 162 Thunder Crown -> Devil's Crown; 164 Lure Cap -> Lure Hat; 197 ? -> Mountain
Water; 211 ? -> Mind Ribbon; 242 Black Crystal -> Black Orb; 251 Silk Shirt -> Silk Bustier; 264 Sleep Ring -> Wind
Ring; 268 Cleric's Ring -> Angel's Ring; 274 Levatine -> Laevateinn; 283 Cloud Brand -> Murakumo; 288 Corsair's Edge
-> Sidereal Edge; 296 Gaia's Axe -> Gaia's Staff; 297 Stellar Axe -> Herculean Axe; 302 Mighty Axe -> Deepsea Axe;
317 Glower Staff -> Asteria's Staff; 318 Goblin's Rod -> Cultist's Rod; 320 Fireman's Pole -> Matoi; 334 Phantasmal
Mail -> Arcadia Mail; 343 Festival Coat -> Festival Happi; 352 ? -> Dark Robe; 356 Terra Shield -> Terror Shield;
373 ? -> Selene's Armlet; 396 Berserker Band -> Berserk Circlet; 405 Knight's Greave -> Knight Greaves; 406 Silver
Greave -> Silver Greaves; 411 Aroma Ring -> Luna Ring; 412 Rainbow Ring -> Iridial Ring; 413 Soul Ring -> Sol Ring;
437 Orihalcon -> Orichalcum; 445 Tomegathericon -> Necronomicon. (22 more changed only their article class.)

Enemy names (row: old -> new): 74 Champa 2 -> Crab; 75 Champa 3 -> Pebble Crab; 83-87 Serpent -> Orochi; 88/89
Serpent 6/7 -> Orochi 6/7; 111 White Wolf -> Brutal Wolf; 117 Baboon Goblin -> Artic Goblin; 185 Dragon -> Nue;
194 Mini-Death -> Mini Death; 201-203 Valukar -> Balrog; 233 Lich -> Lich Ghost; 267 Mauler -> Grizzly; 268 Ravager ->
Brown Bear; 269 Grisly -> Savage Bear; 286 Worm -> Spear Grub; 309 Dread Hound -> Cerberus; 310 Cerberus -> Fenrir;
311 Fenrir -> Hell Hound; 317 Grand Chimera -> Hell Chimera.

Ability names (ability: old -> new): new where clean had "?": 18 Heal, 19 Heal Well, 20 Potent Heal, 21 Blessing,
22 Waterspout, 23 Remedy, 42 Wave, 43 Tidal Wave, 44 Tidal Surge, 81 Punishment, 82 Retribution, 83 Scourge, 84 Boon,
85 Nature Boon, 86 Vital Boon, 130 Psy Drain, 131 Raise, 132 Astral Veil, 158 Veil, 159 Screen, 208 Tyrfing,
209 Meltdown, 239 Rolling Fire, 240 Anathema, 241 Swiftness, 266 Mountain Water, 271 Fairy Ring, 272 Spirit Ring,
413 Cutting Edge, 414 Ice Breath, 415 Drain Soul, 416 Typhoon Blow, 417 Hell Blades, 418 Water Breath, 419 Fire
Breath, 447 Thunder Breath, 448/449 Ghostly Rumble, 519 Poison Tail, 532 Tidal Wave, 533 Soul Doom, 534 Pharaoh's
Curse, 562 Impious Flame, 563 Bursting Star, 583 Sabre Rain, 638 Sand Breath, 639 Final Nemesis, 657 Giga Impact,
658 Harden, 659 Axe Throw. Renames: 57 Blast -> Starburst; 114 Taint -> Poison; 115 Poison -> Toxic; 170 Demon Spear
-> Bravery; 171 Angel Spear -> Courage; 212 Poison Death -> Deadly Poison; 216 Aqua Sock -> Aqua Strike; 218 Frost
Bite -> Frostbite; 221 Psy Leech -> Psynergy Leech; 222 Broil -> Fire Attack; 225 Barrage -> Explosion; 231 Murk ->
Milky Cloud; 269 Adept Ring -> Unicorn Ring; 433/434 Storm Breath -> Thunder Breath; 450 Rumble -> Ghostly Rumble;
473 Forcible Arm -> Forcible Blow; 489 Mad Spatter -> Mud Spatter; 518 Thrash -> Ribbit Stomp; 521 Sarcophagus ->
Punishing Fire; 528 Heartbreak -> Death Call; 529 Vengeance -> Heaven Vengeance; 531 Megiddo -> Armageddon; 540 Flash
Force -> Ocean's Roar; 577 Supernova -> Olympus Rage; 578 Apocalypse -> Final Judgement; 579 Legend -> Ceres' Legend;
620 Ghost Soldier -> Ghost Army; 636 Fire Puppet -> Fear Puppet; 642 Black Ice -> Black Blizzard; 651 Chill Breath ->
Aqua Breath; 691 Doublestep -> Triplestep; 701 Kill Sting -> Deathstab; 717 Formina Sage -> Fulminous Edge; 718 True
Collide -> Dark Contact; 719 Armor Crush -> Mind Crush; 731 Earnest Ply -> Pure Ply.

Djinn descriptions (ability): 303 Vine "Damage foes and drop their Agility."; 310 Mud "Damage and slow foes with
mud."; 316 Mold "A foe attacks itself or other enemies."; 328 Sour "Strike to reduce a foe's Resistance."; 331 Chill
(capital D in Defense); 332 Steam "Boost party Resistance."; 334 Gel "Strike and reduce a foe's Attack.";
350 Char "Stun foes with a strong blow."; 352 Reflux "Counter the enemies' attacks."

Class names: 208 of 245 changed: the whole class-name block was rewritten and re-ordered (e.g. 5 Slayer -> Sovereign,
10 Guard -> Phalanx, 20 Wind Seer -> Angel, 43 Guardian -> Swordsman, 70 Apprentice -> Sun Champion, 71 Illusionist
-> Shinobi, 113 Druid -> Samurai, 115 ? -> Leader, 116 ? -> Warlord, 126 ? -> Divine Mage, 127 ? -> Fateweaver,
150 Ranger -> Miko, 205 ? -> Dragontamer, 213 Captain -> Necromancer; 214-243 old names -> "?"). Full list in the TSV;
it only makes sense together with the class table.

Dialogue (36): "Hamma" -> "Hama" in 26 messages (4968, 11148-11363, 11851-11857, 12051); "Cloud Brand" -> "Murakumo"
(9104, 9105, 9146, 9151); 4881 MsgHereSThe "We only take cash. Is that all right with you?" -> "Is
{argument_signed_number} coins all right with you?"; 4906, 4910 a space added after "Hm..."; 5680 "crystal Saturos
was carrying" -> "orb"; 8848 "Garapas" -> "Apojii" (twice); 9803 "everthing" -> "everything"; 11920 "their can be no
doubt" -> "there"; 11950 MsgProxWhenFelixLeftTownHe: the missing line restored ("he wasn't much of a fighter...").

## 3. Compressed scene overlays
Format (tools/ags-overlays + tools/shared/lz.c): a tag byte (0 = bit-stream LZ, 1 = flag-byte "palette" LZ), then the
stream; after decompression the loader turns stored BL positions back into relative calls. ovl.py implements both
streams and the BL filter; for all five overlays its output from the CLEAN ROM is byte-identical to the build's own
out/tla-en/overlays/<name>.bin (cmp), so the decoder is proved.

| overlay | ROM offset | clean stream | hack stream | decompressed | bytes differing after decompression |
|---|---|---|---|---|---|
| WorldMap | 0xec5a18 | tag 0, 15854 | tag 0, 15538 | 27624 both | **4** |
| KandoreanTemple | 0xed26c4 | tag 1, 12853 | tag 0, 12687 | 25236 both | **0** |
| YampiDesert | 0xee5018 | tag 0, 12830 | tag 0, 12659 | 22600 both | **0** |
| GabombaCatacombs | 0xf035c4 | tag 0, 2663 | tag 0, 2614 | 6016 both | **3** |
| ShopTest | 0xf78bac | tag 0, 2714 | identical bytes | 4924 both | 0 |

All hacked overlays still start at their old offsets (no ResourceDirectoryTable row but row 0 changed) and are
shorter; the freed tails are in the editor's free list. KandoreanTemple and YampiDesert were only re-compressed by
the editor (a different compressor: KandoreanTemple even changed stream kind); nothing in them changed.

WorldMap (offsets in the decompressed image, which loads at 0x02008000; symbols from out/tla-en/overlays/WorldMap.elf):
- 0x0144 scWorldMapMeetChill+0x44: `movs r1,#0x1f` -> `movs r1,#0x0a` : the Djinni given is DJINNI_MUD (10, Venus)
  instead of DJINNI_CHILL (31, Mercury) (WORLD_MAP_TRY_ENCOUNTER's second argument).
- 0x6398 WorldMapActorPlacements+0x60: sprite 0x00f4 -> 0x00f3 (SPRITE_VENUS_DJINNI; 0xf4 is the Mercury Djinni in
  the Gabomba row below) and flag 0x004f -> 0x003a (FLAG_DJINNI(Chill) -> FLAG_DJINNI(Mud); 0x30 + Djinni number).
- 0x680e SceneCues+0x4e: the step cue's flag 0x004f -> 0x003a (the cue for METATILE_BEHAVIOR_WORLD_MAP_CHILL now
  stops once Mud is owned).
GabombaCatacombs:
- 0x003c scGabombaCatacombsFightMud+0x4: `movs r1,#0x0a` -> `movs r1,#0x1f` (fdRequestDjinnBattle(ACTOR_MUD, Chill)).
- 0x13a8 GabombaCatacombsMudActorPlacements[0]: sprite 0x00f3 -> 0x00f4, flag 0x003a -> 0x004f.
So: Chill and Mud swap places. The world-map spot south of Naribwe now holds the Venus Djinni Mud; the Djinni
standing in Gabomba Catacombs is now the Mercury Djinni Chill. (The Djinn battle formations themselves were not
checked: formation changes are all in 251-628.)

OverlayShopTest: the overlay's 2714 bytes are unchanged. The linker symbol is the last one in the ROM, so every
change after 0xf79648 (clean: all zeros to the end) is attributed to it. What was put there is in section 1 (icons
0xfa0000+, byte table 0xfb0000, jump table 0xfb8b00, PsynergyIcons table 0xfff800, success tables 0xffff30/0xffff90).

## 4. Small tables

### Icons (codec: tools/shared/compress.c compressIcon; every picture below decodes to exactly 256 pixels; grids in agentE/icons.txt)
ItemIcons (0x4eb58, 371 pointers; index = icon number, not item id):
- repointed to new pictures: 80 -> 0x08fa0000, 98 -> 0x08fa003e, 152 -> 0x08fa0480, 175 -> 0x08fa0640,
  366 -> 0x08fa007c, 367 -> 0x08fa00d0, 368 -> 0x08fa0111, 369 -> 0x08fa02d0
- redrawn in place (pointer same): 214 (0x52302), 220 (0x5249a), 233 (0x5280a)
PsynergyIcons (clean 0x54a14, 260 pointers -> hack 0xfff800, 269 pointers; all other entries equal the clean ones):
- repointed: 94 -> 0x08fa06a0, 112 -> 0x08fa4000, 113 -> 0x08fa0350, 114 -> 0x08fa0381, 115 -> 0x08fa03be,
  126 -> 0x08fa04d0, 127 -> 0x08fa051f, 128 -> 0x08fa0574, 170 -> 0x08fa0310, 171 -> 0x08fa06f0
- redrawn in place: 110 (0x568da), 111 (0x5691e), 179 (0x57a7f), 242 (0x58b3e)
- NEW: 260 -> 0x08fa40a0, 261 -> 0x08fa4050, 262 -> 0x08fa0160, 263 -> 0x08fa01b7, 264 -> 0x08fa05ba,
  265 -> 0x08fa05f1, 266 -> 0x08fa0210, 267 -> 0x08fa024d, 268 -> 0x08fa0289
- code: mnIconCountPsynergyIcons (0x3d4d0) is now `ldr r0,=0xffff; bx lr` (was (End-Start)/4 = 260).
Which items/abilities use these icon numbers is in the item and ability tables (not covered here).

### FieldPerspectiveDataA = the world map's block grid
games/tla/src/map/world/blocks.blocks (built from blocks.tsv by ags-graphics "blocks"): 2048 offsets (32 x 64 blocks
of 16x16 cells, 1079 present), each block "plz"-packed u32 cells. Cell = low 16 bits picture, byte 2 "place"
(metatile behavior), byte 3 = encounter region in bits 0-5, bit 6 WORLD_MAP_BLOCK_LANDING, bit 7 beach
(fdWorldMapGetBattleEnvironment, field_view.c). Offset table identical; two blocks recompressed to the same sizes:
- block 280 (file offset 0x737c, 465 bytes), 49 cells, grid x 390-398, y 134-140 (blocks.tsv column x, data row y):
  region 5 -> 4 in 41 cells (e.g. 0x05000451 -> 0x04000451); plus, in rows y 137-139, flags changed too:
  0x850004ce -> 0x840004ce (x394-395,y137); 0xc5...-> 0x04000500 (x392,y138: beach+landing dropped);
  0xc5... -> 0x84... (x393-396,y138: landing dropped); 0x4700052d -> 0x0400052d (x392,y139);
  0xc700052e/f -> 0x0700052e/f (x393-395,y139: region 7 kept, flags dropped); 0xc7000530 -> 0x04000530 (x396,y139).
- block 563 (file offset 0x1aeff, 793 bytes), 36 cells, grid x 311-319, y 275-279: region 0 -> 1 (10 cells, e.g.
  0x0000018b -> 0x0100018b) and region 11 -> 1 (26 cells, e.g. 0x0b0018cd -> 0x010018cd).
Regions per WorldMapEncounterRules: 1 -> zones 14/15, 11 -> 25/26, 4 -> 53/54/107, 5 -> 78/79; region 0 has no rule
(no encounters), 7 has none either. Every changed cell: agentE/world.txt. Which places these are on the map was not
looked up (UNCONFIRMED).

## DjinnDefinitionTable (0xc6bb0, 12-byte rows, 20 per element, 80 rows)
- djinn 0 (Venus #0, 300:Flint): hp 8->4
- djinn 1 (Venus #1, 301:Granite): hp 9->6, defense 2->3, agility 2->0
- djinn 2 (Venus #2, 302:Quartz): hp 10->4, pp 3->4, defense 0->1, agility 3->1
- djinn 3 (Venus #3, 303:Vine): hp 12->3, pp 4->5, defense 3->0, agility 0->2
- djinn 4 (Venus #4, 304:Sap): hp 10->5, defense 0->2
- djinn 5 (Venus #5, 305:Ground): hp 9->5
- djinn 6 (Venus #6, 306:Bane): hp 12->6, attack 4->5
- djinn 7 (Venus #7, 307:Echo): hp 9->5, pp 4->2, attack 3->4
- djinn 8 (Venus #8, 308:Iron): hp 11->6, defense 2->3, agility 3->1
- djinn 9 (Venus #9, 309:Steel): hp 9->6, attack 4->2, defense 2->1, agility 0->1
- djinn 10 (Venus #10, 310:Mud): hp 10->5, pp 4->3
- djinn 11 (Venus #11, 311:Flower): hp 12->4, pp 4->5, defense 0->1, agility 0->1
- djinn 12 (Venus #12, 312:Meld): hp 9->5, attack 0->4, agility 4->1
- djinn 13 (Venus #13, 313:Petra): hp 11->5, pp 0->2, defense 3->2, agility 0->2
- djinn 14 (Venus #14, 314:Salt): hp 9->2, pp 5->6, defense 0->1
- djinn 15 (Venus #15, 315:Geode): hp 12->6, attack 6->5
- djinn 16 (Venus #16, 316:Mold): hp 8->6, attack 4->2, defense 0->1, luck 1->0
- djinn 17 (Venus #17, 317:Crystal): hp 10->2, pp 5->6, defense 2->0, luck 0->2
- djinn 20 (Mercury #0, 320:Fizz): hp 9->2, pp 4->5, defense 3->2, agility 0->1, luck 0->1
- djinn 21 (Mercury #1, 321:Sleet): hp 12->6
- djinn 22 (Mercury #2, 322:Mist): hp 11->6, luck 0->1
- djinn 23 (Mercury #3, 323:Spritz): hp 8->3, luck 0->1
- djinn 24 (Mercury #4, 324:Hail): hp 9->7, attack 4->3, agility 0->1, luck 1->0
- djinn 25 (Mercury #5, 325:Tonic): hp 8->4, pp 3->4, defense 2->3, luck 2->0
- djinn 26 (Mercury #6, 326:Dew): hp 13->4, agility 4->2
- djinn 27 (Mercury #7, 327:Fog): hp 9->7, attack 0->3, defense 2->1, agility 2->0, luck 1->0
- djinn 28 (Mercury #8, 328:Sour): hp 8->5, pp 4->2, luck 0->1
- djinn 29 (Mercury #9, 329:Spring): hp 11->5, pp 5->2, defense 0->2, agility 0->2
- djinn 30 (Mercury #10, 330:Shade): hp 9->5, pp 0->2, luck 2->0
- djinn 31 (Mercury #11, 331:Chill): hp 10->7, pp 3->0, attack 0->3, defense 2->0, luck 0->1
- djinn 32 (Mercury #12, 332:Steam): hp 10->4, pp 0->4, attack 5->0, defense 0->2, agility 0->1
- djinn 33 (Mercury #13, 333:Rime): hp 10->3, pp 6->4, agility 0->2, luck 0->1
- djinn 34 (Mercury #14, 334:Gel): hp 9->4, attack 5->3, agility 2->3, luck 0->1
- djinn 35 (Mercury #15, 335:Eddy): hp 9->2, pp 0->5, defense 0->1, agility 3->2, luck 2->1
- djinn 36 (Mercury #16, 336:Balm): hp 13->2, pp 4->6, luck 0->2
- djinn 37 (Mercury #17, 337:Serac): hp 12->6, attack 3->4, agility 0->1
- djinn 40 (Mars #0, 340:Forge): hp 10->5, pp 0->3, defense 0->1, agility 2->0, luck 2->0
- djinn 41 (Mars #1, 341:Fever): hp 8->7, agility 2->0, luck 0->1
- djinn 42 (Mars #2, 342:Corona): hp 12->4, luck 1->0
- djinn 43 (Mars #3, 343:Scorch): hp 8->5, agility 0->3
- djinn 44 (Mars #4, 344:Ember): hp 9->2, pp 4->5, defense 2->1, luck 0->1
- djinn 45 (Mars #5, 345:Flash): hp 14->3, pp 3->4, defense 2->3, luck 0->1
- djinn 46 (Mars #6, 346:Torch): hp 9->6, agility 0->1, luck 1->0
- djinn 47 (Mars #7, 347:Cannon): hp 10->6, agility 0->2
- djinn 48 (Mars #8, 348:Spark): hp 11->3, pp 6->5, defense 0->2, luck 0->1
- djinn 49 (Mars #9, 349:Kindle): hp 8->7, attack 5->4, luck 1->0
- djinn 50 (Mars #10, 350:Char): hp 9->5, pp 0->2, attack 2->3, agility 2->0
- djinn 51 (Mars #11, 351:Coal): hp 11->4, agility 3->4
- djinn 52 (Mars #12, 352:Reflux): hp 9->6, agility 0->2, luck 2->0
- djinn 53 (Mars #13, 353:Core): hp 8->6, attack 4->3, defense 2->1, agility 0->1
- djinn 54 (Mars #14, 354:Tinder): hp 12->3, luck 0->2
- djinn 55 (Mars #15, 355:Shine): hp 9->6, defense 3->1, agility 2->0, luck 0->1
- djinn 56 (Mars #16, 356:Fury): hp 12->3, pp 4->3, attack 0->2, defense 0->2
- djinn 57 (Mars #17, 357:Fugue): hp 11->3, pp 4->5, defense 2->1, agility 0->1
- djinn 60 (Jupiter #0, 360:Gust): hp 9->4, pp 0->3, attack 2->3, agility 2->0, luck 0->1
- djinn 61 (Jupiter #1, 361:Breeze): hp 12->4, pp 5->4, defense 2->3, luck 1->0
- djinn 62 (Jupiter #2, 362:Zephyr): hp 11->4
- djinn 63 (Jupiter #3, 363:Smog): hp 9->7, luck 0->1
- djinn 64 (Jupiter #4, 364:Kite): hp 8->3, luck 0->1
- djinn 65 (Jupiter #5, 365:Squall): hp 10->6, attack 5->4, agility 0->1
- djinn 66 (Jupiter #6, 366:Luff): hp 11->3, pp 5->4, defense 2->1, agility 0->2, luck 1->0
- djinn 67 (Jupiter #7, 367:Breath): hp 9->3, pp 0->5, defense 3->1, agility 4->1
- djinn 68 (Jupiter #8, 368:Blitz): hp 10->6, pp 4->0, defense 0->1, agility 0->1
- djinn 69 (Jupiter #9, 369:Ether): hp 8->3, pp 4->5, defense 0->1, agility 3->1, luck 2->1
- djinn 70 (Jupiter #10, 370:Waft): hp 11->6, luck 0->1
- djinn 71 (Jupiter #11, 371:Haze): hp 10->3, pp 0->4, agility 3->1, luck 2->1
- djinn 72 (Jupiter #12, 372:Wheeze): hp 9->6, pp 3->0, attack 5->3, agility 0->2
- djinn 73 (Jupiter #13, 373:Aroma): hp 11->4, pp 0->4, luck 2->0
- djinn 74 (Jupiter #14, 374:Whorl): hp 9->6, attack 4->3
- djinn 75 (Jupiter #15, 375:Gasp): hp 12->5, pp 5->2, defense 0->1, agility 0->3
- djinn 76 (Jupiter #16, 376:Lull): hp 11->2, luck 0->2
- djinn 77 (Jupiter #17, 377:Gale): hp 10->6, attack 0->3, agility 5->0, luck 3->1
- djinn 79 (Jupiter #19, 379:Wind19): hp 0->7, pp 0->-21, attack 0->-9, defense 0->81, agility 0->-71, luck 0->-82, reserved bytes 7b0100000000000000000000->7b01000007ebf751b9ae56ca

## EnemyElementPresetTable (0xc6684, 24-byte rows, 48 rows)
- preset 2: level[Mercury] 1->0, level[Mars] 1->0, level[Jupiter] 1->0, Venus power 80->105, Venus resist 90->100, Mercury resist 90->72, Mars resist 90->72, Jupiter power 80->70, Jupiter resist 90->48
- preset 3: Venus resist 48->72, Mercury resist 48->72
- preset 4: level[Venus] 1->3, Venus power 100->105, Venus resist 72->127, Mercury power 80->85, Mercury resist 72->90, Mars resist 25->48, Jupiter resist 127->72
- preset 5: level[Venus] 1->0, level[Mars] 0->1, Venus power 95->80, Venus resist 48->72, Mercury power 85->70, Mars power 90->105, Mars resist 25->100, Jupiter power 85->80, Jupiter resist 48->72
- preset 6: level[Venus] 1->0, level[Mercury] 0->1, Venus power 95->80, Mercury power 85->105, Mercury resist 72->100, Mars power 90->70, Jupiter power 85->80, Jupiter resist 100->72
- preset 7: Venus power 105->110, Venus resist 48->90, Mercury power 100->90, Mercury resist 100->127, Mars resist 7->25, Jupiter resist 72->48
- preset 8: level[Venus] 2->3, level[Mercury] 1->2, Venus power 105->115, Venus resist 72->127, Mercury power 100->90, Jupiter resist 100->72
- preset 9: level[Venus] 1->0, level[Jupiter] 2->1, Venus power 90->70, Venus resist 100->25, Mercury power 90->80, Mercury resist 48->72, Mars power 95->80, Mars resist 48->72, Jupiter resist 7->100
- preset 10: level[Venus] 1->2, level[Jupiter] 2->0, Venus power 90->110, Venus resist 152->127, Mercury power 90->70, Mercury resist 72->48, Mars power 95->80, Jupiter power 105->80, Jupiter resist 25->72
- preset 11: level[Venus] 1->0, level[Mercury] 1->0, level[Mars] 1->0, Venus power 95->70, Venus resist 127->48, Mercury power 95->80, Mars power 95->80, Mars resist 48->72, Jupiter resist 7->127
- preset 12: level[Venus] 1->0, level[Mercury] 1->0, level[Mars] 1->2, Venus power 95->90, Venus resist 175->72, Mercury power 95->80, Mercury resist 100->48, Mars power 95->110, Jupiter resist 25->127
- preset 13: level[Mercury] 1->0, Venus power 100->110, Venus resist 25->127, Mercury power 95->80, Mars power 80->70, Mars resist 7->48, Jupiter resist 48->72
- preset 14: Venus power 100->105, Venus resist 25->48, Jupiter resist 48->72
- preset 15: level[Venus] 0->2, level[Mercury] 1->2, level[Jupiter] 2->0, Venus power 100->110, Venus resist 48->72, Mercury power 95->110, Mercury resist 100->72, Mars power 95->90, Mars resist 72->127, Jupiter power 95->80, Jupiter resist 7->48
- preset 16: level[Venus] 0->3, level[Mercury] 1->3, level[Mars] 1->2, level[Jupiter] 2->0, Venus power 100->115, Venus resist 72->100, Mercury resist 152->175, Jupiter power 95->85, Jupiter resist 25->48
- preset 17: level[Venus] 2->0, level[Mercury] 1->2, level[Mars] 1->2, level[Jupiter] 1->4, Venus power 100->85, Mercury power 100->95, Mars power 100->95, Jupiter power 95->115, Jupiter resist 127->175
- preset 18: Venus power 110->115, Venus resist 152->175, Jupiter power 90->85
- preset 19: Mars resist 25->48
- preset 20: Mercury resist 25->48
- preset 21: level[Venus] 0->2, level[Mercury] 2->0, level[Mars] 2->3, level[Jupiter] 4->2, Venus power 90->95, Venus resist 48->100, Mercury power 95->80, Mercury resist 100->48, Mars power 95->110, Mars resist 100->152, Jupiter power 110->95, Jupiter resist 152->100
- preset 22: attackElement 0->1, level[Venus] 6->0, level[Mercury] 2->1, level[Mars] 2->0, Venus power 120->80, Venus resist 100->72, Mercury power 95->100, Mercury resist 48->127, Mars power 95->70, Mars resist 48->25, Jupiter resist 7->72
- preset 23: Venus power 120->125, Venus resist 193->200, Jupiter power 80->75, Jupiter resist 25->48
- preset 24: level[Mercury] 6->4, level[Mars] 0->2, Venus resist 48->100, Mercury power 125->115, Mercury resist 127->175, Mars power 75->115, Mars resist 7->48, Jupiter resist 48->100
- preset 25: Mercury resist 193->200, Mars resist 25->48
- preset 26: attackElement 2->4, level[Venus] 2->0, level[Mercury] 0->1, level[Mars] 6->3, level[Jupiter] 2->3, Venus power 95->75, Mercury power 75->85, Mercury resist 7->72, Mars power 125->110, Mars resist 127->100, Jupiter power 95->110, Jupiter resist 48->127
- preset 27: Mercury resist 25->48, Mars resist 193->200
- preset 28: attackElement 3->4, level[Venus] 0->3, level[Jupiter] 6->0, Venus power 80->110, Venus resist 7->152, Mercury resist 48->100, Mars resist 48->100, Jupiter power 120->80, Jupiter resist 127->48
- preset 29: Venus resist 25->48, Jupiter power 120->125, Jupiter resist 193->200
- preset 30: level[Venus] 3->2, level[Mercury] 2->0, level[Mars] 2->0, level[Jupiter] 2->0, Venus power 100->110, Venus resist 100->127, Mercury power 85->80, Mars power 85->80, Jupiter power 85->70
- preset 31: level[Venus] 3->2, level[Mercury] 2->0, Venus power 100->110, Venus resist 127->72, Mercury power 85->80, Mercury resist 100->48, Mars power 85->110, Mars resist 100->72, Jupiter power 85->110, Jupiter resist 72->127
- preset 32: level[Venus] 2->1, Venus resist 72->90, Mercury power 100->115, Mercury resist 100->152, Mars power 85->110, Jupiter power 85->110, Jupiter resist 72->90
- preset 33: level[Mars] 2->0, Venus power 85->95, Mercury power 100->110, Mercury resist 127->152, Mars power 85->80, Mars resist 72->48, Jupiter power 85->95
- preset 34: level[Venus] 2->5, level[Mercury] 2->3, level[Jupiter] 2->0, Venus power 85->120, Venus resist 72->175, Mercury power 85->100, Mercury resist 48->127, Mars resist 100->127, Jupiter power 85->106
- preset 35: level[Venus] 2->0, level[Mercury] 2->3, level[Jupiter] 2->5, Venus power 85->90, Venus resist 100->72, Mercury power 85->100, Mercury resist 72->127, Jupiter power 85->120, Jupiter resist 100->175
- preset 36: level[Venus] 2->3, level[Mercury] 2->0, level[Mars] 2->5, Venus power 85->100, Venus resist 48->127, Mercury power 85->90, Mars power 85->120, Mars resist 72->175, Jupiter resist 100->127
- preset 37: level[Venus] 2->3, level[Mercury] 2->5, level[Mars] 2->0, Venus power 85->100, Venus resist 72->127, Mercury power 85->120, Mercury resist 100->175, Mars power 85->90, Mars resist 100->72
- preset 38: Venus power 95->105, Venus resist 100->127, Mercury power 100->75, Mercury resist 127->48, Mars power 75->105, Mars resist 25->100
- preset 39: Venus resist 100->127, Mars power 110->120, Jupiter resist 127->100
- preset 40: level[Venus] 8->7, level[Mercury] 6->5, level[Mars] 11->10, level[Jupiter] 8->7, Venus resist 127->100, Mars power 105->120, Jupiter resist 100->127
- preset 41: Mars power 110->130, Mars resist 175->200
- preset 42: level[Venus] 4->6, level[Mercury] 8->12, level[Mars] 6->10, level[Jupiter] 5->8, Mercury resist 193->200
- preset 43: level[Venus] 0->7, level[Mercury] 2->9, level[Mars] 1->11, level[Jupiter] 4->14, Venus power 90->100, Venus resist 152->72, Mercury power 95->110, Mercury resist 110->127, Mars power 95->120, Mars resist 72->152, Jupiter power 110->130, Jupiter resist 48->200
- preset 44: level[Venus] 14->9, level[Mercury] 16->14, level[Mars] 13->7, level[Jupiter] 15->11, Venus resist 130->127, Mercury power 105->130, Mercury resist 180->200, Jupiter power 95->100, Jupiter resist 150->152
- preset 45: Venus power 95->110, Venus resist 100->140, Mercury power 85->95, Mercury resist 60->75, Mars power 105->120, Mars resist 175->190, Jupiter power 95->110, Jupiter resist 100->140
- preset 46: level[Mercury] 14->12, level[Jupiter] 10->13, Venus power 110->130, Venus resist 150->200, Mercury resist 190->150, Mars resist 130->150, Jupiter power 100->110, Jupiter resist 110->120
- preset 47: Venus power 110->130, Mercury resist 130->140, Mars power 105->120, Jupiter resist 98->100

## ElementPowerResistCurve .. DjinnDefinitionTable (0xc6b04-0xc6bb0)
identical

## ShopStockTable (0x10c3f4, 32 rows x 33 s16: 24 items + 8 artifacts + type)
- shop row 1 (type 1) = Daila's weapon shop:
    clean: items 1:Long Sword, 16:Short Sword, 43:Mace, 55:Wooden Stick | artifacts 
    hack:  items 1:Long Sword, 16:Short Sword, 31:Battle Axe, 43:Mace, 55:Wooden Stick | artifacts 56:Magic Rod
- shop row 2 (type 2) = Daila's armor shop:
    clean: items 89:Cotton Shirt, 90:Travel Vest, 103:One-Piece Dress, 118:Wooden Shield, 127:Padded Gloves, 156:Leather Cap | artifacts 
    hack:  items 89:Cotton Shirt, 90:Travel Vest, 103:One-Piece Dress, 118:Wooden Shield, 127:Padded Gloves, 128:Leather Gloves, 156:Leather Cap, 166:Circlet | artifacts 
- shop row 4 (type 1) = Madra's weapon shop:
    clean: items 1:Long Sword, 16:Short Sword, 31:Battle Axe, 43:Mace | artifacts 56:Magic Rod
    hack:  items 2:Broad Sword, 17:Hunter's Sword, 31:Battle Axe, 44:Heavy Mace | artifacts 57:Witch's Wand
- shop row 5 (type 2) = Madra's armor shop:
    clean: items 90:Travel Vest, 118:Wooden Shield, 127:Padded Gloves, 136:Leather Armlet, 156:Leather Cap, 166:Circlet, 402:Leather Boots | artifacts 
    hack:  items 75:Leather Armor, 90:Travel Vest, 104:Travel Robe, 119:Bronze Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 157:Wooden Cap, 402:Leather Boots | artifacts 
- shop row 6 (type 0) = Madra's item shop:
    clean: items 180:Herb, 187:Antidote | artifacts 
    hack:  items 180:Herb, 187:Antidote, 188:Elixir | artifacts 
- shop row 7 (type 1) = Alhafra's weapon shop:
    clean: items 1:Long Sword, 2:Broad Sword, 17:Hunter's Sword, 31:Battle Axe, 44:Heavy Mace | artifacts 
    hack:  items 2:Broad Sword, 17:Hunter's Sword, 32:Broad Axe, 44:Heavy Mace | artifacts 58:Blessed Ankh
- shop row 8 (type 2) = Alhafra's armor shop:
    clean: items 75:Leather Armor, 90:Travel Vest, 104:Travel Robe, 118:Wooden Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 156:Leather Cap, 166:Circlet, 402:Leather Boots | artifacts 
    hack:  items 76:Psynergy Armor, 92:Adept's Clothes, 119:Bronze Shield, 129:Gauntlets, 146:Bronze Helm, 167:Silver Circlet, 402:Leather Boots | artifacts 
- shop row 9 (type 0) = Alhafra's item shop:
    clean: items 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
    hack:  items 180:Herb, 233:Corn, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
- shop row 10 (type 1) = Garoh's weapon shop:
    clean: items 2:Broad Sword, 17:Hunter's Sword, 31:Battle Axe, 44:Heavy Mace | artifacts 57:Witch's Wand
    hack:  items 2:Broad Sword, 18:Battle Rapier, 32:Broad Axe, 45:Battle Mace | artifacts 
- shop row 11 (type 2) = Garoh's armor shop:
    clean: items 75:Leather Armor, 92:Adept's Clothes, 104:Travel Robe, 119:Bronze Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 157:Wooden Cap, 166:Circlet | artifacts 404:Safety Boots
    hack:  items 76:Psynergy Armor, 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 129:Gauntlets, 137:Armlet, 146:Bronze Helm, 167:Silver Circlet | artifacts 404:Safety Boots
- shop row 12 (type 0) = Garoh's item shop:
    clean: items 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
    hack:  items 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
- shop row 13 (type 3) = Mikasalla's general store:
    clean: items 32:Broad Axe, 76:Psynergy Armor, 137:Armlet, 146:Bronze Helm, 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 58:Blessed Ankh, 182:Vial
    hack:  items 2:Broad Sword, 92:Adept's Clothes, 180:Herb, 233:Corn, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 182:Vial
- shop row 14 (type 1) = Naribwe's weapon shop:
    clean: items 2:Broad Sword, 18:Battle Rapier, 32:Broad Axe, 45:Battle Mace | artifacts 59:Psychic Rod (clean name: Psynergy Rod)
    hack:  items 3:Claymore, 18:Battle Rapier, 32:Broad Axe, 45:Battle Mace | artifacts 59:Psychic Rod (clean name: Psynergy Rod)
- shop row 15 (type 2) = Naribwe's armor shop:
    clean: items 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 137:Armlet, 146:Bronze Helm, 157:Wooden Cap, 167:Silver Circlet | artifacts 
    hack:  items 77:Chain Mail, 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 129:Gauntlets, 137:Armlet, 158:Chain Hood (clean name: Mail Cap), 167:Silver Circlet | artifacts 
- shop row 16 (type 0) = Naribwe's item shop:
    clean: items 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
    hack:  items 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
- shop row 17 (type 1) = Kibombo's weapon shop:
    clean: items 3:Claymore, 18:Battle Rapier, 32:Broad Axe, 45:Battle Mace | artifacts 60:Frost Wand
    hack:  items 3:Claymore, 18:Battle Rapier, 33:Great Axe, 45:Battle Mace | artifacts 324:Staff of Anubis
- shop row 18 (type 2) = Kibombo's armor shop:
    clean: items 77:Chain Mail, 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 129:Gauntlets, 137:Armlet, 147:Iron Helm, 167:Silver Circlet | artifacts 
    hack:  items 77:Chain Mail, 107:Jerkin, 120:Iron Shield, 129:Gauntlets, 138:Heavy Armlet, 147:Iron Helm, 158:Chain Hood (clean name: Mail Cap), 167:Silver Circlet | artifacts 
- shop row 19 (type 0) = Kibombo's item shop:
    clean: items 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
    hack:  items 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
- shop row 20 (type 1) = Yallam's weapon shop:
    clean: items 3:Claymore, 18:Battle Rapier, 32:Broad Axe, 45:Battle Mace | artifacts 
    hack:  items 4:Great Sword, 19:Master Rapier, 33:Great Axe, 46:War Mace | artifacts 
- shop row 21 (type 2) = Yallam's armor shop:
    clean: items 107:Jerkin, 138:Heavy Armlet, 158:Chain Hood (clean name: Mail Cap) | artifacts 
    hack:  items 78:Armored Shell, 107:Jerkin, 121:Knight's Shield, 138:Heavy Armlet, 148:Steel Helm, 168:Guardian Circlet | artifacts 
- shop row 22 (type 0) = Yallam's item shop:
    clean: items 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
    hack:  items 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 
- shop row 23 (type 3) = the Apojii Islands' general store:
    clean: items 4:Great Sword, 78:Armored Shell, 121:Knight's Shield, 148:Steel Helm, 168:Guardian Circlet, 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 34:Dragon Axe, 61:Angelic Ankh, 189:Water of Life
    hack:  items 4:Great Sword, 33:Great Axe, 94:Silver Vest, 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 61:Angelic Ankh, 189:Water of Life
- shop row 24 (type 3) = Izumo's general store:
    clean: items 46:War Mace, 94:Silver Vest, 169:Platinum Circlet, 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 5:Shamshir, 20:Ninja Blade, 131:War Gloves, 182:Vial, 186:Psy Crystal
    hack:  items 19:Master Rapier, 149:Silver Helm, 169:Platinum Circlet, 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 48:Grievous Mace, 23:Assassin Blade, 131:War Gloves, 186:Psy Crystal
- shop row 25 (type 3) = Champa's general store:
    clean: items 19:Master Rapier, 33:Great Axe, 79:Plate Mail, 139:Silver Armlet, 149:Silver Helm, 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 62:Demonic Staff, 109:Blessed Robe, 183:Potion
    hack:  items 46:War Mace, 79:Plate Mail, 139:Silver Armlet, 180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 108:Cocktail Dress, 183:Potion
- shop row 26 (type 1) = Contigo's weapon shop:
    clean: items 4:Great Sword, 19:Master Rapier, 33:Great Axe, 46:War Mace | artifacts 21:Swift Sword, 47:Righteous Mace
    hack:  items 4:Great Sword, 19:Master Rapier, 33:Great Axe, 46:War Mace | artifacts 25:Kikuichimonji
- shop row 27 (type 2) = Contigo's armor shop:
    clean: items 80:Steel Armor, 94:Silver Vest, 139:Silver Armlet, 150:Knight's Helm, 169:Platinum Circlet | artifacts 122:Mirror Shield (clean name: Mirrored Shield), 159:Jeweled Crown
    hack:  items 80:Steel Armor, 139:Silver Armlet, 150:Knight's Helm, 169:Platinum Circlet | artifacts 170:Mythril Circlet
- shop row 28 (type 0) = Contigo's item shop:
    clean: items 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 182:Vial, 189:Water of Life, 190:Mist Potion
    hack:  items 180:Herb, 233:Corn, 181:Nut, 182:Vial, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 182:Vial, 189:Water of Life, 190:Mist Potion
- shop row 29 (type 3) = the Shaman Village's general store:
    clean: items 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 6:Silver Blade, 63:Crystal Rod, 110:Magical Cassock, 182:Vial, 183:Potion, 186:Psy Crystal
    hack:  items 80:Steel Armor, 150:Knight's Helm, 180:Herb, 233:Corn, 181:Nut, 182:Vial, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 64:Zodiac Wand, 182:Vial, 183:Potion, 186:Psy Crystal
- shop row 30 (type 3) = Loho's general store:
    clean: items 180:Herb, 181:Nut, 182:Vial, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 140:Spirit Armlet, 183:Potion, 190:Mist Potion, 186:Psy Crystal
    hack:  items 180:Herb, 233:Corn, 181:Nut, 182:Vial, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 140:Spirit Armlet, 183:Potion, 190:Mist Potion, 186:Psy Crystal
- shop row 31 (type 3) = Prox's general store:
    clean: items 180:Herb, 181:Nut, 182:Vial, 190:Mist Potion, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 111:Mysterious Robe, 183:Potion, 186:Psy Crystal, 189:Water of Life
    hack:  items 180:Herb, 233:Corn, 181:Nut, 182:Vial, 187:Antidote, 188:Elixir, 236:Sacred Feather | artifacts 299:Viking Axe, 111:Mysterious Robe, 183:Potion, 190:Mist Potion, 186:Psy Crystal, 189:Water of Life

## ForgeRecipes (0x10cc34, 36-byte rows: item, condition, results[8], weights[8])
- recipe 16 material 424:Rusty Mace:
    clean: 308:Hagbone Mace 100%
    hack:  311:Thanatos Mace 100%

## Formations (0x12ce7c, 24-byte rows, 660 rows)
rows changed: 257; rows with member ids changed 202, with min/max counts changed 235, with layout/reserved changed 61

## CharacterLevelExpTable (0xb12c8, 8 x 99 u32)
ExperienceOneTenth etc 0xb1f28-0xb1f40: identical

## ItemRareItemCounters (0xb1f40, u16[512])
- [12] (12:Caladbolg (clean name: ?)) 0->261
- [51] (51:Alecto's Mace (clean name: ?)) 0->266
- [66] (66:Ker's Weight (clean name: ?)) 0->262
- [91] (91:Fur Coat) 0->264
- [197] (197:Mountain Water (clean name: ?)) 0->260
- [352] (352:Dark Robe (clean name: ?)) 0->263
- [373] (373:Selene's Armlet (clean name: ?)) 0->265

## SummonDefinitionTable (0xc150c, 8-byte rows, 29 rows)
- summon 26: ability 412:Catastrophe -> 412:Catastrophe; djinn V/Me/Ma/J [0, 0, 3, 5] -> [0, 0, 2, 5]; raw 9c01000000000305 -> 9c01000000000205
- summon 27: ability 386:Charon -> 386:Charon; djinn V/Me/Ma/J [8, 0, 0, 2] -> [6, 0, 0, 2]; raw 8201000008000002 -> 8201000006000002
- summon 28: ability 404:Iris -> 404:Iris; djinn V/Me/Ma/J [0, 4, 9, 0] -> [0, 4, 6, 0]; raw 9401000000040900 -> 9401000000040600

## AbilityBattleEffects (0x128c50, u32 x 733)
- ability 18:Heal (clean name: ?): 0x0 (NONE) -> 0xb6 (REVERSE_STAR)
- ability 19:Heal Well (clean name: ?): 0x0 (NONE) -> 0x10b6 (REVERSE_STAR)
- ability 20:Potent Heal (clean name: ?): 0x0 (NONE) -> 0x20b6 (REVERSE_STAR)
- ability 21:Blessing (clean name: ?): 0x0 (NONE) -> 0x1a (IMPACT)
- ability 22:Waterspout (clean name: ?): 0x0 (NONE) -> 0x1bf (OCEAN_FIST)
- ability 23:Remedy (clean name: ?): 0x0 (NONE) -> 0x2018 (CURE_POISON)
- ability 42:Wave (clean name: ?): 0x0 (NONE) -> 0x6a (DREAMTIDE)
- ability 43:Tidal Wave (clean name: ?): 0x0 (NONE) -> 0x106a (DREAMTIDE)
- ability 44:Tidal Surge (clean name: ?): 0x0 (NONE) -> 0x206a (DREAMTIDE)
- ability 81:Punishment (clean name: ?): 0x0 (NONE) -> 0x11 (RAY)
- ability 82:Retribution (clean name: ?): 0x0 (NONE) -> 0x1011 (RAY)
- ability 83:Scourge (clean name: ?): 0x0 (NONE) -> 0x2011 (RAY)
- ability 84:Boon (clean name: ?): 0x0 (NONE) -> 0x30 (48)
- ability 85:Nature Boon (clean name: ?): 0x0 (NONE) -> 0x1030 (48)
- ability 86:Vital Boon (clean name: ?): 0x0 (NONE) -> 0x2030 (48)
- ability 115:Toxic (clean name: Poison): 0x20 (TAINT) -> 0x1020 (TAINT)
- ability 125:Drain: 0x2a (DRAIN) -> 0x102a (DRAIN)
- ability 126:Psy Drain: 0x102a (DRAIN) -> 0x2a (DRAIN)
- ability 130:Psy Drain (clean name: ?): 0x0 (NONE) -> 0x2a (DRAIN)
- ability 131:Raise (clean name: ?): 0x0 (NONE) -> 0xff (SPARK)
- ability 132:Astral Veil (clean name: ?): 0x0 (NONE) -> 0x1e (WARD)
- ability 158:Veil (clean name: ?): 0x0 (NONE) -> 0xdd (STEAM)
- ability 159:Screen (clean name: ?): 0x0 (NONE) -> 0x10dd (STEAM)
- ability 208:Tyrfing (clean name: ?): 0x0 (NONE) -> 0x3d (TITAN_BLADE)
- ability 209:Meltdown (clean name: ?): 0x0 (NONE) -> 0x6e (RADIANT_FIRE)
- ability 220:Life Leech: 0x4094 (148) -> 0x4095 (149)
- ability 221:Psynergy Leech (clean name: Psy Leech): 0x4095 (149) -> 0x4094 (148)
- ability 239:Rolling Fire (clean name: ?): 0x0 (NONE) -> 0x1b2 (ROLLING_FLAME)
- ability 240:Anathema (clean name: ?): 0x0 (NONE) -> 0x1029 (CURSE)
- ability 241:Swiftness (clean name: ?): 0x0 (NONE) -> 0xd8 (ZEPHYR)
- ability 251:Nut: 0x16 (PLY) -> 0x1016 (PLY)
- ability 252:Vial: 0x16 (PLY) -> 0x2016 (PLY)
- ability 253:Potion: 0x16 (PLY) -> 0x2016 (PLY)
- ability 254:Soothing Water: 0x16 (PLY) -> 0x2016 (PLY)
- ability 255:Psy Crystal: 0xd4 (PSY_CRYSTAL) -> 0x20d4 (PSY_CRYSTAL)
- ability 266:Mountain Water (clean name: ?): 0x0 (NONE) -> 0xd4 (PSY_CRYSTAL)
- ability 269:Unicorn Ring (clean name: Adept Ring): 0xd4 (PSY_CRYSTAL) -> 0x18 (CURE_POISON)
- ability 270:Corn: 0x15 (CURE) -> 0x16 (PLY)
- ability 271:Fairy Ring (clean name: ?): 0x0 (NONE) -> 0x1018 (CURE_POISON)
- ability 272:Spirit Ring (clean name: ?): 0x0 (NONE) -> 0x17 (WISH)
- ability 413:Cutting Edge (clean name: ?): 0x0 (NONE) -> 0x39 (CUTTING_EDGE)
- ability 414:Ice Breath (clean name: ?): 0x0 (NONE) -> 0x192 (ICE_BLESSING)
- ability 415:Drain Soul (clean name: ?): 0x0 (NONE) -> 0x1c3 (TRUE_COLLIDE)
- ability 416:Typhoon Blow (clean name: ?): 0x0 (NONE) -> 0x19b (TYPHOON_BLOW)
- ability 417:Hell Blades (clean name: ?): 0x0 (NONE) -> 0x8004c (SABRE_DANCE)
- ability 418:Water Breath (clean name: ?): 0x0 (NONE) -> 0x80191 (WATER_BREATH)
- ability 419:Fire Breath (clean name: ?): 0x0 (NONE) -> 0x80190 (FIRE_BREATH)
- ability 426:Ice Breath: 0x192 (ICE_BLESSING) -> 0x80192 (ICE_BLESSING)
- ability 427:Ice Breath: 0x192 (ICE_BLESSING) -> 0x80192 (ICE_BLESSING)
- ability 428:Ice Breath: 0x192 (ICE_BLESSING) -> 0x80192 (ICE_BLESSING)
- ability 433:Thunder Breath (clean name: Storm Breath): 0x80195 (STORM_BREATH) -> 0x801d7 (STORM_BREATH_STRONG)
- ability 447:Thunder Breath (clean name: ?): 0x0 (NONE) -> 0x80195 (STORM_BREATH)
- ability 448:Ghostly Rumble (clean name: ?): 0x0 (NONE) -> 0x134 (RUMBLE)
- ability 449:Ghostly Rumble (clean name: ?): 0x0 (NONE) -> 0x134 (RUMBLE)
- ability 475:Mortal Blow: 0x14d (MORTAL_BLOW) -> 0x4092 (146)
- ability 519:Poison Tail (clean name: ?): 0x0 (NONE) -> 0x145 (POISON_TAIL)
- ability 521:Punishing Fire (clean name: Sarcophagus): 0x40b9 (185) -> 0x1152 (DYNAMITE)
- ability 527:Wyrd Curse: 0x67 (WYRD_CURSE) -> 0x32 (DEMON_NIGHT)
- ability 528:Death Call (clean name: Heartbreak): 0x45 (HEARTBREAK) -> 0x67 (WYRD_CURSE)
- ability 532:Tidal Wave (clean name: ?): 0x0 (NONE) -> 0x187 (WATERY_GRAVE)
- ability 533:Soul Doom (clean name: ?): 0x0 (NONE) -> 0x45 (HEARTBREAK)
- ability 534:Pharaoh's Curse (clean name: ?): 0x0 (NONE) -> 0x40b9 (185)
- ability 562:Impious Flame (clean name: ?): 0x0 (NONE) -> 0x104a (RAGING_HEAT)
- ability 563:Bursting Star (clean name: ?): 0x0 (NONE) -> 0x1c4 (STAR_MINE)
- ability 571:High Vitals: 0x40b1 (177) -> 0x4094 (148)
- ability 577:Olympus Rage (clean name: Supernova): 0x40b7 (183) -> 0x100d (VOLCANO)
- ability 583:Sabre Rain (clean name: ?): 0x0 (NONE) -> 0x22 (UNUSED_ORBITING_SPIRALS)
- ability 611:Gryphon: 0x14f (TWIN_BEAKS) -> 0x133 (WING_FLUTTER)
- ability 615:Faery: 0x16 (PLY) -> 0x1016 (PLY)
- ability 616:Elder Wood: 0x1017 (WISH) -> 0xb6 (REVERSE_STAR)
- ability 618:Troll: 0x13a (BRUTE_FORCE) -> 0x8013a (BRUTE_FORCE)
- ability 619:Minotaur: 0x1c9 (LIVING_ARMOR) -> 0x801c9 (LIVING_ARMOR)
- ability 623:Weird Nymph: 0x16 (PLY) -> 0x1016 (PLY)
- ability 624:Succubus: 0x1016 (PLY) -> 0x2016 (PLY)
- ability 625:Estre Wood: 0x1017 (WISH) -> 0x10b6 (REVERSE_STAR)
- ability 626:Manticore: 0x2047 (AURA) -> 0x10d4 (PSY_CRYSTAL)
- ability 638:Sand Breath (clean name: ?): 0x0 (NONE) -> 0x80198 (SAND_BREATH)
- ability 639:Final Nemesis (clean name: ?): 0x0 (NONE) -> 0x801d7 (STORM_BREATH_STRONG)
- ability 651:Aqua Breath (clean name: Chill Breath): 0x1d6 (CHILL_BREATH) -> 0x80191 (WATER_BREATH)
- ability 657:Giga Impact (clean name: ?): 0x0 (NONE) -> 0x101a (IMPACT)
- ability 658:Harden (clean name: ?): 0x0 (NONE) -> 0xdc (IRON)
- ability 659:Axe Throw (clean name: ?): 0x0 (NONE) -> 0x1d5 (STRONG_HIT)
- ability 662:Claw Attack: 0x1c6 (CLAW_ATTACK) -> 0x801c6 (CLAW_ATTACK)
- ability 694:Mega Slash: 0x811be (EMU) -> 0x831be (EMU)
- ability 701:Deathstab (clean name: Kill Sting): 0x1b9 (KILL_STING) -> 0x4d (BACKSTAB)
- ability 705:Mucous Gel: 0x1ad (MUCOUS_GEL) -> 0x135 (BONE_CHILLER)
- ability 706:Poison Gel: 0x1ac (POISON_GEL) -> 0x142 (STICKY_POISON)
- ability 719:Mind Crush (clean name: Armor Crush): 0x40be (190) -> 0x40b7 (183)
- ability 723:Guard Aura: 0x1cc (GUARD_AURA) -> 0xc8 (GRANITE)

## BattleSprites (0x130d0c, 8-byte rows; row = enemy id; rows 0-7 party)
- unit 82 (row74:Crab (clean name: Champa 2)):
    clean: animation 574, isSmall 0, attackEffect 5, attackHop 0, heavyImpact 0, palette 0, defeatSound 1, effectHeight 0, reserved 000000
    hack:  animation 541, isSmall 0, attackEffect 5, attackHop 0, heavyImpact 0, palette 0, defeatSound 1, effectHeight 0, reserved 000000
- unit 83 (row75:Pebble Crab (clean name: Champa 3)):
    clean: animation 574, isSmall 0, attackEffect 5, attackHop 0, heavyImpact 0, palette 0, defeatSound 1, effectHeight 0, reserved 000000
    hack:  animation 541, isSmall 0, attackEffect 5, attackHop 0, heavyImpact 0, palette 4, defeatSound 1, effectHeight 0, reserved 000000
- unit 139 (row131:Winged Runner):
    clean: animation 542, isSmall 0, attackEffect 8, attackHop 0, heavyImpact 0, palette 1, defeatSound 1, effectHeight 0, reserved 000000
    hack:  animation 542, isSmall 0, attackEffect 8, attackHop 0, heavyImpact 0, palette 4, defeatSound 1, effectHeight 0, reserved 000000
- unit 148 (row140:Skinwalker):
    clean: animation 551, isSmall 0, attackEffect 2, attackHop 4, heavyImpact 0, palette 4, defeatSound 1, effectHeight 0, reserved 000000
    hack:  animation 551, isSmall 0, attackEffect 2, attackHop 4, heavyImpact 0, palette 0, defeatSound 1, effectHeight 0, reserved 000000
- unit 193 (row185:Nue (clean name: Dragon)):
    clean: animation 526, isSmall 0, attackEffect 2, attackHop 5, heavyImpact 0, palette 4, defeatSound 2, effectHeight 0, reserved 000000
    hack:  animation 533, isSmall 0, attackEffect 2, attackHop 5, heavyImpact 0, palette 0, defeatSound 2, effectHeight 0, reserved 000000
- unit 202 (row194:Mini Death (clean name: Mini-Death)):
    clean: animation 543, isSmall 0, attackEffect 1, attackHop 5, heavyImpact 0, palette 4, defeatSound 1, effectHeight 0, reserved 000000
    hack:  animation 543, isSmall 0, attackEffect 1, attackHop 5, heavyImpact 0, palette 1, defeatSound 1, effectHeight 0, reserved 000000
- unit 330 (row322:Lizard Man):
    clean: animation 630, isSmall 0, attackEffect 0, attackHop 5, heavyImpact 0, palette 0, defeatSound 1, effectHeight 0, reserved 000000
    hack:  animation 630, isSmall 0, attackEffect 0, attackHop 5, heavyImpact 0, palette 5, defeatSound 1, effectHeight 0, reserved 000000

## BattleUnitWeaponKinds (0x12cad0, u16 x 112: item | kind<<9)
- [11] 15:Machete kind LIGHT_BLADE -> 16:Short Sword kind LIGHT_BLADE
- [12] 16:Short Sword kind LIGHT_BLADE -> 17:Hunter's Sword kind LIGHT_BLADE
- [13] 17:Hunter's Sword kind LIGHT_BLADE -> 18:Battle Rapier kind LIGHT_BLADE
- [14] 18:Battle Rapier kind LIGHT_BLADE -> 19:Master Rapier kind LIGHT_BLADE
- [15] 19:Master Rapier kind LIGHT_BLADE -> 20:Ninja Blade kind LIGHT_BLADE
- [16] 20:Ninja Blade kind LIGHT_BLADE -> 21:Swift Sword kind LIGHT_BLADE
- [17] 21:Swift Sword kind LIGHT_BLADE -> 22:Elven Rapier kind LIGHT_BLADE
- [18] 22:Elven Rapier kind LIGHT_BLADE -> 23:Assassin Blade kind LIGHT_BLADE
- [19] 23:Assassin Blade kind LIGHT_BLADE -> 24:Mystery Blade kind LIGHT_BLADE
- [20] 24:Mystery Blade kind LIGHT_BLADE -> 25:Kikuichimonji kind LIGHT_BLADE
- [21] 25:Kikuichimonji kind LIGHT_BLADE -> 26:Masamune kind LIGHT_BLADE
- [22] 26:Masamune kind LIGHT_BLADE -> 27:Bandit's Sword kind LIGHT_BLADE
- [23] 27:Bandit's Sword kind LIGHT_BLADE -> 31:Battle Axe kind AXE
- [24] 31:Battle Axe kind AXE -> 32:Broad Axe kind AXE
- [25] 32:Broad Axe kind AXE -> 33:Great Axe kind AXE
- [26] 33:Great Axe kind AXE -> 34:Dragon Axe kind AXE
- [27] 34:Dragon Axe kind AXE -> 35:Gigant Axe (clean name: Giant Axe) kind AXE
- [28] 35:Gigant Axe (clean name: Giant Axe) kind AXE -> 36:Vulcan Axe kind AXE
- [29] 36:Vulcan Axe kind AXE -> 37:Burning Axe kind AXE
- [30] 37:Burning Axe kind AXE -> 38:Demon Axe kind AXE
- [31] 38:Demon Axe kind AXE -> 43:Mace kind MACE
- [32] 43:Mace kind MACE -> 44:Heavy Mace kind MACE
- [33] 44:Heavy Mace kind MACE -> 45:Battle Mace kind MACE
- [34] 45:Battle Mace kind MACE -> 46:War Mace kind MACE
- [35] 46:War Mace kind MACE -> 47:Righteous Mace kind MACE
- [36] 47:Righteous Mace kind MACE -> 48:Grievous Mace kind MACE
- [37] 48:Grievous Mace kind MACE -> 49:Blessed Mace kind MACE
- [38] 49:Blessed Mace kind MACE -> 50:Wicked Mace kind MACE
- [39] 50:Wicked Mace kind MACE -> 51:Alecto's Mace (clean name: ?) kind MACE
- [52] 273:Mythril Blade kind LONG_SWORD -> 273:Mythril Blade kind LIGHT_BLADE
- [73] 296:Gaia's Staff (clean name: Gaia's Axe) kind AXE -> 296:Gaia's Staff (clean name: Gaia's Axe) kind STAFF
- [94] 319:Meditation Rod kind STAFF -> 319:Meditation Rod kind ANKH
- [95] 320:Matoi (clean name: Fireman's Pole) kind STAFF -> 320:Matoi (clean name: Fireman's Pole) kind ANKH

## SceneItems (0xf2204, s16 stream: header 0x4000+scene, flag; rows kind, point, flag, contents)
- 0xf23cc scene 80 (YampiDesertCaveGuardian) GROUND point 1 flag 0xf8b: contents 435:Mythril Silver -> 436:Dark Matter
- 0xf23e0 scene 81 (YampiDesertCaveCrystal) CHEST point 1 flag 0xf8c: contents 436:Dark Matter -> 7:Fire Brand
- 0xf275c scene 145 (TaopoSwampTearStones) GROUND point 101 flag 0xf64: contents 429:Tear Stone -> 430:Star Dust
- 0xf2840 scene 168 (AquaRockInsideWaterfall) CHEST point 100 flag 0xf72: contents 429:Tear Stone -> 430:Star Dust
- 0xf2980 scene 190 (AnkohlRuinsSecondFloor) CHEST point 1 flag 0xf7a: contents 311:Thanatos Mace -> 303:Tartarus Axe
- 0xf2a50 scene 202 (Lemuria) GROUND point 105 flag 0xfba: contents 417:Rusty Sword -> 419:Rusty Sword
- 0xf2a68 scene 202 (Lemuria) GROUND point 108 flag 0xfbd: contents 430:Star Dust -> 431:Sylph Feather
- 0xf2a90 scene 215 (GondowanSettlementCave) CHEST point 1 flag 0xfc0: contents 430:Star Dust -> 432:Dragon Skin
- 0xf2acc scene 234 (AttekaInlet) CHEST point 1 flag 0xfc4: contents 182:Vial -> 434:Golem Core
- 0xf2ad4 scene 234 (AttekaInlet) CHEST point 2 flag 0xfa7: contents 437:Orichalcum (clean name: Orihalcon) -> 435:Mythril Silver
- 0xf2af0 scene 236 (Contigo) GROUND point 3 flag 0xfc7: contents 240:Bramble Seed -> 434:Golem Core
- 0xf2bc0 scene 299 (TreasureIsleChests) CHEST point 11 flag 0xfdd: contents 422:Rusty Axe -> 311:Thanatos Mace
- 0xf2bc8 scene 299 (TreasureIsleChests) CHEST point 12 flag 0xfde: contents 430:Star Dust -> 432:Dragon Skin
- 0xf2be8 scene 301 (TreasureIsleGale) CHEST point 1 flag 0xfe0: contents 7:Fire Brand -> 436:Dark Matter
- 0xf2c84 scene 262 (JupiterLighthouseRightTowerUpper) CHEST point 1 flag 0xfec: contents 292:Phaeton's Blade -> 288:Sidereal Edge (clean name: Corsair's Edge)
- 0xf2d04 scene 266 (Loho) GROUND point 3 flag 0xff7: contents 434:Golem Core -> 435:Mythril Silver
- 0xf2d18 scene 270 (Prox) GROUND point 100 flag 0xff9: contents 436:Dark Matter -> 435:Mythril Silver
- 0xf2d9c scene 303 (AnemosInnerSanctumGate) CHEST point 100 flag 0xe04: contents 432:Dragon Skin -> 434:Golem Core
- 0xf2db0 scene 306 (AnemosInnerSanctumCrackedFloor) CHEST point 2 flag 0xe06: contents 437:Orichalcum (clean name: Orihalcon) -> 292:Phaeton's Blade
- 0xf2e10 scene 250 (TrialRoadGasp) CHEST point 100 flag 0xe5a: contents 188:Elixir -> 308:Hagbone Mace
- 0xf2e78 scene 2 (WorldMap) POND point 101 flag 0xe5c: contents 424:Rusty Mace -> 429:Tear Stone
- 0xf2e80 scene 2 (WorldMap) POND point 102 flag 0xe5d: contents 419:Rusty Sword -> 229:Lucky Medal
(table walked to 0xf2e98)

## SceneEncounterRules (0xee6d4, 8-byte rows: scene, entrance, flag, groundZone, secondZone)
- rule 179: scene 268 (NorthernReaches) entrance -1 flag -0x1 ground zone 91 second zone 0 -> scene 268 entrance -1 flag -0x1 ground zone 77 second zone 0

## WorldMapEncounterRules (0xeedbc, 8-byte rows: region, environment, flag, zone)
  * rule 44: region 16 env 11 flag -0x1 zone 78  -> region 16 env 11 flag -0x1 zone 91
  * rule 45: region 16 env 12 flag -0x1 zone 79  -> region 16 env 12 flag -0x1 zone 91


Notes on the tables above
- Djinn: all 72 real Djinn rows changed (rows 0-17 of each element); abilityId unchanged everywhere. Row 79 is not an
  edit: its last 8 bytes are the start of text bank 1 (see summary 8). Rows 18, 19, 38, 39, 58, 59, 78 unchanged.
- EnemyElementPresetTable: 46 of 48 rows changed (all but 0 and 1). Presets 2-42 have the same new values as the
  first game's hack (docs/reloaded/tbs-data.md). Element order of columns taken from array order (UNCONFIRMED).
- CharacterLevelExpTable (8 x 99 u32): character 7 (Piers, by table order; UNCONFIRMED name) entries for levels 3-100
  all changed, slightly lower: (level: clean -> hack) 3: 33 -> 32; 5: 198 -> 193; 10: 2414 -> 2293; 20: 30425 ->
  27234; 30: 123416 -> 118853; 50: 1137027 -> 1131905; 70: 3976186 -> 3941888; 90: 7004606 -> 6965315; 99: 8367395 ->
  8325857; 100: 8518816 -> 8477028. Character 5: one entry, level 5: 158 -> 267 (its neighbours 76 and 297 are
  unchanged, so this may be a slip in the hack). Characters 0-4 and 6 identical. Full values: tables.txt.
- ItemRareItemCounters: new counter numbers 260-266 for seven items (clean values are "counter + 1" up to the game's
  ITEM_COUNTER_COUNT); how the hack's code treats numbers this high is UNCONFIRMED (code question).
- AbilityBattleEffects value = effect | variant << 12; names from include/battle_effect/battle_effect_ids.h.
- BattleSprites: enemy rows 74/75 (clean "Champa 2/3", now Crab / Pebble Crab) use sprite 541 BATTLE_BLUE_CRAB
  (was 574 BATTLE_SEA_FIGHTER), and that sprite's scale was cut to 168/256; row 185 (Dragon -> Nue) uses sprite 533
  BATTLE_RED_BEAST (was 526 BATTLE_BLUE_DRAGON); the rest are palette changes.
- BattleUnitWeaponKinds: entry for 15 Machete removed (rows 11-39 shifted up by one), 51 Alecto's Mace added as a
  mace; 273 Mythril Blade long sword -> light blade; 296 Gaia's Axe/Staff axe -> staff; 319 Meditation Rod and
  320 Fireman's Pole/Matoi staff -> ankh.
- Formations: 257 of 660 rows changed, every one in 251-628 (the random-encounter formations); 202 change which
  enemies appear, 235 change min/max counts, 61 change the layout byte (0 -> 2 mostly). Typical: a second enemy kind
  added, "x0-1" made "x1-1" or "x1-2", weak early enemies replaced by later ones. Twelve examples (enemy = table row):
    251: Wild Wolf x1-1 -> Wild Wolf x1-1 + Amaze x1-1
    255: Wild Wolf x1-1, Punch Ant x1-2 -> Wild Wolf x1-1, Punch Ant x0-2
    273: Skeleton x1-1, Ghost x0-1 -> Skeleton x1-1, Ghost x1-2
    275: Mini-Goblin x1-1 -> Mini-Goblin x1-3
    276: Mini-Goblin x1-1, Angle Worm x0-2 -> Mini-Goblin x1-2, Rat Soldier x1-1
    283: Mini-Goblin x1-1, Angle Worm x0-1 (layout 0) -> Troll x1-1, Rat x1-2 (layout 2)
    287: Will Head x1-2 -> Skeleton x1-1, Drone Bee x1-2 (layout 2)
    468: Turtle Dragon x1-1, Hydra x1-1 -> Turtle Dragon x1-1, Gillman x0-1, Nightmare x0-1 (layout 2)
    473: Talon Runner x1-2, Pteranodon x0-1 -> Slayer x1-3
    622: Grave Wight x1-1, Bombander x0-1 -> Spirit Army x1-1, Sky Dragon x1-2 (layout 2)
    625: Sky Dragon x1-1, Grave Wight x0-2 -> Bombander x1-1, Spirit Army x1-1, Sky Dragon x0-1
    628: Mad Demon x2-2 -> Mad Demon x1-1, Aeshma x1-1
  All 257: agentE/formations.txt. Boss and Djinn formations (0-250, 629-659) are untouched.
- SceneEncounterRules rule 179 (NorthernReaches): ground zone 91 -> 77. WorldMapEncounterRules rules 44/45
  (region 16, environments 11/12): zone 78 / 79 -> 91 / 91.
- Not changed at all: ElementPowerResistCurve, ExperienceOneTenth, InnPricesPerGuest, SanctumServiceTunes,
  BattleFormationExcludedEnemies (no run there), TextMessageModels.

## UNCONFIRMED
- Contents of the leftover bytes after the moved text in three fills (0xc7f7a, 0x1abced, 0x1b725e); 0x107d1b is stale text.
- Which editor wrote the free list; whether the game reads ResourceDirectoryTable[0].
- Meaning of the 0xfb0000 byte table and of [r6+0x42] in the success-rate routine.
- Which map places the two re-regioned world-map patches are; why GabombaCatacombs' freed tail is listed as
  0xf0401c/15 while my decoder ends the new stream at 0xf03ffa (the stream decodes to the full 6016 bytes either way).
- Preset element column order; character order in the EXP table.
- No check was made that the Djinn battle scripts for Mud/Chill match the swap.
