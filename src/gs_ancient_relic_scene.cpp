#include "gs_ancient_relic_scene.h"
#include "gs_relic.h"
#include "gs_potion.h"
#include "gs_card.h"
#include "gs_card_upgrades.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "bn_sstream.h"
#include "bn_regular_bg_items_bg_map.h"

namespace gs
{

ancient_relic_scene::ancient_relic_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen)
{
    _bg = bn::regular_bg_items::bg_map.create_bg(0, 0);
    generate_choices();
    refresh_display();
}

void ancient_relic_scene::generate_choices()
{
    // Slay the Spire Neow offers 4 choices in 2 pairs:
    // Pair 1: two small bonuses (no cost)
    // Pair 2: two bigger bonuses (one may have a cost)

    // Pair 1 — small bonuses (pick 2 of 4)
    int small_options[] = {0, 1, 2, 3};
    // Shuffle first 4
    for(int i = 3; i > 0; --i)
    {
        int j = _state.random.next_int(i + 1);
        int tmp = small_options[i];
        small_options[i] = small_options[j];
        small_options[j] = tmp;
    }

    // Pair 2 — big bonuses (pick 2 of 5)
    int big_options[] = {0, 1, 2, 3, 4};
    for(int i = 4; i > 0; --i)
    {
        int j = _state.random.next_int(i + 1);
        int tmp = big_options[i];
        big_options[i] = big_options[j];
        big_options[j] = tmp;
    }

    // Map small option indices to types
    neow_type small_types[] = {
        neow_type::GAIN_100_GOLD,
        neow_type::GAIN_MAX_HP,
        neow_type::GET_RANDOM_COMMON,
        neow_type::GET_3_POTIONS,
    };
    const char* small_descs[] = {
        "Gain 100 Gold",
        "+8 Max HP",
        "Obtain a random Common Relic",
        "Obtain 3 random Potions",
    };

    neow_type big_types[] = {
        neow_type::UPGRADE_CARD,
        neow_type::GET_RANDOM_RARE,
        neow_type::REMOVE_CARD,
        neow_type::NEOWS_LAMENT,
        neow_type::GET_RARE_CARD,
    };
    const char* big_descs[] = {
        "Upgrade a random card",
        "Rare Relic (lose 7 Max HP)",
        "Remove a card from your deck",
        "Enemies in first 3 combats have 1 HP",
        "Obtain a random rare card",
    };

    _choices[0] = { small_types[small_options[0]], small_descs[small_options[0]] };
    _choices[1] = { small_types[small_options[1]], small_descs[small_options[1]] };
    _choices[2] = { big_types[big_options[0]], big_descs[big_options[0]] };
    _choices[3] = { big_types[big_options[1]], big_descs[big_options[1]] };
}

void ancient_relic_scene::apply_choice(int index)
{
    _chosen = true;
    _result_timer = 0;

    neow_choice& choice = _choices[index];

    switch(choice.type)
    {
    case neow_type::GAIN_100_GOLD:
        _state.player.gold += 100;
        _result_msg = "Gained 100 Gold!";
        break;

    case neow_type::GAIN_MAX_HP:
        _state.player.max_hp += 8;
        _state.player.hp += 8;
        _result_msg = "+8 Max HP!";
        break;

    case neow_type::GET_RANDOM_COMMON:
    {
        int pool[20];
        int pool_count = get_relics_by_rarity(relic_rarity::COMMON, pool, 20);
        for(int att = 0; att < 30; ++att)
        {
            int id = pool[_state.random.next_int(pool_count)];
            if(!_state.player.has_relic(id))
            {
                _state.player.acquire_relic(id);
                bn::ostringstream ss(_result_msg);
                ss << "Got " << get_relic(id).name << "!";
                break;
            }
        }
        if(_result_msg.empty()) _result_msg = "No relics available!";
        break;
    }

    case neow_type::GET_3_POTIONS:
    {
        int given = 0;
        for(int i = 0; i < MAX_POTIONS && given < 3; ++i)
        {
            if(_state.player.potions[i] == NO_POTION)
            {
                _state.player.potions[i] = _state.random.next_int(POTION_COUNT);
                given++;
            }
        }
        {
            bn::ostringstream ss(_result_msg);
            ss << "Got " << given << " Potions!";
        }
        break;
    }

    case neow_type::UPGRADE_CARD:
    {
        // Upgrade a random non-upgraded card
        bn::vector<int, 30> upgradeable;
        for(int i = 0; i < _state.player.deck.size(); ++i)
        {
            bool upg = (i < _state.player.deck_upgraded.size()) ?
                       _state.player.deck_upgraded[i] : false;
            if(!upg && can_upgrade(_state.player.deck[i], false))
                upgradeable.push_back(i);
        }
        if(!upgradeable.empty())
        {
            int idx = upgradeable[_state.random.next_int(upgradeable.size())];
            _state.player.deck_upgraded[idx] = true;
            bn::ostringstream ss(_result_msg);
            ss << "Upgraded " << get_card(_state.player.deck[idx]).name << "!";
        }
        else
        {
            _result_msg = "No cards to upgrade!";
        }
        break;
    }

    case neow_type::GET_RANDOM_RARE:
    {
        // Lose 7 max HP as cost
        _state.player.max_hp -= 7;
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;

        int pool[16];
        int pool_count = get_relics_by_rarity(relic_rarity::RARE, pool, 16);
        for(int att = 0; att < 30; ++att)
        {
            int id = pool[_state.random.next_int(pool_count)];
            if(!_state.player.has_relic(id))
            {
                _state.player.acquire_relic(id);
                bn::ostringstream ss(_result_msg);
                ss << "Got " << get_relic(id).name << "! (-7 HP)";
                break;
            }
        }
        if(_result_msg.empty()) _result_msg = "No relics available! (-7 HP)";
        break;
    }

    case neow_type::REMOVE_CARD:
    {
        // Remove a random non-starter card (Strike or Defend)
        bn::vector<int, 20> removable;
        for(int i = 0; i < _state.player.deck.size(); ++i)
        {
            const auto& c = get_card(_state.player.deck[i]);
            // Remove Strikes and Defends preferentially
            if(c.cost <= 1 && (c.type == card_type::ATTACK || c.type == card_type::SKILL))
                removable.push_back(i);
        }
        if(!removable.empty())
        {
            int idx = removable[_state.random.next_int(removable.size())];
            bn::ostringstream ss(_result_msg);
            ss << "Removed " << get_card(_state.player.deck[idx]).name << "!";
            _state.player.remove_card(idx);
        }
        else
        {
            _result_msg = "No cards to remove!";
        }
        break;
    }

    case neow_type::NEOWS_LAMENT:
        _state.player.acquire_relic(54);  // Neow's Lament relic
        _result_msg = "Neow's Lament! 3 easy fights!";
        break;

    case neow_type::GET_RARE_CARD:
    {
        // Add a random rare card for this character
        int start = 0, count = IRONCLAD_CARD_COUNT;
        if(_state.player.character == character_class::SILENT)
            { start = SILENT_CARD_START; count = SILENT_CARD_COUNT; }
        else if(_state.player.character == character_class::DEFECT)
            { start = DEFECT_CARD_START; count = DEFECT_CARD_COUNT; }

        // Find actual rare cards by rarity
        bn::vector<int, 20> rares;
        for(int i = start; i < start + count; ++i)
        {
            const auto& c = get_card(i);
            if(c.rarity == card_rarity::RARE)
                rares.push_back(i);
        }
        if(!rares.empty())
        {
            int card_id = rares[_state.random.next_int(rares.size())];
            _state.player.add_card(card_id);
            bn::ostringstream ss(_result_msg);
            ss << "Got " << get_card(card_id).name << "!";
        }
        else
        {
            _result_msg = "No rare cards!";
        }
        break;
    }
    }
}

void ancient_relic_scene::refresh_display()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();

    _text_gen.generate(0, -65, "~ Neow's Blessing ~", _text_sprites);
    _text_gen.generate(0, -48, "Choose a gift:", _text_sprites);

    _text_gen.set_left_alignment();

    for(int i = 0; i < 4; ++i)
    {
        bn::string<48> line;
        bn::ostringstream ss(line);
        if(i == _cursor) ss << "> ";
        else ss << "  ";
        ss << _choices[i].description;
        _text_gen.generate(-100, -20 + i * 20, line, _text_sprites);
    }

    _text_gen.set_center_alignment();

    // Show category labels
    _text_gen.generate(-100, -32, "-- Small --", _text_sprites);

    {
        bn::string<32> hp_str;
        bn::ostringstream hs(hp_str);
        hs << "HP:" << _state.player.hp << "/" << _state.player.max_hp
           << " Gold:" << _state.player.gold;
        _text_gen.generate(0, 68, hp_str, _text_sprites);
    }

    _text_gen.generate(0, 55, "A:choose  B:skip", _text_sprites);
}

void ancient_relic_scene::refresh_result()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();

    _text_gen.generate(0, -20, "~ Neow's Blessing ~", _text_sprites);
    _text_gen.generate(0, 0, _result_msg, _text_sprites);

    {
        bn::string<32> hp_str;
        bn::ostringstream hs(hp_str);
        hs << "HP:" << _state.player.hp << "/" << _state.player.max_hp
           << " Gold:" << _state.player.gold;
        _text_gen.generate(0, 30, hp_str, _text_sprites);
    }

    _text_gen.generate(0, 55, "Press A to continue", _text_sprites);
}

scene_type ancient_relic_scene::update()
{
    if(_chosen)
    {
        _result_timer++;
        if(_result_timer == 1)
            refresh_result();

        if(bn::keypad::a_pressed() && _result_timer > 20)
            return scene_type::MAP;

        return scene_type::ANCIENT_RELIC;
    }

    // Navigation
    if(bn::keypad::up_pressed() && _cursor > 0)
    {
        _cursor--;
        refresh_display();
    }
    if(bn::keypad::down_pressed() && _cursor < 3)
    {
        _cursor++;
        refresh_display();
    }

    if(bn::keypad::a_pressed())
    {
        apply_choice(_cursor);
        return scene_type::ANCIENT_RELIC;
    }

    if(bn::keypad::b_pressed())
    {
        // Skip — no blessing
        _chosen = true;
        _result_msg = "Skipped Neow's Blessing.";
        return scene_type::ANCIENT_RELIC;
    }

    return scene_type::ANCIENT_RELIC;
}

} // namespace gs
