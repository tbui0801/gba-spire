
@{{BLOCK(relic_icons_bn_gfx)

@=======================================================================
@
@	relic_icons_bn_gfx, 8x56@4, 
@	+ palette 16 entries, not compressed
@	+ 7 tiles not compressed
@	Total size: 32 + 224 = 256
@
@	Time-stamp: 2026-04-05, 00:31:45
@	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
@	( http://www.coranac.com/projects/#grit )
@
@=======================================================================

	.section .rodata
	.align	2
	.global relic_icons_bn_gfxTiles		@ 224 unsigned chars
	.hidden relic_icons_bn_gfxTiles
relic_icons_bn_gfxTiles:
	.word 0xCCCCCCCC,0xCAAAAAAC,0xCAAAAAAC,0xCAAAAAAC,0xCAAAAAAC,0xCAAAAAAC,0xCAAAAAAC,0xCCCCCCCC
	.word 0x77777777,0x71111117,0x71111117,0x71111117,0x71111117,0x71111117,0x71111117,0x77777777
	.word 0x99999999,0x96666669,0x96666669,0x96666669,0x96666669,0x96666669,0x96666669,0x99999999
	.word 0xEEEEEEEE,0xE888888E,0xE888888E,0xE888888E,0xE888888E,0xE888888E,0xE888888E,0xEEEEEEEE
	.word 0x55555555,0x52222225,0x52222225,0x52222225,0x52222225,0x52222225,0x52222225,0x55555555
	.word 0xDDDDDDDD,0xD444444D,0xD444444D,0xD444444D,0xD444444D,0xD444444D,0xD444444D,0xDDDDDDDD
	.word 0xBBBBBBBB,0xB333333B,0xB333333B,0xB333333B,0xB333333B,0xB333333B,0xB333333B,0xBBBBBBBB

	.section .rodata
	.align	2
	.global relic_icons_bn_gfxPal		@ 32 unsigned chars
	.hidden relic_icons_bn_gfxPal
relic_icons_bn_gfxPal:
	.hword 0x7C1F,0x5AD6,0x1AD9,0x19F9,0x6596,0x018F,0x1AC6,0x318C
	.hword 0x6D86,0x0180,0x18D9,0x00AF,0x000F,0x3C4C,0x4440,0x0000

@}}BLOCK(relic_icons_bn_gfx)
