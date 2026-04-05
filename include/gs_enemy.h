#ifndef GS_ENEMY_H
#define GS_ENEMY_H

#include "gs_rng.h"

namespace gs
{

// Enemy intent - what they plan to do this turn (shown to player)
enum class enemy_intent
{
    ATTACK,
    DEFEND,
    BUFF,
    ATTACK_DEFEND,
    DEBUFF,
    ATTACK_DEBUFF,
    UNKNOWN
};

// Enemy types
enum class enemy_type
{
    // === Act 1 Normal ===
    JAW_WORM,
    CULTIST,
    LOUSE_RED,
    LOUSE_GREEN,
    FUNGI_BEAST,
    SMALL_SLIME,

    // === Act 1 Elite ===
    GREMLIN_NOB,
    LAGAVULIN,
    SENTRY,

    // === Act 1 Boss ===
    SLIME_BOSS,
    THE_GUARDIAN,
    HEXAGHOST,

    // === Act 2 Normal ===
    CHOSEN,
    BYRD,
    SPHERIC_GUARDIAN,
    SNECKO,
    BOOK_OF_STABBING,
    SHELLED_PARASITE,

    // === Act 2 Elite ===
    GREMLIN_LEADER,
    SLAVERS,         // uses as "Taskmaster" type
    BOOK_OF_STABBING_ELITE,

    // === Act 2 Boss ===
    CHAMP,
    COLLECTOR,
    AUTOMATON,

    // === Act 3 Normal ===
    REPTOMANCER,
    WRITHING_MASS,
    GIANT_HEAD,
    TRANSIENT,
    NEMESIS,
    ORB_WALKER,

    // === Act 3 Boss ===
    AWAKENED_ONE,
    TIME_EATER,
    DONU,
    DECA,

    ENEMY_TYPE_COUNT
};

// Static enemy definition
struct enemy_def
{
    const char* name;
    int base_hp_min;
    int base_hp_max;
    int base_attack;
    int base_block;
};

// Enemy definitions table — indexed by enemy_type
constexpr enemy_def enemy_defs[static_cast<int>(enemy_type::ENEMY_TYPE_COUNT)] = {
    // === Act 1 Normal ===
    // name,              hp_min, hp_max, atk, blk
    {"Jaw Worm",          40,     44,     11,  6},   // JAW_WORM
    {"Cultist",           48,     54,     6,   0},    // CULTIST
    {"Red Louse",         10,     15,     5,   0},    // LOUSE_RED
    {"Green Louse",       11,     17,     5,   0},    // LOUSE_GREEN
    {"Fungi Beast",       22,     28,     6,   0},    // FUNGI_BEAST
    {"Small Slime",       8,      14,     4,   0},    // SMALL_SLIME

    // === Act 1 Elite ===
    {"Gremlin Nob",       106,    111,    14,  0},    // GREMLIN_NOB (real HP)
    {"Lagavulin",         109,    111,    18,  8},    // LAGAVULIN
    {"Sentry",            38,     42,     9,   0},    // SENTRY

    // === Act 1 Boss ===
    {"Slime Boss",        140,    140,    35,  0},    // SLIME_BOSS
    {"The Guardian",      240,    240,    32,  0},    // THE_GUARDIAN
    {"Hexaghost",         250,    250,    6,   0},    // HEXAGHOST

    // === Act 2 Normal ===
    {"Chosen",            95,     99,     12,  0},    // CHOSEN
    {"Byrd",              25,     31,     1,   0},    // BYRD
    {"Spheric Guardian",  20,     20,     10,  25},   // SPHERIC_GUARDIAN
    {"Snecko",            114,    120,    15,  0},    // SNECKO
    {"Book of Stabbing",  160,    162,    6,   0},    // BOOK_OF_STABBING
    {"Shelled Parasite",  68,     72,     18,  0},    // SHELLED_PARASITE

    // === Act 2 Elite ===
    {"Gremlin Leader",    140,    148,    0,   0},    // GREMLIN_LEADER
    {"Taskmaster",        64,     68,     15,  0},    // SLAVERS
    {"Book of Stabbing",  160,    162,    6,   0},    // BOOK_OF_STABBING_ELITE (same stats)

    // === Act 2 Boss ===
    {"The Champ",         420,    420,    18,  15},   // CHAMP
    {"The Collector",     282,    282,    14,  0},    // COLLECTOR
    {"Bronze Automaton",  300,    300,    7,   9},    // AUTOMATON

    // === Act 3 Normal ===
    {"Reptomancer",       180,    190,    12,  0},    // REPTOMANCER
    {"Writhing Mass",     160,    160,    15,  0},    // WRITHING_MASS
    {"Giant Head",        500,    500,    13,  0},    // GIANT_HEAD
    {"Transient",         999,    999,    30,  0},    // TRANSIENT
    {"Nemesis",           185,    185,    7,   0},    // NEMESIS
    {"Orb Walker",        90,     96,     15,  0},    // ORB_WALKER

    // === Act 3 Boss ===
    {"Awakened One",      300,    300,    20,  0},    // AWAKENED_ONE
    {"Time Eater",        456,    456,    8,   0},    // TIME_EATER
    {"Donu",              250,    250,    10,  0},    // DONU
    {"Deca",              250,    250,    10,  12},   // DECA
};

// Runtime enemy state during combat
struct enemy_state
{
    enemy_type type = enemy_type::JAW_WORM;
    int hp = 0;
    int max_hp = 0;
    int block = 0;
    int strength = 0;
    int vulnerable = 0;
    int weak = 0;
    int poison = 0;
    enemy_intent intent = enemy_intent::UNKNOWN;
    int intent_damage = 0;
    int intent_hits = 1;        // multi-hit attacks show NxM
    int turn_count = 0;
    bool alive = true;

    // Move history: last 3 moves (0=attack, 1=defend, 2=buff, 3=debuff, 4=special)
    int last_move = -1;
    int last_move2 = -1;

    // Special state flags
    int metallicize = 0;        // gain block at end of turn
    bool enraged = false;       // Gremlin Nob: +2 str when player plays skill
    int mode_shift_hp = 0;      // Guardian: HP threshold for mode shift
    bool defensive_mode = false; // Guardian: in defensive mode
    int ritual_amount = 0;      // Cultist: strength gain per turn
    int curl_up_block = 0;      // Louse: block gained when first attacked
    bool activated = false;      // Hexaghost: has activated
    int phase = 0;              // generic phase counter for complex AI
    int stab_count = 0;         // Book of Stabbing: increases over time

    void init(enemy_type t, rng& random)
    {
        type = t;
        const enemy_def& def = enemy_defs[static_cast<int>(t)];
        max_hp = random.next_range(def.base_hp_min, def.base_hp_max);
        hp = max_hp;
        block = 0;
        strength = 0;
        vulnerable = 0;
        weak = 0;
        poison = 0;
        turn_count = 0;
        alive = true;
        last_move = -1;
        last_move2 = -1;
        metallicize = 0;
        enraged = false;
        mode_shift_hp = 0;
        defensive_mode = false;
        ritual_amount = 0;
        curl_up_block = 0;
        activated = false;
        phase = 0;
        stab_count = 0;
        intent_hits = 1;

        // Enemy-specific init
        switch(t)
        {
        case enemy_type::LOUSE_RED:
        case enemy_type::LOUSE_GREEN:
            curl_up_block = random.next_range(3, 7);
            break;
        case enemy_type::THE_GUARDIAN:
            mode_shift_hp = max_hp / 2; // mode shift at 50%
            break;
        case enemy_type::SPHERIC_GUARDIAN:
            block = 25; // starts with Barricade block
            break;
        case enemy_type::BOOK_OF_STABBING:
        case enemy_type::BOOK_OF_STABBING_ELITE:
            stab_count = 3; // starts with 3 multi-stab
            break;
        case enemy_type::TRANSIENT:
            phase = 5; // disappears after 5 turns
            break;
        default: break;
        }

        roll_intent(random);
    }

    void push_move(int move)
    {
        last_move2 = last_move;
        last_move = move;
    }

    // Returns true if the last N moves were all the same
    bool repeated_move(int move, int times) const
    {
        if(times >= 2 && last_move == move && last_move2 == move) return true;
        if(times >= 1 && last_move == move) return true;
        return false;
    }

    // ============================================================
    // AI: Determine what the enemy will do next turn
    // Based on real Slay the Spire move patterns
    // ============================================================
    void roll_intent(rng& random)
    {
        const enemy_def& def = enemy_defs[static_cast<int>(type)];
        intent_hits = 1;

        switch(type)
        {
        // ============================================================
        // ACT 1 NORMAL
        // ============================================================
        case enemy_type::JAW_WORM:
        {
            // Real StS: 75% Chomp(11), 25% Bellow(3str+6blk) on turn 0
            // Then: 45% Chomp, 30% Thrash(7+5blk), 25% Bellow
            // Can't use same move 3x in a row
            if(turn_count == 0)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength; // Chomp
                push_move(0);
            }
            else
            {
                int roll = random.next_int(100);
                if(roll < 45 && !repeated_move(0, 2))
                {
                    // Chomp
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
                else if(roll < 75 && !repeated_move(1, 2))
                {
                    // Thrash: 7 damage + 5 block
                    intent = enemy_intent::ATTACK_DEFEND;
                    intent_damage = 7 + strength;
                    push_move(1);
                }
                else
                {
                    // Bellow: +3 str, +6 block
                    intent = enemy_intent::BUFF;
                    intent_damage = 0;
                    push_move(2);
                }
            }
            break;
        }

        case enemy_type::CULTIST:
        {
            // Real StS: Turn 0 = Incantation (+3 ritual), then Dark Strike(6) every turn
            // Ritual means +3 str at START of each turn after incantation
            if(turn_count == 0)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                ritual_amount = 3;
                push_move(2);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            break;
        }

        case enemy_type::LOUSE_RED:
        {
            // Real StS: 75% Bite(5-7), 25% Grow(+3 str)
            // Can't use same move 3x in a row
            int roll = random.next_int(100);
            if(roll < 75 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = random.next_range(5, 7) + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            break;
        }

        case enemy_type::LOUSE_GREEN:
        {
            // Real StS: 75% Bite(5-7), 25% Spit Web(apply 2 Weak)
            int roll = random.next_int(100);
            if(roll < 75 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = random.next_range(5, 7) + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::DEBUFF;
                intent_damage = 0;
                push_move(3);
            }
            break;
        }

        case enemy_type::FUNGI_BEAST:
        {
            // Fungi Beast: Bite(6) or Grow(+3 str)
            // 60% attack, 40% buff, no 3x repeat
            int roll = random.next_int(100);
            if(roll < 60 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            break;
        }

        case enemy_type::SMALL_SLIME:
        {
            // Small Slime: Tackle(4) or Lick(apply 1 Weak)
            int roll = random.next_int(100);
            if(roll < 60)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::DEBUFF;
                intent_damage = 0;
                push_move(3);
            }
            break;
        }

        // ============================================================
        // ACT 1 ELITE
        // ============================================================
        case enemy_type::GREMLIN_NOB:
        {
            // Real StS: Turn 0 = Bellow (enrage: +2 str whenever player plays a Skill)
            // Then: 33% Rush(14), 33% Skull Bash(6 + apply 2 Vulnerable)
            // Remaining: Rush
            // Can't use same move 3x in a row
            if(turn_count == 0)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                enraged = true;
                push_move(2);
            }
            else
            {
                int roll = random.next_int(100);
                if(roll < 33 && !repeated_move(0, 2))
                {
                    // Skull Bash: 6 + vuln 2
                    intent = enemy_intent::ATTACK_DEBUFF;
                    intent_damage = 6 + strength;
                    push_move(4);
                }
                else
                {
                    // Rush: 14
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
            }
            break;
        }

        case enemy_type::LAGAVULIN:
        {
            // Real StS: Sleeps for 3 turns with 8 metallicize
            // If woken (takes damage while sleeping), starts attacking immediately
            // Awake pattern: Attack(18), Attack(18), Siphon Soul(-1str,-1dex)
            if(turn_count < 3 && !activated)
            {
                intent = enemy_intent::DEFEND;
                intent_damage = 0;
                metallicize = 8;
                push_move(1);
            }
            else
            {
                activated = true;
                metallicize = 0;
                if((turn_count - (activated ? 0 : 3)) % 3 < 2)
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
                else
                {
                    intent = enemy_intent::DEBUFF;
                    intent_damage = 0;
                    push_move(3);
                }
            }
            break;
        }

        case enemy_type::SENTRY:
        {
            // Real StS: Sentries alternate Bolt(9) and Beam(apply 2 Daze to discard)
            // First and third sentry start with Bolt, second starts with Beam
            // We use phase to offset: even phase = bolt, odd = beam
            if(turn_count % 2 == phase % 2)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::DEBUFF;
                intent_damage = 0;
                push_move(3);
            }
            break;
        }

        // ============================================================
        // ACT 1 BOSS
        // ============================================================
        case enemy_type::SLIME_BOSS:
        {
            // Real StS: Slam(35) → Preparing(nothing) → Slam → Preparing...
            // At 50% HP: Split into 2 smaller slimes (we simplify: just get stronger)
            if(turn_count % 2 == 0)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                // Preparing (does nothing, but telegraphs the big slam)
                intent = enemy_intent::UNKNOWN;
                intent_damage = 0;
                push_move(4);
            }
            break;
        }

        case enemy_type::THE_GUARDIAN:
        {
            // Real StS: Offensive Mode → Defensive Mode cycle
            // Offensive: Fierce Bash(32) → Roll Attack(9) → Twin Slam(8x2) → Whirlwind(5x4)
            // At HP threshold: enters Defensive Mode (gains 20 block, Sharp Hide: 3 dmg when attacked)
            // Defensive: Charge Up(9 block) → Roll Attack(9) → back to Offensive
            if(defensive_mode)
            {
                if(phase == 0)
                {
                    intent = enemy_intent::DEFEND;
                    intent_damage = 0;
                    phase = 1;
                    push_move(1);
                }
                else
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = 9 + strength;
                    defensive_mode = false;
                    phase = 0;
                    push_move(0);
                }
            }
            else
            {
                switch(phase)
                {
                case 0: // Fierce Bash
                    intent = enemy_intent::ATTACK;
                    intent_damage = 32 + strength;
                    push_move(0);
                    break;
                case 1: // Roll Attack
                    intent = enemy_intent::ATTACK;
                    intent_damage = 9 + strength;
                    push_move(0);
                    break;
                case 2: // Twin Slam (8x2)
                    intent = enemy_intent::ATTACK;
                    intent_damage = 8 + strength;
                    intent_hits = 2;
                    push_move(0);
                    break;
                case 3: // Whirlwind (5x4)
                    intent = enemy_intent::ATTACK;
                    intent_damage = 5 + strength;
                    intent_hits = 4;
                    push_move(0);
                    break;
                default:
                    phase = -1; // will be incremented to 0
                    intent = enemy_intent::ATTACK;
                    intent_damage = 32 + strength;
                    push_move(0);
                    break;
                }
                phase++;
                if(phase > 3) phase = 0;
            }
            break;
        }

        case enemy_type::HEXAGHOST:
        {
            // Real StS: Turn 0 = Activate (nothing visible)
            // Then cycle: Divider(6x6+) → Inferno(2x6) → Tackle(5x2) → Sear(6)
            if(turn_count == 0)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                activated = true;
                push_move(2);
            }
            else
            {
                int cycle = (turn_count - 1) % 4;
                switch(cycle)
                {
                case 0: // Divider: 6+floor/3 x6
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    intent_hits = 6;
                    push_move(0);
                    break;
                case 1: // Inferno: 2x6
                    intent = enemy_intent::ATTACK;
                    intent_damage = 2 + strength;
                    intent_hits = 6;
                    push_move(0);
                    break;
                case 2: // Tackle: 5x2
                    intent = enemy_intent::ATTACK;
                    intent_damage = 5 + strength;
                    intent_hits = 2;
                    push_move(0);
                    break;
                case 3: // Sear: 6 + burn
                    intent = enemy_intent::ATTACK_DEBUFF;
                    intent_damage = 6 + strength;
                    push_move(4);
                    break;
                }
            }
            break;
        }

        // ============================================================
        // ACT 2 NORMAL
        // ============================================================
        case enemy_type::CHOSEN:
        {
            // Real StS: Turn 0 = Poke(12), Turn 1 = Zap(apply 3 Vulnerable + 2 Weak)
            // Then: 50% Poke, 50% Debilitate(apply 2 Vulnerable)
            if(turn_count == 0)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else if(turn_count == 1)
            {
                intent = enemy_intent::DEBUFF;
                intent_damage = 0;
                push_move(3);
            }
            else
            {
                int roll = random.next_int(100);
                if(roll < 50 && !repeated_move(0, 2))
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
                else
                {
                    intent = enemy_intent::DEBUFF;
                    intent_damage = 0;
                    push_move(3);
                }
            }
            break;
        }

        case enemy_type::BYRD:
        {
            // Byrd: Starts flying. Peck(1x5), Swoop(12), Headbutt(3)
            // Flying: 50% Peck, 25% Swoop, 25% Headbutt
            // Can't repeat 3x
            int roll = random.next_int(100);
            if(roll < 50 && !repeated_move(0, 2))
            {
                // Peck: 1x5
                intent = enemy_intent::ATTACK;
                intent_damage = 1 + strength;
                intent_hits = 5;
                push_move(0);
            }
            else if(roll < 75 && !repeated_move(1, 1))
            {
                // Swoop: 12
                intent = enemy_intent::ATTACK;
                intent_damage = 12 + strength;
                push_move(1);
            }
            else
            {
                // Headbutt: 3
                intent = enemy_intent::ATTACK;
                intent_damage = 3 + strength;
                push_move(4);
            }
            break;
        }

        case enemy_type::SPHERIC_GUARDIAN:
        {
            // Spheric Guardian: Slam(10) → Activate(gain 25 block) → Harden(15 block) cycle
            switch(turn_count % 3)
            {
            case 0:
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
                break;
            case 1:
                intent = enemy_intent::DEFEND;
                intent_damage = 0;
                push_move(1);
                break;
            case 2:
                intent = enemy_intent::ATTACK_DEFEND;
                intent_damage = 10 + strength;
                push_move(4);
                break;
            }
            break;
        }

        case enemy_type::SNECKO:
        {
            // Snecko: Bite(15) or Tail Whip(8 + apply 2 Vulnerable + 2 Weak)
            // 60/40 split, no 3x repeat
            int roll = random.next_int(100);
            if(roll < 60 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::ATTACK_DEBUFF;
                intent_damage = 8 + strength;
                push_move(4);
            }
            break;
        }

        case enemy_type::BOOK_OF_STABBING:
        case enemy_type::BOOK_OF_STABBING_ELITE:
        {
            // Book of Stabbing: Multi-stab (6 x stab_count), stab_count increases each turn
            intent = enemy_intent::ATTACK;
            intent_damage = def.base_attack + strength;
            intent_hits = stab_count;
            push_move(0);
            break;
        }

        case enemy_type::SHELLED_PARASITE:
        {
            // Shelled Parasite: Suck(18 + heal 6) or Double Strike(7x2) or Fell(18)
            int roll = random.next_int(100);
            if(roll < 40 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else if(roll < 70)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = 7 + strength;
                intent_hits = 2;
                push_move(1);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(4);
            }
            break;
        }

        // ============================================================
        // ACT 2 ELITE
        // ============================================================
        case enemy_type::GREMLIN_LEADER:
        {
            // Gremlin Leader: Encourage(+3 str to all allies) or Rally(summon gremlin)
            // Simplified: alternates buff and attack
            if(turn_count % 2 == 0)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = 6 + strength;
                intent_hits = 3;
                push_move(0);
            }
            break;
        }

        case enemy_type::SLAVERS:
        {
            // Taskmaster: Strike(15) or Scouring Whip(7 + apply 1 Weak)
            int roll = random.next_int(100);
            if(roll < 50 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::ATTACK_DEBUFF;
                intent_damage = 7 + strength;
                push_move(4);
            }
            break;
        }

        // ============================================================
        // ACT 2 BOSS
        // ============================================================
        case enemy_type::CHAMP:
        {
            // Real StS: Phase 1 (>50% HP): Face Slap(12+vuln2), Heavy Slash(16), Defensive Stance(15 block+metallicize)
            // Phase 2 (<50% HP): Execute(10x2), Anger(enrage), then relentless attacks
            // Turn 0 always: Defensive Stance
            if(turn_count == 0)
            {
                intent = enemy_intent::DEFEND;
                intent_damage = 0;
                push_move(1);
            }
            else if(hp > max_hp / 2)
            {
                // Phase 1
                int roll = random.next_int(100);
                if(roll < 40 && !repeated_move(0, 2))
                {
                    // Face Slap: 12 + vuln 2
                    intent = enemy_intent::ATTACK_DEBUFF;
                    intent_damage = 12 + strength;
                    push_move(0);
                }
                else if(roll < 70)
                {
                    // Heavy Slash: 16
                    intent = enemy_intent::ATTACK;
                    intent_damage = 16 + strength;
                    push_move(4);
                }
                else
                {
                    // Defensive Stance
                    intent = enemy_intent::DEFEND;
                    intent_damage = 0;
                    push_move(1);
                }
            }
            else
            {
                // Phase 2: Enrage first time, then Execute
                if(!enraged)
                {
                    intent = enemy_intent::BUFF;
                    intent_damage = 0;
                    enraged = true;
                    push_move(2);
                }
                else
                {
                    int roll = random.next_int(100);
                    if(roll < 60)
                    {
                        // Execute: 10x2
                        intent = enemy_intent::ATTACK;
                        intent_damage = 10 + strength;
                        intent_hits = 2;
                        push_move(0);
                    }
                    else
                    {
                        // Heavy Slash: 16
                        intent = enemy_intent::ATTACK;
                        intent_damage = 16 + strength;
                        push_move(4);
                    }
                }
            }
            break;
        }

        case enemy_type::COLLECTOR:
        {
            // Collector: Turn 0 = Spawn(summon 2 minions), then Fireball(14) or Buff(+3 str to all)
            if(turn_count == 0)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            else
            {
                int roll = random.next_int(100);
                if(roll < 60 && !repeated_move(0, 2))
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
                else
                {
                    intent = enemy_intent::BUFF;
                    intent_damage = 0;
                    push_move(2);
                }
            }
            break;
        }

        case enemy_type::AUTOMATON:
        {
            // Bronze Automaton: Flail(7x2) → Hyper Beam(45, then stunned) → cycle
            // Boost(+3 str) every 4th turn
            if(turn_count % 4 == 3)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            else if(turn_count % 4 == 2)
            {
                // Hyper Beam: 45
                intent = enemy_intent::ATTACK;
                intent_damage = 45 + strength;
                push_move(0);
            }
            else
            {
                // Flail: 7x2
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                intent_hits = 2;
                push_move(0);
            }
            break;
        }

        // ============================================================
        // ACT 3 NORMAL
        // ============================================================
        case enemy_type::REPTOMANCER:
        {
            // Reptomancer: Summon daggers, Snake Strike(13x2), Big Bite(30)
            if(turn_count == 0)
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            else
            {
                int roll = random.next_int(100);
                if(roll < 50)
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = 13 + strength;
                    intent_hits = 2;
                    push_move(0);
                }
                else
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = 30 + strength;
                    push_move(4);
                }
            }
            break;
        }

        case enemy_type::WRITHING_MASS:
        {
            // Writhing Mass: Random move each turn, reactive to player
            // Flail(15), Wither(10+apply 2 Weak+2 Vuln), Multi-Strike(7x3), Strong Strike(32)
            int roll = random.next_int(100);
            if(roll < 30)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else if(roll < 55)
            {
                intent = enemy_intent::ATTACK_DEBUFF;
                intent_damage = 10 + strength;
                push_move(4);
            }
            else if(roll < 80)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = 7 + strength;
                intent_hits = 3;
                push_move(1);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = 32 + strength;
                push_move(0);
            }
            break;
        }

        case enemy_type::GIANT_HEAD:
        {
            // Giant Head: Count(nothing) for 5 turns, then Glare(35) forever
            // Also: It Grows(+1 str each turn)
            if(turn_count < 5)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = 35 + strength;
                push_move(0);
            }
            break;
        }

        case enemy_type::TRANSIENT:
        {
            // Transient: Attack(30) every turn, flees after 5 turns
            intent = enemy_intent::ATTACK;
            intent_damage = def.base_attack + strength;
            push_move(0);
            break;
        }

        case enemy_type::NEMESIS:
        {
            // Nemesis: Scythe(7x3) or Debilitate(apply 3 Weak+3 Vuln)
            // Goes intangible (take 1 dmg max) every other turn
            int roll = random.next_int(100);
            if(roll < 60 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                intent_hits = 3;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::DEBUFF;
                intent_damage = 0;
                push_move(3);
            }
            break;
        }

        case enemy_type::ORB_WALKER:
        {
            // Orb Walker: Laser(15) or Claw(11x2)
            int roll = random.next_int(100);
            if(roll < 50 && !repeated_move(0, 2))
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = 11 + strength;
                intent_hits = 2;
                push_move(1);
            }
            break;
        }

        // ============================================================
        // ACT 3 BOSS
        // ============================================================
        case enemy_type::AWAKENED_ONE:
        {
            // Phase 1: Slash(20) or Soul Strike(6x4)
            // When killed: Reborn with 50% HP, +2 str for each power player played
            // Phase 2: Dark Echo(20) or Sludge(18+apply 2 Weak)
            if(phase == 0)
            {
                // Phase 1
                int roll = random.next_int(100);
                if(roll < 50 && !repeated_move(0, 2))
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
                else
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = 6 + strength;
                    intent_hits = 4;
                    push_move(1);
                }
            }
            else
            {
                // Phase 2 (after rebirth)
                int roll = random.next_int(100);
                if(roll < 50)
                {
                    intent = enemy_intent::ATTACK;
                    intent_damage = def.base_attack + strength;
                    push_move(0);
                }
                else
                {
                    intent = enemy_intent::ATTACK_DEBUFF;
                    intent_damage = 18 + strength;
                    push_move(4);
                }
            }
            break;
        }

        case enemy_type::TIME_EATER:
        {
            // Time Eater: Tracks cards played. After 12 cards: Haste (end player turn)
            // Reverberate(8x3), Head Slam(26+apply 1 Vuln+1 Weak), Ripple(def.base_attack)
            // At 50% HP: Heal 48 + remove debuffs (once)
            int roll = random.next_int(100);
            if(roll < 40 && !repeated_move(0, 2))
            {
                // Reverberate: 8x3
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                intent_hits = 3;
                push_move(0);
            }
            else if(roll < 70)
            {
                // Head Slam: 26 + debuffs
                intent = enemy_intent::ATTACK_DEBUFF;
                intent_damage = 26 + strength;
                push_move(4);
            }
            else
            {
                // Ripple: 8
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(1);
            }
            break;
        }

        case enemy_type::DONU:
        {
            // Donu: Circle of Power(+3 str to self and Deca) or Beam(10x2)
            if(turn_count % 2 == 0)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                intent_hits = 2;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::BUFF;
                intent_damage = 0;
                push_move(2);
            }
            break;
        }

        case enemy_type::DECA:
        {
            // Deca: Square of Protection(16 block to self and Donu) or Beam(10x2)
            if(turn_count % 2 == 0)
            {
                intent = enemy_intent::DEFEND;
                intent_damage = 0;
                push_move(1);
            }
            else
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                intent_hits = 2;
                push_move(0);
            }
            break;
        }

        default:
            // Generic fallback
            if(turn_count % 2 == 0)
            {
                intent = enemy_intent::ATTACK;
                intent_damage = def.base_attack + strength;
                push_move(0);
            }
            else
            {
                intent = enemy_intent::DEFEND;
                intent_damage = 0;
                push_move(1);
            }
            break;
        }
    }

    // ============================================================
    // Execute the enemy's turn, returns damage dealt to player
    // Negative return = special signal (-1 = debuff, -2 = multi-hit)
    // ============================================================
    int execute_turn(rng& random)
    {
        const enemy_def& def = enemy_defs[static_cast<int>(type)];
        int damage_to_player = 0;

        // Pre-turn effects
        // Cultist ritual: gain strength each turn after incantation
        if(ritual_amount > 0 && turn_count > 0)
            strength += ritual_amount;

        // Giant Head: gains +1 str each turn
        if(type == enemy_type::GIANT_HEAD)
            strength += 1;

        // Book of Stabbing: increases stab count
        if((type == enemy_type::BOOK_OF_STABBING || type == enemy_type::BOOK_OF_STABBING_ELITE)
            && turn_count > 0)
            stab_count++;

        // Transient: flee after N turns
        if(type == enemy_type::TRANSIENT)
        {
            phase--;
            if(phase <= 0)
            {
                alive = false;
                return 0;
            }
        }

        // Metallicize: gain block at start of turn
        if(metallicize > 0)
            block += metallicize;

        switch(intent)
        {
        case enemy_intent::ATTACK:
        {
            int dmg = intent_damage;
            if(weak > 0) dmg = dmg * 3 / 4;
            damage_to_player = dmg * intent_hits;
            break;
        }

        case enemy_intent::DEFEND:
        {
            // Enemy-specific block amounts
            switch(type)
            {
            case enemy_type::CHAMP:
                block += 15;
                metallicize = 5;
                break;
            case enemy_type::SPHERIC_GUARDIAN:
                block += 25;
                break;
            case enemy_type::DECA:
                block += 16;
                break;
            default:
                block += def.base_block;
                break;
            }
            break;
        }

        case enemy_intent::ATTACK_DEFEND:
        {
            int dmg = intent_damage;
            if(weak > 0) dmg = dmg * 3 / 4;
            damage_to_player = dmg * intent_hits;
            // Block based on type
            switch(type)
            {
            case enemy_type::JAW_WORM:
                block += 5;
                break;
            case enemy_type::SPHERIC_GUARDIAN:
                block += 15;
                break;
            default:
                block += def.base_block;
                break;
            }
            break;
        }

        case enemy_intent::BUFF:
        {
            switch(type)
            {
            case enemy_type::GREMLIN_NOB:
                // Enrage already set in roll_intent
                break;
            case enemy_type::HEXAGHOST:
                strength += 2;
                block += 12;
                break;
            case enemy_type::CULTIST:
                // Ritual already handled above
                break;
            case enemy_type::LOUSE_RED:
                strength += 3;
                break;
            case enemy_type::FUNGI_BEAST:
                strength += 3;
                break;
            case enemy_type::COLLECTOR:
                strength += 3;
                break;
            case enemy_type::GREMLIN_LEADER:
                strength += 3;
                break;
            case enemy_type::AUTOMATON:
                strength += 3;
                break;
            case enemy_type::DONU:
                strength += 3;
                break;
            case enemy_type::REPTOMANCER:
                strength += 2;
                break;
            case enemy_type::CHAMP:
                strength += 6; // Enrage in phase 2
                block += 5;
                break;
            case enemy_type::AWAKENED_ONE:
                strength += 2;
                break;
            default:
                strength += 3;
                break;
            }
            break;
        }

        case enemy_intent::DEBUFF:
            // Signal to combat_state to apply debuffs
            damage_to_player = -1;
            break;

        case enemy_intent::ATTACK_DEBUFF:
        {
            int dmg = intent_damage;
            if(weak > 0) dmg = dmg * 3 / 4;
            damage_to_player = dmg * intent_hits;
            // Also signal debuff (combat_state handles the debuff part)
            // We use a special flag: negative damage means debuff happened too
            // But we need the damage... so we'll handle debuffs in execute_turn caller
            // by checking intent type
            break;
        }

        case enemy_intent::UNKNOWN:
            // Preparing / doing nothing (Slime Boss)
            break;

        default:
            break;
        }

        // Tick status effects
        if(vulnerable > 0) --vulnerable;
        if(weak > 0) --weak;

        ++turn_count;
        roll_intent(random);

        return damage_to_player;
    }

    // Take damage (accounting for block and vulnerable)
    void take_damage(int amount, bool is_vulnerable_bonus = true)
    {
        if(is_vulnerable_bonus && vulnerable > 0)
        {
            amount = amount * 3 / 2;
        }

        if(block > 0)
        {
            if(amount <= block)
            {
                block -= amount;
                return;
            }
            else
            {
                amount -= block;
                block = 0;
            }
        }

        hp -= amount;

        // Louse Curl Up: gain block when first attacked
        if(curl_up_block > 0)
        {
            block += curl_up_block;
            curl_up_block = 0;
        }

        // Guardian: check mode shift
        if(type == enemy_type::THE_GUARDIAN && !defensive_mode && mode_shift_hp > 0)
        {
            if(hp <= mode_shift_hp)
            {
                defensive_mode = true;
                block += 20;
                phase = 0;
            }
        }

        // Awakened One: rebirth at 0 HP in phase 0
        if(type == enemy_type::AWAKENED_ONE && hp <= 0 && phase == 0)
        {
            phase = 1;
            hp = max_hp / 2;
            strength += 6;
            return;
        }

        if(hp <= 0)
        {
            hp = 0;
            alive = false;
        }
    }
};

} // namespace gs

#endif // GS_ENEMY_H