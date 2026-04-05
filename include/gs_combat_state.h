#ifndef GS_COMBAT_STATE_H
#define GS_COMBAT_STATE_H

#include "gs_player.h"
#include "gs_enemy.h"
#include "gs_combat_effects.h"
#include "gs_card_upgrades.h"
#include "bn_array.h"

namespace gs
{

constexpr int MAX_ENEMIES = 3;

enum class combat_phase
{
    PLAYER_START,
    PLAYER_INPUT,
    TARGET_SELECT,  // player picks which enemy to target
    CARD_ANIMATING,
    PLAYER_END,
    ENEMY_TURN,
    ENEMY_ANIMATING,
    COMBAT_WON,
    COMBAT_LOST,
    USE_POTION,
    PICK_CARD,      // player must pick a card from hand to discard/exhaust
};

// What to do with the picked card
enum class pick_action
{
    DISCARD,
    EXHAUST,
};

struct combat_state
{
    player_state* player = nullptr;
    rng* random = nullptr;

    combat_deck deck;
    status_effects player_status;

    // Multi-enemy support
    bn::array<enemy_state, MAX_ENEMIES> enemies;
    int num_enemies = 1;
    int target_enemy = 0;

    int energy = 0;
    int max_energy = BASE_ENERGY;
    int selected_card_index = 0;
    combat_phase phase = combat_phase::PLAYER_START;
    int anim_timer = 0;
    int damage_flash = 0;
    bool first_turn = true;

    // Potion selection
    int selected_potion = 0;

    // Relic counters (per combat)
    int combat_attacks_played = 0;
    int combat_cards_played = 0;

    // Active power effects for this combat
    combat_effects effects;

    // Relic tracking
    int turn_count = 0;            // turns elapsed this combat
    int skills_played = 0;         // for Letter Opener
    int plated_armor = 0;          // from Thread and Needle
    bool pen_nib_active = false;   // next attack deals double
    bool took_damage_this_combat = false; // for Centennial Puzzle

    // Card pick state (for discard/exhaust choices)
    pick_action pending_pick_action = pick_action::DISCARD;
    int pick_cursor = 0;        // which hand card is highlighted for picking
    int pick_source_card = -1;  // the card ID that triggered the pick (for context)

    // Defect: Orb system
    bn::array<orb_state, MAX_ORB_SLOTS> orbs;
    int orb_slots = BASE_ORB_SLOTS;
    int orb_count = 0;
    int focus = 0;
    int loop_bonus = 0;
    bool lightning_hits_all = false;

    // ============================================================
    // Orb methods (channel, evoke, passive, reset)
    // ============================================================
#include "gs_orbs.h"

    // ============================================================
    // Init methods
    // ============================================================

    void init(player_state& p, rng& r, enemy_type enemy_type)
    {
        player = &p;
        random = &r;
        deck.init(p.deck, p.deck_upgraded, r);
        player_status = status_effects();
        num_enemies = 1;
        target_enemy = 0;
        enemies[0].init(enemy_type, r);
        enemies[1] = enemy_state();
        enemies[2] = enemy_state();
        energy = 0;
        max_energy = BASE_ENERGY;
        selected_card_index = 0;
        phase = combat_phase::PLAYER_START;
        anim_timer = 0;
        damage_flash = 0;
        first_turn = true;
        selected_potion = 0;
        combat_attacks_played = 0;
        combat_cards_played = 0;
        turn_count = 0;
        skills_played = 0;
        plated_armor = 0;
        pen_nib_active = false;
        took_damage_this_combat = false;
        effects.clear();
        reset_orbs();

        // Apply permanent stat bonuses
        player_status.strength += p.base_strength;
    }

    void init_multi(player_state& p, rng& r, const enemy_type* types, int count)
    {
        player = &p;
        random = &r;
        deck.init(p.deck, p.deck_upgraded, r);
        player_status = status_effects();
        num_enemies = count > MAX_ENEMIES ? MAX_ENEMIES : count;
        target_enemy = 0;
        for(int i = 0; i < MAX_ENEMIES; ++i)
        {
            if(i < num_enemies)
            {
                enemies[i].init(types[i], r);
                // Sentry phase offset: alternate bolt/beam between sentries
                if(types[i] == enemy_type::SENTRY)
                    enemies[i].phase = i; // 0,1,2 → alternating patterns
            }
            else
            {
                enemies[i] = enemy_state();
                enemies[i].alive = false;
            }
        }
        energy = 0;
        max_energy = BASE_ENERGY;
        selected_card_index = 0;
        phase = combat_phase::PLAYER_START;
        anim_timer = 0;
        damage_flash = 0;
        first_turn = true;
        selected_potion = 0;
        combat_attacks_played = 0;
        combat_cards_played = 0;
        turn_count = 0;
        skills_played = 0;
        plated_armor = 0;
        pen_nib_active = false;
        took_damage_this_combat = false;
        effects.clear();
        reset_orbs();

        // Apply permanent stat bonuses
        player_status.strength += p.base_strength;
    }

    // Ascension modifiers
    int ascension = 0;
    int asc_enemy_dmg_bonus = 0;

    void apply_ascension(int asc, bool is_elite, bool is_boss)
    {
        ascension = asc;
        asc_enemy_dmg_bonus = 0;
        if(asc >= 17) asc_enemy_dmg_bonus = 3;
        else if(asc >= 2) asc_enemy_dmg_bonus = 1;

        // Scale enemy HP
        int hp_pct = 100;
        if(is_boss)
        {
            if(asc >= 9) hp_pct = 150;
            else if(asc >= 7) hp_pct = 125;
        }
        else if(is_elite)
        {
            if(asc >= 8) hp_pct = 140;
            else if(asc >= 7) hp_pct = 125;
        }
        else
        {
            if(asc >= 7) hp_pct = 125;
        }

        if(hp_pct != 100)
        {
            for(int i = 0; i < num_enemies; ++i)
            {
                if(enemies[i].alive)
                {
                    enemies[i].max_hp = enemies[i].max_hp * hp_pct / 100;
                    enemies[i].hp = enemies[i].max_hp;
                }
            }
        }
    }

    // ============================================================
    // Targeting helpers
    // ============================================================

    int alive_enemy_count() const
    {
        int count = 0;
        for(int i = 0; i < num_enemies; ++i)
            if(enemies[i].alive) ++count;
        return count;
    }

    void next_target()
    {
        for(int i = 1; i <= num_enemies; ++i)
        {
            int idx = (target_enemy + i) % num_enemies;
            if(enemies[idx].alive) { target_enemy = idx; return; }
        }
    }

    void validate_target()
    {
        if(target_enemy < num_enemies && enemies[target_enemy].alive) return;
        next_target();
    }

    // ============================================================
    // Relic application
    // ============================================================

    void apply_relics(relic_trigger trigger)
    {
        for(int relic_id : player->relics)
        {
            const relic_def& relic = get_relic(relic_id);
            if(relic.trigger != trigger) continue;

            switch(relic.id)
            {
            // === STARTER ===
            case 0: // Burning Blood — heal 6 HP after combat
                player->hp += relic.value;
                if(player->hp > player->max_hp) player->hp = player->max_hp;
                break;
            case 1: break; // Ring of Snake — handled in start_player_turn
            case 2: // Cracked Core — channel Lightning at combat start
                channel_orb(orb_type::LIGHTNING);
                break;

            // === COMMON ===
            case 3: // Vajra — +1 Strength
                player_status.strength += relic.value; break;
            case 4: // Oddly Smooth Stone — +1 Dexterity
                player_status.dexterity += relic.value; break;
            case 5: // Bag of Marbles — enemies start Vulnerable
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive) enemies[i].vulnerable += relic.value;
                break;
            case 6: // Anchor — 10 Block at combat start
                player_status.block += relic.value; break;
            case 7: break; // Lantern — handled in start_player_turn
            case 8: // Blood Vial — heal 2 at combat start
                player->hp += relic.value;
                if(player->hp > player->max_hp) player->hp = player->max_hp;
                break;
            case 9: break;  // Orichalcum — handled in end_player_turn (PASSIVE)
            case 10: break; // Bag of Prep — handled in start_player_turn
            case 11: // Happy Flower — every 3 turns, +1 Energy
                if(turn_count % relic.value == 0 && turn_count > 0) energy += 1;
                break;
            case 12: break; // Centennial Puzzle — handled in damage section (PASSIVE)
            case 13: break; // Bronze Scales — handled in damage section (PASSIVE)
            case 14: break; // Juzu Bracelet — PASSIVE, handled in map/event
            case 15: break; // Maw Bank — PASSIVE, handled in map
            case 16: break; // Toy Ornithopter — PASSIVE, handled in potion use

            case 17: break; // Boot — PASSIVE, handled in damage calc
            case 18: break; // Meal Ticket — PASSIVE, handled in shop scene
            case 19: break; // Whetstone — ON_PICKUP, handled on acquire

            // === UNCOMMON ===
            case 20: // Pen Nib — every 10 attacks, next attack doubles
                if(player->attacks_played % relic.value == 0 && player->attacks_played > 0)
                    pen_nib_active = true;
                break;
            case 21: // Meat on Bone — heal 12 if below 50%
                if(player->hp <= player->max_hp / 2)
                {
                    player->hp += relic.value;
                    if(player->hp > player->max_hp) player->hp = player->max_hp;
                }
                break;
            case 22: // Ornamental Fan — every 3 cards, gain 4 Block
                if(combat_cards_played % 3 == 0 && combat_cards_played > 0)
                    player_status.block += relic.value;
                break;
            case 23: // Kunai — every 3 attacks, +1 Dex
                if(combat_attacks_played % 3 == 0 && combat_attacks_played > 0)
                    player_status.dexterity += relic.value;
                break;
            case 24: // Shuriken — every 3 attacks, +1 Str
                if(combat_attacks_played % 3 == 0 && combat_attacks_played > 0)
                    player_status.strength += relic.value;
                break;
            case 25: // Tough Bandages — on discard, gain 3 Block
                player_status.block += relic.value; break;
            case 26: // Letter Opener — every 3 skills, deal 5 to ALL
                if(skills_played % 3 == 0 && skills_played > 0)
                    for(int i = 0; i < num_enemies; ++i)
                        if(enemies[i].alive) enemies[i].take_damage(relic.value, false);
                break;
            case 27: // Horn Cleat — gain 14 Block on turn 2 only
                if(turn_count == 2) player_status.block += relic.value;
                break;
            case 28: // Nunchaku — every 10 attacks, +1 Energy
                if(player->attacks_played % relic.value == 0 && player->attacks_played > 0)
                    energy += 1;
                break;
            case 29: break; // Snecko Skull — handled in execute (PASSIVE)
            case 30: // Thread and Needle — plated armor at combat start
                plated_armor = relic.value; break;
            case 31: // Gremlin Horn — on kill: +1 Energy, draw 1
                energy += 1;
                deck.draw_cards(1, *random);
                break;
            case 32: // Mercury Hourglass — deal 3 dmg to ALL at turn start
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive) enemies[i].take_damage(relic.value, false);
                break;
            case 33: break; // Mummified Hand — handled in play_selected_card
            case 34: break; // Singing Bowl — handled in reward scene
            case 35: // Eternal Feather — heal 3 per 5 cards in deck
            {
                int heal = (player->deck.size() / 5) * relic.value;
                player->hp += heal;
                if(player->hp > player->max_hp) player->hp = player->max_hp;
                break;
            }
            case 36: break; // Pantograph — PASSIVE, handled in boss combat start
            case 37: break; // Gambling Chip — PASSIVE, handled in start of combat
            case 38: break; // Sundial — PASSIVE, handled on shuffle
            case 39: break; // Pocketwatch — PASSIVE, handled in end_player_turn

            // === RARE ===
            case 40: // Dead Branch — on exhaust, add random card
            {
                int start = 0, count = IRONCLAD_CARD_COUNT;
                if(player->character == character_class::SILENT)
                    { start = SILENT_CARD_START; count = SILENT_CARD_COUNT; }
                else if(player->character == character_class::DEFECT)
                    { start = DEFECT_CARD_START; count = DEFECT_CARD_COUNT; }
                int new_card = start + random->next_int(count);
                deck.add_to_discard(new_card);
                break;
            }
            case 41: break; // Ice Cream — PASSIVE, handled in end_player_turn
            case 42: break; // Tungsten Rod — PASSIVE, handled in damage calc
            case 43: break; // Torii — PASSIVE, handled in damage calc
            case 44: // Incense Burner — every 6 turns, Intangible
                if(turn_count % relic.value == 0 && turn_count > 0)
                    effects.buffer_charges += 1;
                break;
            case 45: break; // Lizard Tail — PASSIVE, handled on death check
            case 46: break; // Bird-Faced Urn — handled in play_selected_card
            case 47: break; // Calipers — PASSIVE, handled in block decay
            case 48: break; // Mango — ON_PICKUP
            case 49: break; // Pear — ON_PICKUP
            case 50: break; // Strawberry — ON_PICKUP
            case 51: break; // Girya — PASSIVE, handled in rest scene
            case 52: break; // Peace Pipe — PASSIVE, handled in rest scene
            case 53: break; // Shovel — PASSIVE, handled in rest scene
            case 54: break; // Neow's Lament — PASSIVE, handled in combat start

            // === BOSS ===
            case 55: break; // Black Star — PASSIVE, handled in reward generation
            case 56: break; // Cursed Key — energy handled in start_player_turn
            case 57: break; // Ectoplasm — energy + can't gain gold (PASSIVE)
            case 58: break; // Runic Pyramid — keep hand (PASSIVE)
            case 59: break; // Snecko Eye — draw handled in start_player_turn
            case 60: break; // Velvet Choker — energy + 6 card limit (PASSIVE)
            case 61: break; // Sozu — energy + no potions (PASSIVE)
            case 62: // Philosopher's Stone — enemies +1 Str
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive) enemies[i].strength += relic.value;
                break;
            case 63: break; // Fusion Hammer — energy + can't smith (PASSIVE)
            case 64: break; // Runic Dome — energy + can't see intent (PASSIVE)
            case 65: break; // Coffee Dripper — energy + can't rest (PASSIVE)
            case 66: break; // Busted Crown — energy + fewer card choices (PASSIVE)
            case 67: break; // Mark of Pain — energy + Wounds in deck

            default: break;
            }
        }
    }

    // ============================================================
    // Apply active power effects for a given trigger
    // ============================================================

    void apply_active_powers(power_trigger trigger)
    {
        for(const auto& power : effects.active_powers)
        {
            if(power.trigger != trigger) continue;

            switch(power.effect)
            {
            case power_effect::GAIN_STRENGTH:
                player_status.strength += power.value;
                break;
            case power_effect::GAIN_DEXTERITY:
                player_status.dexterity += power.value;
                break;
            case power_effect::GAIN_BLOCK:
                player_status.block += power.value;
                break;
            case power_effect::DEAL_DAMAGE_ALL:
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive)
                        enemies[i].take_damage(power.value, false);
                break;
            case power_effect::DEAL_DAMAGE_BACK:
                // Applied per-hit in execute_enemy_turn
                break;
            case power_effect::APPLY_POISON_ALL:
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive)
                        enemies[i].poison += power.value;
                break;
            case power_effect::DRAW_CARDS:
                deck.draw_cards(power.value, *random);
                break;
            case power_effect::CHANNEL_LIGHTNING:
                for(int i = 0; i < power.value; ++i)
                    channel_orb(orb_type::LIGHTNING);
                break;
            case power_effect::LOSE_HP:
                player->hp -= power.value;
                break;
            case power_effect::COMBUST:
                player->hp -= power.value;
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive)
                        enemies[i].take_damage(power.value2, false);
                break;
            case power_effect::LOSE_DEXTERITY:
                player_status.dexterity -= power.value;
                break;
            default:
                break;
            }
        }
    }

    // Get total "deal back" damage from active powers (Caltrops, etc.)
    int get_on_hit_damage() const
    {
        int total = 0;
        for(const auto& power : effects.active_powers)
        {
            if(power.trigger == power_trigger::ON_HIT &&
               power.effect == power_effect::DEAL_DAMAGE_BACK)
                total += power.value;
        }
        return total;
    }

    // ============================================================
    // Turn flow
    // ============================================================

    // Request the player to pick a card from hand
    void request_pick(pick_action action, int source_card_id)
    {
        pending_pick_action = action;
        pick_source_card = source_card_id;
        pick_cursor = 0;
        phase = combat_phase::PICK_CARD;
    }

    // Complete the pick — discard or exhaust the chosen card
    void complete_pick(int hand_index)
    {
        if(hand_index < 0 || hand_index >= deck.hand().size()) return;

        if(pending_pick_action == pick_action::EXHAUST)
        {
            deck.exhaust_from_hand(hand_index);
            apply_relics(relic_trigger::ON_EXHAUST);
        }
        else
        {
            deck.discard_from_hand(hand_index);
            apply_relics(relic_trigger::ON_DISCARD);
        }

        // Adjust selected_card_index if needed
        if(selected_card_index >= deck.hand().size())
            selected_card_index = deck.hand().size() > 0 ? deck.hand().size() - 1 : 0;

        pick_source_card = -1;
        phase = combat_phase::PLAYER_INPUT;
    }

    void start_player_turn()
    {
        turn_count++;

        // Clear block (unless Blur is active or Calipers)
        if(player->has_relic(47))  // Calipers
        {
            // Calipers: lose only 15 block per turn instead of all
            player_status.block -= 15;
            if(player_status.block < 0) player_status.block = 0;
        }
        else if(!effects.retain_block)
            player_status.clear_block();
        else
            effects.retain_block = false;  // Blur only lasts one turn

        for(int i = 0; i < num_enemies; ++i)
            enemies[i].block = 0;

        energy = max_energy;

        // Boss relics that give +1 Energy
        if(player->has_relic(56)) energy += 1;  // Cursed Key
        if(player->has_relic(57)) energy += 1;  // Ectoplasm
        if(player->has_relic(60)) energy += 1;  // Velvet Choker
        if(player->has_relic(61)) energy += 1;  // Sozu
        if(player->has_relic(63)) energy += 1;  // Fusion Hammer
        if(player->has_relic(64)) energy += 1;  // Runic Dome
        if(player->has_relic(65)) energy += 1;  // Coffee Dripper
        if(player->has_relic(66)) energy += 1;  // Busted Crown
        if(player->has_relic(67)) energy += 1;  // Mark of Pain

        if(first_turn && player->has_relic(7)) energy += 1;  // Lantern
        if(effects.carried_energy > 0) { energy += effects.carried_energy; effects.carried_energy = 0; }

        int draw_count = STARTING_HAND_SIZE;
        if(first_turn && player->has_relic(1)) draw_count += 2;  // Ring of Snake
        if(first_turn && player->has_relic(10)) draw_count += 2; // Bag of Prep
        if(player->has_relic(59)) draw_count += 2;               // Snecko Eye (+2 every turn)

        if(first_turn)
        {
            apply_relics(relic_trigger::ON_COMBAT_START);
            first_turn = false;
        }

        // Turn-start relics (Happy Flower, Horn Cleat)
        apply_relics(relic_trigger::ON_TURN_START);

        // Phantasmal Killer: double damage this turn (add current str as temp)
        if(effects.phantasmal)
        {
            int bonus = player_status.strength;
            if(bonus < 5) bonus = 5;  // minimum +5 even with 0 str
            player_status.strength += bonus;
            effects.temp_strength += bonus;
            effects.phantasmal = false;
        }

        // Apply start-of-turn powers (Demon Form, Machine Learning, etc.)
        apply_active_powers(power_trigger::TURN_START);

        deck.draw_cards(draw_count, *random);
        selected_card_index = 0;
        validate_target();
        phase = combat_phase::PLAYER_INPUT;
    }

    // ============================================================
    // Potion usage
    // ============================================================

    bool use_potion(int slot)
    {
        if(slot < 0 || slot >= MAX_POTIONS) return false;
        int potion_id = player->potions[slot];
        if(potion_id == NO_POTION) return false;

        const potion_def& pot = get_potion(potion_id);
        switch(pot.effect)
        {
        case potion_effect::HEAL_HP:
            player->hp += pot.value;
            if(player->hp > player->max_hp) player->hp = player->max_hp;
            break;
        case potion_effect::GAIN_BLOCK:
            player_status.block += pot.value; break;
        case potion_effect::GAIN_STRENGTH:
            player_status.strength += pot.value; break;
        case potion_effect::GAIN_DEXTERITY:
            player_status.dexterity += pot.value; break;
        case potion_effect::GAIN_ENERGY:
            energy += pot.value; break;
        case potion_effect::DRAW_CARDS:
            deck.draw_cards(pot.value, *random); break;
        case potion_effect::DAMAGE_ENEMY:
            validate_target();
            enemies[target_enemy].take_damage(pot.value, false);
            break;
        case potion_effect::DAMAGE_ALL:
            for(int i = 0; i < num_enemies; ++i)
                if(enemies[i].alive) enemies[i].take_damage(pot.value, false);
            break;
        case potion_effect::APPLY_VULNERABLE:
            validate_target();
            enemies[target_enemy].vulnerable += pot.value;
            break;
        case potion_effect::APPLY_WEAK:
            validate_target();
            enemies[target_enemy].weak += pot.value;
            break;
        }
        player->potions[slot] = NO_POTION;
        if(alive_enemy_count() == 0) phase = combat_phase::COMBAT_WON;
        return true;
    }

    // ============================================================
    // Play a card from hand
    // ============================================================

    bool play_selected_card()
    {
        const auto& hand = deck.hand();
        if(hand.empty()) return false;
        if(selected_card_index < 0 || selected_card_index >= hand.size()) return false;

        int card_id = hand[selected_card_index];
        bool is_upgraded = deck.is_hand_upgraded(selected_card_index);
        const card_def& card = get_card(card_id);

        // Use upgraded cost if applicable
        int cost = card.cost;
        if(is_upgraded)
        {
            upgrade_values uv = get_upgrade(card_id);
            cost = uv.cost;
        }
        if(card.type == card_type::STATUS || card.type == card_type::CURSE)
            return false;  // Status/Curse cards are unplayable
        if(cost == -1) cost = energy;
        if(cost == -2) return false;
        if(cost > energy) return false;

        energy -= cost;
        validate_target();

        // Pen Nib: double damage for this attack
        if(pen_nib_active && card.type == card_type::ATTACK)
        {
            player_status.strength += 999;  // temporary huge boost
        }

        // Track enemies alive before execution (for ON_KILL)
        int alive_before = alive_enemy_count();

        execute_card(card, cost, is_upgraded);

        // Remove Pen Nib boost
        if(pen_nib_active && card.type == card_type::ATTACK)
        {
            player_status.strength -= 999;
            pen_nib_active = false;
        }

        // Echo Form: first card each turn plays twice
        if(effects.echo_form && combat_cards_played == 0)
        {
            execute_card(card, cost, is_upgraded);
        }

        // Snecko Skull: +1 poison when applying poison
        // (handled via value already being increased — simplified)

        combat_cards_played++;
        player->cards_played++;
        apply_relics(relic_trigger::ON_CARD_PLAY);
        apply_active_powers(power_trigger::ON_CARD_PLAY);

        if(card.type == card_type::ATTACK)
        {
            combat_attacks_played++;
            player->attacks_played++;
            apply_relics(relic_trigger::ON_ATTACK_PLAY);
            apply_active_powers(power_trigger::ON_ATTACK_PLAY);
        }

        if(card.type == card_type::SKILL)
        {
            skills_played++;
            apply_relics(relic_trigger::ON_SKILL_PLAY);

            // Gremlin Nob enrage: +2 str whenever player plays a Skill
            for(int i = 0; i < num_enemies; ++i)
            {
                if(enemies[i].alive && enemies[i].enraged)
                    enemies[i].strength += 2;
            }
        }

        if(card.type == card_type::POWER)
        {
            apply_active_powers(power_trigger::ON_POWER_PLAY);
            // Bird-Faced Urn: heal 2 when playing a Power
            if(player->has_relic(46))  // Bird-Faced Urn
            {
                player->hp += 2;
                if(player->hp > player->max_hp) player->hp = player->max_hp;
            }
        }

        // Check for kills (ON_KILL trigger)
        int alive_after = alive_enemy_count();
        if(alive_after < alive_before)
        {
            int kills = alive_before - alive_after;
            for(int k = 0; k < kills; ++k)
                apply_relics(relic_trigger::ON_KILL);
        }

        // Exhaust or discard
        bool should_exhaust = (card_id == 43 || card_id == 79 || card_id == 80 ||
                               card_id == 42 || card_id == 31 || card_id == 69 ||
                               card_id == 18);
        if(should_exhaust)
        {
            deck.exhaust_from_hand(selected_card_index);
            apply_relics(relic_trigger::ON_EXHAUST);  // Dead Branch
        }
        else
        {
            deck.discard_from_hand(selected_card_index);
        }

        if(card_id == 7) deck.add_to_discard(card_id, is_upgraded); // Anger copy

        if(selected_card_index >= hand.size())
            selected_card_index = hand.size() > 0 ? hand.size() - 1 : 0;

        if(alive_enemy_count() == 0)
        {
            phase = combat_phase::COMBAT_WON;
            apply_relics(relic_trigger::ON_COMBAT_END);
        }
        else if(phase != combat_phase::PICK_CARD)
        {
            // Don't override PICK_CARD if a card requested player input
            phase = combat_phase::CARD_ANIMATING;
            anim_timer = 15;
        }
        return true;
    }

    void end_player_turn()
    {
        // Orichalcum: gain 6 block if you have none
        if(player->has_relic(9) && player_status.block == 0)
            player_status.block += 6;

        // Plated Armor: gain block at end of turn
        if(plated_armor > 0)
            player_status.block += plated_armor;

        // Apply end-of-turn powers (Metallicize, Combust, etc.)
        apply_active_powers(power_trigger::TURN_END);

        if(player->hp <= 0)
        {
            player->hp = 0;
            phase = combat_phase::COMBAT_LOST;
            return;
        }

        if(alive_enemy_count() == 0)
        {
            phase = combat_phase::COMBAT_WON;
            apply_relics(relic_trigger::ON_COMBAT_END);
            return;
        }

        // Defect orb passives
        if(player->character == character_class::DEFECT)
        {
            trigger_orb_passives();
            if(alive_enemy_count() == 0)
            {
                phase = combat_phase::COMBAT_WON;
                apply_relics(relic_trigger::ON_COMBAT_END);
                return;
            }
        }

        // Remove temporary effects
        if(effects.temp_strength != 0)
        {
            player_status.strength -= effects.temp_strength;
            effects.temp_strength = 0;
        }
        if(effects.temp_dexterity != 0)
        {
            player_status.dexterity -= effects.temp_dexterity;
            effects.temp_dexterity = 0;
        }

        player_status.tick_turn_end();

        // Tough Bandages: gain 3 Block per card discarded from hand
        if(player->has_relic(25))  // Tough Bandages
        {
            int cards_in_hand = deck.hand().size();
            for(int i = 0; i < cards_in_hand; ++i)
                apply_relics(relic_trigger::ON_DISCARD);
        }

        // Runic Pyramid: keep hand between turns
        if(!player->has_relic(58))  // Runic Pyramid
            deck.discard_hand();

        // Ice Cream: energy carries over
        if(player->has_relic(41))  // Ice Cream
            effects.carried_energy = energy;
        else
            effects.carried_energy = 0;

        phase = combat_phase::ENEMY_TURN;
        anim_timer = 30;
    }

    // ============================================================
    // Enemy turn
    // ============================================================

    // Apply debuff from a specific enemy type to the player
    void apply_enemy_debuff(enemy_type etype)
    {
        switch(etype)
        {
        case enemy_type::LAGAVULIN:
            // Siphon Soul: -1 Str, -1 Dex
            if(player_status.strength > 0) player_status.strength -= 1;
            if(player_status.dexterity > 0) player_status.dexterity -= 1;
            break;
        case enemy_type::SENTRY:
            // Beam: apply 2 Weak
            player_status.weak += 2;
            break;
        case enemy_type::LOUSE_GREEN:
        case enemy_type::SMALL_SLIME:
            // Spit Web / Lick: apply 1 Weak
            player_status.weak += 1;
            break;
        case enemy_type::CHOSEN:
            // Hex: apply 3 Vulnerable + 2 Weak
            player_status.vulnerable += 3;
            player_status.weak += 2;
            break;
        case enemy_type::SNECKO:
            // Tail Whip debuff part: 2 Vulnerable + 2 Weak
            player_status.vulnerable += 2;
            player_status.weak += 2;
            break;
        case enemy_type::GREMLIN_NOB:
            // Skull Bash debuff part: 2 Vulnerable
            player_status.vulnerable += 2;
            break;
        case enemy_type::HEXAGHOST:
            // Sear debuff: 1 Weak
            player_status.weak += 1;
            break;
        case enemy_type::CHAMP:
            // Face Slap debuff: 2 Vulnerable
            player_status.vulnerable += 2;
            break;
        case enemy_type::SLAVERS:
            // Scouring Whip debuff: 1 Weak
            player_status.weak += 1;
            break;
        case enemy_type::WRITHING_MASS:
            // Wither: 2 Weak + 2 Vulnerable
            player_status.weak += 2;
            player_status.vulnerable += 2;
            break;
        case enemy_type::NEMESIS:
            // Debilitate: 3 Weak + 3 Vulnerable
            player_status.weak += 3;
            player_status.vulnerable += 3;
            break;
        case enemy_type::AWAKENED_ONE:
            // Sludge debuff: 2 Weak
            player_status.weak += 2;
            break;
        case enemy_type::TIME_EATER:
            // Head Slam debuff: 1 Vulnerable + 1 Weak
            player_status.vulnerable += 1;
            player_status.weak += 1;
            break;
        default:
            // Generic debuff: 1 Vulnerable
            player_status.vulnerable += 1;
            break;
        }
    }

    void execute_enemy_turn()
    {
        // Apply poison to each enemy (real poison system)
        for(int i = 0; i < num_enemies; ++i)
        {
            if(!enemies[i].alive) continue;
            if(enemies[i].poison > 0)
            {
                enemies[i].take_damage(enemies[i].poison, false);
                enemies[i].poison--;
            }
        }
        if(alive_enemy_count() == 0)
        {
            phase = combat_phase::COMBAT_WON;
            apply_relics(relic_trigger::ON_COMBAT_END);
            return;
        }

        // Gremlin Nob enrage: check if player played a skill last turn
        // (tracked via skills_played counter — Nob gains +2 str per skill)
        // This is handled in play_selected_card via ON_SKILL_PLAY trigger

        // Each enemy takes their turn
        int total_damage = 0;
        int attackers = 0;
        for(int i = 0; i < num_enemies; ++i)
        {
            if(!enemies[i].alive) continue;

            // Save intent before execute_turn (it rolls new intent at end)
            enemy_intent pre_intent = enemies[i].intent;

            int raw_damage = enemies[i].execute_turn(*random);

            // Handle pure debuff intent
            if(raw_damage == -1)
            {
                apply_enemy_debuff(enemies[i].type);
            }
            else if(raw_damage > 0)
            {
                total_damage += raw_damage;
                attackers++;
            }

            // Handle ATTACK_DEBUFF: damage was returned but also apply debuff
            if(pre_intent == enemy_intent::ATTACK_DEBUFF && raw_damage > 0)
            {
                apply_enemy_debuff(enemies[i].type);
            }
        }

        // Ascension damage bonus
        total_damage += asc_enemy_dmg_bonus * attackers;

        if(total_damage > 0)
        {
            int actual = total_damage;

            // Block absorbs damage
            if(player_status.block > 0)
            {
                if(actual <= player_status.block)
                { player_status.block -= actual; actual = 0; }
                else
                { actual -= player_status.block; player_status.block = 0; }
            }

            // Vulnerable increases damage taken
            if(player_status.vulnerable > 0)
                actual = actual * 3 / 2;

            // Buffer prevents HP loss
            if(actual > 0 && effects.buffer_charges > 0)
            {
                effects.buffer_charges--;
                actual = 0;
            }

            // Torii: damage <= 5 reduced to 1
            if(actual > 0 && actual <= 5 && player->has_relic(43))
                actual = 1;

            // Tungsten Rod: reduce all HP loss by 1
            if(actual > 0 && player->has_relic(42))
                actual -= 1;

            if(actual > 0)
            {
                player->hp -= actual;
                if(player->hp <= 0)
                {
                    // Lizard Tail: revive to 50% HP once
                    if(player->has_relic(45))  // Lizard Tail
                    {
                        player->hp = player->max_hp / 2;
                        // Remove Lizard Tail so it can't trigger again
                        for(int ri = 0; ri < player->relics.size(); ++ri)
                        {
                            if(player->relics[ri] == 45)
                            {
                                player->relics.erase(player->relics.begin() + ri);
                                break;
                            }
                        }
                    }
                    else
                    {
                        player->hp = 0;
                        phase = combat_phase::COMBAT_LOST;
                        return;
                    }
                }
                damage_flash = 20;

                // Plated Armor loses 1 when taking unblocked damage
                if(plated_armor > 0)
                    plated_armor--;

                // Centennial Puzzle: first time taking damage, draw 3
                if(!took_damage_this_combat && player->has_relic(12))
                {
                    deck.draw_cards(3, *random);
                }
                took_damage_this_combat = true;

                // Static Discharge: channel Lightning when taking unblocked damage
                apply_active_powers(power_trigger::ON_HIT);
            }

            // Flame Barrier + Caltrops + Bronze Scales
            int reflect_damage = player_status.flame_barrier + get_on_hit_damage();
            if(player->has_relic(13))
                reflect_damage += 3;  // Bronze Scales
            if(reflect_damage > 0)
            {
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive)
                        enemies[i].take_damage(reflect_damage, false);
                if(alive_enemy_count() == 0)
                {
                    phase = combat_phase::COMBAT_WON;
                    apply_relics(relic_trigger::ON_COMBAT_END);
                    return;
                }
            }
        }
        phase = combat_phase::ENEMY_ANIMATING;
        anim_timer = 30;
    }

private:

    // ============================================================
    // Card execution — each character in its own file
    // ============================================================

    void execute_card(const card_def& card, int energy_spent, bool upgraded = false)
    {
        // Get effective values (base or upgraded)
        int eff_value = card.value;
        int eff_value2 = card.value2;
        if(upgraded)
        {
            upgrade_values uv = get_upgrade(card.id);
            eff_value = uv.value;
            eff_value2 = uv.value2;
        }

        // These are the variables available to the execute_*.h files
        int damage = eff_value + player_status.strength;
        if(player_status.weak > 0 && card.type == card_type::ATTACK)
            damage = damage * 3 / 4;
        int block_amount = eff_value + player_status.dexterity;
        int value = eff_value;    // alias for convenience in execute files
        int value2 = eff_value2;  // alias for convenience in execute files
        (void)value; (void)value2; (void)block_amount; // suppress unused warnings
        enemy_state& target = enemies[target_enemy];

        switch(card.id)
        {
#include "gs_execute_ironclad.h"
#include "gs_execute_silent.h"
#include "gs_execute_defect.h"
        default: break;
        }
    }
};

} // namespace gs

#endif
