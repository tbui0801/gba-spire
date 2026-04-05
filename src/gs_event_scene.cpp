#include "gs_event_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "bn_bg_palettes.h"
#include "bn_regular_bg_items_bg_combat.h"
#include "gs_relic.h"
#include "gs_potion.h"
#include "gs_card_upgrades.h"

namespace gs
{

event_scene::event_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _cursor(0),
    _resolved(false),
    _result_timer(0)
{
    _bg = bn::regular_bg_items::bg_combat.create_bg(0, 0);
    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::bg_palettes::set_fade_intensity(0);

    pick_event();
    refresh_display();
}

void event_scene::pick_event()
{
    // Collect events valid for the current act
    int act = _state.current_act;
    bn::vector<int, EVENT_COUNT> candidates;

    for(int i = 0; i < EVENT_COUNT; ++i)
    {
        const event_def& ev = event_database[i];
        bool act_ok = true;
        if(ev.min_act > 0 && act < ev.min_act) act_ok = false;
        if(ev.max_act > 0 && act > ev.max_act) act_ok = false;
        if(act_ok)
            candidates.push_back(i);
    }

    if(candidates.empty())
    {
        _event_idx = 0; // fallback
    }
    else
    {
        _event_idx = candidates[_state.random.next_int(candidates.size())];
    }
}

scene_type event_scene::update()
{
    if(_resolved)
    {
        _result_timer++;
        if(bn::keypad::a_pressed() && _result_timer > 15)
        {
            return scene_type::MAP;
        }
        return scene_type::EVENT;
    }

    const event_def& ev = event_database[_event_idx];

    // Navigate options
    if(bn::keypad::up_pressed() && _cursor > 0)
    {
        _cursor--;
        refresh_display();
    }
    else if(bn::keypad::down_pressed() && _cursor < ev.num_options - 1)
    {
        _cursor++;
        refresh_display();
    }

    // Select option
    if(bn::keypad::a_pressed())
    {
        const event_option& opt = ev.options[_cursor];

        // Check if player can afford gold cost
        if(opt.gold_change < 0 && _state.player.gold < -opt.gold_change)
        {
            // Can't afford — flash or just ignore
            return scene_type::EVENT;
        }

        apply_option(opt);
        _resolved = true;
        show_result(opt);
    }

    // B: leave without choosing (same as "Leave" option if available)
    if(bn::keypad::b_pressed())
    {
        return scene_type::MAP;
    }

    return scene_type::EVENT;
}

void event_scene::apply_option(const event_option& opt)
{
    // HP changes
    if(opt.full_heal)
    {
        _state.player.hp = _state.player.max_hp;
    }
    else if(opt.heal != 0)
    {
        _state.player.hp += opt.heal;
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;
        if(_state.player.hp < 1)
            _state.player.hp = 1;
    }

    // Special: Bonfire Spirits "Rest" = heal 30%
    if(_event_idx == 3 && _cursor == 0)
    {
        int heal_amount = _state.player.max_hp * 3 / 10;
        if(heal_amount < 1) heal_amount = 1;
        _state.player.hp += heal_amount;
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;
    }

    // Max HP change
    if(opt.max_hp_change != 0)
    {
        _state.player.max_hp += opt.max_hp_change;
        if(opt.max_hp_change > 0)
            _state.player.hp += opt.max_hp_change; // also heal the gained amount
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;
    }

    // Gold change
    if(opt.gold_change != 0)
    {
        _state.player.gold += opt.gold_change;
        if(_state.player.gold < 0) _state.player.gold = 0;
    }

    // Remove a card
    if(opt.remove_card)
    {
        // Remove a random non-basic card
        // Special: Winding Halls center door removes 2
        int removals = 1;
        if(_event_idx == 14 && _cursor == 2) removals = 2;

        for(int r = 0; r < removals; ++r)
        {
            // Find non-basic cards
            bn::vector<int, MAX_DECK_SIZE> removable;
            for(int i = 0; i < _state.player.deck.size(); ++i)
            {
                int cid = _state.player.deck[i];
                if(cid >= 2 && cid != 45 && cid != 88 && cid != 89) // skip Strike, Defend, starters
                    removable.push_back(i);
            }
            if(!removable.empty())
            {
                int idx = removable[_state.random.next_int(removable.size())];
                _state.player.remove_card(idx);
            }
        }
    }

    // Add random cards
    if(opt.add_random_card || opt.add_cards > 0)
    {
        int count = opt.add_cards > 0 ? opt.add_cards : 1;
        for(int i = 0; i < count; ++i)
        {
            // Pick a random non-basic card for the player's class
            int start = 2, end = CARD_COUNT; // skip Strike(0) and Defend(1)
            // Filter by class
            int attempts = 0;
            while(attempts < 50)
            {
                int card_id = start + _state.random.next_int(end - start);
                const card_def& c = get_card(card_id);

                card_class target = card_class::IRONCLAD;
                if(_state.player.character == character_class::SILENT) target = card_class::SILENT;
                else if(_state.player.character == character_class::DEFECT) target = card_class::DEFECT;

                if(c.card_char == target && c.rarity != card_rarity::BASIC && c.rarity != card_rarity::SPECIAL)
                {
                    _state.player.add_card(card_id);
                    break;
                }
                attempts++;
            }
        }
    }

    // Gain a relic — events give common or uncommon
    if(opt.gain_relic)
    {
        if(!_state.player.relics.full())
        {
            // 60% common, 40% uncommon from events
            relic_rarity target = (_state.random.next_int(5) < 3)
                ? relic_rarity::COMMON : relic_rarity::UNCOMMON;
            int pool[16];
            int pool_count = get_relics_by_rarity(target, pool, 16);
            int attempts = 0;
            while(attempts < 50)
            {
                int id = pool[_state.random.next_int(pool_count)];
                if(!_state.player.has_relic(id))
                {
                    _state.player.acquire_relic(id);
                    break;
                }
                attempts++;
            }
        }
    }

    // Gain a potion
    if(opt.gain_potion)
    {
        for(int i = 0; i < MAX_POTIONS; ++i)
        {
            if(_state.player.potions[i] == NO_POTION)
            {
                _state.player.potions[i] = _state.random.next_int(POTION_COUNT);
                break;
            }
        }
    }

    // Upgrade a random card
    if(opt.upgrade_card)
    {
        // Find a non-upgraded card
        bn::vector<int, MAX_DECK_SIZE> upgradable;
        for(int i = 0; i < _state.player.deck.size(); ++i)
        {
            if(!_state.player.deck_upgraded[i])
                upgradable.push_back(i);
        }
        if(!upgradable.empty())
        {
            int idx = upgradable[_state.random.next_int(upgradable.size())];
            _state.player.deck_upgraded[idx] = true;
        }
    }
}

void event_scene::show_result(const event_option& opt)
{
    _text_sprites.clear();
    _result_sprites.clear();
    _text_gen.set_center_alignment();

    const event_def& ev = event_database[_event_idx];
    _text_gen.generate(0, -72, ev.title, _text_sprites);

    // Build outcome lines
    int y = -40;

    if(opt.full_heal)
    {
        _text_gen.generate(0, y, "Healed to full HP!", _text_sprites);
        y += 16;
    }
    else if(opt.heal > 0)
    {
        bn::string<28> s;
        bn::ostringstream os(s);
        os << "Healed " << opt.heal << " HP";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }
    else if(opt.heal < 0)
    {
        bn::string<28> s;
        bn::ostringstream os(s);
        os << "Lost " << (-opt.heal) << " HP";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }

    // Special: Bonfire 30% heal
    if(_event_idx == 3 && _cursor == 0)
    {
        _text_gen.generate(0, y, "Rested by the fire.", _text_sprites);
        y += 16;
    }

    if(opt.max_hp_change > 0)
    {
        bn::string<28> s;
        bn::ostringstream os(s);
        os << "+" << opt.max_hp_change << " Max HP";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }
    else if(opt.max_hp_change < 0)
    {
        bn::string<28> s;
        bn::ostringstream os(s);
        os << opt.max_hp_change << " Max HP";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }

    if(opt.gold_change > 0)
    {
        bn::string<28> s;
        bn::ostringstream os(s);
        os << "+" << opt.gold_change << " Gold";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }
    else if(opt.gold_change < 0)
    {
        bn::string<28> s;
        bn::ostringstream os(s);
        os << opt.gold_change << " Gold";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }

    if(opt.remove_card)
    {
        int removals = 1;
        if(_event_idx == 14 && _cursor == 2) removals = 2;
        bn::string<28> s;
        bn::ostringstream os(s);
        os << "Removed " << removals << " card(s)";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }

    if(opt.add_random_card || opt.add_cards > 0)
    {
        int count = opt.add_cards > 0 ? opt.add_cards : 1;
        bn::string<28> s;
        bn::ostringstream os(s);
        os << "Gained " << count << " card(s)";
        _text_gen.generate(0, y, s, _text_sprites);
        y += 16;
    }

    if(opt.gain_relic)
    {
        // Show which relic was gained (it's the last one added)
        if(!_state.player.relics.empty())
        {
            int rid = _state.player.relics.back();
            const relic_def& relic = get_relic(rid);
            bn::string<32> s;
            bn::ostringstream os(s);
            os << "Got relic: " << relic.name;
            _text_gen.generate(0, y, s, _text_sprites);
            y += 16;
        }
    }

    if(opt.gain_potion)
    {
        _text_gen.generate(0, y, "Gained a potion!", _text_sprites);
        y += 16;
    }

    if(opt.upgrade_card)
    {
        _text_gen.generate(0, y, "Upgraded a card!", _text_sprites);
        y += 16;
    }

    // Current stats
    y += 8;
    {
        bn::string<36> stats;
        bn::ostringstream ss(stats);
        ss << "HP:" << _state.player.hp << "/" << _state.player.max_hp
           << "  Gold:" << _state.player.gold;
        _text_gen.generate(0, y, stats, _text_sprites);
    }

    _text_gen.generate(0, 72, "Press A to continue", _text_sprites);
}

void event_scene::refresh_display()
{
    _text_sprites.clear();

    const event_def& ev = event_database[_event_idx];

    _text_gen.set_center_alignment();

    // Title
    _text_gen.generate(0, -72, ev.title, _text_sprites);

    // Flavor text
    _text_gen.generate(0, -50, ev.line1, _text_sprites);
    if(ev.line2[0] != '\0')
        _text_gen.generate(0, -36, ev.line2, _text_sprites);

    // Options
    _text_gen.set_left_alignment();
    int y = -8;
    for(int i = 0; i < ev.num_options; ++i)
    {
        const event_option& opt = ev.options[i];
        if(opt.text[0] == '\0') continue; // skip empty options

        bn::string<40> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        // Truncate option text to fit screen
        for(int c = 0; c < 34 && opt.text[c] != '\0'; ++c)
            ls << opt.text[c];

        // Show if can't afford
        if(opt.gold_change < 0 && _state.player.gold < -opt.gold_change)
        {
            ls << " X";
        }

        _text_gen.generate(-112, y, line, _text_sprites);
        y += 18;
    }

    // Footer
    _text_gen.set_center_alignment();

    // Show current stats
    {
        bn::string<36> stats;
        bn::ostringstream ss(stats);
        ss << "HP:" << _state.player.hp << "/" << _state.player.max_hp
           << "  Gold:" << _state.player.gold;
        _text_gen.generate(0, 56, stats, _text_sprites);
    }

    _text_gen.generate(0, 72, "A:choose  B:leave", _text_sprites);
}

} // namespace gs
