
@{{BLOCK(intent_buff_bn_gfx)

@=======================================================================
@
@	intent_buff_bn_gfx, 16x16@4, 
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
	.global intent_buff_bn_gfxTiles		@ 128 unsigned chars
	.hidden intent_buff_bn_gfxTiles
intent_buff_bn_gfxTiles:
	.word 0x00000000,0x00000000,0xE0000000,0xEE000000,0xEEE00000,0xEEE00000,0xEEEE0000,0xEEEEE000
	.word 0x00000000,0x0000000E,0x000000EE,0x00000EEE,0x0000EEEE,0x0000EEEE,0x000EEEEE,0x00EEEEEE
	.word 0xEEEEEE00,0xEE000000,0xEE000000,0xEE000000,0xEE000000,0xEE000000,0xEE000000,0x00000000
	.word 0x0EEEEEEE,0x00000EEE,0x00000EEE,0x00000EEE,0x00000EEE,0x00000EEE,0x00000EEE,0x00000000

	.section .rodata
	.align	2
	.global intent_buff_bn_gfxPal		@ 32 unsigned chars
	.hidden intent_buff_bn_gfxPal
intent_buff_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(intent_buff_bn_gfx)
