#ifndef BN_SPRITE_ITEMS_C006_H
#define BN_SPRITE_ITEMS_C006_H

#include "bn_sprite_item.h"

//{{BLOCK(c006_bn_gfx)

//======================================================================
//
//	c006_bn_gfx, 32x32@4, 
//	+ palette 16 entries, not compressed
//	+ 16 tiles Metatiled by 4x4 not compressed
//	Total size: 32 + 512 = 544
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_C006_BN_GFX_H
#define GRIT_C006_BN_GFX_H

#define c006_bn_gfxTilesLen 512
extern const bn::tile c006_bn_gfxTiles[16];

#define c006_bn_gfxPalLen 32
extern const bn::color c006_bn_gfxPal[16];

#endif // GRIT_C006_BN_GFX_H

//}}BLOCK(c006_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item c006(sprite_shape_size(sprite_shape::SQUARE, sprite_size::BIG), 
            sprite_tiles_item(span<const tile>(c006_bn_gfxTiles, 16), bpp_mode::BPP_4, compression_type::NONE, 1), 
            sprite_palette_item(span<const color>(c006_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

