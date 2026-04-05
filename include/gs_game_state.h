#ifndef GS_GAME_STATE_H
#define GS_GAME_STATE_H

#include "gs_player.h"
#include "gs_map.h"
#include "gs_rng.h"

namespace gs
{

// Global game state that persists across scenes
struct game_state
{
    player_state player;
    game_map map;
    rng random;

    int current_act = 1;    // 1, 2, or 3
    int ascension = 0;     // 0-20, difficulty modifier
    int combats_won = 0;   // total combats won this run (for Neow's Lament)

    // Highest ascension beaten per character (persists across runs)
    int max_ascension[3] = {0, 0, 0}; // Ironclad, Silent, Defect

    // Reward state
    int reward_gold = 0;
    bn::vector<int, 3> reward_card_choices;
    int reward_potion = -1;  // -1 = no potion reward

    // Boss reward: 3 rare relics to choose from
    int boss_relic_choices[3] = {-1, -1, -1};

    void new_game(character_class character = character_class::IRONCLAD, int asc = 0, unsigned int seed = 42)
    {
        random.seed(seed);
        player = player_state();
        player.character = character;
        player.init_starter_deck();
        ascension = asc;
        current_act = 1;
        map.generate(random, current_act, ascension);

        reward_gold = 0;
        reward_card_choices.clear();
        boss_relic_choices[0] = -1;
        boss_relic_choices[1] = -1;
        boss_relic_choices[2] = -1;

        // Apply ascension modifiers to starting state
        apply_ascension_start();
    }

    // Apply ascension modifiers at game start
    void apply_ascension_start()
    {
        // A6: Start with less gold
        if(ascension >= 6)
            player.gold -= 10; // 99 → 89

        // A10: Start with a curse card in deck (Ascender's Bane)
        // We'll use card ID 0 as a placeholder — ideally a curse card
        // For now, lose 4 max HP instead (simpler)
        if(ascension >= 10)
        {
            player.max_hp -= 4;
            player.hp -= 4;
        }

        // A14: Start with even less HP
        if(ascension >= 14)
        {
            player.max_hp -= 5;
            player.hp -= 5;
        }

        // A15: Lose gold on rest heal
        // (applied in rest scene)

        if(player.hp < 1) player.hp = 1;
        if(player.gold < 0) player.gold = 0;
    }

    // Get enemy HP multiplier for current ascension (percentage, 100 = normal)
    int ascension_enemy_hp_pct() const
    {
        if(ascension >= 7) return 125;  // A7: +25% enemy HP
        return 100;
    }

    // Get elite enemy HP multiplier
    int ascension_elite_hp_pct() const
    {
        if(ascension >= 8) return 140;  // A8: +40% elite HP
        if(ascension >= 7) return 125;
        return 100;
    }

    // Get boss HP multiplier
    int ascension_boss_hp_pct() const
    {
        if(ascension >= 9) return 150;  // A9: +50% boss HP
        if(ascension >= 7) return 125;
        return 100;
    }

    // Does player lose gold when healing at rest? (A15)
    bool ascension_rest_costs_gold() const { return ascension >= 15; }

    // Reduced healing at rest sites (A5: heal 25% instead of 30%)
    int ascension_rest_heal_pct() const
    {
        if(ascension >= 18) return 15;  // A18: only 15%
        if(ascension >= 5) return 25;   // A5: 25% instead of 30%
        return 30;
    }

    // Less gold from combat (A11)
    int ascension_gold_penalty() const
    {
        if(ascension >= 11) return 5;
        return 0;
    }

    // Elites are harder (A3: more elites on map)
    bool ascension_more_elites() const { return ascension >= 3; }

    // Unfavorable events (A13: worse event outcomes)
    bool ascension_worse_events() const { return ascension >= 13; }

    // Enemies hit harder (A2: +damage)
    int ascension_enemy_dmg_bonus() const
    {
        if(ascension >= 17) return 3;
        if(ascension >= 2) return 1;
        return 0;
    }

    // Boss has extra abilities (A19-20)
    bool ascension_boss_enhanced() const { return ascension >= 19; }

    // Advance to the next act after beating a boss
    // Returns true if there is a next act, false if game is won
    bool advance_act()
    {
        if(current_act >= 3)
            return false; // game won after act 3 boss

        current_act++;
        map.generate(random, current_act, ascension);
        player.floor = 0;
        return true;
    }

    // Generate boss relic choices (3 rare relics the player doesn't own)
    void generate_boss_relics()
    {
        // Boss relics only — the powerful ones with downsides
        int boss_ids[16];
        int boss_count = get_relics_by_rarity(relic_rarity::BOSS, boss_ids, 16);

        int found = 0;
        int attempts = 0;
        while(found < 3 && attempts < 50)
        {
            int id = boss_ids[random.next_int(boss_count)];
            bool duplicate = false;
            if(player.has_relic(id)) duplicate = true;
            for(int i = 0; i < found; ++i)
                if(boss_relic_choices[i] == id) duplicate = true;
            if(!duplicate)
            {
                boss_relic_choices[found] = id;
                found++;
            }
            attempts++;
        }
        // Fill remaining if we couldn't find enough
        for(int i = found; i < 3; ++i)
            boss_relic_choices[i] = -1;
    }

    // Generate card reward choices after combat
    // is_elite: true if this was an elite fight (higher potion chance)
    void generate_rewards(bool is_elite = false)
    {
        // Gold scales with act, reduced by ascension
        int base_gold = 10 + (current_act - 1) * 5;
        reward_gold = random.next_range(base_gold, base_gold + 15) - ascension_gold_penalty();
        if(reward_gold < 5) reward_gold = 5;

        // Elites give bonus gold
        if(is_elite)
            reward_gold += 15 + random.next_int(10);

        // Ectoplasm: can't gain gold
        if(player.has_relic(57))  // Ectoplasm
            reward_gold = 0;

        reward_card_choices.clear();

        // Offer 3 random cards (weighted by rarity)
        // Busted Crown: only 1 card choice instead of 3
        int card_count = player.has_relic(66) ? 1 : 3;
        for(int i = 0; i < card_count; ++i)
        {
            int card_id = roll_reward_card();
            reward_card_choices.push_back(card_id);
        }

        // --- POTION REWARD ---
        // Roll for a potion drop. In Slay the Spire:
        //   - 40% base chance after normal combat
        //   - 65% after elites
        //   - Only if player has an empty potion slot
        reward_potion = -1;  // default: no potion

        // Check if player has room for a potion
        bool has_slot = false;
        for(int i = 0; i < MAX_POTIONS; ++i)
        {
            if(player.potions[i] == NO_POTION)
            {
                has_slot = true;
                break;
            }
        }

        // Sozu: can't gain potions
        if(has_slot && !player.has_relic(61))  // Sozu
        {
            int potion_chance = is_elite ? 65 : 40;
            int roll = random.next_int(100);
            if(roll < potion_chance)
            {
                // Pick a random potion from the full pool
                reward_potion = random.next_int(POTION_COUNT);
            }
        }
    }

private:
    int roll_reward_card()
    {
        int rarity_roll = random.next_int(100);
        card_rarity target_rarity;

        if(rarity_roll < 60)
            target_rarity = card_rarity::COMMON;
        else if(rarity_roll < 90)
            target_rarity = card_rarity::UNCOMMON;
        else
            target_rarity = card_rarity::RARE;

        // Determine which class cards to offer
        card_class target_class = card_class::IRONCLAD;
        if(player.character == character_class::SILENT)
            target_class = card_class::SILENT;
        else if(player.character == character_class::DEFECT)
            target_class = card_class::DEFECT;

        // Collect matching cards (skip basics and specials like Shiv)
        bn::vector<int, CARD_COUNT> candidates;
        for(int i = 0; i < CARD_COUNT; ++i)
        {
            const card_def& c = card_database[i];
            if(c.card_char != target_class) continue;
            if(c.rarity == card_rarity::BASIC) continue;
            if(c.rarity == card_rarity::SPECIAL) continue;
            if(c.rarity == target_rarity)
            {
                candidates.push_back(i);
            }
        }

        if(candidates.empty())
        {
            // Fallback: any non-basic card of this class
            for(int i = 0; i < CARD_COUNT; ++i)
            {
                const card_def& c = card_database[i];
                if(c.card_char == target_class &&
                   c.rarity != card_rarity::BASIC &&
                   c.rarity != card_rarity::SPECIAL)
                {
                    candidates.push_back(i);
                }
            }
        }

        if(candidates.empty()) return 0; // ultimate fallback

        return candidates[random.next_int(candidates.size())];
    }
};

} // namespace gs

#endif // GS_GAME_STATE_H
