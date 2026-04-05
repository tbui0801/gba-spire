#ifndef GS_COMBAT_EFFECTS_H
#define GS_COMBAT_EFFECTS_H

#include "bn_vector.h"

namespace gs
{

// ============================================================
// When does this power trigger?
// ============================================================
enum class power_trigger
{
    TURN_START,         // start of player turn
    TURN_END,           // end of player turn (before discard)
    ON_CARD_PLAY,       // after any card is played
    ON_POWER_PLAY,      // after a Power card is played
    ON_ATTACK_PLAY,     // after an Attack card is played
    ON_HIT,             // when player takes damage from enemy
    ON_HP_LOSS_CARD,    // when player loses HP from own card (Offering, etc.)
};

// ============================================================
// What does the power do when triggered?
// ============================================================
enum class power_effect
{
    // Stat changes
    GAIN_STRENGTH,      // +value Strength
    GAIN_DEXTERITY,     // +value Dexterity
    GAIN_BLOCK,         // +value Block

    // Damage
    DEAL_DAMAGE_ALL,    // deal value damage to ALL enemies
    DEAL_DAMAGE_BACK,   // deal value damage back to attacker (on hit)

    // Status
    APPLY_POISON_ALL,   // apply value Poison to ALL enemies

    // Cards
    DRAW_CARDS,         // draw value cards

    // Defect
    CHANNEL_LIGHTNING,  // channel value Lightning orbs

    // HP
    LOSE_HP,            // lose value HP (for Combust, Wraith Form dex loss)

    // Compound: lose HP AND deal damage (Combust)
    COMBUST,            // lose value HP, deal value2 to ALL

    // Dexterity loss (Wraith Form)
    LOSE_DEXTERITY,     // lose value Dexterity
};

// ============================================================
// A single active power effect
// ============================================================
struct active_power
{
    int card_id;            // which card created this (for UI/debugging)
    power_trigger trigger;
    power_effect effect;
    int value;
    int value2;             // for compound effects (e.g., Combust)
};

constexpr int MAX_ACTIVE_POWERS = 12;

// ============================================================
// All combat-level effects that persist between turns
// ============================================================
struct combat_effects
{
    // --- Generic power system ---
    bn::vector<active_power, MAX_ACTIVE_POWERS> active_powers;

    // --- Temporary per-turn effects (clear at end of turn) ---
    int temp_strength = 0;      // from Flex — removed at end of turn
    int temp_dexterity = 0;     // future use

    // --- Special mechanics (too unique for generic system) ---
    int buffer_charges = 0;     // Buffer: prevent next N HP losses
    bool echo_form = false;     // Echo Form: first card each turn plays twice
    bool phantasmal = false;    // Phantasmal Killer: double damage next turn
    bool retain_block = false;  // Blur: don't clear block next turn
    int carried_energy = 0;     // Ice Cream: energy carried over from last turn

    // --- Poison tracking per enemy is on enemy_state ---

    void clear()
    {
        active_powers.clear();
        temp_strength = 0;
        temp_dexterity = 0;
        buffer_charges = 0;
        echo_form = false;
        phantasmal = false;
        retain_block = false;
        carried_energy = 0;
    }

    // Register a new active power
    void add_power(int card_id, power_trigger trigger, power_effect effect,
                   int value, int value2 = 0)
    {
        if(!active_powers.full())
        {
            active_powers.push_back({card_id, trigger, effect, value, value2});
        }
    }

    // Check if a power from a specific card is already active
    // (prevents stacking duplicate powers like Inflame played twice)
    bool has_power_from(int card_id) const
    {
        for(const auto& p : active_powers)
        {
            if(p.card_id == card_id) return true;
        }
        return false;
    }
};

} // namespace gs

#endif // GS_COMBAT_EFFECTS_H
