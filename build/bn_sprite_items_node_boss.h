#ifndef BN_SPRITE_ITEMS_NODE_BOSS_H
#define BN_SPRITE_ITEMS_NODE_BOSS_H

#include "bn_sprite_item.h"

//{{BLOCK(node_boss_bn_gfx)

//======================================================================
//
//	node_boss_bn_gfx, 16x16@4, 
//	+ palette 16 entries, not compressed
//	+ 4 tiles Metatiled by 2x2 not compressed
//	Total size: 32 + 128 = 160
//
//	Time-stamp: 2026-04-05, 00:31:44
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_NODE_BOSS_BN_GFX_H
#define GRIT_NODE_BOSS_BN_GFX_H

#define node_boss_bn_gfxTilesLen 128
extern const bn::tile node_boss_bn_gfxTiles[4];

#define node_boss_bn_gfxPalLen 32
extern const bn::color node_boss_bn_gfxPal[16];

#endif // GRIT_NODE_BOSS_BN_GFX_H

//}}BLOCK(node_boss_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item node_boss(sprite_shape_size(sprite_shape::SQUARE, sprite_size::NORMAL), 
            sprite_tiles_item(span<const tile>(node_boss_bn_gfxTiles, 4), bpp_mode::BPP_4, compression_type::NONE, 1), 
            sprite_palette_item(span<const color>(node_boss_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

