#include "gs_boss_reward_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "bn_bg_palettes.h"
#include "bn_regular_bg_items_bg_combat.h"
#include "gs_relic.h"

namespace gs
{

boss_reward_scene::boss_reward_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _cursor(0),
    _chosen(false),
    _result_timer(0)
{
    _bg = bn::regular_bg_items::bg_combat.create_bg(0, 0);
    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::bg_palettes::set_fade_intensity(0);
    refresh_display();
}

scene_type boss_reward_scene::update()
{
    if(_chosen)
    {
        _result_timer++;
        if(_result_timer > 60 || bn::keypad::a_pressed())
        {
            // Advance to next act
            if(_state.advance_act())
            {
                return scene_type::MAP;
            }
            else
            {
                return scene_type::VICTORY;
            }
        }
        return scene_type::BOSS_REWARD;
    }

    // Navigate
    if(bn::keypad::up_pressed() && _cursor > 0)
    {
        _cursor--;
        refresh_display();
    }
    else if(bn::keypad::down_pressed() && _cursor < 2)
    {
        // Only go to valid choices
        if(_state.boss_relic_choices[_cursor + 1] >= 0)
        {
            _cursor++;
            refresh_display();
        }
    }

    // Select a relic
    if(bn::keypad::a_pressed())
    {
        int relic_id = _state.boss_relic_choices[_cursor];
        if(relic_id >= 0 && !_state.player.relics.full())
        {
            _state.player.acquire_relic(relic_id);
        }

        // Also give some gold and heal
        _state.player.gold += 50 + _state.current_act * 25;
        _state.player.hp += 15;
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;

        _chosen = true;
        _text_sprites.clear();
        _text_gen.set_center_alignment();
        _text_gen.generate(0, -20, "Boss Defeated!", _text_sprites);

        if(relic_id >= 0)
        {
            const relic_def& relic = get_relic(relic_id);
            bn::string<32> got;
            bn::ostringstream gs(got);
            gs << "Got: " << relic.name;
            _text_gen.generate(0, 0, got, _text_sprites);
        }

        bn::string<28> bonus;
        bn::ostringstream bs(bonus);
        bs << "+" << (50 + _state.current_act * 25) << "g  +15 HP";
        _text_gen.generate(0, 16, bonus, _text_sprites);
        _text_gen.generate(0, 40, "Advancing to next act...", _text_sprites);
    }

    // Skip (B) - no relic, just advance
    if(bn::keypad::b_pressed())
    {
        _state.player.gold += 50 + _state.current_act * 25;
        _state.player.hp += 15;
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;

        _chosen = true;
        _text_sprites.clear();
        _text_gen.set_center_alignment();
        _text_gen.generate(0, 0, "Boss Defeated!", _text_sprites);
        _text_gen.generate(0, 20, "Advancing to next act...", _text_sprites);
    }

    return scene_type::BOSS_REWARD;
}

void boss_reward_scene::refresh_display()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();

    _text_gen.generate(0, -72, "== BOSS SLAIN! ==", _text_sprites);

    bn::string<28> act_str;
    bn::ostringstream as(act_str);
    as << "Choose a relic (Act " << _state.current_act << " clear)";
    _text_gen.generate(0, -56, act_str, _text_sprites);

    _text_gen.set_left_alignment();

    for(int i = 0; i < 3; ++i)
    {
        int relic_id = _state.boss_relic_choices[i];
        if(relic_id < 0) continue;

        const relic_def& relic = get_relic(relic_id);
        int y = -28 + i * 32;

        // Cursor
        bn::string<36> name_line;
        bn::ostringstream ns(name_line);
        if(i == _cursor) ns << "> ";
        else ns << "  ";
        ns << relic.name;
        _text_gen.generate(-100, y, name_line, _text_sprites);

        // Description (truncated to fit)
        bn::string<36> desc;
        for(int c = 0; c < 34 && relic.description[c] != '\0'; ++c)
            desc.push_back(relic.description[c]);
        _text_gen.generate(-88, y + 14, desc, _text_sprites);
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 64, "A:pick  B:skip", _text_sprites);
}

} // namespace gs
