
@{{BLOCK(icon_energy_bn_gfx)

@=======================================================================
@
@	icon_energy_bn_gfx, 16x16@4, 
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
	.global icon_energy_bn_gfxTiles		@ 128 unsigned chars
	.hidden icon_energy_bn_gfxTiles
icon_energy_bn_gfxTiles:
	.word 0x00000000,0x00000000,0x88000000,0x99880000,0xBB988000,0xBBB98000,0xBBB99800,0xBBB99800
	.word 0x00000000,0x00000000,0x00000088,0x00008899,0x0008899B,0x000899BB,0x008999BB,0x008999BB
	.word 0xBB999800,0x99999800,0x99998000,0x99988000,0x99880000,0x88000000,0x00000000,0x00000000
	.word 0x0089999B,0x00899999,0x00089999,0x00088999,0x00008899,0x00000088,0x00000000,0x00000000

	.section .rodata
	.align	2
	.global icon_energy_bn_gfxPal		@ 32 unsigned chars
	.hidden icon_energy_bn_gfxPal
icon_energy_bn_gfxPal:
	.hword 0x7C1F,0x0C42,0x14B9,0x215F,0x0851,0x6607,0x72AC,0x4965
	.hword 0x16FB,0x2B9F,0x0A34,0x7FFF,0x18A5,0x2B2A,0x6554,0x358C

@}}BLOCK(icon_energy_bn_gfx)
