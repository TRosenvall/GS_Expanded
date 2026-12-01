@ Both books' sprite bank, in place of The Lost Age's own
@ (games/tla/src/graphics/sprite/sprites.s), written by
@ tools/gs-book1/merge_sprites.py: do not edit.
	.section .rodata
	.global SpriteAnimationMetadata
SpriteAnimationMetadata:
	.include "games/book1/src/graphics/sprite/sprites.sprites"
	.balign 4, 0
	.global B1MonsterLivingArmorSprites
B1MonsterLivingArmorSprites:
	.incbin "games/book1/tbs/src/graphics/monster/living_armor.pictures.lz"
	.balign 4, 0
