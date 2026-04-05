
@{{BLOCK(cursor_bn_gfx)

@=======================================================================
@
@	cursor_bn_gfx, 16x16@4, 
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
	.global cursor_bn_gfxTiles		@ 128 unsigned chars
	.hidden cursor_bn_gfxTiles
cursor_bn_gfxTiles:
	.word 0x00000000,0x00000000,0x00000B00,0x000B9B00,0xB9999B00,0x99999B00,0x99999B00,0x99999B00
	.word 0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x000000B9,0x000B9999,0x00000BB9
	.word 0x99999B00,0x99999B00,0x9BB99B00,0xB0BB9B00,0x0000BB00,0x00000B00,0x00000000,0x00000000
	.word 0x00000099,0x00000099,0x00000999,0x00009999,0x000BB999,0x0000BB90,0x00000B00,0x00000000

	.section .rodata
	.align	2
	.global cursor_bn_gfxPal		@ 32 unsigned chars
	.hidden cursor_bn_gfxPal
cursor_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(cursor_bn_gfx)
