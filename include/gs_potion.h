#ifndef GS_POTION_H
#define GS_POTION_H

#include "bn_vector.h"

namespace gs
{

enum class potion_effect
{
    HEAL_HP,
    GAIN_BLOCK,
    GAIN_STRENGTH,
    GAIN_DEXTERITY,
    GAIN_ENERGY,
    DRAW_CARDS,
    DAMAGE_ENEMY,
    DAMAGE_ALL,
    APPLY_VULNERABLE,
    APPLY_WEAK,
};

struct potion_def
{
    int id;
    const char* name;
    const char* description;
    potion_effect effect;
    int value;
};

constexpr int POTION_COUNT = 10;

constexpr potion_def potion_database[POTION_COUNT] = {
    { 0, "Blood Potion",    "Heal 20 HP.",
        potion_effect::HEAL_HP, 20},
    { 1, "Block Potion",    "Gain 12 Block.",
        potion_effect::GAIN_BLOCK, 12},
    { 2, "Strength Potion", "+2 Strength this combat.",
        potion_effect::GAIN_STRENGTH, 2},
    { 3, "Dex Potion",      "+2 Dexterity this combat.",
        potion_effect::GAIN_DEXTERITY, 2},
    { 4, "Energy Potion",   "Gain 2 Energy.",
        potion_effect::GAIN_ENERGY, 2},
    { 5, "Swift Potion",    "Draw 3 cards.",
        potion_effect::DRAW_CARDS, 3},
    { 6, "Fire Potion",     "Deal 20 damage.",
        potion_effect::DAMAGE_ENEMY, 20},
    { 7, "Explosive Potion","Deal 10 dmg to ALL.",
        potion_effect::DAMAGE_ALL, 10},
    { 8, "Fear Potion",     "Apply 3 Vulnerable.",
        potion_effect::APPLY_VULNERABLE, 3},
    { 9, "Weak Potion",     "Apply 3 Weak.",
        potion_effect::APPLY_WEAK, 3},
};

inline const potion_def& get_potion(int id)
{
    return potion_database[id];
}

constexpr int MAX_POTIONS = 3;
constexpr int NO_POTION = -1;

// Returns true if this potion targets a single enemy (needs target selection)
inline bool potion_needs_target(int potion_id)
{
    if(potion_id < 0 || potion_id >= POTION_COUNT) return false;
    switch(potion_database[potion_id].effect)
    {
    case potion_effect::DAMAGE_ENEMY:
    case potion_effect::APPLY_VULNERABLE:
    case potion_effect::APPLY_WEAK:
        return true;
    default:
        return false;
    }
}

// Returns true if this potion can be used outside combat (on the map)
inline bool potion_usable_on_map(int potion_id)
{
    if(potion_id < 0 || potion_id >= POTION_COUNT) return false;
    return potion_database[potion_id].effect == potion_effect::HEAL_HP;
}

} // namespace gs

#endif
