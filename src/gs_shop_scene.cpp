#include "gs_shop_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"

namespace gs
{

shop_scene::shop_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _tab(shop_tab::CARDS),
    _cursor(0),
    _remove_price(75),
    _remove_used(false)
{
    generate_inventory();
    refresh_display();
}

void shop_scene::generate_inventory()
{
    // === CARDS: 5 cards (class-appropriate) ===
    _cards.clear();

    card_class target_class = card_class::IRONCLAD;
    if(_state.player.character == character_class::SILENT)
        target_class = card_class::SILENT;
    else if(_state.player.character == character_class::DEFECT)
        target_class = card_class::DEFECT;

    // Collect candidate cards (skip basics, specials, and duplicates)
    bn::vector<int, CARD_COUNT> candidates;
    for(int i = 0; i < CARD_COUNT; ++i)
    {
        const card_def& c = card_database[i];
        if(c.card_char != target_class) continue;
        if(c.rarity == card_rarity::BASIC) continue;
        if(c.rarity == card_rarity::SPECIAL) continue;
        candidates.push_back(i);
    }

    // Pick 5 unique cards
    for(int n = 0; n < 5 && !candidates.empty(); ++n)
    {
        int idx = _state.random.next_int(candidates.size());
        int card_id = candidates[idx];
        _cards.push_back({card_id, card_price(card_id), false});
        candidates.erase(candidates.begin() + idx);
    }

    // === RELICS: 3 relics — shops sell common and uncommon ===
    _relics.clear();
    {
        // Build pool of common + uncommon relics player doesn't have
        int pool[32];
        int pool_count = 0;
        int common_ids[16];
        int common_count = get_relics_by_rarity(relic_rarity::COMMON, common_ids, 16);
        for(int i = 0; i < common_count && pool_count < 32; ++i)
            if(!_state.player.has_relic(common_ids[i]))
                pool[pool_count++] = common_ids[i];
        int uncommon_ids[16];
        int uncommon_count = get_relics_by_rarity(relic_rarity::UNCOMMON, uncommon_ids, 16);
        for(int i = 0; i < uncommon_count && pool_count < 32; ++i)
            if(!_state.player.has_relic(uncommon_ids[i]))
                pool[pool_count++] = uncommon_ids[i];

        for(int n = 0; n < 3 && pool_count > 0; ++n)
        {
            int idx = _state.random.next_int(pool_count);
            int relic_id = pool[idx];
            _relics.push_back({relic_id, relic_price(relic_id), false});
            // Remove from pool
            pool[idx] = pool[pool_count - 1];
            pool_count--;
        }
    }

    // === POTIONS: 2 random potions ===
    _potions.clear();
    for(int n = 0; n < 2; ++n)
    {
        int pot_id = _state.random.next_int(POTION_COUNT);
        _potions.push_back({pot_id, 50, false});
    }
}

int shop_scene::card_price(int card_id) const
{
    const card_def& c = get_card(card_id);
    // Use card_id for slight price variation
    int variation = (card_id * 7) % 15;
    switch(c.rarity)
    {
    case card_rarity::COMMON:   return 45 + variation;
    case card_rarity::UNCOMMON: return 68 + variation;
    case card_rarity::RARE:     return 135 + variation * 2;
    default: return 50;
    }
}

int shop_scene::relic_price(int relic_id) const
{
    // Price based on actual rarity tier
    const relic_def& relic = get_relic(relic_id);
    switch(relic.rarity)
    {
    case relic_rarity::COMMON:   return 150;
    case relic_rarity::UNCOMMON: return 250;
    case relic_rarity::RARE:     return 300;
    case relic_rarity::BOSS:     return 300;
    default: return 200;
    }
}

int shop_scene::current_list_size() const
{
    switch(_tab)
    {
    case shop_tab::CARDS:    return _cards.size();
    case shop_tab::RELICS:   return _relics.size();
    case shop_tab::POTIONS:  return _potions.size();
    case shop_tab::SERVICES: return 1; // just card removal
    }
    return 0;
}

scene_type shop_scene::update()
{
    // L/R to switch tabs
    if(bn::keypad::l_pressed())
    {
        int t = static_cast<int>(_tab);
        if(t > 0) { _tab = static_cast<shop_tab>(t - 1); _cursor = 0; refresh_display(); }
    }
    else if(bn::keypad::r_pressed())
    {
        int t = static_cast<int>(_tab);
        if(t < 3) { _tab = static_cast<shop_tab>(t + 1); _cursor = 0; refresh_display(); }
    }

    // Up/Down to navigate
    int list_size = current_list_size();
    if(bn::keypad::up_pressed() && _cursor > 0)
    {
        _cursor--;
        refresh_display();
    }
    else if(bn::keypad::down_pressed() && _cursor < list_size - 1)
    {
        _cursor++;
        refresh_display();
    }

    // A to buy
    if(bn::keypad::a_pressed() && list_size > 0)
    {
        switch(_tab)
        {
        case shop_tab::CARDS:
        {
            if(_cursor < _cards.size() && !_cards[_cursor].sold)
            {
                shop_item& item = _cards[_cursor];
                if(_state.player.gold >= item.price && !_state.player.deck.full())
                {
                    _state.player.gold -= item.price;
                    _state.player.add_card(item.id);
                    item.sold = true;
                    refresh_display();
                }
            }
            break;
        }
        case shop_tab::RELICS:
        {
            if(_cursor < _relics.size() && !_relics[_cursor].sold)
            {
                shop_item& item = _relics[_cursor];
                if(_state.player.gold >= item.price && !_state.player.relics.full())
                {
                    _state.player.gold -= item.price;
                    _state.player.acquire_relic(item.id);
                    item.sold = true;
                    refresh_display();
                }
            }
            break;
        }
        case shop_tab::POTIONS:
        {
            if(_cursor < _potions.size() && !_potions[_cursor].sold)
            {
                shop_item& item = _potions[_cursor];
                // Find an empty potion slot
                int slot = -1;
                for(int i = 0; i < MAX_POTIONS; ++i)
                {
                    if(_state.player.potions[i] == NO_POTION)
                    { slot = i; break; }
                }
                if(_state.player.gold >= item.price && slot >= 0)
                {
                    _state.player.gold -= item.price;
                    _state.player.potions[slot] = item.id;
                    item.sold = true;
                    refresh_display();
                }
            }
            break;
        }
        case shop_tab::SERVICES:
        {
            if(!_remove_used && _state.player.gold >= _remove_price &&
               _state.player.deck.size() > 1)
            {
                // Enter card removal mode — for now, remove a random Strike/Defend
                // (In a full game this would be a selection screen)
                int remove_idx = -1;
                // Prefer removing Strikes (id 0) or Defends (id 1)
                for(int i = 0; i < _state.player.deck.size(); ++i)
                {
                    int cid = _state.player.deck[i];
                    if(cid == 0 || cid == 1)
                    { remove_idx = i; break; }
                }
                // If no basic cards, remove the first card
                if(remove_idx < 0) remove_idx = 0;

                _state.player.gold -= _remove_price;
                _state.player.remove_card(remove_idx);
                _remove_used = true;
                refresh_display();
            }
            break;
        }
        }
    }

    // B to leave
    if(bn::keypad::b_pressed())
    {
        return scene_type::MAP;
    }

    return scene_type::SHOP;
}

void shop_scene::refresh_display()
{
    _text_sprites.clear();

    _text_gen.set_center_alignment();

    // Header
    {
        bn::string<32> header;
        bn::ostringstream hs(header);
        hs << "~ Shop ~  Gold: " << _state.player.gold;
        _text_gen.generate(0, -72, header, _text_sprites);
    }

    // Tab bar
    {
        bn::string<40> tabs;
        bn::ostringstream ts(tabs);
        ts << (_tab == shop_tab::CARDS    ? "[Cards]" : " Cards ");
        ts << (_tab == shop_tab::RELICS   ? "[Relics]" : " Relics ");
        ts << (_tab == shop_tab::POTIONS  ? "[Pots]" : " Pots ");
        ts << (_tab == shop_tab::SERVICES ? "[Svc]" : " Svc ");
        _text_gen.generate(0, -56, tabs, _text_sprites);
    }

    switch(_tab)
    {
    case shop_tab::CARDS:    refresh_cards(); break;
    case shop_tab::RELICS:   refresh_relics(); break;
    case shop_tab::POTIONS:  refresh_potions(); break;
    case shop_tab::SERVICES: refresh_services(); break;
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 72, "L/R:tab  A:buy  B:leave", _text_sprites);
}

void shop_scene::refresh_cards()
{
    _text_gen.set_left_alignment();
    int y = -36;

    for(int i = 0; i < _cards.size(); ++i)
    {
        const shop_item& item = _cards[i];
        const card_def& card = get_card(item.id);

        bn::string<40> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        if(item.sold)
        {
            ls << "--- SOLD ---";
        }
        else
        {
            ls << card.name;

            // Rarity indicator
            switch(card.rarity)
            {
            case card_rarity::UNCOMMON: ls << "*"; break;
            case card_rarity::RARE:     ls << "**"; break;
            default: break;
            }

            ls << " " << item.price << "g";

            // Can't afford indicator
            if(_state.player.gold < item.price)
                ls << " $";
        }

        _text_gen.generate(-112, y, line, _text_sprites);
        y += 18;
    }

    // Show selected card description
    if(_cursor < _cards.size() && !_cards[_cursor].sold)
    {
        const card_def& card = get_card(_cards[_cursor].id);
        _text_gen.set_center_alignment();
        _text_gen.generate(0, 54, card.description, _text_sprites);
    }
}

void shop_scene::refresh_relics()
{
    _text_gen.set_left_alignment();
    int y = -36;

    for(int i = 0; i < _relics.size(); ++i)
    {
        const shop_item& item = _relics[i];
        const relic_def& relic = get_relic(item.id);

        bn::string<40> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        if(item.sold)
        {
            ls << "--- SOLD ---";
        }
        else
        {
            ls << relic.name << " " << item.price << "g";
            if(_state.player.gold < item.price) ls << " $";
        }

        _text_gen.generate(-112, y, line, _text_sprites);
        y += 18;
    }

    // Show selected relic description
    if(_cursor < _relics.size() && !_relics[_cursor].sold)
    {
        const relic_def& relic = get_relic(_relics[_cursor].id);
        _text_gen.set_center_alignment();
        _text_gen.generate(0, 54, relic.description, _text_sprites);
    }
}

void shop_scene::refresh_potions()
{
    _text_gen.set_left_alignment();
    int y = -36;

    for(int i = 0; i < _potions.size(); ++i)
    {
        const shop_item& item = _potions[i];
        const potion_def& pot = get_potion(item.id);

        bn::string<40> line;
        bn::ostringstream ls(line);

        if(i == _cursor) ls << "> ";
        else ls << "  ";

        if(item.sold)
        {
            ls << "--- SOLD ---";
        }
        else
        {
            ls << pot.name << " " << item.price << "g";
            if(_state.player.gold < item.price) ls << " $";
        }

        _text_gen.generate(-112, y, line, _text_sprites);
        y += 18;
    }

    // Check if potion slots are full
    bool slots_full = true;
    for(int i = 0; i < MAX_POTIONS; ++i)
        if(_state.player.potions[i] == NO_POTION) slots_full = false;

    if(slots_full)
    {
        _text_gen.set_center_alignment();
        _text_gen.generate(0, 20, "(Potion slots full!)", _text_sprites);
    }

    // Show selected potion description
    if(_cursor < _potions.size() && !_potions[_cursor].sold)
    {
        const potion_def& pot = get_potion(_potions[_cursor].id);
        _text_gen.set_center_alignment();
        _text_gen.generate(0, 54, pot.description, _text_sprites);
    }
}

void shop_scene::refresh_services()
{
    _text_gen.set_left_alignment();

    bn::string<40> line;
    bn::ostringstream ls(line);

    if(_cursor == 0) ls << "> ";
    else ls << "  ";

    if(_remove_used)
    {
        ls << "Card Removal - DONE";
    }
    else
    {
        ls << "Remove a card  " << _remove_price << "g";
        if(_state.player.gold < _remove_price) ls << " $";
    }

    _text_gen.generate(-112, -36, line, _text_sprites);

    // Show deck info
    _text_gen.set_center_alignment();
    {
        bn::string<24> deck_info;
        bn::ostringstream ds(deck_info);
        ds << "Deck: " << _state.player.deck.size() << " cards";
        _text_gen.generate(0, 0, deck_info, _text_sprites);
    }

    if(!_remove_used)
    {
        _text_gen.generate(0, 20, "(Removes a basic card)", _text_sprites);
    }
}

} // namespace gs
