
@{{BLOCK(icon_heart_bn_gfx)

@=======================================================================
@
@	icon_heart_bn_gfx, 16x16@4, 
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
	.global icon_heart_bn_gfxTiles		@ 128 unsigned chars
	.hidden icon_heart_bn_gfxTiles
icon_heart_bn_gfxTiles:
	.word 0x00000000,0x00000000,0x02222000,0x22332200,0x23333220,0x23333220,0x22332220,0x22222220
	.word 0x00000000,0x00000000,0x00022220,0x00222222,0x02222222,0x02222222,0x02222222,0x02222222
	.word 0x22222200,0x22222000,0x22200000,0x22200000,0x22000000,0x20000000,0x00000000,0x00000000
	.word 0x00222222,0x00022222,0x00002222,0x00000222,0x00000022,0x00000022,0x00000002,0x00000000

	.section .rodata
	.align	2
	.global icon_heart_bn_gfxPal		@ 32 unsigned chars
	.hidden icon_heart_bn_gfxPal
icon_heart_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(icon_heart_bn_gfx)
