// ============================================================
// SILENT card execution (IDs 45-87)
// Included inside combat_state::execute_card() switch statement.
// Available variables: damage, block_amount, value, value2, target, card,
//   energy_spent, upgraded, player, player_status, deck, enemies, num_enemies, random
// value/value2 are the effective (possibly upgraded) card values.
// ============================================================

case 45: target.take_damage(damage); target.weak += value2; break; // Neutralize
case 46: // Survivor
    player_status.block += value + player_status.dexterity;
    if(deck.hand().size() > 1)
        request_pick(pick_action::DISCARD, 46);
    break;
case 47: target.take_damage(damage); break; // Shiv
case 48: // Dagger Spray
    for(int i = 0; i < value2; ++i) target.take_damage(damage);
    break;
case 49: // Poisoned Stab — deal damage + apply real poison
    target.take_damage(damage);
    target.poison += value2;
    break;
case 50: target.take_damage(damage); deck.draw_cards(value2, *random); break; // Quick Slash
case 51: target.take_damage(damage); energy += value2; break; // Flying Knee
case 52: target.take_damage(damage); target.weak += value2; break; // Sucker Punch
case 53: target.take_damage(damage); break; // Slice
case 54: // Dagger Throw
    target.take_damage(damage);
    deck.draw_cards(1, *random);
    if(deck.hand().size() > 1)
        request_pick(pick_action::DISCARD, 54);
    break;
case 55: target.take_damage(damage); break; // Predator
case 56: // Blade Dance - 3 shiv attacks
    for(int i = 0; i < value; ++i)
        target.take_damage(4 + player_status.strength);
    break;
case 57: player_status.block += value + player_status.dexterity; break; // Deflect
case 58: player_status.block += value + value2 + player_status.dexterity; break; // Dodge and Roll
case 59: // Backflip
    player_status.block += value + player_status.dexterity;
    deck.draw_cards(value2, *random);
    break;
case 60: // Prepared
    deck.draw_cards(value, *random);
    if(deck.hand().size() > 1)
        request_pick(pick_action::DISCARD, 60);
    break;
case 61: energy += value; break; // Outmaneuver
case 62: // Cloak and Dagger
    player_status.block += value + player_status.dexterity;
    target.take_damage(4 + player_status.strength);
    break;
case 63: target.poison += value; break; // Deadly Poison — apply real poison
case 64: // Leg Sweep
    player_status.block += value + player_status.dexterity;
    target.weak += value2;
    break;
case 65: // Dash
    target.take_damage(damage);
    player_status.block += value2 + player_status.dexterity;
    break;
case 66: // Skewer - X times
    for(int t = 0; t < energy_spent; ++t)
        target.take_damage(damage);
    break;
case 67: // Riddle with Holes
    for(int t = 0; t < value2; ++t) target.take_damage(damage);
    break;
case 68: // Eviscerate
    for(int t = 0; t < value2; ++t) target.take_damage(damage);
    break;
case 69: // Catalyst — double (or triple if upgraded) enemy poison
    target.poison *= upgraded ? 3 : 2;
    break;
case 70: // Blur — gain block, and it stays next turn
    player_status.block += value + player_status.dexterity;
    effects.retain_block = true;
    break;
case 71: // Escape Plan
    deck.draw_cards(1, *random);
    player_status.block += value;
    break;
case 72: // Noxious Fumes — apply poison to ALL at start of each enemy turn
    effects.add_power(72, power_trigger::TURN_END, power_effect::APPLY_POISON_ALL, value);
    break;
case 73: // Accuracy — permanent strength (Shiv bonus)
    player_status.strength += value;
    break;
case 74: // Footwork — permanent dexterity
    player_status.dexterity += value;
    break;
case 75: // Caltrops — deal damage back when hit (permanent)
    effects.add_power(75, power_trigger::ON_HIT, power_effect::DEAL_DAMAGE_BACK, value);
    break;
case 76: // Envenom — attacks apply poison (on attack play)
    effects.add_power(76, power_trigger::ON_ATTACK_PLAY, power_effect::APPLY_POISON_ALL, value);
    break;
case 77: // Thousand Cuts — deal 1 to ALL on every card play
    effects.add_power(77, power_trigger::ON_CARD_PLAY, power_effect::DEAL_DAMAGE_ALL, value);
    break;
case 78: // After Image — gain 1 Block on every card play
    effects.add_power(78, power_trigger::ON_CARD_PLAY, power_effect::GAIN_BLOCK, value);
    break;
case 79: energy += value; deck.draw_cards(value2, *random); break; // Adrenaline
case 80: // Die Die Die - ALL
    for(int i = 0; i < num_enemies; ++i)
        if(enemies[i].alive) enemies[i].take_damage(damage);
    break;
case 81: // Glass Knife
    for(int i = 0; i < value2; ++i) target.take_damage(damage);
    break;
case 82: energy += 3; break; // Bullet Time
case 83: // Phantasmal Killer — double damage next turn
    effects.phantasmal = true;
    break;
case 84: // Grand Finale
    if(deck.draw_pile_size() == 0)
        target.take_damage(damage);
    break;
case 85: // Wraith Form — gain dexterity but lose 1 dex each turn
    player_status.dexterity += value;
    effects.add_power(85, power_trigger::TURN_START, power_effect::LOSE_DEXTERITY, value2);
    break;
case 86: // Corpse Explode — apply poison
    target.poison += value;
    break;
case 87: // Tools of Trade — draw 1 extra at start of turn
    effects.add_power(87, power_trigger::TURN_START, power_effect::DRAW_CARDS, value);
    break;
