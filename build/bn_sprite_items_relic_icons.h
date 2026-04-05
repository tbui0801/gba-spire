#ifndef BN_SPRITE_ITEMS_RELIC_ICONS_H
#define BN_SPRITE_ITEMS_RELIC_ICONS_H

#include "bn_sprite_item.h"

//{{BLOCK(relic_icons_bn_gfx)

//======================================================================
//
//	relic_icons_bn_gfx, 8x56@4, 
//	+ palette 16 entries, not compressed
//	+ 7 tiles not compressed
//	Total size: 32 + 224 = 256
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_RELIC_ICONS_BN_GFX_H
#define GRIT_RELIC_ICONS_BN_GFX_H

#define relic_icons_bn_gfxTilesLen 224
extern const bn::tile relic_icons_bn_gfxTiles[7];

#define relic_icons_bn_gfxPalLen 32
extern const bn::color relic_icons_bn_gfxPal[16];

#endif // GRIT_RELIC_ICONS_BN_GFX_H

//}}BLOCK(relic_icons_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item relic_icons(sprite_shape_size(sprite_shape::SQUARE, sprite_size::SMALL), 
            sprite_tiles_item(span<const tile>(relic_icons_bn_gfxTiles, 7), bpp_mode::BPP_4, compression_type::NONE, 7), 
            sprite_palette_item(span<const color>(relic_icons_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

