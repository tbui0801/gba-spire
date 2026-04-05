#ifndef GS_RELIC_H
#define GS_RELIC_H

#include "bn_vector.h"

namespace gs
{

// When the relic triggers
enum class relic_trigger
{
    PASSIVE,            // always active (checked manually)
    ON_COMBAT_START,    // at start of each combat
    ON_TURN_START,      // at start of each player turn
    ON_CARD_PLAY,       // when any card is played
    ON_ATTACK_PLAY,     // when an attack card is played
    ON_SKILL_PLAY,      // when a skill card is played
    ON_KILL,            // when an enemy dies
    ON_COMBAT_END,      // at end of combat
    ON_EXHAUST,         // when a card is exhausted
    ON_DISCARD,         // when a card is discarded from hand
    ON_PICKUP,          // one-time effect when relic is obtained
};

// What the relic does
enum class relic_effect
{
    HEAL_HP,            // restore value HP
    GAIN_BLOCK,         // gain value block
    GAIN_STRENGTH,      // gain value strength
    GAIN_DEXTERITY,     // gain value dexterity
    GAIN_ENERGY,        // gain value energy
    DRAW_CARDS,         // draw value cards
    GAIN_MAX_HP,        // increase max HP by value
    GAIN_GOLD,          // gain value gold
    BONUS_DAMAGE,       // deal value extra damage
    HEAL_PERCENT,       // heal value% of max HP
    SPECIAL,            // custom logic in apply_relics
};

// Rarity tiers — determines where relics can appear
enum class relic_rarity
{
    STARTER,    // given at game start (Burning Blood, Ring of Snake, Cracked Core)
    COMMON,     // found in treasure rooms, shops, Neow, events
    UNCOMMON,   // found in treasure rooms, shops, Neow, elite rewards
    RARE,       // boss rewards, rare treasure rooms
    BOSS,       // only from boss reward screen (powerful with a downside)
    SHOP,       // only available in shops
    EVENT,      // only from specific events (not in random pools)
};

struct relic_def
{
    int id;
    const char* name;
    const char* description;
    relic_trigger trigger;
    relic_effect effect;
    int value;
    relic_rarity rarity;
};

constexpr int RELIC_COUNT = 75;

constexpr relic_def relic_database[RELIC_COUNT] = {
    // ============================================================
    // STARTER RELICS (0-2) — one per character
    // ============================================================
    { 0, "Burning Blood",  "Heal 6 HP after combat.",
        relic_trigger::ON_COMBAT_END, relic_effect::HEAL_HP, 6,
        relic_rarity::STARTER},
    { 1, "Ring of Snake",  "Draw 2 extra on turn 1.",
        relic_trigger::ON_COMBAT_START, relic_effect::DRAW_CARDS, 2,
        relic_rarity::STARTER},
    { 2, "Cracked Core",  "Channel 1 Lightning at start.",
        relic_trigger::ON_COMBAT_START, relic_effect::SPECIAL, 1,
        relic_rarity::STARTER},

    // ============================================================
    // COMMON RELICS (3-19)
    // ============================================================
    { 3, "Vajra",          "+1 Strength at combat start.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_STRENGTH, 1,
        relic_rarity::COMMON},
    { 4, "Oddly Smooth Stone", "+1 Dexterity at combat start.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_DEXTERITY, 1,
        relic_rarity::COMMON},
    { 5, "Bag of Marbles", "Enemies start Vulnerable 1.",
        relic_trigger::ON_COMBAT_START, relic_effect::SPECIAL, 1,
        relic_rarity::COMMON},
    { 6, "Anchor",         "Start combat with 10 Block.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_BLOCK, 10,
        relic_rarity::COMMON},
    { 7, "Lantern",        "+1 Energy on turn 1.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::COMMON},
    { 8, "Blood Vial",     "Heal 2 HP at start of combat.",
        relic_trigger::ON_COMBAT_START, relic_effect::HEAL_HP, 2,
        relic_rarity::COMMON},
    { 9, "Orichalcum",    "No Block? Gain 6 at turn end.",
        relic_trigger::PASSIVE, relic_effect::GAIN_BLOCK, 6,
        relic_rarity::COMMON},
    {10, "Bag of Prep",   "Draw 2 extra on turn 1.",
        relic_trigger::ON_COMBAT_START, relic_effect::DRAW_CARDS, 2,
        relic_rarity::COMMON},
    {11, "Happy Flower",  "Every 3 turns: +1 Energy.",
        relic_trigger::ON_TURN_START, relic_effect::SPECIAL, 3,
        relic_rarity::COMMON},
    {12, "Centennial Puzzle", "First hit: draw 3 cards.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 3,
        relic_rarity::COMMON},
    {13, "Bronze Scales", "When hit: deal 3 dmg back.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 3,
        relic_rarity::COMMON},
    {14, "Juzu Bracelet", "No monsters in ? rooms.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::COMMON},
    {15, "Maw Bank",      "Gain 12 gold per non-shop.",
        relic_trigger::PASSIVE, relic_effect::GAIN_GOLD, 12,
        relic_rarity::COMMON},
    {16, "Toy Ornithopter","Potions heal 5 extra HP.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 5,
        relic_rarity::COMMON},
    {17, "Boot",          "Weak attacks deal min 5 dmg.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 5,
        relic_rarity::COMMON},
    {18, "Meal Ticket",   "Heal 15 HP at shops.",
        relic_trigger::PASSIVE, relic_effect::HEAL_HP, 15,
        relic_rarity::COMMON},
    {19, "Whetstone",     "Upgrade 2 random Attacks.",
        relic_trigger::ON_PICKUP, relic_effect::SPECIAL, 2,
        relic_rarity::COMMON},

    // ============================================================
    // UNCOMMON RELICS (20-39)
    // ============================================================
    {20, "Pen Nib",        "Every 10 attacks: double dmg.",
        relic_trigger::ON_ATTACK_PLAY, relic_effect::SPECIAL, 10,
        relic_rarity::UNCOMMON},
    {21, "Meat on Bone",   "End combat <50%: heal 12.",
        relic_trigger::ON_COMBAT_END, relic_effect::SPECIAL, 12,
        relic_rarity::UNCOMMON},
    {22, "Ornamental Fan",  "Every 3 cards: gain 4 Block.",
        relic_trigger::ON_CARD_PLAY, relic_effect::GAIN_BLOCK, 4,
        relic_rarity::UNCOMMON},
    {23, "Kunai",          "Every 3 attacks: +1 Dex.",
        relic_trigger::ON_ATTACK_PLAY, relic_effect::GAIN_DEXTERITY, 1,
        relic_rarity::UNCOMMON},
    {24, "Shuriken",       "Every 3 attacks: +1 Str.",
        relic_trigger::ON_ATTACK_PLAY, relic_effect::GAIN_STRENGTH, 1,
        relic_rarity::UNCOMMON},
    {25, "Tough Bandages", "On Discard: gain 3 Block.",
        relic_trigger::ON_DISCARD, relic_effect::GAIN_BLOCK, 3,
        relic_rarity::UNCOMMON},
    {26, "Letter Opener", "Every 3 skills: 5 dmg to ALL.",
        relic_trigger::ON_SKILL_PLAY, relic_effect::SPECIAL, 5,
        relic_rarity::UNCOMMON},
    {27, "Horn Cleat",    "Turn 2: gain 14 Block.",
        relic_trigger::ON_TURN_START, relic_effect::SPECIAL, 14,
        relic_rarity::UNCOMMON},
    {28, "Nunchaku",      "Every 10 attacks: +1 Energy.",
        relic_trigger::ON_ATTACK_PLAY, relic_effect::SPECIAL, 10,
        relic_rarity::UNCOMMON},
    {29, "Snecko Skull",  "Poison +1 per poison card.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 1,
        relic_rarity::UNCOMMON},
    {30, "Thread & Needle", "Start with 4 Plated Armor.",
        relic_trigger::ON_COMBAT_START, relic_effect::SPECIAL, 4,
        relic_rarity::UNCOMMON},
    {31, "Gremlin Horn",  "On kill: +1 Energy, draw 1.",
        relic_trigger::ON_KILL, relic_effect::SPECIAL, 1,
        relic_rarity::UNCOMMON},
    {32, "Mercury Hourglass", "Deal 3 dmg ALL at turn start.",
        relic_trigger::ON_TURN_START, relic_effect::SPECIAL, 3,
        relic_rarity::UNCOMMON},
    {33, "Mummified Hand", "Play Power: random card 0 cost.",
        relic_trigger::ON_CARD_PLAY, relic_effect::SPECIAL, 0,
        relic_rarity::UNCOMMON},
    {34, "Singing Bowl",  "+2 Max HP on card skip.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 2,
        relic_rarity::UNCOMMON},
    {35, "Eternal Feather","Per 5 cards: heal 3 post-combat.",
        relic_trigger::ON_COMBAT_END, relic_effect::SPECIAL, 3,
        relic_rarity::UNCOMMON},
    {36, "Pantograph",    "Heal 25 HP at boss start.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 25,
        relic_rarity::UNCOMMON},
    {37, "Gambling Chip", "Discard & redraw on turn 1.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::UNCOMMON},
    {38, "Sundial",       "Every 3 shuffles: +2 Energy.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 2,
        relic_rarity::UNCOMMON},
    {39, "Pocketwatch",   "Play <3 cards: draw 3 next turn.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 3,
        relic_rarity::UNCOMMON},

    // ============================================================
    // RARE RELICS (40-54) — powerful effects
    // ============================================================
    {40, "Dead Branch",    "On Exhaust: add random card.",
        relic_trigger::ON_EXHAUST, relic_effect::SPECIAL, 1,
        relic_rarity::RARE},
    {41, "Ice Cream",     "Energy carries over turns.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::RARE},
    {42, "Tungsten Rod",  "Lose 1 less HP from all sources.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 1,
        relic_rarity::RARE},
    {43, "Torii",         "Dmg <= 5 reduced to 1.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 5,
        relic_rarity::RARE},
    {44, "Incense Burner","Every 6 turns: Intangible.",
        relic_trigger::ON_TURN_START, relic_effect::SPECIAL, 6,
        relic_rarity::RARE},
    {45, "Lizard Tail",   "Die? Heal to 50% once.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 50,
        relic_rarity::RARE},
    {46, "Bird-Faced Urn","Play Power: heal 2.",
        relic_trigger::ON_CARD_PLAY, relic_effect::SPECIAL, 2,
        relic_rarity::RARE},
    {47, "Calipers",      "Lose only 15 Block per turn.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 15,
        relic_rarity::RARE},
    {48, "Mango",         "+14 Max HP on pickup.",
        relic_trigger::ON_PICKUP, relic_effect::GAIN_MAX_HP, 14,
        relic_rarity::RARE},
    {49, "Pear",          "+10 Max HP on pickup.",
        relic_trigger::ON_PICKUP, relic_effect::GAIN_MAX_HP, 10,
        relic_rarity::RARE},
    {50, "Strawberry",    "+7 Max HP on pickup.",
        relic_trigger::ON_PICKUP, relic_effect::GAIN_MAX_HP, 7,
        relic_rarity::RARE},
    {51, "Girya",         "Rest site: +1 Str (max 3).",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 1,
        relic_rarity::RARE},
    {52, "Peace Pipe",    "Rest site: remove a card.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::RARE},
    {53, "Shovel",        "Rest site: dig for a relic.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::RARE},
    {54, "Neow's Lament", "First 3 fights: enemies 1 HP.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 3,
        relic_rarity::EVENT},

    // ============================================================
    // BOSS RELICS (55-67) — very powerful, sometimes with downsides
    // ============================================================
    {55, "Black Star",    "Elites drop extra relic.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::BOSS},
    {56, "Cursed Key",    "+1 Energy. Chests give Curse.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {57, "Ectoplasm",     "+1 Energy. Can't gain gold.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {58, "Runic Pyramid", "Keep hand between turns.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::BOSS},
    {59, "Snecko Eye",    "Draw 2 extra. Randomize costs.",
        relic_trigger::ON_COMBAT_START, relic_effect::SPECIAL, 2,
        relic_rarity::BOSS},
    {60, "Velvet Choker", "+1 Energy. 6 cards per turn.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {61, "Sozu",          "+1 Energy. Can't get potions.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {62, "Philosopher Stone", "+1 Energy. Enemies +1 Str.",
        relic_trigger::ON_COMBAT_START, relic_effect::SPECIAL, 1,
        relic_rarity::BOSS},
    {63, "Fusion Hammer", "+1 Energy. Can't Smith.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {64, "Runic Dome",    "+1 Energy. Can't see intent.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {65, "Coffee Dripper", "+1 Energy. Can't Rest.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {66, "Busted Crown",  "+1 Energy. 2 fewer card choices.",
        relic_trigger::ON_COMBAT_START, relic_effect::GAIN_ENERGY, 1,
        relic_rarity::BOSS},
    {67, "Mark of Pain",  "+1 Energy. 2 Wounds in deck.",
        relic_trigger::ON_COMBAT_START, relic_effect::SPECIAL, 1,
        relic_rarity::BOSS},

    // ============================================================
    // SHOP RELICS (68-71) — only available in shops
    // ============================================================
    {68, "Membership Card","25% off at shops.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 25,
        relic_rarity::SHOP},
    {69, "Smiling Mask",  "Card removal costs 50g.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 50,
        relic_rarity::SHOP},
    {70, "The Courier",   "Shops have more items.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 0,
        relic_rarity::SHOP},
    {71, "Lee's Waffle",  "+7 Max HP. Heal to full.",
        relic_trigger::ON_PICKUP, relic_effect::SPECIAL, 7,
        relic_rarity::SHOP},

    // ============================================================
    // EVENT RELICS (72-74) — from specific events or Neow
    // ============================================================
    {72, "Tiny House",    "+1 of everything.",
        relic_trigger::ON_PICKUP, relic_effect::SPECIAL, 1,
        relic_rarity::EVENT},
    {73, "War Paint",     "Upgrade 2 random Skills.",
        relic_trigger::ON_PICKUP, relic_effect::SPECIAL, 2,
        relic_rarity::COMMON},
    {74, "Golden Idol",   "+25% more gold from combat.",
        relic_trigger::PASSIVE, relic_effect::SPECIAL, 25,
        relic_rarity::EVENT},
};

inline const relic_def& get_relic(int id)
{
    if(id < 0 || id >= RELIC_COUNT) return relic_database[0];
    return relic_database[id];
}

constexpr int MAX_RELICS = 15;

// Helper: get all relic IDs of a given rarity
inline int get_relics_by_rarity(relic_rarity rarity, int* out, int max_out)
{
    int count = 0;
    for(int i = 0; i < RELIC_COUNT && count < max_out; ++i)
    {
        if(relic_database[i].rarity == rarity)
            out[count++] = i;
    }
    return count;
}

} // namespace gs

#endif
