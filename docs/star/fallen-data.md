<!-- Read out of Golden Sun: Fallen Star (VanishMantle's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Fallen & Risen Star pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun: Fallen Star (VanishMantle) vs clean TBS (EN): data and scene changes

## Summary
- Clean ROM = baserom.gba = out/tbs-en/tbs-en.gba (cmp identical). In the first 8 MB, 215,890 bytes differ in 610 runs (gaps of 16 or fewer merged). Almost all of that volume is NOT new content: it is 32 recompressed scene overlays and moved text.
- **Scene overlays: no change at all.** 32 of the 96 overlays were recompressed by the hack's editor (11 of them moved); every one decompresses to exactly the clean bytes. The other 64 are byte-identical. No chest, encounter, boss formation, script constant, scene code or text number differs in any scene.
- **Text: 301 messages differ**, all in banks 0-6 (messages 23-1624): item descriptions 125, ability names 84, item names 37, ability descriptions 30, enemy names 23, other 2 (save messages turned into a version banner). Class names 0, Djinn names 0, dialogue 0. Huffman models untouched.
- **Big tables (rows changed):** items 170 of 324, abilities 201 of 519, enemies 156 of 165, classes 36 of 203, characters 2 of 8.
- **Small tables changed:** Formations 26 rows (new superboss parties in rows 291-301), BattleSprites 35 rows, AbilityBattleEffects 80 rows (all were 0), SummonDefinitionTable 8 rows (tier 3 needs 4 Djinn, tier 4 needs 7), CharacterLevelExpTable 102 words (levels 35 or 36 to 55, values look damaged), ItemRareItemStockIndex 23 entries.
- **Unchanged (byte-identical):** DjinnDefinitionTable rows 0-78, EnemyElementPresetTable, ShopStockTable, all encounter tables (EncounterZones, SceneEncounterRules, WorldMapEncounterRules, EncounterDjinnBattles, EncounterBattleMusic), ItemIcons and PsynergyIcons (tables and pictures), the world map (0x337104-0x420000), AbilityStaging, and everything from 0 to 0x38434 except one relocated overlay.
- **Code:** exactly one patch, 5 bytes at 0xadb2c in mnDjinnMenuRunPreview; it looks like a "9999 HP/PP" patch written for another ROM applied at the wrong place (it only breaks a text colour). No other code byte differs.
- **Beyond 8 MB:** all zero except 87 bytes of ASCII at 0xfffd80-0xfffdd6: "The 9999 HP and PP patch was created by Salanewt in 2012, thank you for using my patch!". Nothing points at it.
- Side damage by the editor (it treats trailing zero bytes of tables as free space): the last 8 bytes of DjinnDefinitionTable row 79, the last 4 bytes of MapScreenAreaMarkers, and the last 12 bytes of CreditsFont now hold text bytes.
- Files (all in (working files, not kept)/): text_changes.tsv, overlays.txt, report.md, runs_all.txt (all 610 runs with symbols), classify.txt (runs of 64+ classified), tables2.txt, sprites.txt, ovl_summary.txt, ov/<Name>.clean.bin and .hack.bin; scripts ovlall.py, classify.py, tables2.py, textdiff.py.

## 1. Changed runs

### 1.1 What the 610 runs are
| where | runs | what |
|---|---|---|
| Text archive 0x38434-0x3b660 and TextMessageBanks 0x736b8 | 25 | text payloads rewritten, length tables edited, 7 bank pointers repointed (19 bytes) |
| Linker fill gaps (clean: all zero) at 0x1404c, 0x7396c, 0x89624, 0xa0284, 0xaf314, 0xb4ac4, 0xef054, 0xf1a64, 0xf3ab0, 0xf5428, 0xf8740, 0x184698 | 12 | relocated text payloads and relocated compressed overlays, plus dead older copies |
| CharacterLevelExpTable, ItemRareItemStockIndex, ItemDefinitionTable, AbilityDefinitions, EnemyDefinitions, CharacterDefinitionTable, SummonDefinitionTable, ClassDefinitionTable | about 500 | table edits (sections 4 and 5) |
| AbilityBattleEffects, Formations, BattleSprites | 40 | table edits (section 4) |
| mnDjinnMenuRunPreview+0x458 (0xadb2c) | 1 | the only code change (1.4) |
| ResourceDirectoryTable 0x320000 | 4 | entry 0 = the editor's free-space list pointer; 11 overlay pointers |
| Overlay area 0x779188-0x7fd492 | about 45 | recompressed overlays, one text bank, dead copies |
Evidence: runs_all.txt (map.py over the ELF's symbols); classify.txt lays every run of 64+ bytes against the live text banks, the live overlays (from the hack's own pointer tables) and the free-space list.

### 1.2 Text banks (banks.py; models 0x37464-0x38433 identical, so the original Huffman trees are used)
| bank (messages) | clean payload | hack payload | size |
|---|---|---|---|
| 0 (0-255) | 0x038434 | 0x7969ec (inside the old OverlayLogRoomsA place) | 2003 -> 2827 |
| 1 (256-511) | 0x038d07 | 0x0a0284 (4 bytes before the fill after MapScreenAreaMarkers) | 2067 -> 2649 |
| 2 (512-767) | 0x03961a | 0x038434 (bank 0's old place) | 1526 -> 1666 |
| 3 (768-1023) | 0x039d10 | 0x038d07 (bank 1's old place) | 1239 -> 1545 |
| 4 (1024-1279) | 0x03a2e7 | 0x0b4ac4 (fill after InnPricesPerGuest) | 915 -> 1103 |
| 5 (1280-1535) | 0x03a77a | 0x0f5428 (fill after LuckyDiceRowDepths) | 2580 -> 2941 |
| 6 (1536-1791) | 0x03b28e | 0x0f3ab0 (fill after TitlePaletteFadeChannelCurveContrast) | 889 -> 971 |
Banks 7-41 are identical and unmoved. Length tables stay in place (edited). All 10,723 hack messages decode with no error.

### 1.3 Runs of 64 bytes or more outside the big tables
| offset (len) | clean (symbol) | hack |
|---|---|---|
| 0x01404d (3346) | fill after MapsTail | LIVE overlay TimberRoomsBc, recompressed (0x1404c-0x14d60) |
| 0x038434 (1999) | text bank 0 | LIVE bank 2 payload (to 0x38ab6), then dead bytes (free-listed) |
| 0x038c7d (2278) | bank 0 length table, bank 1 payload | bank 0 lengths; LIVE bank 3 payload 0x38d07-0x39310; LIVE free-space list 0x39310-0x394ac (1.5); bank 1 lengths |
| 0x03958c (68) | bank 1 length table | edited lengths |
| 0x03960e (1537) | bank 2 payload | LIVE overlay IncreaseItemAndLevel 0x3961a-0x39c0a (a debug overlay parked in the text area) |
| 0x039ced (1257) | bank 2 lengths, bank 3 payload | lengths; dead text 0x39d10-0x3a0b6; LIVE overlay GomaCavePond 0x3a0b6-0x3a1d6 |
| 0x03a2df (928) | bank 3 lengths, bank 4 payload | lengths; dead text (free-listed) |
| 0x03a76d (2592) | bank 4 lengths, bank 5 payload | lengths; dead older copy of bank 1 (free-listed) |
| 0x07396d (11414) | fill after WindowSpritePointerTiles | LIVE overlay LogRoomsA 0x7396c-0x76604 |
| 0x07a8b8.. (5 runs of 79-83) | CharacterLevelExpTable | table edit (4.5) |
| 0x089624 (2524) | last 8 bytes of DjinnDefinitionTable + fill | dead older copy of bank 1 (free-listed). Overwrites row 79's stats (1.6) |
| 0x0a0284 (2649) | last 4 bytes of MapScreenAreaMarkers + fill | LIVE bank 1 payload |
| 0x0af315 (3288) | fill after DjinnFiguresSpriteIds | LIVE overlay Lalivero |
| 0x0b4ac4 (1337) | fill after InnPricesPerGuest | LIVE bank 4 payload (to 0xb4f13) + a dead older free-space list |
| 0x0c31dc (65) | AbilityBattleEffects (zeros) | table edit: new effect words (4.6) |
| 0x0c6e69 (123) | Formations | table edit (4.3) |
| 0x0ef055 (3965) | fill after BlitterImmediatePowers | LIVE overlay LemurianShip |
| 0x0f1a64 (1436) | last 12 bytes of CreditsFont + fill | dead older copy of bank 3 (free-listed) |
| 0x0f3ab0 (1357) | fill | LIVE bank 6 payload (to 0xf3e7b) + dead older free-space list |
| 0x0f5428 (3018) | fill | LIVE bank 5 payload (to 0xf5fa5) + dead older free-space list |
| 0x0f8740 (2235) | fill after LuckyWheelsTitleLetterWidths | dead older copy of bank 1 (free-listed) |
| 0x184698 (2396) | fill after SongSeUnusedSparklingLettering | dead older copy of bank 1 (free-listed) |
| 0x779274 (878), 0x7796c2 (4323) | OverlayTitle, OverlayFileScreen | same overlays recompressed in place |
| 0x77a9b3 (39192) | OverlayWorldMap .. OverlayVale | WorldMap in place; ValePrologue now at 0x77dc34; Vale at 0x78082a; 232 dead bytes between |
| 0x784360 (7296), 0x78b2ac (5255), 0x78c81e (5123), 0x7937dd (373), 0x79398a (4328) | ValePlaza, SolSanctumLunaSolRooms, SolSanctumStatue, Vault | same overlays recompressed in place |
| 0x794ac0 (11220) | OverlayLogRoomsA | LIVE overlay BabiLighthouse 0x794ac0-0x7969ec; LIVE text bank 0 payload 0x7969ec-0x7974f7; dead bytes |
| 0x7977ab (4055) | StoneRooms, VaultRevisit | StoneRooms in place; VaultRevisit now at 0x79798c |
| 0x79999e (256) | OverlayGomaCavePond | LIVE overlay TestScenes (0x799998) |
| 0x799bd4 (112), 0x799cc4 (3548) | GomaCavePillar | recompressed in place |
| 0x7a739f (6299), 0x7a8c8c (5952), 0x7aa4cd (7569) | Imil, ImilFuchinFalls, MercuryLighthouseEntrance | recompressed in place |
| 0x7d647d (4565) | TolbiGames | recompressed in place |
| 0x7ebe52 (144), 0x7ebef7 (672), 0x7ec23c (1799), 0x7ec9ee (1693), 0x7ed1ae (8856) | Suhalla, TimberRoomsA, SuhallaGate, TunnelRuins | recompressed in place |
| 0x7f2230 (3228) | old OverlayTimberRoomsBc place | DEAD: an earlier recompression of TimberRoomsBc (decodes from 0x7f21b8 to the clean overlay); area is free-listed |
| 0x7f2fab (29836) | VenusLighthouse, VenusLighthouseAerie | both recompressed in place |
| 0x7fb5b1 (4130) | BattleArena | recompressed in place |
| 0x7fc618 (260) | old OverlayTestScenes place | dead bytes (free-listed) |
| 0x7fcdb0 (1762) | MenuTest | recompressed in place |
No run is graphics, icons, sound or new code. The clean overlays left behind at 0x7ef4f4 (BabiLighthouse), 0x7f148c (Lalivero), 0x7fa4ec (LemurianShip), 0x7fc720 (IncreaseItemAndLevel) are untouched but no longer pointed at.

### 1.4 The one code change (0xadb2c, mnDjinnMenuRunPreview, games/tbs/src/menu/menu_djinn_preview.c lines 227-230)
Clean: `00 2b 03 d1 02 20` = `cmp r3,#0; bne skip; movs r0,#2` then `bl mnTextSetColorStub`.
Hack: `9c 20 80 01 0f 20` = `movs r0,#0x9c; lsls r0,r0,#6; movs r0,#15` then the same `bl`.
Pseudo-C: `if ((menu->pairEntries[0] & DJINN_ENTRY_IS_SET) == 0) mnTextSetColorStub(TEXT_COLOR_RED);` became `mnTextSetColorStub(15);` always. Effect: in the Djinn give/trade/set preview the first Djinni's name is no longer drawn red when it is on standby (colour 15 is what the line before already sets).
0x9c << 6 = 0x2700 and + 15 = 9999, so these five bytes are the start of "load 9999" from the 9999 HP/PP patch whose credit is at 0xfffd80. That the patch was made for a different ROM and landed on unrelated code here is UNCONFIRMED (inferred from the constant); what is proved is that no HP/PP cap code changed anywhere, so the patch does nothing useful in this ROM. Do not carry it over.

### 1.5 The editor's free-space list
ResourceDirectoryTable[0] (clean 0x08000000) = 0x08039310. At 0x39310: 51 pairs (address, size) sorted by size, ended by ff ff ff 7f; address high byte 0x18 = inside the text or overlay areas, 0x08 = other ROM space. It matches the holes found (old bank places, old overlay places, 0x7fd4bc to 0x2000000). Older dead copies of the list sit after banks 4, 5 and 6. Same bookkeeping as in Golden Sun Reloaded (docs/reloaded/tbs-data.md 1.1), so the same editor; which editor is UNCONFIRMED. Note the pair order here is (address, size).

### 1.6 Side damage (real data bytes the editor took for free space)
- DjinnDefinitionTable row 79 (Jupiter spare 19, ability 379): bytes 4-11 (hp, pp, attack, defense, agility, luck, 2 reserved) 00.. -> 5a b8 33 ae c1 32 46 14 (text bytes: hp 90, pp -72, attack 51, defense -82, agility -63, luck 50). Rows 0-78 identical. Not a design change; ignore.
- MapScreenAreaMarkers: the word after the closing -1 (0xa0284) 0 -> 0xae33b85a. The table ends at -1; whether the second word of the closing row is ever read is UNCONFIRMED.
- CreditsFont: last 12 bytes (0xf1a64-0xf1a6f, the end of the 1bpp font) now hold text bytes. Visible only if the last glyphs are drawn; UNCONFIRMED.

## 2. Text (text_changes.tsv; decoder agentC/textdec.py, reproduces en.po on the clean ROM)
301 messages differ; the highest is 1624. Messages 10724 and up "differ" only because they do not exist (they read past the archive).
| group (range; index = message - base) | changed |
|---|---|
| other: 23 MsgGameSaved "Your game was saved." -> "Playing Ver 1. 0. 1. s "; 26 MsgSaving "Saving..." -> "Fallen Star..." | 2 |
| item descriptions (117-385, MsgItemPlainName + item) | 125 |
| item names (386-654, MsgItemName + item) | 37 |
| enemy names (655-818, MsgEnemyName + row) | 23 |
| ability names (819-1337, MsgAbilityName + ability) | 84 |
| Djinn names (1119-1198) | 0 |
| ability descriptions (1338-1856) | 30 |
| class names (1857-2059) | 0 |
| battle/menu text, dialogue (2060 and up) | 0 |
Highlights:
- Item descriptions now state effects: "Long Sword: Shatter Chance, 15", "Armor: Boosts HP but Lowers Agi", "Robe: PP Regen & Boosts Luck", "Shield: Grants Radiant Field", "Replenishes 50 HP and Heals Poison" (Herb), 353 "Reduces monster encounters" -> "Party recovers 30 percent of their HP."
- New items where clean had "?": 12 Sun Crest, 13 Masamune, 28 Forming Edge, 39 Cinder, 51 Ice Cap, 114-117 Fallen Venus/Mars/Jupiter/Mercury, 173 Broken, 174-177 Genji Shield/Helmet/Armor/Gauntlet, 179 Bone Anchor, 190 Elixer, 197 Psyphon Plume, 198 Antidote, 208-211 Broke Venus/Mercury/Mars/Jupiter, 253 Vortex Ring, 254 Tidal Ring, 255 Turtle Boots, 260 Glaive Ring, 261 Phoenix Ring.
- Item renames: 82 Dragon Scales -> Dragon Skin, 123 Dragon Shield -> Basilisk Shield, 124 Earth Shield -> Dragon Scales, 134 Aura Gloves -> Eidolon Brace, 187 Antidote -> Psy Shard, 188 Elixir -> Water of Life, 189 Water of Life -> Water of Aleph, 236 Sacred Feather -> Sacred Water, 259 Turtle Boots -> Atlanta's Leaf, 266 Unicorn Ring -> Ivy Ring.
- Enemy rows renamed: 0 ??? -> Kain, 2 Vermin -> Gnome Mage, 46 Gnome Mage -> ???, 53 Grisly -> Fuhjin, 78 Salamander -> Luna, 80 Thunder Lizard -> Jupiter Spirit, 86 Hobgoblin -> Venus Soul, 90 Gryphon -> Grisly, 92 Wise Gryphon -> Teruko, 95 Grand Golem -> Venus Spirit, 97 Cerebus -> Shade, 101 Raging Rock -> Salamander, 102 Chimera -> Mars Soul, 104 ? -> Mars Spirit, 109 Zombie -> Lizard Guard, 110-112 ? -> Raziel, Auronymous, Kyouzan, 121 Lizard King -> Mercury Soul, 132 Doodle Bug -> Mystery Dragon, 134 Poison Toad -> Alice, 135 ? -> Mercury Spirit, 149 Mimic -> Jupiter Soul.
- New abilities where clean had "?": 18-23 Earth Glaives, Sand Blades, Soul Grasp, Venom Cloud, Earth Glaive, Legacy; 39-42 Prism Veil, Aqua Rift, Living Water, Rift; 60-65 Dragon Arte, Phoenix Soul, Solar Flash, Ether Flames, Solar Ray, Ember Wraith; 81-89 Air Render, Haste, Rending Shadow, Void Vortex, Fulmination, Void Lightning, Valkyrie, Gravitation, Supersonic Gale; 130-139 Astral Line, Terra Wraith, Spirit Surge, Torrent, Storm Tempest, Lost Souls, Arcana, Magna, Fortuna, Divina; 151-155 Sacred Water, Shatter, Numbing Strike, Ruin, Rending Edge; 159 Sacred Ashe; 197-209 Frostbite Pinion ... Psyphon Feather; 239 Radiant Field; 259 Psy Shard; 266 Elixer; 271-287 Water of Anemos, Draw Out, Calamity, Fissure, Mourning Blade, Black Feathers, Life Render, Soul Void, Perish Blade, Alpha, Beta, Gamma, Delta, Heat Field, Ashe Flames, Pirate Brand, Cutlass; 295-299 Phoenix Ashe, Zero Degree, Breeze Bite, Singe, Solar; 419 Poison Gas; 448 Soul Search; 449 Killing Strike. Renames: 257 Elixir -> Water of Life, 258 Water of Life -> Ring of Life.

## 3. Scene overlays (overlays.txt, ovl_summary.txt)
Method: for each OverlayId (ResourceDirectoryTable entries 879-974) take the pointer from each ROM, decompress (agentE/ovl.py, both stream kinds), undo the BL filter. Check: all 96 clean results equal out/tbs-en/overlays/<Name>.bin.
- 64 overlays: compressed bytes identical, same address.
- 32 overlays recompressed (the editor always writes stream kind 0 and packs a little tighter, so the bytes differ from the first literal on): Title, FileScreen, WorldMap, ValePrologue, Vale, ValePlaza, SolSanctumLunaSolRooms, SolSanctumStatue, Vault, LogRoomsA, StoneRooms, VaultRevisit, GomaCavePond, GomaCavePillar, Imil, ImilFuchinFalls, MercuryLighthouseEntrance, TolbiGames, Suhalla, TimberRoomsA, SuhallaGate, TunnelRuins, BabiLighthouse, Lalivero, TimberRoomsBc, VenusLighthouse, VenusLighthouseAerie, LemurianShip, BattleArena, TestScenes, IncreaseItemAndLevel, MenuTest.
- **Every one of the 32 decompresses to the same length and the same bytes as clean: 0 bytes differ.** So there is nothing to report per symbol: no scene's code, chest or spot item, encounter, boss formation, script constant or text number changed.
- 11 were moved (new pointer): ValePrologue 0x77dd1c -> 0x77dc34, Vale 0x780898 -> 0x78082a, LogRoomsA 0x794ac0 -> 0x07396c, VaultRevisit 0x797990 -> 0x79798c, GomaCavePond 0x799998 -> 0x03a0b6, BabiLighthouse 0x7ef4f4 -> 0x794ac0, Lalivero 0x7f148c -> 0x0af314, TimberRoomsBc 0x7f21b8 -> 0x01404c, LemurianShip 0x7fa4ec -> 0x0ef054, TestScenes 0x7fc618 -> 0x799998, IncreaseItemAndLevel 0x7fc720 -> 0x03961a.
- Why the editor rewrote them is UNCONFIRMED (most likely it re-saves scene code it has opened). The hack's new bosses therefore reach the player only through data: formation rows that existing scenes and encounter tables already name (4.3).

## 4. Small tables
### 4.1 Unchanged
DjinnDefinitionTable rows 0-78 (row 79 see 1.6), EnemyElementPresetTable, ShopStockTable, SanctumServiceTunes, InnPricesPerGuest, EncounterZones, SceneEncounterRules, WorldMapEncounterRules, EncounterDjinnBattles, EncounterBattleMusic, SummonOrderList, ClassSeriesByElements, ElementPowerResistByLevel, ElementPowerResistCurve, CharacterNewGameIds, AbilityStaging (0xc35bc-0xc5c38), ItemIcons and PsynergyIcons pointer tables and all icon pictures (0x29ee4-0x36108: no icon changed or added), world map picture and blocks (0x337104-0x420000).

### 4.2 SummonDefinitionTable (0x84a9c; Djinn needed Venus/Mercury/Mars/Jupiter)
Cybele 3 -> 4 Venus, Neptune 3 -> 4 Mercury, Tiamat 3 -> 4 Mars, Procne 3 -> 4 Jupiter; Judgment 4 -> 7 Venus, Boreas 4 -> 7 Mercury, Meteor 4 -> 7 Mars, Thor 4 -> 7 Jupiter. Rows 0-7 unchanged.

### 4.3 Formations (0xc5c38, 26 of 380 rows; names are each ROM's own name for the enemy row)
Re-pointing after enemy rows were reused:
- 20, 26, 31: Vermin row 2 -> row 1 (row 2 is now Gnome Mage).
- 225, 226, 227, 231: Gnome Mage row 46 -> row 2.
- 165, 166, 167: Salamander row 78 -> row 101 (row 78 is now Luna).
- 107: Lizard Man (row 119) x1 -> Lizard Guard (row 109) x1.
- 337: second kind Grand Golem (95) -> Fenrir (98); 341: Thunder Lizard (80) -> Earth Lizard (79); 342: Grand Golem (95) -> Wild Gryphon (91); 344: Thunder Lizard (80) -> Earth Lizard (79); 357: Mimic row 149 -> row 148.
New boss parties (layout, then kind x count):
- 291: layout 2; Venus Spirit (95) x1, Venus Soul (86) x2 [was Hobgoblin x1, Virago x2]
- 292: layout 0 -> 2; Mars Spirit (104) x1, Mars Soul (102) x2 [was Grisly x2, Succubus x1]
- 293: layout 2; Jupiter Spirit (80) x1, Jupiter Soul (149) x2 [was Lich x1, Fiendish Ghoul x2]
- 294: layout 0 -> 2; Mercury Spirit (135) x1, Mercury Soul (121) x2 [was Gryphon x2]
- 295: layout 0; Bat (4) x1, Kain (0) x1, Gnome Wizard (47) x1 [was empty]
- 296: layout 2 -> 0; Alice (134) x1, Luna (78) x1, Teruko (92) x1 [was Lizard King, Harridan, Stone Soldier x2]
- 297: Mystery Man (114) x1, Mystery Woman (117) x1 [was Chimera x2]
- 298: Mystery Dragon (132) x1 [was Earth Lizard x2]
- 300: layout 2; Raziel (110) x1, Kain (0) x1, Fuhjin (53) x1 [was Poison Toad x1, Thunder Lizard x2]
- 301: Auronymous (111) x1, Kyouzan (112) x1 [was Cerebus x2]
Which scene or zone calls rows 291-301 was not traced here (the encounter tables and scenes are unchanged, so they are whatever used those rows before).

### 4.4 The new and reused enemy rows (from EnemyDefinitions; level, HP, PP, attack, defense, agility, luck, turns)
All the bosses are level 50, HP 32000, 2 turns, experience 0:
- 0 Kain: PP 5000, 637/245/700/60; coins 200; drops Psyphon Plume (197); Alpha, Beta, Gamma, Delta, Pure Wish, Spark Plasma, Inferno, Stone Spire
- 53 Fuhjin: PP 7000, 523/120/800/42; Void Lightning, Valkyrie, Gravitation, Supersonic Gale, Tempest, Air Render, Fulmination, Void Vortex. Row 90 "Grisly" has the same set (attack 213).
- 78 Luna: PP 6000, 521/122/90/60; drops Masamune (7); Burning Brand, Illusion Flame, Seething Cloud, Acid Flames, Inferno, Protector, Annihilation, Planet Diver
- 92 Teruko: PP 0, 254/200/320/60; Ice Vortex, Dream Flare, Heaven's Brand, Grand Gale, Meteor, Boreas, Judgment, Thor
- 134 Alice: PP 8000, 397/89/182/60; Frostbite Pinion, Reverse, Cleansing, Mercury Rush, Freeze Prism, Froth Spiral, Rift, Glacier
- 110 Raziel: PP 4000, 812/145/134/60; drops Genji Armor; Perish Blade, Soul Void, Life Render, Black Feathers, Annihilation, Death Plunge, Haunt, Curse
- 111 Auronymous: PP 4000, 922/248/578/43; drops Genji Gauntlet; Draw Out, Calamity, Fissure, Mourning Blade, Planet Diver, Quick Strike, Ragnarok, Pure Ply
- 112 Kyouzan: PP 7000, 743/342/439/35; drops Psyphon Plume; Arcana, Magna, Fortuna, Divina, Pyroclasm, Nettle, Angel Spear, Froth Spiral
- 132 Mystery Dragon: PP 7000, 1280/389/863/50; drops Genji Helmet; Outer Space, Severe Blow, Evil Blessing, Dragon Driver, Break, Drain Fang, Deadly Gas, Annihilation
- 95 Venus Spirit (drops Sun Crest 12), 104 Mars Spirit (attack 1152; drops Cinder 39), 80 Jupiter Spirit (drops Forming Edge 28), 135 Mercury Spirit (PP 10000; drops Ice Cap 51); 86 Venus Soul, 102 Mars Soul, 149 Jupiter Soul, 121 Mercury Soul (each uses its element's four summons).
- Ordinary: 2 Gnome Mage (level 18, HP 500), 46 "???" (same stats), 101 Salamander (level 15, HP 340), 109 Lizard Guard (level 12, HP 840, 2 turns). Full lines: Appendix A in report.md.

### 4.5 CharacterLevelExpTable (0x7a830; word [character * 99 + level - 1])
102 words changed: Isaac levels 35-55 and 70, Garet, Ivan, Mia and Felix levels 36-55. Pattern (Isaac): L35 232463 -> 238463, L36 262429 -> 624012, then L37-L50 are the clean value with its last two digits cut off (295691 -> 2956 ... 1171738 -> 11717), then L51-L55 = 8294967 (Garet L54 8226562, L55 8255033); Isaac L70 3898601 -> 3937500. Jenna, Sheba, Piers untouched. The table is no longer rising (L36 needs 624012, L37 needs 2956), which reads as editor damage or a crude level-36 wall; intent UNCONFIRMED. Full list in Appendix A.

### 4.6 AbilityBattleEffects (0xc2da0): 80 abilities, all were 0
Word = effect id | variant << 12, plus 0x4000 EFFECT_BY_ID_RANGE, 0x8000 EFFECT_SUMMON, 0x80000 EFFECT_VIEW_REVERSED.
18 Earth Glaives 0x1140; 19 Sand Blades 0x36; 20 Soul Grasp 0x27; 21 Venom Cloud 0x2020; 22 Earth Glaive 0x3140; 23 Legacy 0x80197; 39 Prism Veil 0x2d; 40 Aqua Rift 0x203f; 41 Living Water 0x20cf; 42 Rift 0xd1; 60 Dragon Arte 0x31; 61 Phoenix Soul 0x200c; 62 Solar Flash 0x20d6; 63 Ether Flames 0x2040; 64 Solar Ray 0xd4; 65 Ember Wraith 0x4087; 81 Air Render 0x3136; 82 Haste 0x20d8; 83 Rending Shadow 0x41; 84 Void Vortex 0x4082; 85 Fulmination 0x2195; 86 Void Lightning 0x2012; 87 Valkyrie 0x4084; 88 Gravitation 0x30cb; 89 Supersonic Gale 0x136; 130 Astral Line 0x3e; 131 Terra Wraith 0x406f; 132 Spirit Surge 0x2c; 133 Torrent 0x80191; 134 Storm Tempest 0x4012; 135 Lost Souls 0x27; 136 Arcana 0x3042; 137 Magna 0x4068; 138 Fortuna 0x4086; 139 Divina 0x407b; 151 Sacred Water 0x16; 152 Shatter 0x1d; 153 Numbing Strike 0x24; 154 Ruin 0x26; 155 Rending Edge 0x1b; 159 Sacred Ashe 0xd4; 197 Frostbite Pinion 0x4074; 198 Cleansing 0x3042; 199 Reverse 0x200a; 200 Mercury Rush 0x4072; 201 Burning Brand 0x4079; 202 Illusion Flame 0x407a; 203 Seething Cloud 0x4081; 204 Acid Flames 0x80194; 205 Ice Vortex 0x80192; 206 Heaven's Brand 0x3d; 207 Dream Flare 0x2190; 208 Grand Gale 0x2014; 209 Psyphon Feather 0x4083; 239 Radiant Field 0x201c; 259 Psy Shard 0xd4; 266 Elixer 0x1018; 271 Water of Anemos 0x2009; 272 Draw Out 0x80181; 273 Calamity 0x8180; 274 Fissure 0x80003; 275 Mourning Blade 0x34; 276 Black Feathers 0x80193; 277 Life Render 0x4070; 278 Soul Void 0x4070; 279 Perish Blade 0x4071; 280 Alpha 0x4068; 281 Beta 0x406a; 282 Gamma 0x4069; 283 Delta 0x30d1; 284 Heat Field 0xd5; 285 Ashe Flames 0x80190; 286 Pirate Brand 0x34; 287 Cutlass 0x41; 295 Phoenix Ashe 0x200c; 296 Zero Degree 0x80192; 297 Breeze Bite 0x144; 298 Singe 0x152; 299 Solar 0x19; 449 Killing Strike 0x213d.
Effect ids (battle_effect_ids.h): 3 GAIA, 9 DOUSE, 10 FROTH, 12 FIRE, 18 PLASMA, 20 WHIRLWIND, 22 PLY, 24 CURE_POISON, 25 REVIVE, 27 DULL, 28 GUARD, 29 IMPAIR, 32 TAINT, 36 PARALYZE, 38 BIND, 39 HAUNT, 44 REGENERATE, 45 REFLECT, 49 DRAGON_CLOUD, 52 QUICK_STRIKE, 54 SHURIKEN, 61 TITAN_BLADE, 62 SHINING_STAR, 63 BLIZZARD, 64 DEMON_FIRE, 65 VORPAL_SLASH, 66 DROWN, 203 GROUND, 207 HAIL, 209 DEW, 212 PSY_CRYSTAL, 213 FLASH, 214 TORCH, 216 ZEPHYR, 310 RAPID_SMASH, 317 BEAR_CLAW, 320 UNDEAD_SWORD, 324 ELECTRIC_BITE, 338 DYNAMITE, 384 OUTER_SPACE, 385 DRAGON_DRIVER, 400-405 FIRE/WATER/ICE/DARK/ACID/STORM_BLESSING, 407 DEADLY_GAS; with 0x4000 the number (104-135) is one of the weapon-unleash range effects.

### 4.7 BattleSprites (0xc7420; row = 8 + enemy row; 35 rows)
Animation = sprite id. New looks: 0 Kain 0 -> 480 (SPRITE_ISAAC_MACHETE), palette 3; 53 Fuhjin 450 -> 482 (SPRITE_GARET_MACHETE); 90 Grisly 408 -> 482, palette 4; 46 ??? 468 -> 482; 112 Kyouzan 0 -> 480, palette 5; 78 Luna 466 -> 479 (Menardi), palette 1; 110 Raziel 0 -> 479, palette 3; 111 Auronymous 0 -> 478 (Saturos), palette 1; 132 Mystery Dragon 472 -> 483 (Fusion Dragon), palette 5; 97 Shade 448 -> 510 (SPRITE_BATTLE_SHADOW); 95 Venus Spirit 403 -> 300 (Isaac's battle sprite), 104 Mars Spirit 411 -> 301 (Garet), 80 Jupiter Spirit 466 -> 302 (Ivan), 135 Mercury Spirit 474 -> 303 (Mia), 92 Teruko 408 -> 303 (Mia), 134 Alice 474 -> 305 (Jenna), palettes 0 or as listed; 86 Venus Soul 421 -> 433, 149 Jupiter Soul 473 -> 434, 102 Mars Soul 411 -> 435, 121 Mercury Soul 429 -> 436 (the four Djinni battle sprites); 2 Gnome Mage 453 -> 468, palette 2; 101 Salamander 459 -> 466, palette 0; 109 Lizard Guard 401 -> 429, palette 5.
Palette only: 22 Thief 4 -> 3, 23 Brigand 0 -> 1, 71 Dirty Ape 2 -> 4, 77 Orc Lord 3 -> 5, 98 Fenrir 5 -> 2, 103 Chimera Mage 2 -> 3, 120 Lizard Fighter 5 -> 3, 138 Tempest Lizard 4 -> 3, Mimic rows 142 0 -> 3, 144 0 -> 4, 145 0 -> 2, 147 0 -> 2. Exact lines: sprites.txt.

### 4.8 ItemRareItemStockIndex (0x7b490; item -> stock number, all were 0)
12 Sun Crest 119, 28 Forming Edge 121, 39 Cinder 120, 51 Ice Cap 122, 114 Fallen Venus 115, 115 Fallen Mars 116, 116 Fallen Jupiter 117, 117 Fallen Mercury 118, 174 Genji Shield 111, 175 Genji Helmet 112, 176 Genji Armor 113, 177 Genji Gauntlet 114, 179 Bone Anchor 109, 197 Psyphon Plume 108, 208 Broke Venus 104, 209 Broke Mercury 105, 210 Broke Mars 106, 211 Broke Jupiter 107, 230 Dragon's Eye 110, 253 Vortex Ring 103, 254 Tidal Ring 102, 260 Glaive Ring 100, 261 Phoenix Ring 101. (RARE_ITEM_STOCK_COUNT is 128, so 100-122 are in range.)

## 5. Big tables (counts only; field counts are rows or slots touched)
- ItemDefinitionTable (0x7b6a8, 324 x 44): 170 rows. effects (kind 363 slots, value 387 slots), defense 89, equipMask 74, attack 42, price 38, icon 33, unleashChance 31, abilityId 31, flags 30, element 30, useType 27, unleashAbility 26, type 26.
- AbilityDefinitions (0x7ee58, 519 x 16): 201 rows. effect 156, power 139, flags 109, ppCost 98, range 92, targetMode 80, element 66, icon 25.
- EnemyDefinitions (0x80ec8, 165 x 84): 156 rows (all but 4, 10, 17, 40, 49, 52, 61, 87 and the closing row 164). abilities 600 slots, hp 140, pp 101, defense 99, agility 92, level 89, attack 83, experience 82, actionCount 72, luck 69, spoilsItem 59, carriedItems 52, coins 41, hpRegen 40, spoilsChance 37, actionStrategy 25, itemActions 20, weakEffects 12, targetStrategy 4. elementPreset never changes.
- CharacterDefinitionTable (0x844ec, 8 x 180): 2 rows. Garet agility curve 76/144/212/281/349 -> 70/133/207/262/359 (points 1-5). Ivan starting items [5], [6], [7]: none -> item 188 three times (Water of Life in the hack, Elixir in clean).
- ClassDefinitionTable (0x84b1c, 203 x 84): 36 rows, ability slots only.
  - Slot 15 added at level 1: classes 1-5 (Squire line) ability 19 Sand Blades; 10-14 (Guard line) 60 Dragon Arte; 20-24 (Wind Seer line) 81 Air Render; 30-34 (Water Seer line) 39 Prism Veil.
  - Learn levels lowered: classes 3, 4, 5 slot 10 54 -> 50; 130-134 slot 5 52 -> 50; 170, 171 slot 6 54 -> 50; 180-185 slot 2 52 -> 50; 190, 191 slot 2 52 -> 50; 202 Flame User slot 2 18 -> 10.
Row lists: Appendix A in report.md.

## UNCONFIRMED
- Which editor wrote the free-space list and recompressed the 32 overlays, and why those 32.
- That the 5 bytes at 0xadb2c are the 9999 HP/PP patch applied for the wrong ROM (inferred from 0x9c << 6 | 15 = 9999 and the credit string).
- Whether the EXP table values for levels 36-55 are intended.
- Whether the overwritten tails of MapScreenAreaMarkers and CreditsFont are ever read.
- Which scenes or zones call formations 291-301 (not traced; scenes and encounter tables are unchanged).

# Appendix A: generated table differences (tables2.txt)

## Big tables: changed rows
- ItemDefinitionTable (0x7b6a8, 324 rows x 44): 170 rows changed
    fields changed (number of rows/slots): effect.value 387, effect.kind 363, defense 89, equipMask 74, attack 42, price 38, icon 33, unleashChance 31, abilityId 31, flags 30, element 30, useType 27, unleashAbility 26, type 26
    rows: 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 31, 32, 33, 34, 35, 36, 37, 38, 39, 43, 44, 45, 46, 47, 48, 49, 50, 51, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 127, 128, 129, 130, 131, 132, 133, 134, 136, 137, 138, 139, 140, 141, 142, 145, 146, 147, 148, 149, 150, 151, 152, 156, 157, 158, 159, 160, 161, 162, 163, 164, 166, 167, 168, 169, 170, 171, 173, 174, 175, 176, 177, 179, 180, 187, 188, 189, 190, 197, 198, 208, 209, 210, 211, 230, 236, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 266, 268
- AbilityDefinitions (0x7ee58, 519 rows x 16): 201 rows changed
    fields changed (number of rows/slots): effect 156, power 139, flags 109, ppCost 98, range 92, targetMode 80, element 66, icon 25
    rows: 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 69, 70, 71, 72, 73, 74, 75, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 105, 109, 113, 121, 125, 126, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 151, 152, 153, 154, 155, 159, 160, 161, 164, 165, 166, 167, 168, 169, 173, 175, 177, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 239, 250, 251, 259, 266, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 295, 296, 297, 298, 299, 302, 325, 340, 364, 381, 382, 383, 387, 388, 389, 393, 394, 395, 399, 400, 401, 432, 445, 446, 448, 449, 452, 468, 510, 514, 515, 516, 517
- EnemyDefinitions (0x80ec8, 165 rows x 84): 156 rows changed
    fields changed (number of rows/slots): abilities 600, hp 140, pp 101, defense 99, agility 92, level 89, attack 83, experience 82, actionCount 72, luck 69, spoilsItem 59, carriedItems 52, carriedCounts 48, coins 41, hpRegen 40, spoilsChance 37, actionStrategy 25, itemActions 20, weakEffects 12, targetStrategy 4
    rows: 0, 1, 2, 3, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41, 42, 43, 44, 45, 46, 47, 48, 50, 51, 53, 54, 55, 56, 57, 58, 59, 60, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163

### Enemy rows that were blank (hp 0, level 0) in clean and are filled in the hack, and renamed rows
- row 0: name '???' -> 'Kain'; level 0->50, hp 18->32000, pp 0->5000, atk 22->637, def 6->245, agi 9->700, luck 1->60, turns 1->2, preset 0->0, coins 1->200, exp 1->0, spoils 0/0 -> 197:Psyphon Plume [clean name ?]/1; abilities -> 280:Alpha [clean name ?], 281:Beta [clean name ?], 282:Gamma [clean name ?], 283:Delta [clean name ?], 98:Pure Wish, 74:Spark Plasma, 50:Inferno, 8:Stone Spire
- row 2: name 'Vermin' -> 'Gnome Mage'; level 3->18, hp 36->500, pp 0->400, atk 32->179, def 7->120, agi 9->108, luck 2->32, turns 1->1, preset 3->3, coins 4->126, exp 4->81, spoils 180/5 -> 241:Crystal Powder/5; abilities -> 79:Tornado, 68:Blue Bolt, 50:Inferno, 97:Wish Well, 116:Delude, 97:Wish Well, 13:Mad Growth, 10:Mother Gaia
- row 46: name 'Gnome Mage' -> '???'; level 18->18, hp 162->500, pp 24->400, atk 179->179, def 50->120, agi 108->108, luck 8->32, turns 1->1, preset 36->36, coins 126->126, exp 86->81, spoils 241/5 -> 241:Crystal Powder/5; abilities -> 79:Tornado, 68:Blue Bolt, 50:Inferno, 97:Wish Well, 116:Delude, 97:Wish Well, 13:Mad Growth, 10:Mother Gaia
- row 53: name 'Grisly' -> 'Fuhjin'; level 23->50, hp 800->32000, pp 0->7000, atk 208->523, def 63->120, agi 78->800, luck 13->42, turns 1->2, preset 4->4, coins 700->200, exp 243->0, spoils 183/1 -> 197:Psyphon Plume [clean name ?]/1; abilities -> 86:Void Lightning [clean name ?], 87:Valkyrie [clean name ?], 88:Gravitation [clean name ?], 89:Supersonic Gale [clean name ?], 80:Tempest, 81:Air Render [clean name ?], 85:Fulmination [clean name ?], 84:Void Vortex [clean name ?]
- row 78: name 'Salamander' -> 'Luna'; level 14->50, hp 212->32000, pp 18->6000, atk 158->521, def 49->122, agi 50->90, luck 6->60, turns 1->2, preset 27->27, coins 190->2000, exp 84->0, spoils 238/5 -> 7:Masamune/1; abilities -> 201:Burning Brand [clean name ?], 202:Illusion Flame [clean name ?], 203:Seething Cloud [clean name ?], 204:Acid Flames [clean name ?], 50:Inferno, 173:Protector, 178:Annihilation, 196:Planet Diver
- row 80: name 'Thunder Lizard' -> 'Jupiter Spirit'; level 28->50, hp 456->32000, pp 0->8600, atk 347->367, def 133->70, agi 134->750, luck 10->59, turns 1->2, preset 29->29, coins 221->8000, exp 422->0, spoils 49/8 -> 28:Forming Edge [clean name ?]/1; abilities -> 233:Psyphon Seal, 85:Fulmination [clean name ?], 236:Asura, 74:Spark Plasma, 401:Thor, 362:Zephyr, 366:Luff, 365:Squall
- row 86: name 'Hobgoblin' -> 'Venus Soul'; level 23->50, hp 650->32000, pp 0->1500, atk 203->320, def 54->440, agi 65->138, luck 9->39, turns 1->2, preset 31->31, coins 800->3000, exp 223->0, spoils 229/1 -> 229:Lucky Medal/1; abilities -> 192:Ragnarok, 11:Grand Gaia, 17:Nettle, 7:Clay Spire, 380:Venus, 381:Ramses, 382:Cybele, 383:Judgment
- row 90: name 'Gryphon' -> 'Grisly'; level 23->50, hp 1100->32000, pp 36->7000, atk 213->213, def 56->120, agi 98->800, luck 19->42, turns 1->2, preset 43->43, coins 1900->200, exp 303->0, spoils 183/1 -> 198:Antidote [clean name ?]/1; abilities -> 86:Void Lightning [clean name ?], 87:Valkyrie [clean name ?], 88:Gravitation [clean name ?], 89:Supersonic Gale [clean name ?], 80:Tempest, 81:Air Render [clean name ?], 85:Fulmination [clean name ?], 84:Void Vortex [clean name ?]
- row 92: name 'Wise Gryphon' -> 'Teruko'; level 0->50, hp 18->32000, pp 33->0, atk 22->254, def 6->200, agi 9->320, luck 1->60, turns 1->2, preset 43->43, coins 1->1, exp 1->0, spoils 0/0 -> 197:Psyphon Plume [clean name ?]/1; abilities -> 205:Ice Vortex [clean name ?], 207:Dream Flare [clean name ?], 206:Heaven's Brand [clean name ?], 208:Grand Gale [clean name ?], 395:Meteor, 389:Boreas, 383:Judgment, 401:Thor
- row 95: name 'Grand Golem' -> 'Venus Spirit'; level 28->50, hp 476->32000, pp 0->5000, atk 367->667, def 149->572, agi 80->437, luck 5->40, turns 1->2, preset 23->23, coins 208->10000, exp 412->0, spoils 64/8 -> 12:Sun Crest [clean name ?]/1; abilities -> 192:Ragnarok, 237:Titan Blade, 23:Legacy [clean name ?], 383:Judgment, 92:Potent Cure, 305:Ground, 300:Flint, 301:Granite
- row 97: name 'Cerebus' -> 'Shade'; level 35->50, hp 2200->2200, pp 42->42, atk 369->369, def 130->130, agi 151->151, luck 22->22, turns 1->1, preset 19->19, coins 3200->3200, exp 1863->1863, spoils 186/1 -> 186:Psy Crystal/1; abilities -> 428:Ice Blessing, 474:Double Fang, 474:Double Fang, 100:Restore, 441:Wicked Howl, 1:Attack, 1:Attack, 29:Ice Missile
- row 101: name 'Raging Rock' -> 'Salamander'; level 0->15, hp 18->340, pp 14->50, atk 22->158, def 6->49, agi 9->78, luck 1->6, turns 1->1, preset 27->27, coins 1->190, exp 1->84, spoils 0/0 -> 238:Oil Drop/5; abilities -> 420:Fire Blessing, 420:Fire Blessing, 49:Fireball, 49:Fireball, 54:Blast, 107:Protect, 1:Attack, 1:Attack
- row 102: name 'Chimera' -> 'Mars Soul'; level 28->50, hp 1350->32000, pp 48->5000, atk 294->723, def 90->80, agi 121->210, luck 18->39, turns 1->2, preset 20->20, coins 800->2500, exp 465->0, spoils 183/1 -> 191:Power Bread/1; abilities -> 59:Supernova, 196:Planet Diver, 50:Inferno, 53:Pyroclasm, 392:Mars, 393:Kirin, 394:Tiamat, 395:Meteor
- row 104: name '?' -> 'Mars Spirit'; level 0->50, hp 18->32000, pp 0->4000, atk 22->1152, def 6->90, agi 9->210, luck 1->45, turns 1->2, preset 20->20, coins 1->9000, exp 1->0, spoils 0/0 -> 39:Cinder [clean name ?]/1; abilities -> 59:Supernova, 223:Meltdown, 53:Pyroclasm, 63:Ether Flames [clean name ?], 345:Flash, 340:Forge, 342:Corona, 395:Meteor
- row 109: name 'Zombie' -> 'Lizard Guard'; level 4->12, hp 55->840, pp 0->600, atk 41->182, def 9->72, agi 1->5, luck 1->27, turns 1->2, preset 13->13, coins 0->325, exp 0->132, spoils 0/0 -> 189:Water of Aleph [clean name Water of Life]/1; abilities -> 26:Glacier, 452:Slice, 28:Ice Horn, 1:Attack, 93:Ply, 1:Attack, 25:Tundra, 1:Attack
- row 110: name '?' -> 'Raziel'; level 0->50, hp 0->32000, pp 0->4000, atk 0->812, def 0->145, agi 0->134, luck 0->60, turns 0->2, preset 0->0, coins 0->600, exp 0->0, spoils 0/0 -> 176:Genji Armor [clean name ?]/1; abilities -> 279:Perish Blade [clean name ?], 278:Soul Void [clean name ?], 277:Life Render [clean name ?], 276:Black Feathers [clean name ?], 178:Annihilation, 176:Death Plunge, 122:Haunt, 123:Curse
- row 111: name '?' -> 'Auronymous'; level 0->50, hp 0->32000, pp 0->4000, atk 0->922, def 0->248, agi 0->578, luck 0->43, turns 0->2, preset 0->0, coins 0->0, exp 0->0, spoils 0/0 -> 177:Genji Gauntlet [clean name ?]/1; abilities -> 272:Draw Out [clean name ?], 273:Calamity [clean name ?], 274:Fissure [clean name ?], 275:Mourning Blade [clean name ?], 196:Planet Diver, 163:Quick Strike, 192:Ragnarok, 95:Pure Ply
- row 112: name '?' -> 'Kyouzan'; level 0->50, hp 0->32000, pp 0->7000, atk 0->743, def 0->342, agi 0->439, luck 0->35, turns 0->2, preset 0->0, coins 0->0, exp 0->0, spoils 0/0 -> 197:Psyphon Plume [clean name ?]/1; abilities -> 136:Arcana [clean name ?], 137:Magna [clean name ?], 138:Fortuna [clean name ?], 139:Divina [clean name ?], 53:Pyroclasm, 17:Nettle, 171:Angel Spear, 38:Froth Spiral
- row 121: name 'Lizard King' -> 'Mercury Soul'; level 28->50, hp 2000->32000, pp 52->5000, atk 285->285, def 93->93, agi 92->287, luck 13->80, turns 1->2, preset 33->33, coins 1200->1500, exp 535->0, spoils 186/1 -> 186:Psy Crystal/1; abilities -> 32:Freeze Prism, 38:Froth Spiral, 26:Glacier, 98:Pure Wish, 386:Mercury, 387:Nereid, 388:Neptune, 389:Boreas
- row 132: name 'Doodle Bug' -> 'Mystery Dragon'; level 0->50, hp 18->32000, pp 0->7000, atk 22->1280, def 6->389, agi 9->863, luck 1->50, turns 1->2, preset 20->20, coins 1->2000, exp 1->0, spoils 0/0 -> 175:Genji Helmet [clean name ?]/1; abilities -> 514:Outer Space, 517:Severe Blow, 445:Evil Blessing, 515:Dragon Driver, 127:Break, 516:Drain Fang, 446:Deadly Gas, 178:Annihilation
- row 134: name 'Poison Toad' -> 'Alice'; level 34->50, hp 2250->32000, pp 0->8000, atk 363->397, def 97->89, agi 93->182, luck 20->60, turns 1->2, preset 19->19, coins 2200->2000, exp 1732->0, spoils 189/1 -> 189:Water of Aleph [clean name Water of Life]/1; abilities -> 197:Frostbite Pinion [clean name ?], 199:Reverse [clean name ?], 198:Cleansing [clean name ?], 200:Mercury Rush [clean name ?], 32:Freeze Prism, 38:Froth Spiral, 42:Rift [clean name ?], 26:Glacier
- row 135: name '?' -> 'Mercury Spirit'; level 0->50, hp 18->32000, pp 0->10000, atk 22->389, def 6->100, agi 9->249, luck 1->80, turns 1->2, preset 19->19, coins 1->7000, exp 1->0, spoils 0/0 -> 51:Ice Cap [clean name ?]/1; abilities -> 218:Frost Bite, 41:Living Water [clean name ?], 219:Drown, 389:Boreas, 29:Ice Missile, 323:Spritz, 32:Freeze Prism, 322:Mist
- row 149: name 'Mimic' -> 'Jupiter Soul'; level 30->50, hp 1206->32000, pp 68->3000, atk 367->258, def 126->50, agi 167->620, luck 18->75, turns 1->2, preset 38->38, coins 643->8000, exp 1009->0, spoils 183/1 -> 195:Mint/1; abilities -> 80:Tempest, 73:Shine Plasma, 70:Storm Ray, 77:Sonic Slash, 398:Jupiter, 399:Atalanta, 400:Procne, 401:Thor

## CharacterDefinitionTable (0x844ec, 8 rows x 180)
- character 1 (Garet): agility[1] 76->70, agility[2] 144->133, agility[3] 212->207, agility[4] 281->262, agility[5] 349->359
- character 2 (Ivan): items[5] 0->188 (0:??? -> 188:Water of Life [clean name Elixir]), items[6] 0->188 (0:??? -> 188:Water of Life [clean name Elixir]), items[7] 0->188 (0:??? -> 188:Water of Life [clean name Elixir])

## ClassDefinitionTable (0x84b1c, 203 rows x 84)
- class 1:Squire: abilities[15].ability 0->19 (0:Nothing -> 19:Sand Blades [clean name ?]), abilities[15].level 0->1
- class 2:Knight: abilities[15].ability 0->19 (0:Nothing -> 19:Sand Blades [clean name ?]), abilities[15].level 0->1
- class 3:Gallant: abilities[10].level 54->50, abilities[15].ability 0->19 (0:Nothing -> 19:Sand Blades [clean name ?]), abilities[15].level 0->1
- class 4:Lord: abilities[10].level 54->50, abilities[15].ability 0->19 (0:Nothing -> 19:Sand Blades [clean name ?]), abilities[15].level 0->1
- class 5:Slayer: abilities[10].level 54->50, abilities[15].ability 0->19 (0:Nothing -> 19:Sand Blades [clean name ?]), abilities[15].level 0->1
- class 10:Guard: abilities[15].ability 0->60 (0:Nothing -> 60:Dragon Arte [clean name ?]), abilities[15].level 0->1
- class 11:Soldier: abilities[15].ability 0->60 (0:Nothing -> 60:Dragon Arte [clean name ?]), abilities[15].level 0->1
- class 12:Warrior: abilities[15].ability 0->60 (0:Nothing -> 60:Dragon Arte [clean name ?]), abilities[15].level 0->1
- class 13:Champion: abilities[15].ability 0->60 (0:Nothing -> 60:Dragon Arte [clean name ?]), abilities[15].level 0->1
- class 14:Hero: abilities[15].ability 0->60 (0:Nothing -> 60:Dragon Arte [clean name ?]), abilities[15].level 0->1
- class 20:Wind Seer: abilities[15].ability 0->81 (0:Nothing -> 81:Air Render [clean name ?]), abilities[15].level 0->1
- class 21:Magician: abilities[15].ability 0->81 (0:Nothing -> 81:Air Render [clean name ?]), abilities[15].level 0->1
- class 22:Mage: abilities[15].ability 0->81 (0:Nothing -> 81:Air Render [clean name ?]), abilities[15].level 0->1
- class 23:Magister: abilities[15].ability 0->81 (0:Nothing -> 81:Air Render [clean name ?]), abilities[15].level 0->1
- class 24:Sorcerer: abilities[15].ability 0->81 (0:Nothing -> 81:Air Render [clean name ?]), abilities[15].level 0->1
- class 30:Water Seer: abilities[15].ability 0->39 (0:Nothing -> 39:Prism Veil [clean name ?]), abilities[15].level 0->1
- class 31:Scribe: abilities[15].ability 0->39 (0:Nothing -> 39:Prism Veil [clean name ?]), abilities[15].level 0->1
- class 32:Cleric: abilities[15].ability 0->39 (0:Nothing -> 39:Prism Veil [clean name ?]), abilities[15].level 0->1
- class 33:Paragon: abilities[15].ability 0->39 (0:Nothing -> 39:Prism Veil [clean name ?]), abilities[15].level 0->1
- class 34:Angel: abilities[15].ability 0->39 (0:Nothing -> 39:Prism Veil [clean name ?]), abilities[15].level 0->1
- class 130:Pilgrim: abilities[5].level 52->50
- class 131:Wanderer: abilities[5].level 52->50
- class 132:Ascetic: abilities[5].level 52->50
- class 133:Water Monk: abilities[5].level 52->50
- class 134:Guru: abilities[5].level 52->50
- class 170:Samurai: abilities[6].level 54->50
- class 171:Ronin: abilities[6].level 54->50
- class 180:Hermit: abilities[2].level 52->50
- class 181:Elder: abilities[2].level 52->50
- class 182:Scholar: abilities[2].level 52->50
- class 183:Savant: abilities[2].level 52->50
- class 184:Sage: abilities[2].level 52->50
- class 185:Wizard: abilities[2].level 52->50
- class 190:White Mage: abilities[2].level 52->50
- class 191:Pure Mage: abilities[2].level 52->50
- class 202:Flame User: abilities[2].level 18->10
(36 class rows changed)
IDENTICAL CHECK CharacterLighthouseGroupTable [0x7a828..0x7a830): identical
IDENTICAL CHECK CharacterNewGameIds [0x7b690..0x7b6a8): identical
IDENTICAL CHECK SummonOrderList [0x84a8c..0x84a9c): identical
IDENTICAL CHECK ClassSeriesByElements [0x88db8..0x88df8): identical
IDENTICAL CHECK ElementPowerResistByLevel [0x88df8..0x88e38): identical
IDENTICAL CHECK EnemyElementPresetTable [0x88e38..0x89258): identical
IDENTICAL CHECK ElementPowerResistCurve [0x89258..0x8926c): identical
IDENTICAL CHECK DjinnDefinitionTable (80 rows) [0x8926c..0x8962c): DIFFERS
IDENTICAL CHECK ShopStockTable..InnPrices [0xb41ac..0xb4ac2): identical
IDENTICAL CHECK EncounterZones [0x9c610..0x9d170): identical
IDENTICAL CHECK SceneEncounterRules [0x9d170..0x9d7a8): identical
IDENTICAL CHECK WorldMapEncounterRules [0x9d7a8..0x9d8b0): identical
IDENTICAL CHECK EncounterDjinnBattles [0x9d8b0..0x9e488): identical
IDENTICAL CHECK EncounterBattleMusic [0x9e488..0x9e500): identical
IDENTICAL CHECK ItemIcons table [0x29ee4..0x2a2e0): identical
IDENTICAL CHECK icon pictures 0x2a2e0..PsynergyIcons [0x2a2e0..0x2de88): identical
IDENTICAL CHECK PsynergyIcons table [0x2de88..0x2e108): identical
IDENTICAL CHECK psynergy icon pictures (next 0x8000) [0x2e108..0x36108): identical
IDENTICAL CHECK FieldWorldMapPicture..end of world map tiles (0x337104..0x420000) [0x337104..0x420000): identical
IDENTICAL CHECK all code+data 0x0..0x38434 except overlay at 0x1404c [0x0..0x1404c): identical
IDENTICAL CHECK 0x14d60..0x38434 [0x14d60..0x38434): identical

## Formations (0xc5c38, 16-byte rows, 380 rows; names are each ROM's own name for the row)
- formation 20: clean: layout 0; Vermin(row 2) x1-3  ->  hack: layout 0; Vermin(row 1) x1-3
- formation 26: clean: layout 0; Vermin(row 2) x1-2, Bat(row 5) x0-1, Wild Mushroom(row 8) x0-1  ->  hack: layout 0; Vermin(row 1) x1-2, Bat(row 5) x0-1, Wild Mushroom(row 8) x0-1
- formation 31: clean: layout 0; Ghost(row 14) x1-1, Vermin(row 2) x0-2, Wild Mushroom(row 8) x0-2  ->  hack: layout 0; Ghost(row 14) x1-1, Vermin(row 1) x0-2, Wild Mushroom(row 8) x0-2
- formation 107: clean: layout 0; Lizard Man(row 119) x1-1  ->  hack: layout 0; Lizard Guard(row 109) x1-1
- formation 165: clean: layout 0; Salamander(row 78) x1-1, Grub(row 72) x0-2  ->  hack: layout 0; Salamander(row 101) x1-1, Grub(row 72) x0-2
- formation 166: clean: layout 0; Salamander(row 78) x1-1, Fighter Bee(row 37) x0-2  ->  hack: layout 0; Salamander(row 101) x1-1, Fighter Bee(row 37) x0-2
- formation 167: clean: layout 0; Salamander(row 78) x2-2  ->  hack: layout 0; Salamander(row 101) x2-2
- formation 225: clean: layout 0; Gnome Mage(row 46) x1-2  ->  hack: layout 0; Gnome Mage(row 2) x1-2
- formation 226: clean: layout 0; Gnome Mage(row 46) x1-1, Mad Mole(row 64) x0-2  ->  hack: layout 0; Gnome Mage(row 2) x1-1, Mad Mole(row 64) x0-2
- formation 227: clean: layout 0; Gnome Mage(row 46) x1-1, Foul Dirge(row 67) x0-2  ->  hack: layout 0; Gnome Mage(row 2) x1-1, Foul Dirge(row 67) x0-2
- formation 231: clean: layout 0; Gnome Mage(row 46) x1-1, Wight(row 20) x0-2  ->  hack: layout 0; Gnome Mage(row 2) x1-1, Wight(row 20) x0-2
- formation 291: clean: layout 2; Hobgoblin(row 86) x1-1, Virago(row 58) x2-2  ->  hack: layout 2; Venus Spirit(row 95) x1-1, Venus Soul(row 86) x2-2
- formation 292: clean: layout 0; Grisly(row 53) x2-2, Succubus(row 61) x1-1  ->  hack: layout 2; Mars Spirit(row 104) x1-1, Mars Soul(row 102) x2-2
- formation 293: clean: layout 2; Lich(row 17) x1-1, Fiendish Ghoul(row 49) x2-2  ->  hack: layout 2; Jupiter Spirit(row 80) x1-1, Jupiter Soul(row 149) x2-2
- formation 294: clean: layout 0; Gryphon(row 90) x2-2  ->  hack: layout 2; Mercury Spirit(row 135) x1-1, Mercury Soul(row 121) x2-2
- formation 295: clean: layout 0; (empty)  ->  hack: layout 0; Bat(row 4) x1-1, Kain(row 0) x1-1, Gnome Wizard(row 47) x1-1
- formation 296: clean: layout 2; Lizard King(row 121) x1-1, Harridan(row 59) x1-1, Stone Soldier(row 99) x2-2  ->  hack: layout 0; Alice(row 134) x1-1, Luna(row 78) x1-1, Teruko(row 92) x1-1
- formation 297: clean: layout 0; Chimera(row 102) x2-2  ->  hack: layout 0; Mystery Man(row 114) x1-1, Mystery Woman(row 117) x1-1
- formation 298: clean: layout 0; Earth Lizard(row 79) x2-2  ->  hack: layout 0; Mystery Dragon(row 132) x1-1
- formation 300: clean: layout 2; Poison Toad(row 134) x1-1, Thunder Lizard(row 80) x2-2  ->  hack: layout 2; Raziel(row 110) x1-1, Kain(row 0) x1-1, Fuhjin(row 53) x1-1
- formation 301: clean: layout 0; Cerebus(row 97) x2-2  ->  hack: layout 0; Auronymous(row 111) x1-1, Kyouzan(row 112) x1-1
- formation 337: clean: layout 0; Wild Gryphon(row 91) x1-2, Grand Golem(row 95) x0-1  ->  hack: layout 0; Wild Gryphon(row 91) x1-2, Fenrir(row 98) x0-1
- formation 341: clean: layout 0; Boulder Beast(row 100) x1-2, Thunder Lizard(row 80) x0-1  ->  hack: layout 0; Boulder Beast(row 100) x1-2, Earth Lizard(row 79) x0-1
- formation 342: clean: layout 0; Grand Golem(row 95) x1-1, Boulder Beast(row 100) x0-4  ->  hack: layout 0; Wild Gryphon(row 91) x1-1, Boulder Beast(row 100) x0-4
- formation 344: clean: layout 0; Thunder Lizard(row 80) x1-1, Chimera Mage(row 103) x0-2  ->  hack: layout 0; Earth Lizard(row 79) x1-1, Chimera Mage(row 103) x0-2
- formation 357: clean: layout 0; Mimic(row 149) x1-1  ->  hack: layout 0; Mimic(row 148) x1-1

## CharacterLevelExpTable (0x7a830; 8 characters x 99 words, word = experience needed for level index+1)
- Isaac: L35 232463->238463, L36 262429->624012, L37 295691->2956, L38 332612->3326, L39 373594->3735, L40 418674->4186, L41 468262->4682, L42 522809->5228, L43 582811->5828, L44 648813->6488, L45 720095->7200, L46 797080->7970, L47 880224->8802, L48 970020->9700, L49 1067000->10670, L50 1171738->11717, L51 1281713->8294967, L52 1397187->8294967, L53 1518435->8294967, L54 1645745->8294967, L55 1775601->8294967, L70 3898601->3937500
- Garet: L36 277787->681875, L37 313493->3134, L38 353127->3531, L39 397121->3971, L40 445514->4455, L41 498746->4987, L42 557301->5573, L43 621711->6217, L44 692562->6925, L45 769081->7690, L46 851722->8517, L47 940974->9409, L48 1035581->10357, L49 1135864->11359, L50 1242164->12421, L51 1353779->8294967, L52 1470975->8294967, L53 1594031->8294967, L54 1723240->8226562, L55 1855033->8255033
- Ivan: L36 275047->679471, L37 308230->3082, L38 345063->3450, L39 385948->3859, L40 430922->4309, L41 480393->4803, L42 534811->5348, L43 594671->5946, L44 660517->6605, L45 731631->7316, L46 808434->8084, L47 891381->8913, L48 980964->9809, L49 1077714->10777, L50 1182204->11822, L51 1294008->8294967, L52 1413638->8294967, L53 1540446->8294967, L54 1673594->8294967, L55 1810736->8294967
- Mia: L36 286255->692559, L37 322077->3220, L38 361123->3611, L39 403683->4036, L40 450073->4500, L41 501102->5011, L42 557234->5572, L43 618979->6189, L44 686899->6868, L45 760253->7602, L46 839475->8394, L47 925035->9250, L48 1017440->10174, L49 1117237->11172, L50 1225018->12250, L51 1338188->8294967, L52 1457016->8294967, L53 1581785->8294967, L54 1712792->8294967, L55 1846419->8294967
- Felix: L36 260545->649618, L37 293565->2935, L38 330217->3302, L39 370901->3709, L40 415653->4156, L41 464880->4648, L42 519030->5190, L43 578595->5785, L44 644117->6441, L45 714881->7148, L46 791306->7913, L47 873845->8738, L48 962987->9629, L49 1059260->10592, L50 1163235->11632, L51 1272409->8294967, L52 1387042->8294967, L53 1507407->8294967, L54 1633790->8294967, L55 1762701->8294967

## SummonDefinitionTable (0x84a9c, 16 rows x 8: abilityId, 2 reserved, Djinn needed Venus/Mercury/Mars/Jupiter)
- summon 8 (382:Cybele): djinn [3, 0, 0, 0] -> [4, 0, 0, 0]
- summon 9 (388:Neptune): djinn [0, 3, 0, 0] -> [0, 4, 0, 0]
- summon 10 (394:Tiamat): djinn [0, 0, 3, 0] -> [0, 0, 4, 0]
- summon 11 (400:Procne): djinn [0, 0, 0, 3] -> [0, 0, 0, 4]
- summon 12 (383:Judgment): djinn [4, 0, 0, 0] -> [7, 0, 0, 0]
- summon 13 (389:Boreas): djinn [0, 4, 0, 0] -> [0, 7, 0, 0]
- summon 14 (395:Meteor): djinn [0, 0, 4, 0] -> [0, 0, 7, 0]
- summon 15 (401:Thor): djinn [0, 0, 0, 4] -> [0, 0, 0, 7]

## ItemRareItemStockIndex (0x7b490, 512 bytes: item -> rare stock number)
- [12] 12:Sun Crest [clean name ?]: 0->119
- [28] 28:Forming Edge [clean name ?]: 0->121
- [39] 39:Cinder [clean name ?]: 0->120
- [51] 51:Ice Cap [clean name ?]: 0->122
- [114] 114:Fallen Venus [clean name ?]: 0->115
- [115] 115:Fallen Mars [clean name ?]: 0->116
- [116] 116:Fallen Jupiter [clean name ?]: 0->117
- [117] 117:Fallen Mercury [clean name ?]: 0->118
- [174] 174:Genji Shield [clean name ?]: 0->111
- [175] 175:Genji Helmet [clean name ?]: 0->112
- [176] 176:Genji Armor [clean name ?]: 0->113
- [177] 177:Genji Gauntlet [clean name ?]: 0->114
- [179] 179:Bone Anchor [clean name ?]: 0->109
- [197] 197:Psyphon Plume [clean name ?]: 0->108
- [208] 208:Broke Venus [clean name ?]: 0->104
- [209] 209:Broke Mercury [clean name ?]: 0->105
- [210] 210:Broke Mars [clean name ?]: 0->106
- [211] 211:Broke Jupiter [clean name ?]: 0->107
- [230] 230:Dragon's Eye: 0->110
- [253] 253:Vortex Ring [clean name ?]: 0->103
- [254] 254:Tidal Ring [clean name ?]: 0->102
- [260] 260:Glaive Ring [clean name ?]: 0->100
- [261] 261:Phoenix Ring [clean name ?]: 0->101

## AbilityBattleEffects (0xc2da0, u32 per ability 0..518): effect id (low 12 bits), variant (bits 12-13), flags 0x4000 ?, 0x8000 SUMMON, 0x10000 ON_DOWNED, 0x20000 OTHER_SIDE, 0x40000 VIEW_ACROSS, 0x80000 VIEW_REVERSED
- ability 18:Earth Glaives [clean name ?]: 0x0 (effect 0, variant 0) -> 0x1140 (effect 320, variant 1)
- ability 19:Sand Blades [clean name ?]: 0x0 (effect 0, variant 0) -> 0x36 (effect 54, variant 0)
- ability 20:Soul Grasp [clean name ?]: 0x0 (effect 0, variant 0) -> 0x27 (effect 39, variant 0)
- ability 21:Venom Cloud [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2020 (effect 32, variant 2)
- ability 22:Earth Glaive [clean name ?]: 0x0 (effect 0, variant 0) -> 0x3140 (effect 320, variant 3)
- ability 23:Legacy [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80197 (effect 407, variant 0, VIEW_REVERSED)
- ability 39:Prism Veil [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2d (effect 45, variant 0)
- ability 40:Aqua Rift [clean name ?]: 0x0 (effect 0, variant 0) -> 0x203f (effect 63, variant 2)
- ability 41:Living Water [clean name ?]: 0x0 (effect 0, variant 0) -> 0x20cf (effect 207, variant 2)
- ability 42:Rift [clean name ?]: 0x0 (effect 0, variant 0) -> 0xd1 (effect 209, variant 0)
- ability 60:Dragon Arte [clean name ?]: 0x0 (effect 0, variant 0) -> 0x31 (effect 49, variant 0)
- ability 61:Phoenix Soul [clean name ?]: 0x0 (effect 0, variant 0) -> 0x200c (effect 12, variant 2)
- ability 62:Solar Flash [clean name ?]: 0x0 (effect 0, variant 0) -> 0x20d6 (effect 214, variant 2)
- ability 63:Ether Flames [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2040 (effect 64, variant 2)
- ability 64:Solar Ray [clean name ?]: 0x0 (effect 0, variant 0) -> 0xd4 (effect 212, variant 0)
- ability 65:Ember Wraith [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4087 (effect 135, variant 0, 0x4000)
- ability 81:Air Render [clean name ?]: 0x0 (effect 0, variant 0) -> 0x3136 (effect 310, variant 3)
- ability 82:Haste [clean name ?]: 0x0 (effect 0, variant 0) -> 0x20d8 (effect 216, variant 2)
- ability 83:Rending Shadow [clean name ?]: 0x0 (effect 0, variant 0) -> 0x41 (effect 65, variant 0)
- ability 84:Void Vortex [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4082 (effect 130, variant 0, 0x4000)
- ability 85:Fulmination [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2195 (effect 405, variant 2)
- ability 86:Void Lightning [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2012 (effect 18, variant 2)
- ability 87:Valkyrie [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4084 (effect 132, variant 0, 0x4000)
- ability 88:Gravitation [clean name ?]: 0x0 (effect 0, variant 0) -> 0x30cb (effect 203, variant 3)
- ability 89:Supersonic Gale [clean name ?]: 0x0 (effect 0, variant 0) -> 0x136 (effect 310, variant 0)
- ability 130:Astral Line [clean name ?]: 0x0 (effect 0, variant 0) -> 0x3e (effect 62, variant 0)
- ability 131:Terra Wraith [clean name ?]: 0x0 (effect 0, variant 0) -> 0x406f (effect 111, variant 0, 0x4000)
- ability 132:Spirit Surge [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2c (effect 44, variant 0)
- ability 133:Torrent [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80191 (effect 401, variant 0, VIEW_REVERSED)
- ability 134:Storm Tempest [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4012 (effect 18, variant 0, 0x4000)
- ability 135:Lost Souls [clean name ?]: 0x0 (effect 0, variant 0) -> 0x27 (effect 39, variant 0)
- ability 136:Arcana [clean name ?]: 0x0 (effect 0, variant 0) -> 0x3042 (effect 66, variant 3)
- ability 137:Magna [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4068 (effect 104, variant 0, 0x4000)
- ability 138:Fortuna [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4086 (effect 134, variant 0, 0x4000)
- ability 139:Divina [clean name ?]: 0x0 (effect 0, variant 0) -> 0x407b (effect 123, variant 0, 0x4000)
- ability 151:Sacred Water [clean name ?]: 0x0 (effect 0, variant 0) -> 0x16 (effect 22, variant 0)
- ability 152:Shatter [clean name ?]: 0x0 (effect 0, variant 0) -> 0x1d (effect 29, variant 0)
- ability 153:Numbing Strike [clean name ?]: 0x0 (effect 0, variant 0) -> 0x24 (effect 36, variant 0)
- ability 154:Ruin [clean name ?]: 0x0 (effect 0, variant 0) -> 0x26 (effect 38, variant 0)
- ability 155:Rending Edge [clean name ?]: 0x0 (effect 0, variant 0) -> 0x1b (effect 27, variant 0)
- ability 159:Sacred Ashe [clean name ?]: 0x0 (effect 0, variant 0) -> 0xd4 (effect 212, variant 0)
- ability 197:Frostbite Pinion [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4074 (effect 116, variant 0, 0x4000)
- ability 198:Cleansing [clean name ?]: 0x0 (effect 0, variant 0) -> 0x3042 (effect 66, variant 3)
- ability 199:Reverse [clean name ?]: 0x0 (effect 0, variant 0) -> 0x200a (effect 10, variant 2)
- ability 200:Mercury Rush [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4072 (effect 114, variant 0, 0x4000)
- ability 201:Burning Brand [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4079 (effect 121, variant 0, 0x4000)
- ability 202:Illusion Flame [clean name ?]: 0x0 (effect 0, variant 0) -> 0x407a (effect 122, variant 0, 0x4000)
- ability 203:Seething Cloud [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4081 (effect 129, variant 0, 0x4000)
- ability 204:Acid Flames [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80194 (effect 404, variant 0, VIEW_REVERSED)
- ability 205:Ice Vortex [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80192 (effect 402, variant 0, VIEW_REVERSED)
- ability 206:Heaven's Brand [clean name ?]: 0x0 (effect 0, variant 0) -> 0x3d (effect 61, variant 0)
- ability 207:Dream Flare [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2190 (effect 400, variant 2)
- ability 208:Grand Gale [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2014 (effect 20, variant 2)
- ability 209:Psyphon Feather [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4083 (effect 131, variant 0, 0x4000)
- ability 239:Radiant Field [clean name ?]: 0x0 (effect 0, variant 0) -> 0x201c (effect 28, variant 2)
- ability 259:Psy Shard [clean name ?]: 0x0 (effect 0, variant 0) -> 0xd4 (effect 212, variant 0)
- ability 266:Elixer [clean name ?]: 0x0 (effect 0, variant 0) -> 0x1018 (effect 24, variant 1)
- ability 271:Water of Anemos [clean name ?]: 0x0 (effect 0, variant 0) -> 0x2009 (effect 9, variant 2)
- ability 272:Draw Out [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80181 (effect 385, variant 0, VIEW_REVERSED)
- ability 273:Calamity [clean name ?]: 0x0 (effect 0, variant 0) -> 0x8180 (effect 384, variant 0, SUMMON)
- ability 274:Fissure [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80003 (effect 3, variant 0, VIEW_REVERSED)
- ability 275:Mourning Blade [clean name ?]: 0x0 (effect 0, variant 0) -> 0x34 (effect 52, variant 0)
- ability 276:Black Feathers [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80193 (effect 403, variant 0, VIEW_REVERSED)
- ability 277:Life Render [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4070 (effect 112, variant 0, 0x4000)
- ability 278:Soul Void [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4070 (effect 112, variant 0, 0x4000)
- ability 279:Perish Blade [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4071 (effect 113, variant 0, 0x4000)
- ability 280:Alpha [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4068 (effect 104, variant 0, 0x4000)
- ability 281:Beta [clean name ?]: 0x0 (effect 0, variant 0) -> 0x406a (effect 106, variant 0, 0x4000)
- ability 282:Gamma [clean name ?]: 0x0 (effect 0, variant 0) -> 0x4069 (effect 105, variant 0, 0x4000)
- ability 283:Delta [clean name ?]: 0x0 (effect 0, variant 0) -> 0x30d1 (effect 209, variant 3)
- ability 284:Heat Field [clean name ?]: 0x0 (effect 0, variant 0) -> 0xd5 (effect 213, variant 0)
- ability 285:Ashe Flames [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80190 (effect 400, variant 0, VIEW_REVERSED)
- ability 286:Pirate Brand [clean name ?]: 0x0 (effect 0, variant 0) -> 0x34 (effect 52, variant 0)
- ability 287:Cutlass [clean name ?]: 0x0 (effect 0, variant 0) -> 0x41 (effect 65, variant 0)
- ability 295:Phoenix Ashe [clean name ?]: 0x0 (effect 0, variant 0) -> 0x200c (effect 12, variant 2)
- ability 296:Zero Degree [clean name ?]: 0x0 (effect 0, variant 0) -> 0x80192 (effect 402, variant 0, VIEW_REVERSED)
- ability 297:Breeze Bite [clean name ?]: 0x0 (effect 0, variant 0) -> 0x144 (effect 324, variant 0)
- ability 298:Singe [clean name ?]: 0x0 (effect 0, variant 0) -> 0x152 (effect 338, variant 0)
- ability 299:Solar [clean name ?]: 0x0 (effect 0, variant 0) -> 0x19 (effect 25, variant 0)
- ability 449:Killing Strike [clean name ?]: 0x0 (effect 0, variant 0) -> 0x213d (effect 317, variant 2)
AbilityStaging etc. between 0xc35bc and Formations 0xc5c38: identical

# Appendix B: BattleSprites rows (enemy row, hack name: changes)

0 Kain: animation 0->480, palette 0->3
2 Gnome Mage: animation 453->468, palette 0->2
22 Thief: palette 4->3
23 Brigand: palette 0->1
46 ???: animation 468->482
53 Fuhjin: animation 450->482
71 Dirty Ape: palette 2->4
77 Orc Lord: palette 3->5
78 Luna: animation 466->479, palette 0->1
80 Jupiter Spirit: animation 466->302, palette 3->0
86 Venus Soul: animation 421->433
90 Grisly: animation 408->482, palette 0->4
92 Teruko: animation 408->303
95 Venus Spirit: animation 403->300, palette 2->0
97 Shade: animation 448->510
98 Fenrir: palette 5->2
101 Salamander: animation 459->466, palette 4->0
102 Mars Soul: animation 411->435, palette 0->2
103 Chimera Mage: palette 2->3
104 Mars Spirit: animation 411->301, palette 3->0
109 Lizard Guard: animation 401->429, palette 0->5
110 Raziel: animation 0->479, palette 0->3
111 Auronymous: animation 0->478, palette 0->1
112 Kyouzan: animation 0->480, palette 0->5
120 Lizard Fighter: palette 5->3
121 Mercury Soul: animation 429->436, palette 1->2
132 Mystery Dragon: animation 472->483, palette 2->5
134 Alice: animation 474->305, palette 3->2
135 Mercury Spirit: animation 474->303, palette 5->0
138 Tempest Lizard: palette 4->3
142 Mimic: palette 0->3
144 Mimic: palette 0->4
145 Mimic: palette 0->2
147 Mimic: palette 0->2
149 Jupiter Soul: animation 473->434, palette 0->1

# Appendix C: every changed run of 64 bytes or more, classified (classify.txt)

```
free list at 0x39310 to 0x394ac
  free 0x7795e2..0x7795e6 size 4 flag 0x18
  free 0x7ec197..0x7ec19c size 5 flag 0x18
  free 0x039c0a..0x039c10 size 6 flag 0x18
  free 0x03a1d6..0x03a1e7 size 17 flag 0x18
  free 0x0affee..0x0b0000 size 18 flag 0x8
  free 0x7ed08b..0x7ed09d size 18 flag 0x18
  free 0x799a9e..0x799aba size 28 flag 0x18
  free 0x77a7a5..0x77a7c5 size 32 flag 0x18
  free 0x7ec943..0x7ec968 size 37 flag 0x18
  free 0x798782..0x7987a9 size 39 flag 0x18
  free 0x7fd492..0x7fd4b9 size 39 flag 0x18
  free 0x0effd3..0x0f0000 size 45 flag 0x8
  free 0x79aaa0..0x79aad8 size 56 flag 0x18
  free 0x78c733..0x78c76b size 56 flag 0x18
  free 0x7d7652..0x7d768b size 57 flag 0x18
  free 0x7fc5d3..0x7fc617 size 68 flag 0x18
  free 0x794a72..0x794abd size 75 flag 0x18
  free 0x7a8c3a..0x7a8c8b size 81 flag 0x18
  free 0x0f5fa5..0x0f6000 size 91 flag 0x18
  free 0x78dc21..0x78dc7d size 92 flag 0x18
  free 0x785fe0..0x78603c size 92 flag 0x18
  free 0x7aa3cc..0x7aa42e size 98 flag 0x18
  free 0x0394ac..0x03951a size 110 flag 0x18
  free 0x7ac25e..0x7ac2d7 size 121 flag 0x18
  free 0x7842cb..0x78435e size 147 flag 0x18
  free 0x7fa437..0x7fa4eb size 180 flag 0x18
  free 0x0b4f13..0x0b4ff0 size 221 flag 0x18
  free 0x780742..0x78082a size 232 flag 0x18
  free 0x7fc618..0x7fc71f size 263 flag 0x18
  free 0x7f6d29..0x7f6e61 size 312 flag 0x18
  free 0x038ab6..0x038c07 size 337 flag 0x18
  free 0x0f3e7b..0x0f4000 size 389 flag 0x18
  free 0x7974f7..0x79773e size 583 flag 0x18
  free 0x014d60..0x015000 size 672 flag 0x8
  free 0x0a0cdd..0x0a1000 size 803 flag 0x8
  free 0x03b28e..0x03b607 size 889 flag 0x18
  free 0x03a2e7..0x03a67a size 915 flag 0x18
  free 0x039d10..0x03a0b6 size 934 flag 0x18
  free 0x0f1a64..0x0f2000 size 1436 flag 0x18
  free 0x7fc720..0x7fcd1d size 1533 flag 0x18
  free 0x0f8740..0x0f9000 size 2240 flag 0x18
  free 0x184698..0x185000 size 2408 flag 0x18
  free 0x089624..0x08a000 size 2524 flag 0x18
  free 0x076604..0x077000 size 2556 flag 0x8
  free 0x03a77a..0x03b18e size 2580 flag 0x18
  free 0x7fa4ec..0x7fb4a5 size 4025 flag 0x18
  free 0x31efd4..0x320000 size 4140 flag 0x8
  free 0x007c64..0x009000 size 5020 flag 0x8
  free 0x0c797c..0x0c9000 size 5764 flag 0x8
  free 0x7ef446..0x7f2f11 size 15051 flag 0x18
  free 0x7fd4bc..0x2000000 size 25176900 flag 0x8
0x01404d..0x014d5f len 3346 diff 3323 MapsTail+0x11 (clean: all zero)
      LIVE overlay TimberRoomsBc (compressed, 3348 bytes) [0x1404c..0x14d60]
0x038434..0x038c03 len 1999 diff 1993 TextMessageContexts+0x8
      LIVE text bank 2 payload (1666 bytes; clean was 0x3961a+1526) [0x38434..0x38ab6]
      FREE-LISTED 0x38ab6..0x38c07
      not live: 0x38ab6..0x38c03 (333 bytes) 
0x038c7d..0x039563 len 2278 diff 2154 TextMessageContexts+0x851
      text bank 0 length table [0x38c07..0x38d07]
      LIVE text bank 3 payload (1545 bytes; clean was 0x39d10+1239) [0x38d07..0x39310]
      LIVE free-space list (51 entries) [0x39310..0x394ac]
      text bank 1 length table [0x3951a..0x3961a]
      FREE-LISTED 0x394ac..0x3951a
      not live: 0x394ac..0x3951a (110 bytes) 
0x03958c..0x0395d0 len 68 diff 15 TextMessageContexts+0x1160
      text bank 1 length table [0x3951a..0x3961a]
0x03960e..0x039c0f len 1537 diff 1526 TextMessageContexts+0x11e2
      text bank 1 length table [0x3951a..0x3961a]
      LIVE overlay IncreaseItemAndLevel (compressed, 1520 bytes) [0x3961a..0x39c0a]
      FREE-LISTED 0x39c0a..0x39c10
0x039ced..0x03a1d6 len 1257 diff 1221 TextMessageContexts+0x18c1
      text bank 2 length table [0x39c10..0x39d10]
      LIVE overlay GomaCavePond (compressed, 288 bytes) [0x3a0b6..0x3a1d6]
      FREE-LISTED 0x39d10..0x3a0b6
      not live: 0x39d10..0x3a0b6 (934 bytes) copy of bank 6 payload at 0x39e7b: first 28 of 971 bytes equal the live one; copy of bank 7 payload at 0x39e7b: first 28 of 610 bytes equal the live one
0x03a2df..0x03a67f len 928 diff 909 TextMessageContexts+0x1eb3
      text bank 3 length table [0x3a1e7..0x3a2e7]
      text bank 4 length table [0x3a67a..0x3a77a]
      FREE-LISTED 0x3a2e7..0x3a67a
      not live: 0x3a2e7..0x3a67a (915 bytes) copy of bank 6 payload at 0x3a2e7: first 41 of 971 bytes equal the live one; copy of bank 7 payload at 0x3a2e7: first 61 of 610 bytes equal the live one
0x03a76d..0x03b18d len 2592 diff 2570 TextMessageContexts+0x2341
      text bank 4 length table [0x3a67a..0x3a77a]
      FREE-LISTED 0x3a77a..0x3b18e
      not live: 0x3a77a..0x3b18d (2579 bytes) copy of bank 1 payload at 0x3a77a: first 21 of 2649 bytes equal the live one
0x07396d..0x076603 len 11414 diff 11324 WindowSpritePointerTiles+0x5 (clean: all zero)
      LIVE overlay LogRoomsA (compressed, 11416 bytes) [0x7396c..0x76604]
0x07a8b8..0x07a90b len 83 diff 62 CharacterLevelExpTable+0x88
      not live: 0x7a8b8..0x7a90b (83 bytes) 
0x07aa48..0x07aa97 len 79 diff 58 CharacterLevelExpTable+0x218
      not live: 0x7aa48..0x7aa97 (79 bytes) 
0x07abd4..0x07ac23 len 79 diff 59 CharacterLevelExpTable+0x3a4
      not live: 0x7abd4..0x7ac23 (79 bytes) 
0x07ad60..0x07adaf len 79 diff 60 CharacterLevelExpTable+0x530
      not live: 0x7ad60..0x7adaf (79 bytes) 
0x07aeec..0x07af3b len 79 diff 59 CharacterLevelExpTable+0x6bc
      not live: 0x7aeec..0x7af3b (79 bytes) 
0x07b8a4..0x07b906 len 98 diff 42 ItemDefinitionTable+0x1fc (clean: all zero)
      not live: 0x7b8a4..0x7b906 (98 bytes) 
0x07ba7a..0x07baee len 116 diff 31 ItemDefinitionTable+0x3d2
      not live: 0x7ba7a..0x7baee (116 bytes) 
0x07bb0c..0x07bb9e len 146 diff 46 ItemDefinitionTable+0x464
      not live: 0x7bb0c..0x7bb9e (146 bytes) 
0x07bd38..0x07bd82 len 74 diff 31 ItemDefinitionTable+0x690
      not live: 0x7bd38..0x7bd82 (74 bytes) 
0x07bef0..0x07bf92 len 162 diff 52 ItemDefinitionTable+0x848
      not live: 0x7bef0..0x7bf92 (162 bytes) 
0x07c190..0x07c1fa len 106 diff 28 ItemDefinitionTable+0xae8
      not live: 0x7c190..0x7c1fa (106 bytes) 
0x07c3fc..0x07c441 len 69 diff 11 ItemDefinitionTable+0xd54
      not live: 0x7c3fc..0x7c441 (69 bytes) 
0x07c454..0x07c49d len 73 diff 12 ItemDefinitionTable+0xdac
      not live: 0x7c454..0x7c49d (73 bytes) 
0x07c4e0..0x07c521 len 65 diff 16 ItemDefinitionTable+0xe38
      not live: 0x7c4e0..0x7c521 (65 bytes) 
0x07c97d..0x07c9c1 len 68 diff 11 ItemDefinitionTable+0x12d5
      not live: 0x7c97d..0x7c9c1 (68 bytes) 
0x07ca30..0x07cb21 len 241 diff 80 ItemDefinitionTable+0x1388
      not live: 0x7ca30..0x7cb21 (241 bytes) 
0x07cb8c..0x07cc21 len 149 diff 33 ItemDefinitionTable+0x14e4
      not live: 0x7cb8c..0x7cc21 (149 bytes) 
0x07cd34..0x07cdd9 len 165 diff 35 ItemDefinitionTable+0x168c
      not live: 0x7cd34..0x7cdd9 (165 bytes) 
0x07ce0c..0x07ce91 len 133 diff 21 ItemDefinitionTable+0x1764
      not live: 0x7ce0c..0x7ce91 (133 bytes) 
0x07cf98..0x07d0ba len 290 diff 40 ItemDefinitionTable+0x18f0
      not live: 0x7cf98..0x7d0ba (290 bytes) 
0x07d334..0x07d3fa len 198 diff 28 ItemDefinitionTable+0x1c8c
      not live: 0x7d334..0x7d3fa (198 bytes) 
0x07d464..0x07d53a len 214 diff 77 ItemDefinitionTable+0x1dbc (clean: all zero)
      not live: 0x7d464..0x7d53a (214 bytes) 
0x07da68..0x07db15 len 173 diff 67 ItemDefinitionTable+0x23c0 (clean: all zero)
      not live: 0x7da68..0x7db15 (173 bytes) 
0x07ee8b..0x07f102 len 631 diff 153 AbilityDefinitions+0x33
      not live: 0x7ee8b..0x7f102 (631 bytes) 
0x07f131..0x07f274 len 323 diff 85 AbilityDefinitions+0x2d9
      not live: 0x7f131..0x7f274 (323 bytes) 
0x07f2a9..0x07f30c len 99 diff 17 AbilityDefinitions+0x451
      not live: 0x7f2a9..0x7f30c (99 bytes) 
0x07f33b..0x07f41c len 225 diff 75 AbilityDefinitions+0x4e3
      not live: 0x7f33b..0x7f41c (225 bytes) 
0x07f678..0x07f713 len 155 diff 66 AbilityDefinitions+0x820 (clean: all zero)
      not live: 0x7f678..0x7f713 (155 bytes) 
0x07f7c8..0x07f813 len 75 diff 25 AbilityDefinitions+0x970 (clean: all zero)
      not live: 0x7f7c8..0x7f813 (75 bytes) 
0x07f8a2..0x07f8f3 len 81 diff 17 AbilityDefinitions+0xa4a
      not live: 0x7f8a2..0x7f8f3 (81 bytes) 
0x07f989..0x07fa42 len 185 diff 29 AbilityDefinitions+0xb31
      not live: 0x7f989..0x7fa42 (185 bytes) 
0x07fa59..0x07fb71 len 280 diff 90 AbilityDefinitions+0xc01
      not live: 0x7fa59..0x7fb71 (280 bytes) 
0x07ff48..0x080053 len 267 diff 106 AbilityDefinitions+0x10f0 (clean: all zero)
      not live: 0x7ff48..0x80053 (267 bytes) 
0x0800c8..0x080113 len 75 diff 30 AbilityDefinitions+0x1270 (clean: all zero)
      not live: 0x800c8..0x80113 (75 bytes) 
0x080ed7..0x080f1b len 68 diff 32 EnemyDefinitions+0xf
      not live: 0x80ed7..0x80f1b (68 bytes) 
0x0815bc..0x0815ff len 67 diff 28 EnemyDefinitions+0x6f4
      not live: 0x815bc..0x815ff (67 bytes) 
0x081610..0x081653 len 67 diff 20 EnemyDefinitions+0x748
      not live: 0x81610..0x81653 (67 bytes) 
0x081663..0x0816a7 len 68 diff 31 EnemyDefinitions+0x79b
      not live: 0x81663..0x816a7 (68 bytes) 
0x08203b..0x08207f len 68 diff 35 EnemyDefinitions+0x1173
      not live: 0x8203b..0x8207f (68 bytes) 
0x082288..0x0822cb len 67 diff 16 EnemyDefinitions+0x13c0
      not live: 0x82288..0x822cb (67 bytes) 
0x0825cf..0x082613 len 68 diff 24 EnemyDefinitions+0x1707
      not live: 0x825cf..0x82613 (68 bytes) 
0x08286f..0x0828b3 len 68 diff 31 EnemyDefinitions+0x19a7
      not live: 0x8286f..0x828b3 (68 bytes) 
0x082917..0x082977 len 96 diff 48 EnemyDefinitions+0x1a4f
      not live: 0x82917..0x82977 (96 bytes) 
0x082ad6..0x082b53 len 125 diff 49 EnemyDefinitions+0x1c0e
      not live: 0x82ad6..0x82b53 (125 bytes) 
0x082c34..0x082cc0 len 140 diff 48 EnemyDefinitions+0x1d6c
      not live: 0x82c34..0x82cc0 (140 bytes) 
0x082d07..0x082d4b len 68 diff 31 EnemyDefinitions+0x1e3f
      not live: 0x82d07..0x82d4b (68 bytes) 
0x082df2..0x082e64 len 114 diff 53 EnemyDefinitions+0x1f2a
      not live: 0x82df2..0x82e64 (114 bytes) 
0x08304f..0x0830b0 len 97 diff 42 EnemyDefinitions+0x2187
      not live: 0x8304f..0x830b0 (97 bytes) 
0x0830e6..0x08313b len 85 diff 42 EnemyDefinitions+0x221e
      not live: 0x830e6..0x8313b (85 bytes) 
0x08329b..0x0832df len 68 diff 29 EnemyDefinitions+0x23d3
      not live: 0x8329b..0x832df (68 bytes) 
0x0832ef..0x083331 len 66 diff 30 EnemyDefinitions+0x2427 (clean: all zero)
      not live: 0x832ef..0x83331 (66 bytes) 
0x083343..0x083385 len 66 diff 30 EnemyDefinitions+0x247b (clean: all zero)
      not live: 0x83343..0x83385 (66 bytes) 
0x083397..0x0833d9 len 66 diff 27 EnemyDefinitions+0x24cf (clean: all zero)
      not live: 0x83397..0x833d9 (66 bytes) 
0x08343f..0x083481 len 66 diff 33 EnemyDefinitions+0x2577
      not live: 0x8343f..0x83481 (66 bytes) 
0x083494..0x0834d7 len 67 diff 25 EnemyDefinitions+0x25cc
      not live: 0x83494..0x834d7 (67 bytes) 
0x08350e..0x08357d len 111 diff 44 EnemyDefinitions+0x2646
      not live: 0x8350e..0x8357d (111 bytes) 
0x083aa2..0x083b67 len 197 diff 85 EnemyDefinitions+0x2bda
      not live: 0x83aa2..0x83b67 (197 bytes) 
0x083fbb..0x084000 len 69 diff 31 EnemyDefinitions+0x30f3
      not live: 0x83fbb..0x84000 (69 bytes) 
0x089624..0x08a000 len 2524 diff 2495 DjinnDefinitionTable+0x3b8 (clean: all zero)
      FREE-LISTED 0x89624..0x8a000
      not live: 0x89624..0x8a000 (2524 bytes) copy of bank 1 payload at 0x89624: first 21 of 2649 bytes equal the live one
0x0a0284..0x0a0cdd len 2649 diff 2621 MapScreenAreaMarkers+0x14c (clean: all zero)
      LIVE text bank 1 payload (2649 bytes; clean was 0x38d07+2067) [0xa0284..0xa0cdd]
0x0af315..0x0affed len 3288 diff 3259 DjinnFiguresSpriteIds+0x11 (clean: all zero)
      LIVE overlay Lalivero (compressed, 3290 bytes) [0xaf314..0xaffee]
0x0b4ac4..0x0b4ffd len 1337 diff 1252 InnPricesPerGuest+0xe (clean: all zero)
      LIVE text bank 4 payload (1103 bytes; clean was 0x3a2e7+915) [0xb4ac4..0xb4f13]
      FREE-LISTED 0xb4f13..0xb4ff0
      not live: 0xb4f13..0xb4ffd (234 bytes) 
0x0c31dc..0x0c321d len 65 diff 33 AbilityBattleEffects+0x43c (clean: all zero)
      not live: 0xc31dc..0xc321d (65 bytes) 
0x0c6e69..0x0c6ee4 len 123 diff 41 Formations+0x1231
      not live: 0xc6e69..0xc6ee4 (123 bytes) 
0x0ef055..0x0effd2 len 3965 diff 3925 BlitterImmediatePowers+0x21 (clean: all zero)
      LIVE overlay LemurianShip (compressed, 3967 bytes) [0xef054..0xeffd3]
0x0f1a64..0x0f2000 len 1436 diff 1420 CreditsFont+0x2f4 (clean: all zero)
      FREE-LISTED 0xf1a64..0xf2000
      not live: 0xf1a64..0xf2000 (1436 bytes) copy of bank 3 payload at 0xf1a64: first 51 of 1545 bytes equal the live one
0x0f3ab0..0x0f3ffd len 1357 diff 1236 TitlePaletteFadeChannelCurveContrast+0x42 (clean: all zero)
      LIVE text bank 6 payload (971 bytes; clean was 0x3b28e+889) [0xf3ab0..0xf3e7b]
      FREE-LISTED 0xf3e7b..0xf4000
      not live: 0xf3e7b..0xf3ffd (386 bytes) 
0x0f5428..0x0f5ff2 len 3018 diff 2991 LuckyDiceRowDepths+0xe (clean: all zero)
      LIVE text bank 5 payload (2941 bytes; clean was 0x3a77a+2580) [0xf5428..0xf5fa5]
      FREE-LISTED 0xf5fa5..0xf6000
      not live: 0xf5fa5..0xf5ff2 (77 bytes) 
0x0f8740..0x0f8ffb len 2235 diff 2206 LuckyWheelsTitleLetterWidths+0xa (clean: all zero)
      FREE-LISTED 0xf8740..0xf9000
      not live: 0xf8740..0xf8ffb (2235 bytes) copy of bank 1 payload at 0xf8740: first 21 of 2649 bytes equal the live one; copy of bank 6 payload at 0xf8a2a: first 12 of 971 bytes equal the live one; copy of bank 7 payload at 0xf8a2a: first 12 of 610 bytes equal the live one
0x184698..0x184ff4 len 2396 diff 2366 SongSeUnusedSparklingLettering+0x18 (clean: all zero)
      FREE-LISTED 0x184698..0x185000
      not live: 0x184698..0x184ff4 (2396 bytes) copy of bank 1 payload at 0x184698: first 21 of 2649 bytes equal the live one
0x779274..0x7795e2 len 878 diff 871 OverlayTitle+0xec
      LIVE overlay Title (compressed, 1114 bytes) [0x779188..0x7795e2]
0x7796c2..0x77a7a5 len 4323 diff 4299 OverlayFileScreen+0xda
      LIVE overlay FileScreen (compressed, 4541 bytes) [0x7795e8..0x77a7a5]
0x77a9b3..0x7842cb len 39192 diff 39012 OverlayWorldMap+0x1eb
      LIVE overlay WorldMap (compressed, 13420 bytes) [0x77a7c8..0x77dc34]
      LIVE overlay ValePrologue (compressed, 11022 bytes) [0x77dc34..0x780742]
      LIVE overlay Vale (compressed, 15009 bytes) [0x78082a..0x7842cb]
      FREE-LISTED 0x780742..0x78082a
      not live: 0x780742..0x78082a (232 bytes) 
0x784360..0x785fe0 len 7296 diff 7261 OverlayValePlaza+0x0
      LIVE overlay ValePlaza (compressed, 7296 bytes) [0x784360..0x785fe0]
0x78b2ac..0x78c733 len 5255 diff 5226 OverlaySolSanctumLunaSolRooms+0x0
      LIVE overlay SolSanctumLunaSolRooms (compressed, 5255 bytes) [0x78b2ac..0x78c733]
0x78c81e..0x78dc21 len 5123 diff 5099 OverlaySolSanctumStatue+0xb2
      LIVE overlay SolSanctumStatue (compressed, 5301 bytes) [0x78c76c..0x78dc21]
0x7937dd..0x793952 len 373 diff 337 OverlayVault+0x75
      LIVE overlay Vault (compressed, 4874 bytes) [0x793768..0x794a72]
0x79398a..0x794a72 len 4328 diff 4306 OverlayVault+0x222
      LIVE overlay Vault (compressed, 4874 bytes) [0x793768..0x794a72]
0x794ac0..0x797694 len 11220 diff 11173 OverlayLogRoomsA+0x0
      LIVE overlay BabiLighthouse (compressed, 7980 bytes) [0x794ac0..0x7969ec]
      LIVE text bank 0 payload (2827 bytes; clean was 0x38434+2003) [0x7969ec..0x7974f7]
      FREE-LISTED 0x7974f7..0x79773e
      not live: 0x7974f7..0x797694 (413 bytes) 
0x7977ab..0x798782 len 4055 diff 4033 OverlayStoneRooms+0x6b
      LIVE overlay StoneRooms (compressed, 588 bytes) [0x797740..0x79798c]
      LIVE overlay VaultRevisit (compressed, 3574 bytes) [0x79798c..0x798782]
0x79999e..0x799a9e len 256 diff 228 OverlayGomaCavePond+0x6
      LIVE overlay TestScenes (compressed, 262 bytes) [0x799998..0x799a9e]
0x799bd4..0x799c44 len 112 diff 112 OverlayGomaCavePillar+0x118
      LIVE overlay GomaCavePillar (compressed, 4068 bytes) [0x799abc..0x79aaa0]
0x799cc4..0x79aaa0 len 3548 diff 3520 OverlayGomaCavePillar+0x208
      LIVE overlay GomaCavePillar (compressed, 4068 bytes) [0x799abc..0x79aaa0]
0x7a739f..0x7a8c3a len 6299 diff 6271 OverlayImil+0x107
      LIVE overlay Imil (compressed, 6562 bytes) [0x7a7298..0x7a8c3a]
0x7a8c8c..0x7aa3cc len 5952 diff 5924 OverlayImilFuchinFalls+0x0
      LIVE overlay ImilFuchinFalls (compressed, 5952 bytes) [0x7a8c8c..0x7aa3cc]
0x7aa4cd..0x7ac25e len 7569 diff 7536 OverlayMercuryLighthouseEntrance+0x9d
      LIVE overlay MercuryLighthouseEntrance (compressed, 7726 bytes) [0x7aa430..0x7ac25e]
0x7d647d..0x7d7652 len 4565 diff 4514 OverlayTolbiGames+0x65
      LIVE overlay TolbiGames (compressed, 4666 bytes) [0x7d6418..0x7d7652]
0x7ebe52..0x7ebee2 len 144 diff 144 OverlaySuhalla+0x56
      LIVE overlay Suhalla (compressed, 923 bytes) [0x7ebdfc..0x7ec197]
0x7ebef7..0x7ec197 len 672 diff 667 OverlaySuhalla+0xfb
      LIVE overlay Suhalla (compressed, 923 bytes) [0x7ebdfc..0x7ec197]
0x7ec23c..0x7ec943 len 1799 diff 1770 OverlayTimberRoomsA+0xa0
      LIVE overlay TimberRoomsA (compressed, 1959 bytes) [0x7ec19c..0x7ec943]
0x7ec9ee..0x7ed08b len 1693 diff 1678 OverlaySuhallaGate+0x86
      LIVE overlay SuhallaGate (compressed, 1827 bytes) [0x7ec968..0x7ed08b]
0x7ed1ae..0x7ef446 len 8856 diff 8813 OverlayTunnelRuins+0x10e
      LIVE overlay TunnelRuins (compressed, 9126 bytes) [0x7ed0a0..0x7ef446]
0x7f2230..0x7f2ecc len 3228 diff 3208 OverlayTimberRoomsBc+0x78
      FREE-LISTED 0x7ef446..0x7f2f11
      not live: 0x7f2230..0x7f2ecc (3228 bytes) 
0x7f2fab..0x7fa437 len 29836 diff 29675 OverlayVenusLighthouse+0x97
      LIVE overlay VenusLighthouse (compressed, 15893 bytes) [0x7f2f14..0x7f6d29]
      LIVE overlay VenusLighthouseAerie (compressed, 13779 bytes) [0x7f6e64..0x7fa437]
      FREE-LISTED 0x7f6d29..0x7f6e61
      not live: 0x7f6d29..0x7f6e64 (315 bytes) 
0x7fb5b1..0x7fc5d3 len 4130 diff 4099 OverlayBattleArena+0x109
      LIVE overlay BattleArena (compressed, 4395 bytes) [0x7fb4a8..0x7fc5d3]
0x7fc618..0x7fc71c len 260 diff 258 OverlayTestScenes+0x0
      FREE-LISTED 0x7fc618..0x7fc71f
      not live: 0x7fc618..0x7fc71c (260 bytes) 
0x7fcdb0..0x7fd492 len 1762 diff 1744 OverlayMenuTest+0x90
      LIVE overlay MenuTest (compressed, 1906 bytes) [0x7fcd20..0x7fd492]
```

# Appendix D: overlays (overlays.txt)

```
Fallen Star vs clean TBS: scene overlays (ResourceDirectoryTable 0x320000, entries OverlayIdTitle 879 .. 974)
Method: agentG/ovlall.py = agentE/ovl.py unlz (both stream kinds) + BL unfilter; every CLEAN overlay's output was compared with out/tbs-en/overlays/<Name>.bin (verify=True on all 96).
Result: 64 overlays are byte-identical in compressed form and unmoved. 32 were recompressed by the hack's editor (always stream kind 0, a little smaller), 11 of them moved; ALL 32 DECOMPRESS TO EXACTLY THE CLEAN BYTES (dec diff bytes=0, cmp of agentG/ov/<Name>.clean.bin and .hack.bin). No scene code, chest, encounter, formation or text number differs in any overlay.

== recompressed (identical after decompression) ==
879 Title: clean@0x779188 len 1118 tag 0 -> hack@0x779188 len 1114 tag 0; dec 1618 -> 1618; verify=True reflen=1618; compressed_same=False; dec diff bytes=0
880 FileScreen: clean@0x7795e8 len 4573 tag 0 -> hack@0x7795e8 len 4541 tag 0; dec 5914 -> 5914; verify=True reflen=5914; compressed_same=False; dec diff bytes=0
881 WorldMap: clean@0x77a7c8 len 13652 tag 0 -> hack@0x77a7c8 len 13420 tag 0; dec 26524 -> 26524; verify=True reflen=26524; compressed_same=False; dec diff bytes=0
882 ValePrologue: clean@0x77dd1c len 11132 tag 1 -> hack@0x77dc34 len 11022 tag 0; dec 22520 -> 22520; verify=True reflen=22520; compressed_same=False; dec diff bytes=0
883 Vale: clean@0x780898 len 15046 tag 1 -> hack@0x78082a len 15009 tag 0; dec 30764 -> 30764; verify=True reflen=30764; compressed_same=False; dec diff bytes=0
884 ValePlaza: clean@0x784360 len 7388 tag 1 -> hack@0x784360 len 7296 tag 0; dec 16084 -> 16084; verify=True reflen=16084; compressed_same=False; dec diff bytes=0
890 SolSanctumLunaSolRooms: clean@0x78b2ac len 5311 tag 1 -> hack@0x78b2ac len 5255 tag 0; dec 11740 -> 11740; verify=True reflen=11740; compressed_same=False; dec diff bytes=0
891 SolSanctumStatue: clean@0x78c76c len 5393 tag 0 -> hack@0x78c76c len 5301 tag 0; dec 10616 -> 10616; verify=True reflen=10616; compressed_same=False; dec diff bytes=0
898 Vault: clean@0x793768 len 4949 tag 0 -> hack@0x793768 len 4874 tag 0; dec 10484 -> 10484; verify=True reflen=10484; compressed_same=False; dec diff bytes=0
899 LogRoomsA: clean@0x794ac0 len 11390 tag 1 -> hack@0x7396c len 11416 tag 0; dec 25848 -> 25848; verify=True reflen=25848; compressed_same=False; dec diff bytes=0
900 StoneRooms: clean@0x797740 len 592 tag 0 -> hack@0x797740 len 588 tag 0; dec 1232 -> 1232; verify=True reflen=1232; compressed_same=False; dec diff bytes=0
901 VaultRevisit: clean@0x797990 len 3609 tag 0 -> hack@0x79798c len 3574 tag 0; dec 6720 -> 6720; verify=True reflen=6720; compressed_same=False; dec diff bytes=0
904 GomaCavePond: clean@0x799998 len 290 tag 0 -> hack@0x3a0b6 len 288 tag 0; dec 500 -> 500; verify=True reflen=500; compressed_same=False; dec diff bytes=0
905 GomaCavePillar: clean@0x799abc len 4124 tag 0 -> hack@0x799abc len 4068 tag 0; dec 6380 -> 6380; verify=True reflen=6380; compressed_same=False; dec diff bytes=0
921 Imil: clean@0x7a7298 len 6643 tag 0 -> hack@0x7a7298 len 6562 tag 0; dec 12780 -> 12780; verify=True reflen=12780; compressed_same=False; dec diff bytes=0
922 ImilFuchinFalls: clean@0x7a8c8c len 6050 tag 1 -> hack@0x7a8c8c len 5952 tag 0; dec 13096 -> 13096; verify=True reflen=13096; compressed_same=False; dec diff bytes=0
923 MercuryLighthouseEntrance: clean@0x7aa430 len 7847 tag 0 -> hack@0x7aa430 len 7726 tag 0; dec 12284 -> 12284; verify=True reflen=12284; compressed_same=False; dec diff bytes=0
951 TolbiGames: clean@0x7d6418 len 4723 tag 0 -> hack@0x7d6418 len 4666 tag 0; dec 8298 -> 8298; verify=True reflen=8298; compressed_same=False; dec diff bytes=0
961 Suhalla: clean@0x7ebdfc len 928 tag 0 -> hack@0x7ebdfc len 923 tag 0; dec 2228 -> 2228; verify=True reflen=2228; compressed_same=False; dec diff bytes=0
962 TimberRoomsA: clean@0x7ec19c len 1996 tag 0 -> hack@0x7ec19c len 1959 tag 0; dec 5068 -> 5068; verify=True reflen=5068; compressed_same=False; dec diff bytes=0
963 SuhallaGate: clean@0x7ec968 len 1845 tag 0 -> hack@0x7ec968 len 1827 tag 0; dec 3740 -> 3740; verify=True reflen=3740; compressed_same=False; dec diff bytes=0
964 TunnelRuins: clean@0x7ed0a0 len 9300 tag 0 -> hack@0x7ed0a0 len 9126 tag 0; dec 16764 -> 16764; verify=True reflen=16764; compressed_same=False; dec diff bytes=0
965 BabiLighthouse: clean@0x7ef4f4 len 8088 tag 0 -> hack@0x794ac0 len 7980 tag 0; dec 15604 -> 15604; verify=True reflen=15604; compressed_same=False; dec diff bytes=0
966 Lalivero: clean@0x7f148c len 3372 tag 1 -> hack@0xaf314 len 3290 tag 0; dec 8424 -> 8424; verify=True reflen=8424; compressed_same=False; dec diff bytes=0
967 TimberRoomsBc: clean@0x7f21b8 len 3417 tag 0 -> hack@0x1404c len 3348 tag 0; dec 8616 -> 8616; verify=True reflen=8616; compressed_same=False; dec diff bytes=0
968 VenusLighthouse: clean@0x7f2f14 len 16205 tag 0 -> hack@0x7f2f14 len 15893 tag 0; dec 30732 -> 30732; verify=True reflen=30732; compressed_same=False; dec diff bytes=0
969 VenusLighthouseAerie: clean@0x7f6e64 len 13959 tag 1 -> hack@0x7f6e64 len 13779 tag 0; dec 26464 -> 26464; verify=True reflen=26464; compressed_same=False; dec diff bytes=0
970 LemurianShip: clean@0x7fa4ec len 4025 tag 0 -> hack@0xef054 len 3967 tag 0; dec 6904 -> 6904; verify=True reflen=6904; compressed_same=False; dec diff bytes=0
971 BattleArena: clean@0x7fb4a8 len 4463 tag 0 -> hack@0x7fb4a8 len 4395 tag 0; dec 8012 -> 8012; verify=True reflen=8012; compressed_same=False; dec diff bytes=0
972 TestScenes: clean@0x7fc618 len 263 tag 0 -> hack@0x799998 len 262 tag 0; dec 672 -> 672; verify=True reflen=672; compressed_same=False; dec diff bytes=0
973 IncreaseItemAndLevel: clean@0x7fc720 len 1533 tag 0 -> hack@0x3961a len 1520 tag 0; dec 2768 -> 2768; verify=True reflen=2768; compressed_same=False; dec diff bytes=0
974 MenuTest: clean@0x7fcd20 len 1945 tag 0 -> hack@0x7fcd20 len 1906 tag 0; dec 5772 -> 5772; verify=True reflen=5772; compressed_same=False; dec diff bytes=0

== untouched (compressed bytes identical, same address) ==
ValeKradensCottage: CottageRoomsA: CottageRoomsB: Sanctum: ValeEruption: SolSanctumPsynergyStone: SolSanctumMaze: SolSanctumCorridor: SolSanctumEntrance: SolSanctumElementalStarRoom: SolSanctumEruption: LogRoomsB: GomaCaveEntrance: GomaCaveStream: Bilibin: CottageRoomsC: McCoyPalace: McCoyPalaceGrounds: Kolima: LogRoomsC: KolimaForestEntrance: KolimaForestGlade: KolimaForestCliff: KolimaForestFloodgate: KolimaForestTree: TreeRooms: TretTreeBranch: BilibinCave: MercuryLighthouse: MercuryLighthouseAerie: FuchinTemple: MogallForest: Xian: LacquerRoomsB: AlpineCrossingLamaTemple: Altin: AltinPeak: LamakanDesert: ValeCave: VaultCave: Kalay: StuccoRoomsA: HammetPalace: Lunpa: RockRooms: WestLunpaCave: KalayTolbiDocks: TolbiShipDeck: TolbiShipMast: ShipRooms: CrossboneIsle: CrossboneIsleSteppingStones: CrossboneIsleKeys: Tolbi: StuccoRoomsB: BabiPalace: ColosseumEntrance: ColosseumAzartMatch: ColosseumSatrageMatch: ColosseumNavampaMatch: AltmillerCave: GondowanCave: LunpaFortress: SuhallaDesert: 
```
