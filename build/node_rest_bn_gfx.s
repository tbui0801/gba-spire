
@{{BLOCK(node_rest_bn_gfx)

@=======================================================================
@
@	node_rest_bn_gfx, 16x16@4, 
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
	.global node_rest_bn_gfxTiles		@ 128 unsigned chars
	.hidden node_rest_bn_gfxTiles
node_rest_bn_gfxTiles:
	.word 0x00000000,0x00000000,0x00000000,0x30000000,0x30000000,0x93000000,0x93300000,0x99300000
	.word 0x00000000,0x00000000,0x00000003,0x00000033,0x00000039,0x00000399,0x00003399,0x00003999
	.word 0x93330000,0x33300000,0x33000000,0x00000000,0xCCCCC000,0xCCCCC000,0xCCCCC000,0xCCCCC000
	.word 0x00033399,0x00003339,0x00000333,0x00000000,0x00CCCCCC,0x00CCCCCC,0x00CCCCCC,0x00CCCCCC

	.section .rodata
	.align	2
	.global node_rest_bn_gfxPal		@ 32 unsigned chars
	.hidden node_rest_bn_gfxPal
node_rest_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(node_rest_bn_gfx)
