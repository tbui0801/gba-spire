#ifndef BN_SPRITE_ITEMS_C012_H
#define BN_SPRITE_ITEMS_C012_H

#include "bn_sprite_item.h"

//{{BLOCK(c012_bn_gfx)

//======================================================================
//
//	c012_bn_gfx, 32x32@4, 
//	+ palette 16 entries, not compressed
//	+ 16 tiles Metatiled by 4x4 not compressed
//	Total size: 32 + 512 = 544
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_C012_BN_GFX_H
#define GRIT_C012_BN_GFX_H

#define c012_bn_gfxTilesLen 512
extern const bn::tile c012_bn_gfxTiles[16];

#define c012_bn_gfxPalLen 32
extern const bn::color c012_bn_gfxPal[16];

#endif // GRIT_C012_BN_GFX_H

//}}BLOCK(c012_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item c012(sprite_shape_size(sprite_shape::SQUARE, sprite_size::BIG), 
            sprite_tiles_item(span<const tile>(c012_bn_gfxTiles, 16), bpp_mode::BPP_4, compression_type::NONE, 1), 
            sprite_palette_item(span<const color>(c012_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

