#ifndef BN_REGULAR_BG_ITEMS_BG_COMBAT_H
#define BN_REGULAR_BG_ITEMS_BG_COMBAT_H

#include "bn_regular_bg_item.h"

//{{BLOCK(bg_combat_bn_gfx)

//======================================================================
//
//	bg_combat_bn_gfx, 256x256@4, 
//	+ palette 16 entries, not compressed
//	+ 1016 tiles (t|f|p reduced) not compressed
//	+ regular map (flat), not compressed, 32x32 
//	Total size: 32 + 32512 + 2048 = 34592
//
//	Time-stamp: 2026-04-05, 00:31:45
//	Exported by Cearn's GBA Image Transmogrifier, v0.9.2
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_BG_COMBAT_BN_GFX_H
#define GRIT_BG_COMBAT_BN_GFX_H

#define bg_combat_bn_gfxTilesLen 32512
extern const bn::tile bg_combat_bn_gfxTiles[1016];

#define bg_combat_bn_gfxMapLen 2048
extern const bn::regular_bg_map_cell bg_combat_bn_gfxMap[1024];

#define bg_combat_bn_gfxPalLen 32
extern const bn::color bg_combat_bn_gfxPal[16];

#endif // GRIT_BG_COMBAT_BN_GFX_H

//}}BLOCK(bg_combat_bn_gfx)

namespace bn::regular_bg_items
{
    constexpr inline regular_bg_item bg_combat(
            regular_bg_tiles_item(span<const tile>(bg_combat_bn_gfxTiles, 1016), bpp_mode::BPP_4, compression_type::NONE), 
            bg_palette_item(span<const color>(bg_combat_bn_gfxPal, 16), bpp_mode::BPP_4, compression_type::NONE),
            regular_bg_map_item(bg_combat_bn_gfxMap[0], size(32, 32), compression_type::NONE, 1, false));
}

#endif

