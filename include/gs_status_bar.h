#ifndef GS_STATUS_BAR_H
#define GS_STATUS_BAR_H

/*
 * STATUS BAR
 *
 * Persistent top-of-screen bar showing:
 *   Left:   Act, Ascension, HP, Gold (text)
 *   Right:  8x8 relic icons in a row (one sprite sheet, different frames per tier)
 *
 * Used by both map_scene and combat_scene.
 * Call refresh() whenever state changes.
 * Call clear() when leaving the scene or opening overlays.
 *
 * Uses ONE sprite sheet (relic_icons.bmp) with 7 frames:
 *   Frame 0 = Starter (red)
 *   Frame 1 = Common (gray)
 *   Frame 2 = Uncommon (green)
 *   Frame 3 = Rare (blue)
 *   Frame 4 = Boss (gold)
 *   Frame 5 = Shop (purple)
 *   Frame 6 = Event (orange)
 */

#include "gs_game_state.h"
#include "gs_relic.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_string.h"
#include "bn_sstream.h"
#include "bn_sprite_items_relic_icons.h"

namespace gs
{

inline int relic_frame_for_tier(relic_rarity rarity)
{
    switch(rarity)
    {
    case relic_rarity::STARTER:  return 0;
    case relic_rarity::COMMON:   return 1;
    case relic_rarity::UNCOMMON: return 2;
    case relic_rarity::RARE:     return 3;
    case relic_rarity::BOSS:     return 4;
    case relic_rarity::SHOP:     return 5;
    case relic_rarity::EVENT:    return 6;
    default:                     return 1;
    }
}

struct status_bar
{
    bn::vector<bn::sprite_ptr, 24> text_sprites;
    bn::vector<bn::sprite_ptr, 16> relic_sprites;

    void clear()
    {
        text_sprites.clear();
        relic_sprites.clear();
    }

    void refresh(const game_state& state, bn::sprite_text_generator& text_gen)
    {
        clear();

        // Y position: very top of screen
        constexpr int BAR_Y = -76;

        // --- Left side: Act, Ascension, HP, Gold ---
        text_gen.set_left_alignment();

        bn::string<40> info;
        bn::ostringstream is(info);
        is << "A" << state.current_act;
        if(state.ascension > 0) is << " Asc" << state.ascension;
        is << " HP:" << state.player.hp << "/" << state.player.max_hp
           << " $" << state.player.gold;
        text_gen.generate(-116, BAR_Y, info, text_sprites);

        // --- Right side: 8x8 relic icons using sprite sheet frames ---
        int num_relics = state.player.relics.size();
        if(num_relics > 15) num_relics = 15;

        // Place relics from right side, 9px apart (8px icon + 1px gap)
        int relic_start_x = 116 - (num_relics * 9);

        for(int i = 0; i < num_relics; ++i)
        {
            int relic_id = state.player.relics[i];
            if(relic_id < 0 || relic_id >= RELIC_COUNT) continue;

            const relic_def& r = get_relic(relic_id);
            int frame = relic_frame_for_tier(r.rarity);

            auto sprite = bn::sprite_items::relic_icons.create_sprite(
                relic_start_x + i * 9, BAR_Y, frame);
            relic_sprites.push_back(bn::move(sprite));
        }
    }
};

} // namespace gs

#endif // GS_STATUS_BAR_H
