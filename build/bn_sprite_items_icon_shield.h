#ifndef BN_SPRITE_ITEMS_ICON_SHIELD_H
#define BN_SPRITE_ITEMS_ICON_SHIELD_H

#include "bn_sprite_item.h"

//{{BLOCK(icon_shield_bn_gfx)

//======================================================================
//
//	icon_shield_bn_gfx, 16x16@4, 
//	+ palette 16 entries, not compressed
//	+ 4 tiles Metatiled by 2x2 not compressed
//	Total size: 32 + 128 = 160
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_ICON_SHIELD_BN_GFX_H
#define GRIT_ICON_SHIELD_BN_GFX_H

#define icon_shield_bn_gfxTilesLen 128
extern const bn::tile icon_shield_bn_gfxTiles[4];

#define icon_shield_bn_gfxPalLen 32
extern const bn::color icon_shield_bn_gfxPal[16];

#endif // GRIT_ICON_SHIELD_BN_GFX_H

//}}BLOCK(icon_shield_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item icon_shield(sprite_shape_size(sprite_shape::SQUARE, sprite_size::NORMAL), 
            sprite_tiles_item(span<const tile>(icon_shield_bn_gfxTiles, 4), bpp_mode::BPP_4, compression_type::NONE, 1), 
            sprite_palette_item(span<const color>(icon_shield_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

