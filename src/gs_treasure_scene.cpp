#include "gs_treasure_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "bn_bg_palettes.h"
#include "bn_regular_bg_items_bg_combat.h"
#include "gs_relic.h"

namespace gs
{

treasure_scene::treasure_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _opened(false),
    _result_timer(0),
    _gold_reward(0),
    _relic_reward(-1)
{
    _bg = bn::regular_bg_items::bg_combat.create_bg(0, 0);
    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::bg_palettes::set_fade_intensity(0);

    generate_loot();
    refresh_display();
}

void treasure_scene::generate_loot()
{
    // Gold scales with act
    int base_gold = 25 + (_state.current_act - 1) * 15;
    _gold_reward = base_gold + _state.random.next_range(10, 35);

    // Always a relic — treasure rooms give uncommon or rare relics
    _relic_reward = -1;
    if(!_state.player.relics.full())
    {
        // 75% uncommon, 25% rare
        relic_rarity target_rarity = (_state.random.next_int(4) == 0)
            ? relic_rarity::RARE : relic_rarity::UNCOMMON;

        int pool_ids[16];
        int pool_count = get_relics_by_rarity(target_rarity, pool_ids, 16);

        int attempts = 0;
        while(attempts < 50)
        {
            int id = pool_ids[_state.random.next_int(pool_count)];
            if(!_state.player.has_relic(id))
            {
                _relic_reward = id;
                break;
            }
            attempts++;
        }
    }
}

void treasure_scene::open_chest()
{
    _opened = true;
    _result_timer = 0;

    _state.player.gold += _gold_reward;

    if(_relic_reward >= 0 && !_state.player.relics.full())
        _state.player.acquire_relic(_relic_reward);

    refresh_display();
}

scene_type treasure_scene::update()
{
    _result_timer++;

    if(!_opened)
    {
        if(bn::keypad::a_pressed())
            open_chest();

        if(bn::keypad::b_pressed())
            return scene_type::MAP;

        return scene_type::TREASURE;
    }

    if(bn::keypad::a_pressed() && _result_timer > 20)
        return scene_type::MAP;

    return scene_type::TREASURE;
}

void treasure_scene::refresh_display()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();

    if(!_opened)
    {
        _text_gen.generate(0, -60, "== Treasure Room ==", _text_sprites);
        _text_gen.generate(0, -34, "You found a chest!", _text_sprites);

        _text_gen.generate(0, -4,  " _________ ", _text_sprites);
        _text_gen.generate(0,  8,  "|  [===]  |", _text_sprites);
        _text_gen.generate(0, 20,  "|_________|", _text_sprites);

        _text_gen.generate(0, 50, "A: Open chest", _text_sprites);
        _text_gen.generate(0, 66, "B: Leave", _text_sprites);
    }
    else
    {
        _text_gen.generate(0, -72, "== Chest Opened! ==", _text_sprites);

        int y = -36;

        // Gold
        {
            bn::string<28> s;
            bn::ostringstream os(s);
            os << "+" << _gold_reward << " Gold";
            _text_gen.generate(0, y, s, _text_sprites);
            y += 20;
        }

        // Relic
        if(_relic_reward >= 0)
        {
            const relic_def& relic = get_relic(_relic_reward);

            bn::string<36> s;
            bn::ostringstream os(s);
            os << "Relic: " << relic.name;
            _text_gen.generate(0, y, s, _text_sprites);
            y += 16;

            bn::string<36> desc;
            for(int c = 0; c < 34 && relic.description[c] != '\0'; ++c)
                desc.push_back(relic.description[c]);
            _text_gen.generate(0, y, desc, _text_sprites);
            y += 20;
        }
        else
        {
            _text_gen.generate(0, y, "Relic inventory full!", _text_sprites);
            y += 20;
        }

        // Stats
        {
            bn::string<36> stats;
            bn::ostringstream ss(stats);
            ss << "HP:" << _state.player.hp << "/" << _state.player.max_hp
               << "  Gold:" << _state.player.gold;
            _text_gen.generate(0, y + 8, stats, _text_sprites);
        }

        _text_gen.generate(0, 72, "Press A to continue", _text_sprites);
    }
}

} // namespace gs
