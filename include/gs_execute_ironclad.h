// ============================================================
// IRONCLAD card execution (IDs 0-44)
// Included inside combat_state::execute_card() switch statement.
// Available variables: damage, block_amount, value, value2, target, card,
//   energy_spent, upgraded, player, player_status, deck, enemies, num_enemies, random
// value/value2 are the effective (possibly upgraded) card values.
// ============================================================

case 0: target.take_damage(damage); break; // Strike
case 1: player_status.block += block_amount; break; // Defend
case 2: target.take_damage(damage); target.vulnerable += value2; break; // Bash
case 3: // Cleave - ALL
    for(int i = 0; i < num_enemies; ++i)
        if(enemies[i].alive) enemies[i].take_damage(damage);
    break;
case 4: // Iron Wave
    player_status.block += value2 + player_status.dexterity;
    target.take_damage(damage);
    break;
case 5: target.take_damage(damage); deck.draw_cards(value2, *random); break; // Pommel
case 6: // Twin Strike
    for(int i = 0; i < value2; ++i) target.take_damage(damage);
    break;
case 7: target.take_damage(damage); break; // Anger (copy handled in play_selected_card)
case 8: target.take_damage(player_status.block); break; // Body Slam
case 9: target.take_damage(damage); break; // Clash
case 10: // Sword Boomerang - 3 dmg 3 random times
    for(int t = 0; t < value2; ++t)
    {
        int alive = alive_enemy_count();
        if(alive > 0)
        {
            int pick = random->next_int(alive);
            int cnt = 0;
            for(int i = 0; i < num_enemies; ++i)
            {
                if(enemies[i].alive)
                {
                    if(cnt == pick) { enemies[i].take_damage(damage); break; }
                    cnt++;
                }
            }
        }
    }
    break;
case 11: target.take_damage(damage); break; // Headbutt
case 12: target.take_damage(damage); break; // Wild Strike
case 13: // Thunderclap - ALL + vuln ALL
    for(int i = 0; i < num_enemies; ++i)
        if(enemies[i].alive) { enemies[i].take_damage(damage); enemies[i].vulnerable += value2; }
    break;
case 14: player_status.block += block_amount; break; // Armaments
case 15: // Shrug It Off
    player_status.block += value + player_status.dexterity;
    deck.draw_cards(value2, *random);
    break;
case 16: // True Grit
    player_status.block += value + player_status.dexterity;
    if(deck.hand().size() > 1)  // >1 because the card itself hasn't been removed yet
        request_pick(pick_action::EXHAUST, 16);
    break;
case 17: // Flex — TEMPORARY strength, wears off end of turn
    player_status.strength += value;
    effects.temp_strength += value;
    break;
case 18: deck.draw_cards(value, *random); break; // Warcry
case 19: break; // Havoc (simplified)
case 20: target.take_damage(damage); break; // Carnage
case 21: // Uppercut
    target.take_damage(damage);
    target.weak += value2;
    target.vulnerable += value2;
    break;
case 22: // Hemo Strike
    player->hp -= value2;
    apply_active_powers(power_trigger::ON_HP_LOSS_CARD);
    target.take_damage(damage);
    break;
case 23: // Whirlwind - ALL X times
    for(int t = 0; t < energy_spent; ++t)
        for(int i = 0; i < num_enemies; ++i)
            if(enemies[i].alive) enemies[i].take_damage(damage);
    break;
case 24: target.take_damage(damage); break; // Rampage
case 25: // Clothesline
    target.take_damage(damage); target.weak += value2;
    break;
case 26: deck.draw_cards(value, *random); break; // Battle Trance
case 27: // Flame Barrier
    player_status.block += value + player_status.dexterity;
    player_status.flame_barrier = value2;
    break;
case 28: player_status.block += value + player_status.dexterity; break; // Ghostly Armor
case 29: // Bloodletting
    player->hp -= value;
    apply_active_powers(power_trigger::ON_HP_LOSS_CARD);
    energy += value2;
    break;
case 30: // Entrench
    player_status.block *= 2;
    break;
case 31: // Disarm
    target.weak += value;
    break;
case 32: // Power Through
    player_status.block += value + player_status.dexterity;
    break;
case 33: // Second Wind
{
    int exhausted = 0;
    for(int i = deck.hand().size() - 1; i >= 0; --i)
    {
        if(i == selected_card_index) continue;
        const card_def& hc = get_card(deck.hand()[i]);
        if(hc.type != card_type::ATTACK)
        {
            deck.exhaust_from_hand(i);
            apply_relics(relic_trigger::ON_EXHAUST);
            exhausted++;
            if(selected_card_index > i) selected_card_index--;
        }
    }
    player_status.block += exhausted * value + player_status.dexterity;
    break;
}
case 34: // Spot Weakness
    if(target.intent == enemy_intent::ATTACK || target.intent == enemy_intent::ATTACK_DEFEND)
        player_status.strength += value;
    break;
case 35: // Inflame — permanent strength (instant, no per-turn)
    player_status.strength += value;
    break;
case 36: // Metallicize — gain block at END of every turn
    effects.add_power(36, power_trigger::TURN_END, power_effect::GAIN_BLOCK, value);
    break;
case 37: // Combust — lose HP and deal damage at END of every turn
    effects.add_power(37, power_trigger::TURN_END, power_effect::COMBUST, value, value2);
    break;
case 38: // Rupture — gain strength when you lose HP from a card
    effects.add_power(38, power_trigger::ON_HP_LOSS_CARD, power_effect::GAIN_STRENGTH, value);
    break;
case 39: target.take_damage(damage); break; // Bludgeon
case 40: // Feed
    target.take_damage(damage);
    if(!target.alive) { player->max_hp += value2; player->hp += value2; }
    break;
case 41: // Reaper
{
    int healed = 0;
    for(int i = 0; i < num_enemies; ++i)
    {
        if(enemies[i].alive)
        {
            int before = enemies[i].hp;
            enemies[i].take_damage(damage);
            healed += before - enemies[i].hp;
        }
    }
    player->hp += healed;
    if(player->hp > player->max_hp) player->hp = player->max_hp;
    break;
}
case 42: // Offering
    player->hp -= value;
    apply_active_powers(power_trigger::ON_HP_LOSS_CARD);
    energy += 2;
    deck.draw_cards(value2, *random);
    break;
case 43: player_status.block += value; break; // Impervious
case 44: // Demon Form — gain strength at START of every turn
    effects.add_power(44, power_trigger::TURN_START, power_effect::GAIN_STRENGTH, value);
    break;
