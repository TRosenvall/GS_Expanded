<!-- Read out of Golden Sun Reloaded (Caledor's work, included with their permission) beside the clean ROM, 4 December 2026, as the specification the Reloaded pack is written from. Claims marked UNCONFIRMED were not proved. See docs/packs.md. -->

# Golden Sun Reloaded vs clean TBS (EN): data changes outside the big tables

Clean ROM = baserom.gba (byte-identical to out/tbs-en/tbs-en.gba, checked with cmp). 44,060 bytes differ in 759 runs
(runs merged over gaps of 16 or fewer equal bytes). Full run list with owning symbol:
`agentC/runs_all.txt`. Scripts: `runs.py`, `map.py`, `textdec.py`, `textdiff.py`, `texttsv.py`, `banks.py`, `world.py`,
`tables.py`, `misc.py` (all in agentC/). The ROMs were only read (python -I, xxd, objdump -D).

## 1. Large changed regions

### Summary: almost all of them are TEXT, moved by a text editor into free space
The message archive (games/tbs/text/messages.s, built by tools/ags-text) is: TextMessageModels 0x37464 (Huffman
trees), TextMessageContexts 0x3842c (8 bytes), then 42 banks of 256 messages, each a payload block followed by a
256-byte length table, then TextMessageBanks 0x736b8 (42 pairs: payload pointer, length-table pointer).
- The models (0x37464-0x38433) are byte-identical in the hack: the hack re-encoded changed messages with the ORIGINAL
  Huffman trees.
- Length tables stay where they were (edited in place). Payload blocks whose size changed were moved; the pointer in
  TextMessageBanks was repointed (22 changed bytes at 0x736b8-0x7375f).
Evidence: `banks.py` output; every message decodes cleanly from the new locations (section 2).

| bank (messages) | clean payload | hack payload | size clean -> hack |
|---|---|---|---|
| 0 (0-255) | 0x038434 | **0x0f8740** (fill after LuckyWheelsTitleLetterWidths) | 2003 -> 2059 |
| 1 (256-511) | 0x038d07 | in place | 2067 -> 2017 |
| 2 (512-767) | 0x03961a | 0x038434 (bank 0's old place) | 1526 -> 1543 |
| 3 (768-1023) | 0x039d10 | **0x0b4ac4** (fill after InnPricesPerGuest) | 1239 -> 1268 |
| 4 (1024-1279) | 0x03a2e7 | 0x039d10 (bank 3's old place) | 915 -> 1007 |
| 5 (1280-1535) | 0x03a77a | **0x0f5428** (fill after LuckyDiceRowDepths) | 2580 -> 2689 |
| 6 (1536-1791) | 0x03b28e | 0x03a2e7 (bank 4's old place) | 889 -> 908 |
| 7 (1792-2047) | 0x03b707 | 0x03b28e (bank 6's old place) | 610 -> 656 |
| 8 (2048-2303) | 0x03ba69 | **0x0af314** (fill after DjinnFiguresSpriteIds) | 3132 -> 3142 |
| 9 (2304-2559) | 0x03c7a5 | 0x03ba69 (bank 8's old place) | 2647 -> 2650 |
| 11 (2816-3071) | 0x03da04 | in place | 2143 -> 2128 |
| 12 (3072-3327) | 0x03e363 | in place | 4425 -> 4425 |
| 17 (4352-4607) | 0x044e0e | **0x07396c** (fill after WindowSpritePointerTiles) | 6939 -> 6941 |
| 21 (5376-5631) | 0x04be05 | 0x044e0e (bank 17's old place) | 6398 -> 6408 |
All other banks are byte-identical and unmoved. Bank 21's old place 0x04be05 still holds its old bytes (unchanged, now dead).

### The regions asked about
| offset (len) | clean ROM (linker map) | hack |
|---|---|---|
| 0x038434-0x03f47c (ten runs) | text bank payloads + length tables, banks 0-12 | text: banks 2,4,6,7,9 written over older banks' places, banks 1,11,12 edited in place, length tables edited. Not graphics, not code. |
| 0x044e0e (6409) | text, bank 17 payload | text, bank 21 payload (6408 bytes) |
| 0x07396c (6941) | `*fill*` 0x0807396c len 0x3694, zeros, after WindowSpritePointerTiles (window/fixed_tile_blocks.o), up to StubsGame 0x77000 | text, bank 17 payload (exactly 6941 bytes) |
| 0x0af314 (3142) | `*fill*` 0xcec zeros after DjinnFiguresSpriteIds | text, bank 8 payload (exactly 3142 bytes) |
| 0x0b4ac4 (1268) | `*fill*` 0x53e zeros after InnPricesPerGuest (shop tables) | text, bank 3 payload (exactly 1268 bytes). InnPricesPerGuest/SanctumServiceTunes themselves are identical. |
| 0x0f5428 (2927) | `*fill*` 0xbda zeros after LuckyDiceRowDepths | text, bank 5 payload (2689 bytes, to 0xf5ea9) + the editor's free-space list (0xf5ea9-0xf5f94, see below) |
| 0x0f8740 (2235) | `*fill*` 0x8c2 zeros after LuckyWheelsTitleLetterWidths | text, bank 0 payload (2059 bytes, to 0xf8f4b) + a stale older copy of the free-space list (0xf8f4f-0xf8ffa) |
| 0x7fcd20 (~800) | OverlayMenuTest (compressed overlay), ends 0x7fd4bc; zeros after | **No byte differs in 0x7fcd20-0x7fda03.** First change after it is 0x7fda04. |
| 0x7fda04 (53) | zeros (past the end of the built ROM's data, 0x7fd4bc) | new ITEM ICON picture; ItemIcons[192] repointed 0x0802cf4f -> 0x087fda00. Decodes with the icon4 codec to exactly 256 pixels (a potion-bottle shape; clean icon 192 was the "??" placeholder). Item 192's use is in the item table (other agent). |
| 0x7ff002-0x7ff22f (two runs: 63 + 478) | zeros | eight new PSYNERGY ICON pictures (see below). The objdump of this range is nonsense as Thumb; every block decodes as a 16x16 icon. |
| 0x7ffe00 (108) | zeros | a 27-entry table of Thumb code pointers (0x080775c3 ... 0x080776fd, all inside gmUnitCalculate), referenced by a literal at 0x0776f0: a relocated/extended jump table for gmUnitCalculate's item-effect switch (cases point at old and new case bodies, default 0x080776fd). CODE support data, not game data. |
| 0x7fff30 (94) and 0x7fff90 (92) | zeros | two byte tables indexed by effect id, referenced by literals at 0x079e98 and 0x079d98 in the rewritten gmBattleGetEffectBaseSuccessRate (see 1.3). |

### 1.1 The editor's free-space list (new data, not in the clean game)
ROM 0x320000 (ResourceDirectoryTable[0], clean value 0x08000000) now holds 0x080f5ea9. At 0xf5ea9 is a list of
(address, size) pairs sorted by size, ended by ff ff ff 7f; address high byte 0x18 marks blocks inside text areas, 0x08
other ROM space. Every entry ends exactly at a length table, a 0x1000 boundary, or 0x2000000, and they match the holes
left by the bank moves (e.g. 0x03961a/1526 = bank 2's old place; 0x04be05/6398 = bank 21's old place; 0x7fd4bc to
0x2000000 = everything past the game's data). So this is the text editor's free-space bookkeeping. It lists the linker
`*fill*` gaps at 0x007c64, 0x01404c, 0x089624, 0x0a0284, 0x0c797c, 0x0ef054, 0x0f1a64, 0x0f3ab0, 0x184698, 0x31efd4 as
free too. Which editor wrote it is UNCONFIRMED. A second, older copy at 0xf8f4f is dead. Full parse:
`agentC/freelist.txt` (live list: 29 entries from 0x03a673/7 up to 0x7fd4bc/0x1802b44).
NOTE: ResourceDirectoryTable entry 0 is changed by this; whether the game ever reads entry 0 is UNCONFIRMED.
NOTE: the list calls 0x7fd4bc+ free, yet the hack's hand-placed icons/tables sit at 0x7fda00-0x7fffeb.

### 1.2 Icons (pictures DID change)
Codec: tools/shared/compress.c compressIcon (move-to-front + prefix code, LSB-first); verified on clean icons
(256 pixels each). Rendered pixel grids: `agentC/icons_and_freelist.txt`.
- ItemIcons[192]: 0x0802cf4f -> 0x087fda00 (new picture).
- PsynergyIcons repointed to new pictures: [0] -> 0x087ff0b0 (was the "X" blank; now a sword/staff), [92] -> 0x087ff000,
  [112] -> 0x087ff0f0, [113] -> 0x087ff121, [114] -> 0x087ff15e (three lightning bolts of growing size),
  [126] -> 0x087ff1b0, [127] -> 0x087ff1e7, [159] -> 0x087ff050.
- PsynergyIcons redrawn in place (pointer unchanged): [110] and [111] at 0x02fbbc/0x02fc00 (run 0x02fbc5, 123 bytes):
  same shapes, right-hand arrow recoloured (colours 6/5 -> 2/4); [128] at 0x030055 (run 0x030057, 68 bytes): wholly new picture.
- No other icon pointer or icon data differs. Which abilities use these icon numbers is in the ability table (other agent).

### 1.3 Other changed runs of 64 bytes or more (outside text and the big tables)
| offset (len, bytes differing) | where | what |
|---|---|---|
| 0x022c54 (73, 6) | mnBattleDjinnMenuShowChangePreview | code patch (scattered bytes) |
| 0x02fbc5 (123), 0x030057 (68) | psynergy icon data | icons 110, 111, 128 (above) |
| 0x0775c0 (108), 0x0777ae (81, 6) | gmUnitCalculate | code: new switch-case bodies; uses the jump table at 0x7ffe00 |
| 0x079d7e (285, 276) | gmBattleGetEffectBaseSuccessRate (0x79d7c-0x79e9b) | function REPLACED: now a table lookup, plus several unrelated small helper routines packed into the freed space (disassembles as sensible Thumb: push/ldr/bl/pop). Table A 0x7fff30 (normal), table B 0x7fff90 used when byte [r6+0x42] >= 40; values < 151 returned as is, values >= 151 return -(v-151) (251 = -100, 151 = -0). Meaning of [r6+0x42] UNCONFIRMED. Table A, index = effect id 0..93: 8,9,12,13,16,17 = 75,125 pairs; 18..28 = 45,40,70,50,40,60,45,55,60,20,60; 30=40; 34=30; 35-38=90; 39=70; 41=0; 43=0; 53=115; 54=5; 58=130; 67=100; 75=100; 80=100; 82=40; 83=130; 85=100; all others 251. Table B is the same except 18,19,22,23,24,26,27,28,30,34,39,41,43,54,82 = 151. |
| 0x0aa31a (112, 106) | mnAbilityApplyToTargets | code |
| 0x0bc2f2 (136, 122), 0x0bcce8 (80, 79) | btAbilityApplyToTarget (25 runs in all) | code |
| 0x4142f1 (152, 150) | FieldWorldMapPerspectiveTiles (map/world/blocks.blocks), world tile 45 | DATA: 9 world-map cells in one row had their encounter region (bits 24-30) changed 3 -> 2. In games/tbs/src/map/world/blocks.tsv coordinates: data row y=28, columns x=213, 215, 216, 217, 218, 219, 221, 222, 223 (e.g. 0x03000356 -> 0x02000356). Decoded both ROMs' tile 45 (flag-byte LZ, MSB-first, ends exactly at next tile's offset); same compressed size, offset table untouched. |
| 0x0c7a00 (12) | `*fill*` after BattleSprites | 6 Thumb instructions (r3 = sign-extended 3*r3): code helper, not sprite data |
Smaller code patches (under 64 bytes) exist in about 30 more functions (gmUnitLevelUp, mnBattleCollectPartyCommands,
btEffectRunTitanBlade, btUnitCountDown*, ...): see runs_all.txt.

## 2. Text
Decoder written from tools/ags-text/archive.c (`textdec.py`); it reproduces en.po for all 10,723 clean messages
(the only 12 mismatches are colour names: en.po writes {text_color:yellow}, the decoder prints {text_color:5}).
**226 messages differ.** Full list: `agentC/text_changes.tsv` (message, name, group, index in group, old, new).
en.po names almost all of them only "message"; the one named is 5486 MsgImilMiaIsAGoodGirlI.

| group (message range; index = message - base) | changed |
|---|---|
| item descriptions (117-385, MsgItemPlainName + item) | 49 |
| item names (386-654, MsgItemName + item) | 18 |
| enemy names (655-818, MsgEnemyName + row) | 7 |
| ability names (819-1337, MsgAbilityName + ability; includes monster skills and item-use abilities) | 54 |
| ability descriptions (1338-1856) | 19 |
| class names (1857-2059) | 64 |
| other: area names 2502, 2535, 2544; item-detail labels 2898-2900, 2902 | 7 |
| dialogue (3294, 3323, 4472, 5486, 5564, 5566, 5567, 5578) | 8 |
Highlights: new names where clean had "?": item 197 Mountain Water (message 583); abilities 266 Mountain Water, 271 Fairy Ring, 23 Remedy,
81-83 Punishment/Retribution/Scourge, 130 Psy Drain, 131 Raise, 132 Sweep, 208 Tyrfing, 413-419 Break/Freeze Prism/
Spark Plasma/Inferno/Mystic Flame/Cutting Edge, 447 War Cry, 448-449 Ghostly Rumble; classes 2029 Leader, 2030 Warlord,
2049 Divine Mage, 2050 Fateweaver. Renames: Blast -> Starburst, Taint/Poison -> Poison/Toxic, Demon Spear/Angel Spear ->
Bravery/Courage, "... Blessing" -> "... Breath", Dread Hound/Cerebus -> Cerberus/Hell Hound, Mauler/Ravager/Grisly ->
Grizzly/Brown Bear/Savage Bear, Ninja Garb -> Black Garb, Lucky Cap -> Ninja Headband, Thunder Crown -> Devil's Crown,
Sleep Ring -> Wind Ring, Cleric's Ring -> Angel's Ring, Adept Ring -> Unicorn Ring, and most class-line names.
Note the hack's messages use only symbols the original trees can encode (models untouched).

## 3. Small tables
(Full output: `agentC/tables.txt`.)
## DjinnDefinitionTable (0x8926c, 12-byte rows, 20 per element)
- djinn 0 (Venus #0, 300:Flint): hp 8->4
- djinn 1 (Venus #1, 301:Granite): hp 9->6, defense 2->3, agility 2->0
- djinn 2 (Venus #2, 302:Quartz): hp 10->4, pp 3->4, defense 0->1, agility 3->1
- djinn 3 (Venus #3, 303:Vine): hp 12->3, pp 4->5, defense 3->0, agility 0->2
- djinn 4 (Venus #4, 304:Sap): hp 10->5, defense 0->2
- djinn 5 (Venus #5, 305:Ground): hp 9->5
- djinn 6 (Venus #6, 306:Bane): hp 12->6, attack 4->5
- djinn 20 (Mercury #0, 320:Fizz): hp 9->2, pp 4->5, defense 3->2, agility 0->1, luck 0->1
- djinn 21 (Mercury #1, 321:Sleet): hp 12->6
- djinn 22 (Mercury #2, 322:Mist): hp 11->6, luck 0->1
- djinn 23 (Mercury #3, 323:Spritz): hp 8->3, luck 0->1
- djinn 24 (Mercury #4, 324:Hail): hp 9->7, attack 4->3, agility 0->1, luck 1->0
- djinn 25 (Mercury #5, 325:Tonic): hp 8->4, pp 3->4, defense 2->3, luck 2->0
- djinn 26 (Mercury #6, 326:Dew): hp 13->4, agility 4->2
- djinn 40 (Mars #0, 340:Forge): hp 10->5, pp 0->3, defense 0->1, agility 2->0, luck 2->0
- djinn 41 (Mars #1, 341:Fever): hp 8->7, agility 2->0, luck 0->1
- djinn 42 (Mars #2, 342:Corona): hp 12->4, luck 1->0
- djinn 43 (Mars #3, 343:Scorch): hp 8->5, agility 0->3
- djinn 44 (Mars #4, 344:Ember): hp 9->2, pp 4->5, defense 2->1, luck 0->1
- djinn 45 (Mars #5, 345:Flash): hp 14->3, pp 3->4, defense 2->3, luck 0->1
- djinn 46 (Mars #6, 346:Torch): hp 9->6, agility 0->1, luck 1->0
- djinn 60 (Jupiter #0, 360:Gust): hp 9->4, pp 0->3, attack 2->3, agility 2->0, luck 0->1
- djinn 61 (Jupiter #1, 361:Breeze): hp 12->4, pp 5->4, defense 2->3, luck 1->0
- djinn 62 (Jupiter #2, 362:Zephyr): hp 11->4
- djinn 63 (Jupiter #3, 363:Smog): hp 9->7, luck 0->1
- djinn 64 (Jupiter #4, 364:Kite): hp 8->3, luck 0->1
- djinn 65 (Jupiter #5, 365:Squall): hp 10->6, attack 5->4, agility 0->1
- djinn 66 (Jupiter #6, 366:Luff): hp 11->3, pp 5->4, defense 2->1, agility 0->2, luck 1->0

## EnemyElementPresetTable (0x88e38, 24-byte rows, 44 rows)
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

## ShopStockTable (0xb41ac, 35 rows x 33 s16: 32 item slots + type)
- shop row 5 (type 2):
    clean: 90:Travel Vest, 118:Wooden Shield, 127:Padded Gloves, 136:Leather Armlet, 156:Leather Cap, 166:Circlet
    hack:  90:Travel Vest, 118:Wooden Shield, 128:Leather Gloves, 145:Open Helm, 156:Leather Cap, 166:Circlet
    slots changed: [2] 127->128, [3] 136->145
- shop row 7 (type 1):
    clean: 1:Long Sword, 2:Broad Sword, 17:Hunter's Sword, 31:Battle Axe, 44:Heavy Mace, 57:Witch's Wand
    hack:  2:Broad Sword, 17:Hunter's Sword, 31:Battle Axe, 44:Heavy Mace, 57:Witch's Wand
    slots changed: [0] 1->2, [1] 2->17, [2] 17->31, [3] 31->44, [4] 44->0
- shop row 8 (type 2):
    clean: 75:Leather Armor, 90:Travel Vest, 104:Travel Robe, 119:Bronze Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 157:Wooden Cap, 166:Circlet
    hack:  75:Leather Armor, 90:Travel Vest, 104:Travel Robe, 119:Bronze Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 157:Wooden Cap
    slots changed: [8] 166->0
- shop row 10 (type 1):
    clean: 2:Broad Sword, 17:Hunter's Sword, 31:Battle Axe, 44:Heavy Mace, 58:Blessed Ankh
    hack:  2:Broad Sword, 17:Hunter's Sword, 32:Broad Axe, 44:Heavy Mace
    slots changed: [2] 31->32, [24] 58->0
- shop row 11 (type 2):
    clean: 75:Leather Armor, 92:Adept's Clothes, 119:Bronze Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 157:Wooden Cap, 166:Circlet
    hack:  75:Leather Armor, 92:Adept's Clothes, 104:Travel Robe, 119:Bronze Shield, 128:Leather Gloves, 136:Leather Armlet, 145:Open Helm, 157:Wooden Cap
    slots changed: [2] 119->104, [3] 128->119, [4] 136->128, [5] 145->136, [6] 157->145, [7] 166->157
- shop row 12 (type 0):
    clean: 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather
    hack:  180:Herb, 233:Corn, 187:Antidote, 188:Elixir, 236:Sacred Feather
    slots changed: [1] 187->233, [2] 188->187, [3] 236->188, [4] 0->236
- shop row 13 (type 1):
    clean: 2:Broad Sword, 17:Hunter's Sword, 32:Broad Axe, 44:Heavy Mace
    hack:  2:Broad Sword, 17:Hunter's Sword, 32:Broad Axe, 44:Heavy Mace, 58:Blessed Ankh
    slots changed: [24] 0->58
- shop row 14 (type 2):
    clean: 75:Leather Armor, 92:Adept's Clothes, 119:Bronze Shield, 128:Leather Gloves, 137:Armlet, 146:Bronze Helm, 157:Wooden Cap
    hack:  76:Psynergy Armor, 92:Adept's Clothes, 119:Bronze Shield, 129:Gauntlets, 146:Bronze Helm, 167:Silver Circlet
    slots changed: [0] 75->76, [3] 128->129, [4] 137->146, [5] 146->167, [6] 157->0
- shop row 15 (type 0):
    clean: 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather
    hack:  180:Herb, 233:Corn, 187:Antidote, 188:Elixir, 236:Sacred Feather
    slots changed: [1] 187->233, [2] 188->187, [3] 236->188, [4] 0->236
- shop row 17 (type 2):
    clean: 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 137:Armlet, 146:Bronze Helm, 157:Wooden Cap, 167:Silver Circlet, 106:Cheongsam (clean name: China Dress)
    hack:  76:Psynergy Armor, 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 129:Gauntlets, 137:Armlet, 146:Bronze Helm, 167:Silver Circlet, 106:Cheongsam (clean name: China Dress)
    slots changed: [0] 92->76, [1] 105->92, [2] 120->105, [3] 137->120, [4] 146->129, [5] 157->137, [6] 167->146, [7] 0->167
- shop row 18 (type 0):
    clean: 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather
    hack:  180:Herb, 233:Corn, 187:Antidote, 188:Elixir, 236:Sacred Feather
    slots changed: [1] 187->233, [2] 188->187, [3] 236->188, [4] 0->236
- shop row 20 (type 2):
    clean: 77:Chain Mail, 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 129:Gauntlets, 137:Armlet, 147:Iron Helm, 167:Silver Circlet
    hack:  77:Chain Mail, 92:Adept's Clothes, 105:Silk Robe, 120:Iron Shield, 129:Gauntlets, 137:Armlet, 158:Chain Hood (clean name: Mail Cap), 167:Silver Circlet
    slots changed: [6] 147->158
- shop row 21 (type 0):
    clean: 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather
    hack:  180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather
    slots changed: [1] 181->233, [2] 187->181, [3] 188->187, [4] 236->188, [5] 0->236
- shop row 24 (type 0):
    clean: 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather
    hack:  180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather
    slots changed: [1] 181->233, [2] 187->181, [3] 188->187, [4] 236->188, [5] 0->236
- shop row 25 (type 0):
    clean: 180:Herb, 187:Antidote, 188:Elixir, 236:Sacred Feather
    hack:  180:Herb, 233:Corn, 187:Antidote, 188:Elixir, 236:Sacred Feather
    slots changed: [1] 187->233, [2] 188->187, [3] 236->188, [4] 0->236
- shop row 27 (type 2):
    clean: 78:Armored Shell, 94:Silver Vest, 107:Jerkin, 121:Knight's Shield, 129:Gauntlets, 138:Heavy Armlet, 148:Steel Helm, 158:Chain Hood (clean name: Mail Cap), 168:Guardian Circlet
    hack:  78:Armored Shell, 94:Silver Vest, 107:Jerkin, 121:Knight's Shield, 138:Heavy Armlet, 148:Steel Helm, 158:Chain Hood (clean name: Mail Cap), 168:Guardian Circlet
    slots changed: [4] 129->138, [5] 138->148, [6] 148->158, [7] 158->168, [8] 168->0
- shop row 28 (type 0):
    clean: 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather, 182:Vial, 189:Water of Life
    hack:  180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather, 182:Vial, 189:Water of Life
    slots changed: [1] 181->233, [2] 187->181, [3] 188->187, [4] 236->188, [5] 0->236
- shop row 31 (type 0):
    clean: 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather, 182:Vial, 183:Potion, 189:Water of Life, 186:Psy Crystal
    hack:  180:Herb, 233:Corn, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather, 182:Vial, 183:Potion, 189:Water of Life, 186:Psy Crystal
    slots changed: [1] 181->233, [2] 187->181, [3] 188->187, [4] 236->188, [5] 0->236
- shop row 33 (type 2):
    clean: 80:Steel Armor, 150:Knight's Helm, 169:Platinum Circlet, 110:Magical Cassock, 122:Mirror Shield (clean name: Mirrored Shield), 140:Spirit Armlet, 159:Jeweled Crown
    hack:  80:Steel Armor, 139:Silver Armlet, 150:Knight's Helm, 169:Platinum Circlet, 110:Magical Cassock, 122:Mirror Shield (clean name: Mirrored Shield), 140:Spirit Armlet, 159:Jeweled Crown
    slots changed: [1] 150->139, [2] 169->150, [3] 0->169
- shop row 34 (type 0):
    clean: 180:Herb, 181:Nut, 187:Antidote, 188:Elixir, 236:Sacred Feather, 182:Vial, 183:Potion, 189:Water of Life, 186:Psy Crystal
    hack:  180:Herb, 233:Corn, 181:Nut, 182:Vial, 187:Antidote, 188:Elixir, 236:Sacred Feather, 182:Vial, 183:Potion, 189:Water of Life, 186:Psy Crystal
    slots changed: [1] 181->233, [2] 187->181, [3] 188->182, [4] 236->187, [5] 0->188, [6] 0->236

## Formations (0xc5c38, 16-byte rows, 380 rows)
- formation 126:
    clean: layout 0; row24:Skeleton x1-1
    hack:  layout 0; row25:Bone Fighter x1-2
    raw 00180000000001000000000100000000 -> 00190000000001000000000200000000
- formation 280:
    clean: layout 0; row82:Magicore x1-1
    hack:  layout 0; row82:Magicore x2-2
    raw 00520000000001000000000100000000 -> 00520000000002000000000200000000

## CharacterLevelExpTable (0x7a830 .. 0x7b490)
entries 792; differing: 0

## ItemRareItemStockIndex (0x7b490, 0x200 bytes)
- [91] (91:Fur Coat) 0->101
- [197] (197:Mountain Water (clean name: ?)) 0->100

## SummonDefinitionTable (0x84a9c, 8-byte rows, 16 rows)
identical

## AbilityBattleEffects (0xc2da0, u32 per ability, up to 0xc35bc)
- ability 23:Remedy (clean name: ?): 0x0 (effect 0, variant 0) -> 0x2018 (effect 24, variant 2)
- ability 81:Punishment (clean name: ?): 0x0 (effect 0, variant 0) -> 0x11 (effect 17, variant 0)
- ability 82:Retribution (clean name: ?): 0x0 (effect 0, variant 0) -> 0x1011 (effect 17, variant 1)
- ability 83:Scourge (clean name: ?): 0x0 (effect 0, variant 0) -> 0x2011 (effect 17, variant 2)
- ability 115:Toxic (clean name: Poison): 0x20 (effect 32, variant 0) -> 0x1020 (effect 32, variant 1)
- ability 125:Drain: 0x2a (effect 42, variant 0) -> 0x102a (effect 42, variant 1)
- ability 126:Psy Drain: 0x102a (effect 42, variant 1) -> 0x2a (effect 42, variant 0)
- ability 130:Psy Drain (clean name: ?): 0x0 (effect 0, variant 0) -> 0x2a (effect 42, variant 0)
- ability 131:Raise (clean name: ?): 0x0 (effect 0, variant 0) -> 0x19 (effect 25, variant 0)
- ability 132:Sweep (clean name: ?): 0x0 (effect 0, variant 0) -> 0x34 (effect 52, variant 0)
- ability 208:Tyrfing (clean name: ?): 0x0 (effect 0, variant 0) -> 0x3d (effect 61, variant 0)
- ability 220:Life Leech: 0x4076 (effect 118, variant 4) -> 0x4077 (effect 119, variant 4)
- ability 221:Psynergy Leech (clean name: Psy Leech): 0x4077 (effect 119, variant 4) -> 0x4076 (effect 118, variant 4)
- ability 251:Nut: 0x16 (effect 22, variant 0) -> 0x1016 (effect 22, variant 1)
- ability 252:Vial: 0x16 (effect 22, variant 0) -> 0x2016 (effect 22, variant 2)
- ability 253:Potion: 0x16 (effect 22, variant 0) -> 0x2016 (effect 22, variant 2)
- ability 254:Soothing Water: 0x16 (effect 22, variant 0) -> 0x2016 (effect 22, variant 2)
- ability 255:Psy Crystal: 0xd4 (effect 212, variant 0) -> 0x20d4 (effect 212, variant 2)
- ability 266:Mountain Water (clean name: ?): 0x0 (effect 0, variant 0) -> 0xd4 (effect 212, variant 0)
- ability 269:Unicorn Ring (clean name: Adept Ring): 0xd4 (effect 212, variant 0) -> 0x18 (effect 24, variant 0)
- ability 270:Corn: 0x15 (effect 21, variant 0) -> 0x16 (effect 22, variant 0)
- ability 271:Fairy Ring (clean name: ?): 0x0 (effect 0, variant 0) -> 0x1018 (effect 24, variant 1)
- ability 326:Dew: 0xd1 (effect 209, variant 0) -> 0x10d1 (effect 209, variant 1)
- ability 413:Break (clean name: ?): 0x0 (effect 0, variant 0) -> 0x2b (effect 43, variant 0)
- ability 414:Freeze Prism (clean name: ?): 0x0 (effect 0, variant 0) -> 0x2008 (effect 8, variant 2)
- ability 415:Spark Plasma (clean name: ?): 0x0 (effect 0, variant 0) -> 0x2012 (effect 18, variant 2)
- ability 416:Inferno (clean name: ?): 0x0 (effect 0, variant 0) -> 0x200c (effect 12, variant 2)
- ability 418:Mystic Flame (clean name: ?): 0x0 (effect 0, variant 0) -> 0x138 (effect 312, variant 0)
- ability 419:Cutting Edge (clean name: ?): 0x0 (effect 0, variant 0) -> 0x39 (effect 57, variant 0)
- ability 447:War Cry (clean name: ?): 0x0 (effect 0, variant 0) -> 0x130 (effect 304, variant 0)
- ability 448:Ghostly Rumble (clean name: ?): 0x0 (effect 0, variant 0) -> 0x134 (effect 308, variant 0)
- ability 449:Ghostly Rumble (clean name: ?): 0x0 (effect 0, variant 0) -> 0x134 (effect 308, variant 0)
- ability 460:Poisonous Bite: 0x13e (effect 318, variant 0) -> 0x14c (effect 332, variant 0)

## BattleSprites (0xc7420, 8-byte rows, 172 rows: units 0-7 characters, 8+ enemies)
- unit 55 (row47:Gnome Wizard):
    clean: animation 468, isSmall 1, attackEffect 0, attackHop 5, heavyImpact 0, palette 3, defeatSound 0, effectHeight 0
    hack:  animation 468, isSmall 1, attackEffect 0, attackHop 5, heavyImpact 0, palette 1, defeatSound 0, effectHeight 0

## InnPricesPerGuest / SanctumServiceTunes
identical

Notes on section 3:
- Djinn: only the first 7 Djinn of each element (the ones Book 1 has) changed; abilityId unchanged everywhere.
- EnemyElementPresetTable: 41 of 44 presets changed (all but 0, 1, 43). Columns are in table order (assumed Venus,
  Mercury, Mars, Jupiter = element 0-3 as in the struct's arrays).
- AbilityBattleEffects ids: 8 PRISM, 12 FIRE, 17 RAY, 18 PLASMA, 21 CURE, 22 PLY, 24 CURE_POISON, 25 REVIVE, 32 TAINT,
  42 DRAIN, 43 BREAK, 52 QUICK_STRIKE, 57 CUTTING_EDGE, 61 TITAN_BLADE, 209 DEW, 212 PSY_CRYSTAL, 304 WAR_CRY,
  308 RUMBLE, 312 MYSTIC_FLAME, 318 POISONOUS_BITE, 332 DOUBLE_FANG (battle_effect/battle_effect_ids.h); value =
  effect | variant << 12.
- CharacterLevelExpTable, SummonDefinitionTable: identical. Formations: 2 rows. BattleSprites: 1 row (Gnome Wizard
  palette 3 -> 1); the 12 changed bytes at "BattleSprites+0x5e0" are past the table's end (code in fill, see 1.3).
- ItemRareItemStockIndex (not asked, small): [91] Fur Coat 0 -> 101, [197] Mountain Water 0 -> 100.
- ItemIcons / PsynergyIcons: pointer tables changed in 1 + 8 entries and 3 icons redrawn in place: section 1.2.
- Enemy names in Formations/BattleSprites assume MsgEnemyName + table row (as formations.h says memberIds are rows).

## UNCONFIRMED items
- Which tool produced the free-space list at 0xf5ea9, and whether anything in the game reads ResourceDirectoryTable[0].
- Meaning of the selector byte [r6+0x42] >= 40 in the new success-rate routine, and of values >= 151 in its tables.
- Element order of the preset columns (taken from array order).
- The "about 800 bytes at 0x7fcd20": not reproduced; no difference found there.
