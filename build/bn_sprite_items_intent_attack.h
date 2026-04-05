#ifndef BN_SPRITE_ITEMS_INTENT_ATTACK_H
#define BN_SPRITE_ITEMS_INTENT_ATTACK_H

#include "bn_sprite_item.h"

//{{BLOCK(intent_attack_bn_gfx)

//======================================================================
//
//	intent_attack_bn_gfx, 16x16@4, 
//	+ palette 16 entries, not compressed
//	+ 4 tiles Metatiled by 2x2 not compressed
//	Total size: 32 + 128 = 160
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_INTENT_ATTACK_BN_GFX_H
#define GRIT_INTENT_ATTACK_BN_GFX_H

#define intent_attack_bn_gfxTilesLen 128
extern const bn::tile intent_attack_bn_gfxTiles[4];

#define intent_attack_bn_gfxPalLen 32
extern const bn::color intent_attack_bn_gfxPal[16];

#endif // GRIT_INTENT_ATTACK_BN_GFX_H

//}}BLOCK(intent_attack_bn_gfx)

namespace bn::sprite_items
{
    constexpr inline sprite_item intent_attack(sprite_shape_size(sprite_shape::SQUARE, sprite_size::NORMAL), 
            sprite_tiles_item(span<const tile>(intent_attack_bn_gfxTiles, 4), bpp_mode::BPP_4, compression_type::NONE, 1), 
            sprite_palette_item(span<const color>(intent_attack_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE));
}

#endif

