
@{{BLOCK(node_boss_bn_gfx)

@=======================================================================
@
@	node_boss_bn_gfx, 16x16@4, 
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
	.global node_boss_bn_gfxTiles		@ 128 unsigned chars
	.hidden node_boss_bn_gfxTiles
node_boss_bn_gfxTiles:
	.word 0x00000000,0x00800000,0x08800000,0x88880000,0x88880000,0x88888000,0x44442000,0x4B444200
	.word 0x00000000,0x00008000,0x00008800,0x00088882,0x00088888,0x00888888,0x00244444,0x02444B44
	.word 0xBBB44200,0x4B444200,0x44444200,0x44444200,0x44442000,0x44420000,0x44200000,0x22000000
	.word 0x0244BBB4,0x02444B44,0x02444444,0x02444444,0x00244444,0x00024444,0x00002444,0x00000222

	.section .rodata
	.align	2
	.global node_boss_bn_gfxPal		@ 32 unsigned chars
	.hidden node_boss_bn_gfxPal
node_boss_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(node_boss_bn_gfx)
