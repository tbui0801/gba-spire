#ifndef BN_SPRITE_ITEMS_C003_H
#define BN_SPRITE_ITEMS_C003_H

#include "bn_sprite_item.h"

//{{BLOCK(c003_bn_gfx)

//======================================================================
//
//	c003_bn_gfx, 32x32@4, 
//	+ palette 16 entries, not compressed
//	+ 16 tiles Metatiled by 4x4 not compressed
//	Total size: 32 + 512 = 544
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_C003_BN_GFX_H
#define GRIT_C003_BN_GFX_H

#define c003_bn_gfxTilesLen 512
extern const bn::tile c003_bn_gfxTiles[16];

#define c003_bn_gfxPalLen 32
extern const bn::color c003_bn_gfxPal[16];

#endif // GRIT_C003_BN_GFX_H

//}}BLOCK(c003_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item c003(sprite_shape_size(sprite_shape::SQUARE, sprite_size::BIG), 
            sprite_tiles_item(span<const tile>(c003_bn_gfxTiles, 16), bpp_mode::BPP_4, compression_type::NONE, 1), 
            sprite_palette_item(span<const color>(c003_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

