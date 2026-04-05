// ============================================================
// DEFECT card execution (IDs 88-130)
// Included inside combat_state::execute_card() switch statement.
// Available variables: damage, block_amount, value, value2, target, card,
//   energy_spent, upgraded, player, player_status, deck, enemies, num_enemies, random
// value/value2 are the effective (possibly upgraded) card values.
// Also: channel_orb(), evoke_orb(), orbs, orb_count, orb_slots, focus
// ============================================================

case 88: channel_orb(orb_type::LIGHTNING); break; // Zap
case 89: // Dualcast
    if(orb_count > 0)
    {
        evoke_orb(0, 2);
        for(int i = 0; i < orb_count - 1; ++i)
            orbs[i] = orbs[i + 1];
        orbs[orb_count - 1].clear();
        orb_count--;
    }
    break;
case 90: target.take_damage(damage); channel_orb(orb_type::LIGHTNING); break; // Ball Lightning
case 91: target.take_damage(damage); channel_orb(orb_type::FROST); break; // Cold Snap
case 92: target.take_damage(damage); target.vulnerable += value2; break; // Beam Cell
case 93: target.take_damage(damage); deck.draw_cards(orb_count, *random); break; // Compile Driver
case 94: target.take_damage(damage); target.weak += value2; break; // Go for Eyes
case 95: target.take_damage(damage); break; // Streamline
case 96: // Sweeping Beam - ALL + draw
    for(int i = 0; i < num_enemies; ++i)
        if(enemies[i].alive) enemies[i].take_damage(damage);
    deck.draw_cards(value2, *random);
    break;
case 97: // Claw
    target.take_damage(damage);
    break;
case 98: // Barrage - 4 dmg per orb
    for(int i = 0; i < orb_count; ++i)
        target.take_damage(damage);
    break;
case 99: // Charge Battery
    player_status.block += value + player_status.dexterity;
    channel_orb(orb_type::LIGHTNING);
    break;
case 100: // Coolheaded
    channel_orb(orb_type::FROST);
    deck.draw_cards(value2, *random);
    break;
case 101: player_status.block += value + player_status.dexterity; break; // Leap
case 102: player_status.block += deck.discard_pile_size() + player_status.dexterity; break; // Stack
case 103: // Hologram
    player_status.block += value + player_status.dexterity;
    deck.draw_cards(value2, *random);
    break;
case 104: // Reboot
{
    int hand_count = deck.hand().size();
    deck.discard_hand();
    // Trigger ON_DISCARD for each card (Tough Bandages)
    if(player->has_relic(25))  // Tough Bandages
        for(int d = 0; d < hand_count; ++d)
            apply_relics(relic_trigger::ON_DISCARD);
    deck.draw_cards(value, *random);
    break;
}
case 105: // Turbo
    energy += value;
    break;
case 106: target.take_damage(damage); channel_orb(orb_type::DARK); break; // Doom and Gloom
case 107: // Rip and Tear
    for(int i = 0; i < value2; ++i) target.take_damage(damage);
    break;
case 108: // Sunder
    target.take_damage(damage);
    if(!target.alive) energy += value2;
    break;
case 109: // Blizzard
{
    int frost_dmg = value * orb_count;
    target.take_damage(frost_dmg);
    break;
}
case 110: // Melter
    target.block = 0;
    target.take_damage(damage);
    break;
case 111: // Glacier
    player_status.block += value + player_status.dexterity;
    for(int i = 0; i < value2; ++i) channel_orb(orb_type::FROST);
    break;
case 112: // Consume
{
    focus += value;
    if(orb_slots > 1) orb_slots -= value2;
    while(orb_count > orb_slots)
    {
        evoke_orb(0, 1);
        for(int i = 0; i < orb_count - 1; ++i) orbs[i] = orbs[i + 1];
        orbs[orb_count - 1].clear();
        orb_count--;
    }
    break;
}
case 113: // Chaos - random orb
{
    int roll = random->next_int(4);
    orb_type ot = orb_type::LIGHTNING;
    if(roll == 1) ot = orb_type::FROST;
    else if(roll == 2) ot = orb_type::DARK;
    else if(roll == 3) ot = orb_type::PLASMA;
    channel_orb(ot);
    break;
}
case 114: deck.draw_cards(value, *random); break; // Seek
case 115: break; // White Noise (simplified)
case 116: deck.draw_cards(value, *random); break; // Skim
case 117: focus += value; break; // Defragment
case 118: // Capacitor
    orb_slots += value;
    if(orb_slots > MAX_ORB_SLOTS) orb_slots = MAX_ORB_SLOTS;
    break;
case 119: loop_bonus += value; break; // Loop
case 120: // Heatsinks — draw 1 on Power play
    effects.add_power(120, power_trigger::ON_POWER_PLAY, power_effect::DRAW_CARDS, value);
    break;
case 121: // Storm — channel Lightning on Power play
    effects.add_power(121, power_trigger::ON_POWER_PLAY, power_effect::CHANNEL_LIGHTNING, value);
    break;
case 122: // Static Discharge — channel Lightning when hit
    effects.add_power(122, power_trigger::ON_HIT, power_effect::CHANNEL_LIGHTNING, value);
    break;
case 123: // Electrodynamics
    lightning_hits_all = true;
    for(int i = 0; i < value; ++i) channel_orb(orb_type::LIGHTNING);
    break;
case 124: // Thunder Strike
{
    int hits = player->lightning_channeled;
    for(int i = 0; i < hits; ++i) target.take_damage(damage);
    break;
}
case 125: // Hyperbeam
    target.take_damage(damage);
    focus -= value2;
    break;
case 126: // Meteor Strike
    target.take_damage(damage);
    for(int i = 0; i < value2; ++i) channel_orb(orb_type::PLASMA);
    break;
case 127: // Creative AI — draw 1 card at start of turn (simplified: draw instead of random power)
    effects.add_power(127, power_trigger::TURN_START, power_effect::DRAW_CARDS, value);
    break;
case 128: // Echo Form — first card each turn plays twice
    effects.echo_form = true;
    break;
case 129: // Buffer — prevent next HP loss (upgraded: 2 charges)
    effects.buffer_charges += upgraded ? 2 : 1;
    break;
case 130: // Machine Learning — draw 1 extra at start of turn
    effects.add_power(130, power_trigger::TURN_START, power_effect::DRAW_CARDS, value);
    break;
