@ Book 1's World Map, written by tools/gs-book1/convert_world.py: do not
@ edit.
	.section .rodata
	.balign 4, 0
	.global FieldB1WorldBlocks
FieldB1WorldBlocks:
	.incbin "games/book1/src/world/blocks.blocks"
	.balign 4, 0
	.global FieldB1WorldMetatiles
FieldB1WorldMetatiles:
	.incbin "games/book1/tbs/src/map/default/metatile_tiles.table.lz"
	.balign 4, 0
	.global FieldB1WorldCollision
FieldB1WorldCollision:
	.incbin "games/book1/tbs/src/map/default/collision.collision.lz"
	.balign 4, 0
	.global FieldB1WorldEntrances
FieldB1WorldEntrances:
	.incbin "games/book1/src/map/b1_empty_map/scene.scene.lz"
	.balign 4, 0
	.global B1WorldMapPaletteA
B1WorldMapPaletteA:
	.incbin "games/book1/tbs/src/graphics/world_map/palette_a.gbapal.plz"
	.balign 4, 0
	.global B1WorldMapTilesA1
B1WorldMapTilesA1:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_a.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesA2
B1WorldMapTilesA2:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_b.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesA3
B1WorldMapTilesA3:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_c.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesA4
B1WorldMapTilesA4:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_d.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesA5
B1WorldMapTilesA5:
	.incbin "games/book1/src/world/tiles_e1.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesA6
B1WorldMapTilesA6:
	.incbin "games/book1/src/world/tiles_e2.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapPaletteB
B1WorldMapPaletteB:
	.incbin "games/book1/tbs/src/graphics/world_map/palette_b.gbapal.plz"
	.balign 4, 0
	.global B1WorldMapTilesB1
B1WorldMapTilesB1:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_f.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesB2
B1WorldMapTilesB2:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_g.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesB3
B1WorldMapTilesB3:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_h.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesB4
B1WorldMapTilesB4:
	.incbin "games/book1/tbs/src/graphics/world_map/tiles_i.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesB5
B1WorldMapTilesB5:
	.incbin "games/book1/src/world/tiles_j1.8bpp.lz"
	.balign 4, 0
	.global B1WorldMapTilesB6
B1WorldMapTilesB6:
	.incbin "games/book1/src/world/tiles_j2.8bpp.lz"
	.balign 4, 0
	.global BattleB1GomaCaveBackdrop
BattleB1GomaCaveBackdrop:
	.incbin "games/book1/tbs/src/graphics/battle_backgrounds/goma_cave.gbapal"
	.incbin "games/book1/tbs/src/graphics/battle_backgrounds/goma_cave.bitmap.d7"
	.balign 4, 0
	.global TitleB1IntroSun
TitleB1IntroSun:
	.incbin "games/book1/tbs/src/graphics/title/intro_sun_glare.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/intro_sun.parts.plz"
	.balign 4, 0
	.global TitleB1TitleScreen
TitleB1TitleScreen:
	.ifdef TLA_EDITION_JA
	.incbin "games/book1/tbs/src/graphics/title/screen_ja.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/screen_ja.8bpp.plz"
	.endif
	.ifdef TLA_EDITION_EN
	.incbin "games/book1/tbs/src/graphics/title/screen.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/screen.8bpp.plz"
	.endif
	.ifdef TLA_EDITION_DE
	.incbin "games/book1/tbs/src/graphics/title/screen_de.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/screen_de.8bpp.plz"
	.endif
	.ifdef TLA_EDITION_ES
	.incbin "games/book1/tbs/src/graphics/title/screen_de.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/screen_de.8bpp.plz"
	.endif
	.ifdef TLA_EDITION_FR
	.incbin "games/book1/tbs/src/graphics/title/screen_de.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/screen_de.8bpp.plz"
	.endif
	.ifdef TLA_EDITION_IT
	.incbin "games/book1/tbs/src/graphics/title/screen_de.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/screen_de.8bpp.plz"
	.endif
	.balign 4, 0
	.global TitleB1IntroPeak
TitleB1IntroPeak:
	.incbin "games/book1/tbs/src/graphics/title/intro_peak.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/intro_peak.parts.plz"
	.balign 4, 0
	.global TitleB1GoldenSunLogo
TitleB1GoldenSunLogo:
	.ifdef TLA_EDITION_JA
	.incbin "games/book1/tbs/src/graphics/title/golden_sun_ja.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/golden_sun_ja.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_EN
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_DE
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_ES
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_FR
	.incbin "games/book1/tbs/src/graphics/title/golden_sun_fr.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/golden_sun_fr.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_IT
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/golden_sun.8bpp.lz"
	.endif
	.balign 4, 0
	.global TitleB1ToBeContinuedLettering
TitleB1ToBeContinuedLettering:
	.ifdef TLA_EDITION_JA
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued.parts.lz"
	.endif
	.ifdef TLA_EDITION_EN
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued.parts.lz"
	.endif
	.ifdef TLA_EDITION_DE
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_de.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_de.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_ES
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_es.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_es.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_FR
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_fr.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_fr.8bpp.lz"
	.endif
	.ifdef TLA_EDITION_IT
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_it.gbapal"
	.incbin "games/book1/tbs/src/graphics/title/to_be_continued_it.8bpp.lz"
	.endif
	.balign 4, 0
	.global FieldB1WorldMapPicture
FieldB1WorldMapPicture:
	.incbin "games/book1/tbs/src/graphics/world_map/picture.gbapal"
	.incbin "games/book1/tbs/src/graphics/world_map/picture.8bpp.lz"
	.balign 4, 0
	.global UiB1Icons
UiB1Icons:
	.incbin "games/book1/src/graphics/ui/icons/icons.icons4"
	.balign 4, 0
	.global ColossoB1AzartOpponentPath
ColossoB1AzartOpponentPath:
	.incbin "games/book1/src/world/azart_opponent_path.bin"
	.balign 4, 0
	.global ColossoB1SatrageOpponentPath
ColossoB1SatrageOpponentPath:
	.incbin "games/book1/src/world/satrage_opponent_path.bin"
	.balign 4, 0
	.global ColossoB1NavampaOpponentPath
ColossoB1NavampaOpponentPath:
	.incbin "games/book1/src/world/navampa_opponent_path.bin"
	.balign 4, 0
	.global ColossoB1Lettering
ColossoB1Lettering:
	.ifdef TLA_EDITION_JA
	.incbin "games/book1/tbs/src/graphics/colosso/lettering_ja.parts.lz"
	.endif
	.ifdef TLA_EDITION_EN
	.incbin "games/book1/tbs/src/graphics/colosso/lettering.parts.lz"
	.endif
	.ifdef TLA_EDITION_DE
	.incbin "games/book1/tbs/src/graphics/colosso/lettering_de.parts.lz"
	.endif
	.ifdef TLA_EDITION_ES
	.incbin "games/book1/tbs/src/graphics/colosso/lettering_es.parts.lz"
	.endif
	.ifdef TLA_EDITION_FR
	.incbin "games/book1/tbs/src/graphics/colosso/lettering_fr.parts.lz"
	.endif
	.ifdef TLA_EDITION_IT
	.incbin "games/book1/tbs/src/graphics/colosso/lettering_it.parts.lz"
	.endif
	.balign 4, 0
