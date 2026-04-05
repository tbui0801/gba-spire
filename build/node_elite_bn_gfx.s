
@{{BLOCK(node_elite_bn_gfx)

@=======================================================================
@
@	node_elite_bn_gfx, 16x16@4, 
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
	.global node_elite_bn_gfxTiles		@ 128 unsigned chars
	.hidden node_elite_bn_gfxTiles
node_elite_bn_gfxTiles:
	.word 0x00000000,0x00300000,0x30300000,0x33300000,0x33330000,0x33330000,0x99980000,0x99988000
	.word 0x00000003,0x00003003,0x00003033,0x00003333,0x00033333,0x00033339,0x00089999,0x00889999
	.word 0x11198000,0x11198000,0x11198000,0x99988000,0x99980000,0x98800000,0x88000000,0x00000000
	.word 0x00891119,0x00891119,0x00891119,0x00889999,0x00089999,0x00008899,0x00000888,0x00000000

	.section .rodata
	.align	2
	.global node_elite_bn_gfxPal		@ 32 unsigned chars
	.hidden node_elite_bn_gfxPal
node_elite_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(node_elite_bn_gfx)
