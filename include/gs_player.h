#ifndef GS_PLAYER_H
#define GS_PLAYER_H

#include "bn_vector.h"
#include "bn_array.h"
#include "gs_card.h"
#include "gs_rng.h"
#include "gs_relic.h"
#include "gs_potion.h"

namespace gs
{

// Maximum cards in any pile
constexpr int MAX_DECK_SIZE = 64;  // decks can grow large with card rewards
constexpr int MAX_HAND_SIZE = 10;  // StS max hand size is 10
constexpr int STARTING_HAND_SIZE = 5;
constexpr int BASE_ENERGY = 3;

// Status effects / buffs / debuffs
struct status_effects
{
    int strength = 0;       // bonus damage on attacks
    int dexterity = 0;      // bonus block on skills
    int vulnerable = 0;     // turns remaining (take 50% more damage)
    int weak = 0;           // turns remaining (deal 25% less damage)
    int block = 0;          // current block (damage shield)
    int flame_barrier = 0;  // damage dealt to attackers

    void tick_turn_end()
    {
        if(vulnerable > 0) --vulnerable;
        if(weak > 0) --weak;
        flame_barrier = 0;  // flame barrier lasts one turn
    }

    void clear_block()
    {
        block = 0;
    }
};

// Character class
enum class character_class
{
    IRONCLAD,
    SILENT,
    DEFECT
};

// Orb types for Defect
enum class orb_type
{
    NONE,
    LIGHTNING,
    FROST,
    DARK,
    PLASMA
};

constexpr int BASE_ORB_SLOTS = 3;
constexpr int MAX_ORB_SLOTS = 6;

struct orb_state
{
    orb_type type = orb_type::NONE;
    int dark_damage = 0;  // accumulated damage for Dark orbs

    void clear() { type = orb_type::NONE; dark_damage = 0; }
};

// Player state persists across combats
struct player_state
{
    int hp = 80;
    int max_hp = 80;
    int gold = 99;
    int floor = 0;
    character_class character = character_class::IRONCLAD;
    int poison_per_turn = 0;  // from Noxious Fumes

    // Relics
    bn::vector<int, MAX_RELICS> relics;

    // Potions (3 slots, -1 = empty)
    bn::array<int, MAX_POTIONS> potions;

    // Relic counters (for "every N" relics)
    int attacks_played = 0;     // for Pen Nib, Kunai, Shuriken
    int cards_played = 0;       // for Ornamental Fan

    // Permanent stat bonuses (from relics like Girya)
    int base_strength = 0;

    // The master deck (persists between combats)
    bn::vector<int, MAX_DECK_SIZE> deck;
    bn::vector<bool, MAX_DECK_SIZE> deck_upgraded;  // parallel: true if card at same index is upgraded

    // Defect: total lightning orbs channeled this combat (for Thunder Strike)
    int lightning_channeled = 0;

    bool has_relic(int relic_id) const
    {
        for(int r : relics)
        {
            if(r == relic_id) return true;
        }
        return false;
    }

    // Acquire a relic and apply ON_PICKUP effects
    void acquire_relic(int relic_id)
    {
        if(relics.full() || has_relic(relic_id)) return;
        relics.push_back(relic_id);

        // Handle ON_PICKUP effects
        switch(relic_id)
        {
        case 48: // Mango: +14 Max HP
            max_hp += 14; hp += 14; break;
        case 49: // Pear: +10 Max HP
            max_hp += 10; hp += 10; break;
        case 50: // Strawberry: +7 Max HP
            max_hp += 7; hp += 7; break;
        case 71: // Lee's Waffle: +7 Max HP, heal to full
            max_hp += 7; hp = max_hp; break;
        case 72: // Tiny House: +1 of everything
            max_hp += 5; hp = (hp + 5 > max_hp) ? max_hp : hp + 5;
            gold += 50;
            break;
        case 19: // Whetstone: upgrade 2 random Attacks
        {
            int upgraded_count = 0;
            for(int i = 0; i < deck.size() && upgraded_count < 2; ++i)
            {
                if(i < deck_upgraded.size() && !deck_upgraded[i])
                {
                    const auto& c = get_card(deck[i]);
                    if(c.type == card_type::ATTACK)
                    {
                        deck_upgraded[i] = true;
                        upgraded_count++;
                    }
                }
            }
            break;
        }
        case 73: // War Paint: upgrade 2 random Skills
        {
            int upgraded_count = 0;
            for(int i = 0; i < deck.size() && upgraded_count < 2; ++i)
            {
                if(i < deck_upgraded.size() && !deck_upgraded[i])
                {
                    const auto& c = get_card(deck[i]);
                    if(c.type == card_type::SKILL)
                    {
                        deck_upgraded[i] = true;
                        upgraded_count++;
                    }
                }
            }
            break;
        }
        default: break;
        }
    }

    // Add a card to the master deck
    void add_card(int card_id, bool upgraded = false)
    {
        if(!deck.full())
        {
            deck.push_back(card_id);
            deck_upgraded.push_back(upgraded);
        }
    }

    // Remove a card from the master deck by index
    void remove_card(int index)
    {
        if(index >= 0 && index < deck.size())
        {
            deck.erase(deck.begin() + index);
            deck_upgraded.erase(deck_upgraded.begin() + index);
        }
    }

    // Initialize with starter deck based on character
    void init_starter_deck()
    {
        deck.clear();
        deck_upgraded.clear();
        relics.clear();
        potions.fill(NO_POTION);
        attacks_played = 0;
        cards_played = 0;
        poison_per_turn = 0;
        lightning_channeled = 0;

        if(character == character_class::IRONCLAD)
        {
            hp = 80;
            max_hp = 80;
            for(int i = 0; i < 5; ++i) add_card(0);  // Strike
            for(int i = 0; i < 4; ++i) add_card(1);  // Defend
            add_card(2);  // Bash
            relics.push_back(0); // Burning Blood
        }
        else if(character == character_class::SILENT)
        {
            hp = 70;
            max_hp = 70;
            for(int i = 0; i < 5; ++i) add_card(0);  // Strike
            for(int i = 0; i < 5; ++i) add_card(1);  // Defend
            add_card(45); // Neutralize
            add_card(46); // Survivor
            relics.push_back(1); // Ring of the Snake
        }
        else // DEFECT
        {
            hp = 75;
            max_hp = 75;
            for(int i = 0; i < 4; ++i) add_card(0);  // Strike
            for(int i = 0; i < 4; ++i) add_card(1);  // Defend
            add_card(88); // Zap
            add_card(89); // Dualcast
            relics.push_back(2); // Cracked Core
        }
    }
};

// Combat-specific deck management
// Tracks both card IDs and their upgrade status through all piles.
class combat_deck
{
public:
    void init(const bn::vector<int, MAX_DECK_SIZE>& master_deck,
              const bn::vector<bool, MAX_DECK_SIZE>& master_upgraded,
              rng& random)
    {
        _draw_pile.clear();
        _draw_upg.clear();
        _hand.clear();
        _hand_upg.clear();
        _discard_pile.clear();
        _discard_upg.clear();
        _exhaust_pile.clear();
        _exhaust_upg.clear();

        // Copy master deck into draw pile
        for(int i = 0; i < master_deck.size(); ++i)
        {
            _draw_pile.push_back(master_deck[i]);
            _draw_upg.push_back(i < master_upgraded.size() ? master_upgraded[i] : false);
        }

        // Shuffle draw pile
        shuffle_draw_pile(random);
    }

    void draw_cards(int count, rng& random)
    {
        for(int i = 0; i < count; ++i)
        {
            if(_hand.full()) break;

            // If draw pile empty, shuffle discard into draw
            if(_draw_pile.empty())
            {
                if(_discard_pile.empty()) break; // no cards left at all
                reshuffle_discard(random);
            }

            // Hand full — stop drawing
            if(_hand.full()) break;

            // Draw from top of draw pile
            int card_id = _draw_pile.back();
            bool upg = _draw_upg.back();
            _draw_pile.pop_back();
            _draw_upg.pop_back();
            _hand.push_back(card_id);
            _hand_upg.push_back(upg);
        }
    }

    void discard_hand()
    {
        for(int i = 0; i < _hand.size(); ++i)
        {
            _discard_pile.push_back(_hand[i]);
            _discard_upg.push_back(_hand_upg[i]);
        }
        _hand.clear();
        _hand_upg.clear();
    }

    void discard_from_hand(int hand_index)
    {
        if(hand_index >= 0 && hand_index < _hand.size())
        {
            _discard_pile.push_back(_hand[hand_index]);
            _discard_upg.push_back(_hand_upg[hand_index]);
            _hand.erase(_hand.begin() + hand_index);
            _hand_upg.erase(_hand_upg.begin() + hand_index);
        }
    }

    void exhaust_from_hand(int hand_index)
    {
        if(hand_index >= 0 && hand_index < _hand.size())
        {
            _exhaust_pile.push_back(_hand[hand_index]);
            _exhaust_upg.push_back(_hand_upg[hand_index]);
            _hand.erase(_hand.begin() + hand_index);
            _hand_upg.erase(_hand_upg.begin() + hand_index);
        }
    }

    void add_to_discard(int card_id, bool upgraded = false)
    {
        if(!_discard_pile.full())
        {
            _discard_pile.push_back(card_id);
            _discard_upg.push_back(upgraded);
        }
    }

    void add_to_draw(int card_id, bool upgraded = false)
    {
        if(!_draw_pile.full())
        {
            _draw_pile.push_back(card_id);
            _draw_upg.push_back(upgraded);
        }
    }

    const bn::vector<int, MAX_HAND_SIZE>& hand() const { return _hand; }
    const bn::vector<bool, MAX_HAND_SIZE>& hand_upgraded() const { return _hand_upg; }
    const bn::vector<int, MAX_DECK_SIZE>& draw_pile() const { return _draw_pile; }
    const bn::vector<bool, MAX_DECK_SIZE>& draw_pile_upgraded() const { return _draw_upg; }
    const bn::vector<int, MAX_DECK_SIZE>& discard_pile() const { return _discard_pile; }
    const bn::vector<bool, MAX_DECK_SIZE>& discard_pile_upgraded() const { return _discard_upg; }
    int draw_pile_size() const { return _draw_pile.size(); }
    int discard_pile_size() const { return _discard_pile.size(); }

    bool is_hand_upgraded(int hand_index) const
    {
        if(hand_index >= 0 && hand_index < _hand_upg.size())
            return _hand_upg[hand_index];
        return false;
    }

private:
    bn::vector<int, MAX_DECK_SIZE> _draw_pile;
    bn::vector<bool, MAX_DECK_SIZE> _draw_upg;
    bn::vector<int, MAX_HAND_SIZE> _hand;
    bn::vector<bool, MAX_HAND_SIZE> _hand_upg;
    bn::vector<int, MAX_DECK_SIZE> _discard_pile;
    bn::vector<bool, MAX_DECK_SIZE> _discard_upg;
    bn::vector<int, MAX_DECK_SIZE> _exhaust_pile;
    bn::vector<bool, MAX_DECK_SIZE> _exhaust_upg;

    void shuffle_draw_pile(rng& random)
    {
        // Fisher-Yates shuffle — swap both card ID and upgrade flag together
        for(int i = _draw_pile.size() - 1; i > 0; --i)
        {
            int j = random.next_int(i + 1);
            int tmp = _draw_pile[i];
            _draw_pile[i] = _draw_pile[j];
            _draw_pile[j] = tmp;
            bool utmp = _draw_upg[i];
            _draw_upg[i] = _draw_upg[j];
            _draw_upg[j] = utmp;
        }
    }

    void reshuffle_discard(rng& random)
    {
        for(int i = 0; i < _discard_pile.size(); ++i)
        {
            _draw_pile.push_back(_discard_pile[i]);
            _draw_upg.push_back(_discard_upg[i]);
        }
        _discard_pile.clear();
        _discard_upg.clear();
        shuffle_draw_pile(random);
    }
};

} // namespace gs

#endif // GS_PLAYER_H
