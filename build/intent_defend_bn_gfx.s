
@{{BLOCK(intent_defend_bn_gfx)

@=======================================================================
@
@	intent_defend_bn_gfx, 16x16@4, 
@	+ palette 16 entries, not compressed
@	+ 4 tiles Metatiled by 2x2 not compressed
@	Total size: 32 + 128 = 160
@
@	Time-stamp: 2026-04-05, 00:31:44
@	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
@	( http://www.coranac.com/projects/#grit )
@
@=======================================================================

	.section .rodata
	.align	2
	.global intent_defend_bn_gfxTiles		@ 128 unsigned chars
	.hidden intent_defend_bn_gfxTiles
intent_defend_bn_gfxTiles:
	.word 0x00000000,0x00000000,0x55000000,0x55550000,0x66555500,0x66665500,0x66665500,0x66665500
	.word 0x00000000,0x00000005,0x00000555,0x00055556,0x05555666,0x05566666,0x05566666,0x05566666
	.word 0x66665500,0x66665500,0x66655500,0x66555000,0x65550000,0x55000000,0x50000000,0x00000000
	.word 0x05566666,0x05566666,0x05556666,0x00555666,0x00055566,0x00000556,0x00000055,0x00000005

	.section .rodata
	.align	2
	.global intent_defend_bn_gfxPal		@ 32 unsigned chars
	.hidden intent_defend_bn_gfxPal
intent_defend_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(intent_defend_bn_gfx)
