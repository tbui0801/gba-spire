/*
 * GBA SPIRE - A Slay the Spire clone for Game Boy Advance
 * Built with Butano engine
 *
 * Controls:
 *   D-Pad: Navigate menus / select cards
 *   A: Confirm / Play card
 *   B: Cancel / End turn
 *   START: Start game / End turn
 */

#include "bn_core.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"
#include "bn_color.h"
#include "bn_fixed.h"

#include "common_variable_8x16_sprite_font.h"

#include "gs_scene.h"
#include "gs_game_state.h"
#include "gs_title_scene.h"
#include "gs_map_scene.h"
#include "gs_combat_scene.h"
#include "gs_reward_scene.h"
#include "gs_rest_scene.h"
#include "gs_shop_scene.h"
#include "gs_game_over_scene.h"
#include "gs_event_scene.h"
#include "gs_compendium_scene.h"
#include "gs_boss_reward_scene.h"
#include "gs_ancient_relic_scene.h"
#include "gs_treasure_scene.h"

// ============================================================
// Fade helpers — smooth transitions between scenes
// ============================================================
static constexpr int FADE_FRAMES = 12;  // ~0.2 seconds at 60fps

// Fade to black (call between scenes)
static void fade_out()
{
    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::sprite_palettes::set_fade_color(bn::color(0, 0, 0));
    for(int i = 1; i <= FADE_FRAMES; ++i)
    {
        bn::fixed t = bn::fixed(i) / FADE_FRAMES;
        bn::bg_palettes::set_fade_intensity(t);
        bn::sprite_palettes::set_fade_intensity(t);
        bn::core::update();
    }
    bn::bg_palettes::set_fade_intensity(1);
    bn::sprite_palettes::set_fade_intensity(1);
}

// Fade from black (call after creating new scene)
static void fade_in()
{
    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::sprite_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::bg_palettes::set_fade_intensity(1);
    bn::sprite_palettes::set_fade_intensity(1);
    for(int i = FADE_FRAMES; i >= 0; --i)
    {
        bn::fixed t = bn::fixed(i) / FADE_FRAMES;
        bn::bg_palettes::set_fade_intensity(t);
        bn::sprite_palettes::set_fade_intensity(t);
        bn::core::update();
    }
    bn::bg_palettes::set_fade_intensity(0);
    bn::sprite_palettes::set_fade_intensity(0);
}

int main()
{
    bn::core::init();

    // Dark background
    bn::bg_palettes::set_transparent_color(bn::color(2, 2, 4));

    // Text generator using the common variable-width font
    bn::sprite_text_generator text_generator(common::variable_8x16_sprite_font);

    // Global game state
    gs::game_state game_state;

    // Start at the title screen
    gs::scene_type current_scene_type = gs::scene_type::TITLE;
    gs::scene_type previous_scene_type = gs::scene_type::TITLE;

    // First scene gets a fade-in
    bool first_scene = true;

    while(true)
    {
        switch(current_scene_type)
        {
        case gs::scene_type::TITLE:
        {
            gs::title_scene scene(game_state, text_generator);
            if(!first_scene) fade_in();
            first_scene = false;
            gs::scene_type next = gs::scene_type::TITLE;
            while(next == gs::scene_type::TITLE)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::ANCIENT_RELIC:
        {
            gs::ancient_relic_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::ANCIENT_RELIC;
            while(next == gs::scene_type::ANCIENT_RELIC)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::MAP:
        {
            gs::map_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::MAP;
            while(next == gs::scene_type::MAP)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::COMBAT:
        {
            gs::combat_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::COMBAT;
            while(next == gs::scene_type::COMBAT)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::REWARD:
        {
            gs::reward_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::REWARD;
            while(next == gs::scene_type::REWARD)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::REST:
        {
            gs::rest_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::REST;
            while(next == gs::scene_type::REST)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::EVENT:
        {
            gs::event_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::EVENT;
            while(next == gs::scene_type::EVENT)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::TREASURE:
        {
            gs::treasure_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::TREASURE;
            while(next == gs::scene_type::TREASURE)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::SHOP:
        {
            gs::shop_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::SHOP;
            while(next == gs::scene_type::SHOP)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::BOSS_REWARD:
        {
            gs::boss_reward_scene scene(game_state, text_generator);
            fade_in();
            gs::scene_type next = gs::scene_type::BOSS_REWARD;
            while(next == gs::scene_type::BOSS_REWARD)
            {
                next = scene.update();
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        case gs::scene_type::GAME_OVER:
        {
            if(previous_scene_type == gs::scene_type::TITLE)
            {
                gs::compendium_scene scene(text_generator);
                fade_in();
                gs::scene_type next = gs::scene_type::GAME_OVER;
                while(next == gs::scene_type::GAME_OVER)
                {
                    next = scene.update();
                    bn::core::update();
                }
                fade_out();
                previous_scene_type = current_scene_type;
                current_scene_type = next;
            }
            else
            {
                gs::game_over_scene scene(game_state, text_generator, false);
                fade_in();
                gs::scene_type next = gs::scene_type::GAME_OVER;
                while(next == gs::scene_type::GAME_OVER)
                {
                    next = scene.update();
                    bn::core::update();
                }
                fade_out();
                previous_scene_type = current_scene_type;
                current_scene_type = next;
            }
            break;
        }

        case gs::scene_type::VICTORY:
        {
            gs::game_over_scene scene(game_state, text_generator, true);
            fade_in();
            gs::scene_type next = gs::scene_type::VICTORY;
            while(next == gs::scene_type::VICTORY)
            {
                next = scene.update();
                if(next == gs::scene_type::GAME_OVER)
                {
                    next = gs::scene_type::VICTORY;
                }
                else if(next == gs::scene_type::TITLE)
                {
                    break;
                }
                bn::core::update();
            }
            fade_out();
            previous_scene_type = current_scene_type;
            current_scene_type = next;
            break;
        }

        default:
            current_scene_type = gs::scene_type::TITLE;
            break;
        }
    }
}
