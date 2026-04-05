#include "gs_rest_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "gs_card_upgrades.h"
#include "gs_relic.h"

namespace gs
{

rest_scene::rest_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _cursor(0),
    _mode(rest_mode::MENU),
    _smith_scroll(0)
{
    build_options();
    refresh_display();
}

void rest_scene::build_options()
{
    _options.clear();

    // Rest is always an option (even if locked by Coffee Dripper — shown as locked)
    _options.push_back(rest_option::REST);

    // Smith is always an option (even if locked by Fusion Hammer)
    _options.push_back(rest_option::SMITH);

    // Peace Pipe: Toke (remove a card)
    if(_state.player.has_relic(52))
        _options.push_back(rest_option::TOKE);

    // Shovel: Dig for a relic
    if(_state.player.has_relic(53))
        _options.push_back(rest_option::DIG);

    // Girya: Lift (+1 Strength, max 3 times per run)
    if(_state.player.has_relic(51) && _girya_count < 3)
        _options.push_back(rest_option::LIFT);
}

int rest_scene::upgradeable_count() const
{
    int count = 0;
    for(int i = 0; i < _state.player.deck.size(); ++i)
    {
        bool upg = (i < _state.player.deck_upgraded.size()) ? _state.player.deck_upgraded[i] : false;
        if(can_upgrade(_state.player.deck[i], upg))
            count++;
    }
    return count;
}

scene_type rest_scene::update()
{
    switch(_mode)
    {
    case rest_mode::MENU:
    {
        int max_opt = _options.size() - 1;
        if(bn::keypad::up_pressed() && _cursor > 0)
        {
            _cursor--;
            refresh_display();
        }
        else if(bn::keypad::down_pressed() && _cursor < max_opt)
        {
            _cursor++;
            refresh_display();
        }

        if(bn::keypad::a_pressed() && _cursor < _options.size())
        {
            rest_option opt = _options[_cursor];

            switch(opt)
            {
            case rest_option::REST:
                if(_state.player.has_relic(65))  // Coffee Dripper
                    break;  // locked
                {
                    int heal_pct = _state.ascension_rest_heal_pct();
                    int heal = _state.player.max_hp * heal_pct / 100;
                    _state.player.hp += heal;
                    if(_state.player.hp > _state.player.max_hp)
                        _state.player.hp = _state.player.max_hp;
                    _result_msg.clear();
                    bn::ostringstream ms(_result_msg);
                    ms << "Healed " << heal << " HP.";
                    _mode = rest_mode::DONE;
                }
                break;

            case rest_option::SMITH:
                if(_state.player.has_relic(63))  // Fusion Hammer
                    break;  // locked
                if(upgradeable_count() > 0)
                {
                    _mode = rest_mode::SMITH_SELECT;
                    _cursor = 0;
                    _smith_scroll = 0;
                    // Skip to first upgradeable card
                    while(_cursor < _state.player.deck.size())
                    {
                        bool upg = (_cursor < _state.player.deck_upgraded.size()) ?
                                   _state.player.deck_upgraded[_cursor] : false;
                        if(can_upgrade(_state.player.deck[_cursor], upg))
                            break;
                        _cursor++;
                    }
                }
                else
                {
                    _result_msg.clear();
                    bn::ostringstream ms(_result_msg);
                    ms << "No cards to upgrade!";
                    _mode = rest_mode::DONE;
                }
                break;

            case rest_option::TOKE:
                if(_state.player.deck.size() > 1)
                {
                    _mode = rest_mode::TOKE_SELECT;
                    _cursor = 0;
                    _smith_scroll = 0;
                }
                else
                {
                    _result_msg.clear();
                    bn::ostringstream ms(_result_msg);
                    ms << "Can't remove last card!";
                    _mode = rest_mode::DONE;
                }
                break;

            case rest_option::DIG:
            {
                // Dig for a relic (random uncommon/rare)
                int pool[20];
                int rarity_roll = _state.random.next_int(100);
                relic_rarity rr = (rarity_roll < 75) ? relic_rarity::UNCOMMON : relic_rarity::RARE;
                int pool_count = get_relics_by_rarity(rr, pool, 20);
                _result_msg.clear();
                for(int att = 0; att < 30; ++att)
                {
                    int id = pool[_state.random.next_int(pool_count)];
                    if(!_state.player.has_relic(id))
                    {
                        _state.player.acquire_relic(id);
                        bn::ostringstream ms(_result_msg);
                        ms << "Dug up " << get_relic(id).name << "!";
                        break;
                    }
                }
                if(_result_msg.empty())
                {
                    bn::ostringstream ms(_result_msg);
                    ms << "Found nothing...";
                }
                _mode = rest_mode::DONE;
                break;
            }

            case rest_option::LIFT:
                _girya_count++;
                _result_msg.clear();
                {
                    bn::ostringstream ms(_result_msg);
                    ms << "+1 Strength! (Lift " << _girya_count << "/3)";
                }
                // Girya gives permanent strength — store on player
                _state.player.base_strength++;
                _mode = rest_mode::DONE;
                break;
            }

            refresh_display();
        }

        if(bn::keypad::b_pressed())
            return scene_type::MAP;
        break;
    }

    case rest_mode::SMITH_SELECT:
    {
        int deck_size = _state.player.deck.size();

        if(bn::keypad::up_pressed())
        {
            int prev = _cursor - 1;
            while(prev >= 0)
            {
                bool upg = (prev < _state.player.deck_upgraded.size()) ?
                           _state.player.deck_upgraded[prev] : false;
                if(can_upgrade(_state.player.deck[prev], upg))
                {
                    _cursor = prev;
                    break;
                }
                prev--;
            }
            if(_cursor < _smith_scroll)
                _smith_scroll = _cursor;
            refresh_display();
        }
        else if(bn::keypad::down_pressed())
        {
            int next = _cursor + 1;
            while(next < deck_size)
            {
                bool upg = (next < _state.player.deck_upgraded.size()) ?
                           _state.player.deck_upgraded[next] : false;
                if(can_upgrade(_state.player.deck[next], upg))
                {
                    _cursor = next;
                    break;
                }
                next++;
            }
            if(_cursor >= _smith_scroll + 7)
                _smith_scroll = _cursor - 6;
            refresh_display();
        }

        if(bn::keypad::a_pressed())
        {
            if(_cursor >= 0 && _cursor < deck_size)
            {
                while(_state.player.deck_upgraded.size() < _state.player.deck.size())
                    _state.player.deck_upgraded.push_back(false);
                _state.player.deck_upgraded[_cursor] = true;
                const card_def& card = get_card(_state.player.deck[_cursor]);
                _result_msg.clear();
                bn::ostringstream ms(_result_msg);
                ms << card.name << " upgraded!";
                _mode = rest_mode::DONE;
                refresh_display();
            }
        }

        if(bn::keypad::b_pressed())
        {
            _mode = rest_mode::MENU;
            _cursor = 1;
            build_options();
            refresh_display();
        }
        break;
    }

    case rest_mode::TOKE_SELECT:
    {
        int deck_size = _state.player.deck.size();

        if(bn::keypad::up_pressed() && _cursor > 0)
        {
            _cursor--;
            if(_cursor < _smith_scroll)
                _smith_scroll = _cursor;
            refresh_display();
        }
        else if(bn::keypad::down_pressed() && _cursor < deck_size - 1)
        {
            _cursor++;
            if(_cursor >= _smith_scroll + 7)
                _smith_scroll = _cursor - 6;
            refresh_display();
        }

        if(bn::keypad::a_pressed())
        {
            if(_cursor >= 0 && _cursor < deck_size)
            {
                const card_def& card = get_card(_state.player.deck[_cursor]);
                _result_msg.clear();
                bn::ostringstream ms(_result_msg);
                ms << "Removed " << card.name << "!";
                _state.player.remove_card(_cursor);
                _mode = rest_mode::DONE;
                refresh_display();
            }
        }

        if(bn::keypad::b_pressed())
        {
            _mode = rest_mode::MENU;
            _cursor = 0;
            build_options();
            refresh_display();
        }
        break;
    }

    case rest_mode::DONE:
    {
        if(bn::keypad::a_pressed())
            return scene_type::MAP;
        break;
    }
    }

    return scene_type::REST;
}

void rest_scene::refresh_display()
{
    _text_sprites.clear();

    switch(_mode)
    {
    case rest_mode::MENU:       refresh_menu(); break;
    case rest_mode::SMITH_SELECT: refresh_smith(); break;
    case rest_mode::TOKE_SELECT:  refresh_toke(); break;
    case rest_mode::DONE:       refresh_done(); break;
    }
}

void rest_scene::refresh_menu()
{
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -68, "~ Rest Site ~", _text_sprites);

    {
        bn::string<24> hp_str;
        bn::ostringstream hs(hp_str);
        hs << "HP: " << _state.player.hp << "/" << _state.player.max_hp;
        _text_gen.generate(0, -50, hp_str, _text_sprites);
    }

    _text_gen.set_left_alignment();

    int y = -28;
    for(int i = 0; i < _options.size(); ++i)
    {
        bn::string<42> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        switch(_options[i])
        {
        case rest_option::REST:
            if(_state.player.has_relic(65))
                ls << "Rest (LOCKED)";
            else
            {
                int heal = _state.player.max_hp * _state.ascension_rest_heal_pct() / 100;
                ls << "Rest (heal " << heal << " HP)";
            }
            break;
        case rest_option::SMITH:
            if(_state.player.has_relic(63))
                ls << "Smith (LOCKED)";
            else
                ls << "Smith (upgrade a card)";
            break;
        case rest_option::TOKE:
            ls << "Toke (remove a card)";
            break;
        case rest_option::DIG:
            ls << "Dig (find a relic)";
            break;
        case rest_option::LIFT:
            ls << "Lift (" << _girya_count << "/3 Strength)";
            break;
        }

        _text_gen.generate(-95, y, line, _text_sprites);
        y += 16;
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 68, "A:select  B:leave", _text_sprites);
}

void rest_scene::refresh_smith()
{
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -72, "~ Upgrade a card ~", _text_sprites);

    _text_gen.set_left_alignment();

    int deck_size = _state.player.deck.size();
    int lines_shown = 7;
    int end = _smith_scroll + lines_shown;
    if(end > deck_size) end = deck_size;

    int y = -48;
    for(int i = _smith_scroll; i < end; ++i)
    {
        int card_id = _state.player.deck[i];
        bool is_upg = (i < _state.player.deck_upgraded.size()) ?
                      _state.player.deck_upgraded[i] : false;
        const card_def& card = get_card(card_id);
        bool can_upg = can_upgrade(card_id, is_upg);

        bn::string<40> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        ls << card.name;
        if(is_upg) ls << "+";

        if(can_upg)
        {
            upgrade_values uv = get_upgrade(card_id);
            if(uv.cost < card.cost && card.cost > 0)
                ls << " [-cost]";
            else if(uv.value > card.value)
                ls << " [" << card.value << ">" << uv.value << "]";
            else
                ls << " [+]";
        }
        else
        {
            ls << " (done)";
        }

        _text_gen.generate(-112, y, line, _text_sprites);
        y += 16;
    }

    _text_gen.set_center_alignment();
    if(_smith_scroll > 0)
        _text_gen.generate(100, -48, "^", _text_sprites);
    if(end < deck_size)
        _text_gen.generate(100, y - 16, "v", _text_sprites);

    {
        bn::string<24> count;
        bn::ostringstream cs(count);
        cs << upgradeable_count() << " upgradeable";
        _text_gen.generate(0, 72, count, _text_sprites);
    }
}

void rest_scene::refresh_toke()
{
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -72, "~ Remove a card ~", _text_sprites);

    _text_gen.set_left_alignment();

    int deck_size = _state.player.deck.size();
    int lines_shown = 7;
    int end = _smith_scroll + lines_shown;
    if(end > deck_size) end = deck_size;

    int y = -48;
    for(int i = _smith_scroll; i < end; ++i)
    {
        int card_id = _state.player.deck[i];
        bool is_upg = (i < _state.player.deck_upgraded.size()) ?
                      _state.player.deck_upgraded[i] : false;
        const card_def& card = get_card(card_id);

        bn::string<40> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        // Show card type indicator
        switch(card.type)
        {
        case card_type::ATTACK: ls << "A "; break;
        case card_type::SKILL:  ls << "S "; break;
        case card_type::POWER:  ls << "P "; break;
        default: ls << "  "; break;
        }

        ls << card.name;
        if(is_upg) ls << "+";
        ls << " [" << card.cost << "]";

        _text_gen.generate(-112, y, line, _text_sprites);
        y += 16;
    }

    _text_gen.set_center_alignment();
    if(_smith_scroll > 0)
        _text_gen.generate(100, -48, "^", _text_sprites);
    if(end < deck_size)
        _text_gen.generate(100, y - 16, "v", _text_sprites);

    {
        bn::string<24> count;
        bn::ostringstream cs(count);
        cs << "Deck: " << deck_size << " cards";
        _text_gen.generate(0, 72, count, _text_sprites);
    }
}

void rest_scene::refresh_done()
{
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -60, "~ Rest Site ~", _text_sprites);

    {
        bn::string<24> hp_str;
        bn::ostringstream hs(hp_str);
        hs << "HP: " << _state.player.hp << "/" << _state.player.max_hp;
        _text_gen.generate(0, -30, hp_str, _text_sprites);
    }

    _text_gen.generate(0, 0, _result_msg, _text_sprites);
    _text_gen.generate(0, 50, "Press A to continue", _text_sprites);
}

} // namespace gs
