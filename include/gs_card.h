#ifndef GS_CARD_H
#define GS_CARD_H

#include "bn_string_view.h"
#include "bn_array.h"

namespace gs
{

// ============================================================
// Card types and enums
// ============================================================

enum class card_type   { ATTACK, SKILL, POWER, STATUS, CURSE };
enum class card_rarity { COMMON, UNCOMMON, RARE, BASIC, SPECIAL };
enum class card_class  { IRONCLAD, SILENT, DEFECT, NEUTRAL };

// Targeting mode for cards
enum class card_target { NONE, ENEMY, ALL_ENEMIES, RANDOM };

struct card_def
{
    int id;
    const char* name;
    int cost;               // -1 = X (costs all energy)
    card_type type;
    card_rarity rarity;
    card_class card_char;
    int value;              // primary effect (damage, block, etc.)
    int value2;             // secondary effect (hits, status amount, etc.)
    const char* description;
};

// ============================================================
// Card counts and ranges
// ============================================================

constexpr int IRONCLAD_CARD_COUNT = 45;   // IDs 0-44
constexpr int SILENT_CARD_START   = 45;
constexpr int SILENT_CARD_COUNT   = 43;   // IDs 45-87
constexpr int DEFECT_CARD_START   = 88;
constexpr int DEFECT_CARD_COUNT   = 43;   // IDs 88-130

// Status/Curse cards (not in any character pool)
constexpr int STATUS_CARD_START   = 131;
constexpr int WOUND_CARD          = 131;  // Unplayable, 0 cost
constexpr int DAZED_CARD          = 132;  // Unplayable, 0 cost (Ethereal)
constexpr int BURN_CARD           = 133;  // Unplayable, take 2 damage at end of turn
constexpr int VOID_CARD           = 134;  // Unplayable, lose 1 energy when drawn
constexpr int CARD_COUNT          = 135;

// ============================================================
// Card database — each character's cards are in their own file
// ============================================================

constexpr card_def card_database[CARD_COUNT] = {
#include "gs_cards_ironclad.h"
#include "gs_cards_silent.h"
#include "gs_cards_defect.h"
// Status/Curse cards (id, name, cost, type, rarity, class, value, value2, description)
{131, "Wound",  99, card_type::STATUS, card_rarity::COMMON, card_class::NEUTRAL, 0, 0, "Unplayable."},
{132, "Dazed",  99, card_type::STATUS, card_rarity::COMMON, card_class::NEUTRAL, 0, 0, "Unplayable. Ethereal."},
{133, "Burn",   99, card_type::STATUS, card_rarity::COMMON, card_class::NEUTRAL, 2, 0, "Unplayable. Take 2 dmg EOT."},
{134, "Void",   99, card_type::STATUS, card_rarity::COMMON, card_class::NEUTRAL, 0, 0, "Unplayable. Lose 1 energy."},
};

// ============================================================
// Lookup
// ============================================================

inline const card_def& get_card(int id)
{
    return card_database[id];
}

// Returns the targeting mode for a card.
// ENEMY = single target (needs target selection in multi-enemy fights)
// ALL_ENEMIES = hits all enemies (no targeting needed)
// RANDOM = random target(s) (no targeting needed)
// NONE = self/buff/skill/power (no enemy targeting needed)
inline card_target get_card_target(int card_id)
{
    // AOE attacks
    switch(card_id)
    {
    case  3: return card_target::ALL_ENEMIES;  // Cleave
    case 13: return card_target::ALL_ENEMIES;  // Thunderclap
    case 23: return card_target::ALL_ENEMIES;  // Whirlwind
    case 41: return card_target::ALL_ENEMIES;  // Reaper
    case 80: return card_target::ALL_ENEMIES;  // Die Die Die
    case 96: return card_target::ALL_ENEMIES;  // Sweeping Beam
    case 10: return card_target::RANDOM;       // Sword Boomerang
    // Poison/debuff skills that target one enemy
    case 31: return card_target::ENEMY;        // Disarm
    case 63: return card_target::ENEMY;        // Deadly Poison
    case 69: return card_target::ENEMY;        // Catalyst
    case 86: return card_target::ENEMY;        // Corpse Explode
    default: break;
    }

    // Non-attacks = no enemy targeting (self-buff, block, draw, etc.)
    const card_def& card = get_card(card_id);
    if(card.type != card_type::ATTACK)
        return card_target::NONE;

    // All other attacks are single-target
    return card_target::ENEMY;
}

} // namespace gs

#endif // GS_CARD_H
