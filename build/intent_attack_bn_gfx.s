
@{{BLOCK(intent_attack_bn_gfx)

@=======================================================================
@
@	intent_attack_bn_gfx, 16x16@4, 
@	+ palette 16 entries, not compressed
@	+ 4 tiles Metatiled by 2x2 not compressed
@	Total size: 32 + 128 = 160
@
@	Time-stamp: 2026-04-05, 00:31:45
@	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
@	( http://www.coranac.com/projects/#grit )
@
@=======================================================================

	.section .rodata
	.align	2
	.global intent_attack_bn_gfxTiles		@ 128 unsigned chars
	.hidden intent_attack_bn_gfxTiles
intent_attack_bn_gfxTiles:
	.word 0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x20000000
	.word 0x00000000,0x00000000,0x02222000,0x02222000,0x02222200,0x02222220,0x00022222,0x00002222
	.word 0x22000000,0x22200000,0x222C0000,0x22CCC000,0x0CCC0000,0xCCC00000,0x0C000000,0x00000000
	.word 0x00000222,0x00000022,0x00000002,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000

	.section .rodata
	.align	2
	.global intent_attack_bn_gfxPal		@ 32 unsigned chars
	.hidden intent_attack_bn_gfxPal
intent_attack_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(intent_attack_bn_gfx)
