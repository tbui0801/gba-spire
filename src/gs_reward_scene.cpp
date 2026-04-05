/*
 * REWARD SCENE
 *
 * Shown after winning combat. Two modes:
 *
 * MENU mode — pick from reward list:
 *   - Gold (always)
 *   - Potion (if one dropped)
 *   - "Card Reward" (opens card selection sub-screen)
 *   - Skip
 *
 * CARD_SELECT mode — pick one of 3 cards:
 *   - Shows card sprites side by side
 *   - Selected card is raised up with description
 *   - A to take, B to skip back to menu
 */

#include "gs_reward_scene.h"
#include "gs_card_sprites.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"

namespace gs
{

// ============================================================
// Option system — maps cursor index to reward type
// ============================================================

enum class reward_option { GOLD, POTION, CARD, SKIP };

struct option_info
{
    reward_option type;
};

reward_scene::reward_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _cursor(0),
    _gold_taken(false),
    _potion_taken(false),
    _card_taken(false),
    _mode(reward_mode::MENU),
    _card_cursor(0)
{
    refresh_display();
}

int reward_scene::total_options() const
{
    int count = 1;  // gold always
    if(_state.reward_potion >= 0) count++;
    if(!_card_taken && !_state.reward_card_choices.empty()) count++;  // card reward
    count++;  // skip
    return count;
}

option_info reward_scene::get_option(int index) const
{
    option_info info;
    int pos = 0;

    // Gold
    if(index == pos) { info.type = reward_option::GOLD; return info; }
    pos++;

    // Potion
    if(_state.reward_potion >= 0)
    {
        if(index == pos) { info.type = reward_option::POTION; return info; }
        pos++;
    }

    // Card reward
    if(!_card_taken && !_state.reward_card_choices.empty())
    {
        if(index == pos) { info.type = reward_option::CARD; return info; }
        pos++;
    }

    info.type = reward_option::SKIP;
    return info;
}

// ============================================================
// Update
// ============================================================

scene_type reward_scene::update()
{
    if(_mode == reward_mode::CARD_SELECT)
    {
        // --- Card selection sub-screen ---
        int num_cards = _state.reward_card_choices.size();

        if(bn::keypad::left_pressed() && _card_cursor > 0)
        {
            _card_cursor--;
            refresh_card_select();
        }
        else if(bn::keypad::right_pressed() && _card_cursor < num_cards - 1)
        {
            _card_cursor++;
            refresh_card_select();
        }

        // A to take the selected card
        if(bn::keypad::a_pressed())
        {
            int card_id = _state.reward_card_choices[_card_cursor];
            _state.player.add_card(card_id);
            return scene_type::MAP;
        }

        // B to go back to reward menu without taking a card
        if(bn::keypad::b_pressed())
        {
            _card_select_sprites.clear();
            _mode = reward_mode::MENU;
            refresh_display();
        }

        return scene_type::REWARD;
    }

    // --- MENU mode ---
    int num_options = total_options();

    if(bn::keypad::up_pressed() && _cursor > 0)
    {
        _cursor--;
        refresh_display();
    }
    else if(bn::keypad::down_pressed() && _cursor < num_options - 1)
    {
        _cursor++;
        refresh_display();
    }

    if(bn::keypad::a_pressed())
    {
        option_info opt = get_option(_cursor);

        switch(opt.type)
        {
        case reward_option::GOLD:
            if(!_gold_taken)
            {
                _state.player.gold += _state.reward_gold;
                _gold_taken = true;
                refresh_display();
            }
            break;

        case reward_option::POTION:
            if(!_potion_taken && _state.reward_potion >= 0)
            {
                for(int i = 0; i < MAX_POTIONS; ++i)
                {
                    if(_state.player.potions[i] == NO_POTION)
                    {
                        _state.player.potions[i] = _state.reward_potion;
                        break;
                    }
                }
                _potion_taken = true;
                refresh_display();
            }
            break;

        case reward_option::CARD:
            // Open card selection sub-screen
            _card_cursor = 0;
            _mode = reward_mode::CARD_SELECT;
            _text_sprites.clear();
            refresh_card_select();
            break;

        case reward_option::SKIP:
            return scene_type::MAP;
        }
    }

    if(bn::keypad::b_pressed())
    {
        return scene_type::MAP;
    }

    return scene_type::REWARD;
}

// ============================================================
// Reward menu display
// ============================================================

void reward_scene::refresh_display()
{
    _text_sprites.clear();

    _text_gen.set_center_alignment();
    _text_gen.generate(0, -72, "=== REWARDS ===", _text_sprites);

    _text_gen.set_left_alignment();

    int y = -36;
    int num_options = total_options();

    for(int i = 0; i < num_options; ++i)
    {
        option_info opt = get_option(i);
        const char* prefix = (_cursor == i) ? "> " : "  ";

        switch(opt.type)
        {
        case reward_option::GOLD:
        {
            bn::string<32> str;
            bn::ostringstream ss(str);
            ss << prefix;
            if(_gold_taken) ss << "(Gold taken)";
            else ss << "Gold: +" << _state.reward_gold;
            _text_gen.generate(-100, y, str, _text_sprites);
            break;
        }

        case reward_option::POTION:
        {
            bn::string<40> str;
            bn::ostringstream ss(str);
            ss << prefix;
            if(_potion_taken)
                ss << "(Potion taken)";
            else
            {
                const potion_def& pot = get_potion(_state.reward_potion);
                ss << "Potion: " << pot.name;
            }
            _text_gen.generate(-100, y, str, _text_sprites);

            // Show description when highlighted
            if(_cursor == i && !_potion_taken)
            {
                y += 14;
                const potion_def& pot = get_potion(_state.reward_potion);
                bn::string<44> desc;
                bn::ostringstream ds(desc);
                ds << "    " << pot.description;
                _text_gen.generate(-100, y, desc, _text_sprites);
            }
            break;
        }

        case reward_option::CARD:
        {
            bn::string<24> str;
            bn::ostringstream cs(str);
            cs << prefix << "Card Reward";
            _text_gen.generate(-100, y, str, _text_sprites);
            break;
        }

        case reward_option::SKIP:
        {
            bn::string<16> str;
            bn::ostringstream ss(str);
            ss << prefix << "Skip";
            _text_gen.generate(-100, y, str, _text_sprites);
            break;
        }
        }

        y += 20;
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 72, "A:select  B:skip all", _text_sprites);
}

// ============================================================
// Card selection sub-screen
// ============================================================

void reward_scene::refresh_card_select()
{
    _text_sprites.clear();
    _card_select_sprites.clear();

    int num_cards = _state.reward_card_choices.size();
    if(num_cards == 0) return;

    // Header
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -72, "=== CHOOSE A CARD ===", _text_sprites);

    // Lay out card sprites horizontally
    // Cards are 32px wide, space them 48px apart for breathing room
    int spacing = 48;
    int total_width = (num_cards - 1) * spacing;
    int start_x = -total_width / 2;

    for(int i = 0; i < num_cards; ++i)
    {
        int x = start_x + i * spacing;
        int y = 0;

        // Raise the selected card
        if(i == _card_cursor) y = -16;

        _card_select_sprites.push_back(create_card_sprite(
            _state.reward_card_choices[i], x, y));
    }

    // Show cursor arrow under selected card
    int sel_x = start_x + _card_cursor * spacing;
    _text_gen.generate(sel_x, 20, "^", _text_sprites);

    // Show selected card info below
    int card_id = _state.reward_card_choices[_card_cursor];
    const card_def& card = get_card(card_id);

    // Name + cost
    bn::string<40> name_str;
    bn::ostringstream ns(name_str);
    ns << card.name << " [" << card.cost << "]";

    // Type tag
    switch(card.type)
    {
    case card_type::ATTACK: ns << " ATK"; break;
    case card_type::SKILL:  ns << " SKL"; break;
    case card_type::POWER:  ns << " PWR"; break;
    default: break;
    }

    // Rarity tag
    switch(card.rarity)
    {
    case card_rarity::COMMON:   ns << " (C)"; break;
    case card_rarity::UNCOMMON: ns << " (U)"; break;
    case card_rarity::RARE:     ns << " (R)"; break;
    default: break;
    }

    _text_gen.generate(0, 40, name_str, _text_sprites);

    // Description
    bn::string<48> desc;
    for(int c = 0; c < 44 && card.description[c] != '\0'; ++c)
        desc.push_back(card.description[c]);
    _text_gen.generate(0, 52, desc, _text_sprites);

    // Controls
    _text_gen.generate(0, 72, "A:take  B:back  </>:browse", _text_sprites);
}

} // namespace gs
