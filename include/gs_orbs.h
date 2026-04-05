#ifndef GS_ORBS_H
#define GS_ORBS_H

// ============================================================
// Defect Orb System — channel, evoke, passive logic
// ============================================================
// This file is included directly inside combat_state in gs_combat_state.h.
// It has access to all combat_state members (orbs, orb_count, orb_slots,
// focus, loop_bonus, lightning_hits_all, enemies, num_enemies, energy, etc.)
// ============================================================

// Channel an orb into the next available slot.
// If full, evoke the front orb first and shift others forward.
void channel_orb(orb_type type)
{
    if(orb_count >= orb_slots)
    {
        evoke_orb(0, 1);
        for(int i = 0; i < orb_count - 1; ++i)
            orbs[i] = orbs[i + 1];
        orbs[orb_count - 1].clear();
        orb_count--;
    }

    if(orb_count < orb_slots)
    {
        orbs[orb_count].type = type;
        orbs[orb_count].dark_damage = (type == orb_type::DARK) ? 6 : 0;
        orb_count++;
    }

    if(type == orb_type::LIGHTNING)
        player->lightning_channeled++;
}

// Evoke orb at index, multiplier times (e.g. Dualcast = 2).
void evoke_orb(int index, int multiplier)
{
    if(index < 0 || index >= orb_count) return;
    orb_state& orb = orbs[index];

    for(int m = 0; m < multiplier; ++m)
    {
        switch(orb.type)
        {
        case orb_type::LIGHTNING:
        {
            int dmg = 8 + focus;
            if(dmg < 0) dmg = 0;
            if(lightning_hits_all)
            {
                for(int i = 0; i < num_enemies; ++i)
                    if(enemies[i].alive) enemies[i].take_damage(dmg, false);
            }
            else
            {
                int alive = alive_enemy_count();
                if(alive > 0)
                {
                    int pick = random->next_int(alive);
                    int count = 0;
                    for(int i = 0; i < num_enemies; ++i)
                    {
                        if(enemies[i].alive)
                        {
                            if(count == pick) { enemies[i].take_damage(dmg, false); break; }
                            count++;
                        }
                    }
                }
            }
            break;
        }
        case orb_type::FROST:
        {
            int blk = 5 + focus;
            if(blk < 0) blk = 0;
            player_status.block += blk;
            break;
        }
        case orb_type::DARK:
        {
            int dmg = orb.dark_damage;
            int lowest_idx = -1;
            int lowest_hp = 9999;
            for(int i = 0; i < num_enemies; ++i)
            {
                if(enemies[i].alive && enemies[i].hp < lowest_hp)
                {
                    lowest_hp = enemies[i].hp;
                    lowest_idx = i;
                }
            }
            if(lowest_idx >= 0)
                enemies[lowest_idx].take_damage(dmg, false);
            break;
        }
        case orb_type::PLASMA:
            energy += 2;
            break;
        default:
            break;
        }
    }
}

// Trigger passive orb effects (called at end of player turn).
void trigger_orb_passives()
{
    for(int i = 0; i < orb_count; ++i)
    {
        int times = (i == 0) ? (1 + loop_bonus) : 1;
        for(int t = 0; t < times; ++t)
        {
            switch(orbs[i].type)
            {
            case orb_type::LIGHTNING:
            {
                int dmg = 3 + focus;
                if(dmg < 0) dmg = 0;
                if(lightning_hits_all)
                {
                    for(int e = 0; e < num_enemies; ++e)
                        if(enemies[e].alive) enemies[e].take_damage(dmg, false);
                }
                else
                {
                    int alive = alive_enemy_count();
                    if(alive > 0)
                    {
                        int pick = random->next_int(alive);
                        int count = 0;
                        for(int e = 0; e < num_enemies; ++e)
                        {
                            if(enemies[e].alive)
                            {
                                if(count == pick) { enemies[e].take_damage(dmg, false); break; }
                                count++;
                            }
                        }
                    }
                }
                break;
            }
            case orb_type::FROST:
            {
                int blk = 2 + focus;
                if(blk < 0) blk = 0;
                player_status.block += blk;
                break;
            }
            case orb_type::DARK:
            {
                int gain = 6 + focus;
                if(gain < 0) gain = 0;
                orbs[i].dark_damage += gain;
                break;
            }
            case orb_type::PLASMA:
                energy += 1;
                break;
            default:
                break;
            }
        }
    }
}

void reset_orbs()
{
    for(int i = 0; i < MAX_ORB_SLOTS; ++i)
        orbs[i].clear();
    orb_slots = BASE_ORB_SLOTS;
    orb_count = 0;
    focus = 0;
    loop_bonus = 0;
    lightning_hits_all = false;
    player->lightning_channeled = 0;
}

#endif // GS_ORBS_H
