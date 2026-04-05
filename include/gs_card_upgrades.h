#ifndef GS_CARD_UPGRADES_H
#define GS_CARD_UPGRADES_H

#include "gs_card.h"

namespace gs
{

// ============================================================
// Card upgrade data
// When a card is upgraded, its stats change.
// This struct holds the REPLACEMENT values (not deltas).
// ============================================================

struct upgrade_values
{
    int cost;    // upgraded cost (-1 = X, unchanged if same)
    int value;   // upgraded primary value
    int value2;  // upgraded secondary value
};

// Returns upgraded stats for a given card ID.
// Based on real Slay the Spire upgrade values.
inline upgrade_values get_upgrade(int card_id)
{
    const card_def& base = get_card(card_id);

    switch(card_id)
    {
    // ============================================================
    // IRONCLAD (0-44)
    // ============================================================
    case  0: return { 1,  9, 0};  // Strike+ : 6 -> 9 dmg
    case  1: return { 1,  8, 0};  // Defend+ : 5 -> 8 block
    case  2: return { 2, 10, 3};  // Bash+ : 8->10 dmg, 2->3 vuln
    case  3: return { 1, 11, 0};  // Cleave+ : 8 -> 11
    case  4: return { 1,  7, 7};  // Iron Wave+ : 5/5 -> 7/7
    case  5: return { 1, 10, 2};  // Pommel Strike+ : 9->10, draw 2
    case  6: return { 1,  7, 2};  // Twin Strike+ : 5->7 x2
    case  7: return { 0,  9, 0};  // Anger+ : 6->9
    case  8: return { 1,  0, 0};  // Body Slam+ : cost 1->1 (same, but in real game cost 0)
    case  9: return { 0, 18, 0};  // Clash+ : 14->18
    case 10: return { 1,  3, 4};  // Sword Boomerang+ : 3x3 -> 3x4
    case 11: return { 1, 12, 0};  // Headbutt+ : 9->12
    case 12: return { 1, 17, 0};  // Wild Strike+ : 12->17
    case 13: return { 1,  7, 1};  // Thunderclap+ : 4->7 to ALL
    case 14: return { 1,  5, 0};  // Armaments+ : 5 block (upgrade ALL cards in hand in real game, simplified)
    case 15: return { 1, 11, 1};  // Shrug It Off+ : 8->11 block
    case 16: return { 1, 10, 0};  // True Grit+ : 7->10 block
    case 17: return { 0,  4, 0};  // Flex+ : 2->4 temp str
    case 18: return { 0,  2, 0};  // Warcry+ : draw 1->2
    case 19: return { 0,  0, 0};  // Havoc+ : cost 1->0
    case 20: return { 2, 28, 0};  // Carnage+ : 20->28
    case 21: return { 2, 13, 2};  // Uppercut+ : 1->2 weak+vuln
    case 22: return { 2, 18, 2};  // Hemo Strike+ : 15->18 dmg, 3->2 HP loss
    case 23: return {-1,  8, 0};  // Whirlwind+ : 5->8 per hit
    case 24: return { 1,  8, 8};  // Rampage+ : +5->+8 per play
    case 25: return { 2, 14, 3};  // Clothesline+ : 12->14, 2->3 weak
    case 26: return { 0,  4, 0};  // Battle Trance+ : draw 3->4
    case 27: return { 2, 16, 6};  // Flame Barrier+ : 12->16 block, 4->6 reflect
    case 28: return { 1, 13, 0};  // Ghostly Armor+ : 10->13
    case 29: return { 0,  2, 3};  // Bloodletting+ : lose 3->2 HP, gain 2->3 NRG
    case 30: return { 1,  0, 0};  // Entrench+ : cost 2->1
    case 31: return { 1,  3, 0};  // Disarm+ : -2 -> -3 str
    case 32: return { 1, 20, 0};  // Power Through+ : 15->20 block
    case 33: return { 1,  7, 0};  // Second Wind+ : 5->7 block per exhaust
    case 34: return { 1,  4, 0};  // Spot Weakness+ : +3->+4 str
    case 35: return { 1,  3, 0};  // Inflame+ : +2->+3 str
    case 36: return { 1,  4, 0};  // Metallicize+ : 3->4 block/turn
    case 37: return { 1,  1, 7};  // Combust+ : 1 HP, 5->7 dmg
    case 38: return { 1,  2, 0};  // Rupture+ : +1->+2 str on HP loss
    case 39: return { 3, 42, 0};  // Bludgeon+ : 32->42
    case 40: return { 1, 12, 4};  // Feed+ : 10->12 dmg, +3->+4 max HP
    case 41: return { 2,  5, 0};  // Reaper+ : 4->5 to ALL
    case 42: return { 0,  6, 5};  // Offering+ : draw 3->5
    case 43: return { 2, 40, 0};  // Impervious+ : 30->40 block
    case 44: return { 3,  3, 0};  // Demon Form+ : +2->+3 str/turn

    // ============================================================
    // SILENT (45-87)
    // ============================================================
    case 45: return { 0,  4, 2};  // Neutralize+ : 3->4 dmg, 1->2 weak
    case 46: return { 1, 11, 1};  // Survivor+ : 8->11 block
    case 47: return { 0,  6, 0};  // Shiv+ : 4->6 (rarely seen upgraded)
    case 48: return { 1,  6, 2};  // Dagger Spray+ : 4->6 x2
    case 49: return { 1,  6, 4};  // Poisoned Stab+ : 5->6 dmg, 3->4 poison
    case 50: return { 1, 12, 1};  // Quick Slash+ : 8->12, draw 1
    case 51: return { 1, 14, 1};  // Flying Knee+ : 10->14
    case 52: return { 1,  9, 2};  // Sucker Punch+ : 7->9, 1->2 weak
    case 53: return { 0,  9, 0};  // Slice+ : 6->9
    case 54: return { 1, 12, 1};  // Dagger Throw+ : 9->12
    case 55: return { 2, 20, 3};  // Predator+ : 15->20, draw 2->3
    case 56: return { 1,  4, 0};  // Blade Dance+ : 3->4 shivs
    case 57: return { 0,  7, 0};  // Deflect+ : 4->7
    case 58: return { 1,  6, 6};  // Dodge and Roll+ : 4/4 -> 6/6
    case 59: return { 1,  8, 2};  // Backflip+ : 5->8 block
    case 60: return { 0,  2, 1};  // Prepared+ : draw 1->2, disc 1
    case 61: return { 1,  3, 0};  // Outmaneuver+ : +2->+3 NRG
    case 62: return { 1,  9, 2};  // Cloak Dagger+ : 6->9 block, 1->2 shivs
    case 63: return { 1,  7, 0};  // Deadly Poison+ : 5->7 poison
    case 64: return { 2, 14, 3};  // Leg Sweep+ : 11->14 block, 2->3 weak
    case 65: return { 2, 13,13};  // Dash+ : 10/10 -> 13/13
    case 66: return {-1, 10, 0};  // Skewer+ : 7->10 per hit
    case 67: return { 2,  4, 5};  // Riddle Holes+ : 3->4 x5
    case 68: return { 3,  8, 3};  // Eviscerate+ : 7->8 x3
    case 69: return { 1,  0, 0};  // Catalyst+ : triple instead of double (handled in execute)
    case 70: return { 1,  8, 0};  // Blur+ : 5->8 block
    case 71: return { 0,  5, 1};  // Escape Plan+ : 3->5 block
    case 72: return { 1,  3, 0};  // Noxious Fumes+ : 2->3 poison/turn
    case 73: return { 1,  5, 0};  // Accuracy+ : +3->+5 shiv damage
    case 74: return { 1,  3, 0};  // Footwork+ : +2->+3 dex
    case 75: return { 1,  5, 0};  // Caltrops+ : 3->5 dmg back
    case 76: return { 1,  1, 0};  // Envenom+ : cost 2->1
    case 77: return { 2,  2, 0};  // Thousand Cuts+ : 1->2 dmg
    case 78: return { 1,  1, 0};  // After Image+ : cost stays, same effect (real: no change)
    case 79: return { 0,  2, 3};  // Adrenaline+ : +1->+2 NRG, draw 2->3
    case 80: return { 1, 17, 0};  // Die Die Die+ : 13->17
    case 81: return { 1, 12, 2};  // Glass Knife+ : 8->12 x2
    case 82: return { 2,  0, 0};  // Bullet Time+ : cost 3->2
    case 83: return { 0,  0, 0};  // Phantasmal+ : cost 1->0
    case 84: return { 0, 60, 0};  // Grand Finale+ : 50->60
    case 85: return { 3,  3, 1};  // Wraith Form+ : 2->3 intangible
    case 86: return { 2,  9, 0};  // Corpse Explode+ : 6->9 poison
    case 87: return { 0,  1, 1};  // Tools of Trade+ : cost 1->0

    // ============================================================
    // DEFECT (88-130)
    // ============================================================
    case 88: return { 0,  1, 0};  // Zap+ : cost 1->0
    case 89: return { 0,  0, 0};  // Dualcast+ : cost 1->0
    case 90: return { 1, 10, 1};  // Ball Lightning+ : 7->10
    case 91: return { 1,  9, 1};  // Cold Snap+ : 6->9
    case 92: return { 0,  4, 2};  // Beam Cell+ : 3->4, 1->2 vuln
    case 93: return { 1, 10, 0};  // Compile Driver+ : 7->10
    case 94: return { 0,  4, 2};  // Go for Eyes+ : 3->4, 1->2 weak
    case 95: return { 2, 20, 0};  // Streamline+ : 15->20
    case 96: return { 1,  9, 1};  // Sweeping Beam+ : 6->9
    case 97: return { 0,  5, 2};  // Claw+ : 3->5 base, +2 same
    case 98: return { 1,  5, 0};  // Barrage+ : 4->5 per orb
    case 99: return { 1, 10, 1};  // Charge Battery+ : 7->10 block
    case 100: return { 1,  1, 2}; // Coolheaded+ : draw 1->2
    case 101: return { 1, 12, 0}; // Leap+ : 9->12
    case 102: return { 1,  0, 0}; // Stack+ : same (real: innate)
    case 103: return { 1,  5, 1}; // Hologram+ : 3->5 block
    case 104: return { 1,  6, 0}; // Reboot+ : draw 4->6
    case 105: return { 0,  3, 0}; // Turbo+ : +2->+3 NRG
    case 106: return { 2, 14, 1}; // Doom and Gloom+ : 10->14
    case 107: return { 1,  9, 2}; // Rip and Tear+ : 7->9 x2
    case 108: return { 3, 32, 3}; // Sunder+ : 24->32
    case 109: return { 1,  3, 0}; // Blizzard+ : 2->3 per frost
    case 110: return { 1, 14, 0}; // Melter+ : 10->14
    case 111: return { 2, 10, 2}; // Glacier+ : 7->10 block
    case 112: return { 2,  3, 1}; // Consume+ : +2->+3 focus
    case 113: return { 1,  1, 0}; // Chaos+ : cost stays (real: innate)
    case 114: return { 0,  2, 0}; // Seek+ : 1->2 cards
    case 115: return { 0,  0, 0}; // White Noise+ : cost 1->0
    case 116: return { 1,  4, 0}; // Skim+ : draw 3->4
    case 117: return { 1,  2, 0}; // Defragment+ : +1->+2 focus
    case 118: return { 1,  3, 0}; // Capacitor+ : +2->+3 slots
    case 119: return { 1,  2, 0}; // Loop+ : +1->+2 extra triggers
    case 120: return { 1,  2, 0}; // Heatsinks+ : draw 1->2
    case 121: return { 1,  1, 0}; // Storm+ : same (real: innate)
    case 122: return { 1,  2, 0}; // Static Discharge+ : 1->2 lightning
    case 123: return { 2,  3, 0}; // Electrodynamics+ : 2->3 lightning
    case 124: return { 3,  9, 0}; // Thunder Strike+ : 7->9 per
    case 125: return { 2, 34, 3}; // Hyperbeam+ : 26->34
    case 126: return { 5, 30, 3}; // Meteor Strike+ : 24->30
    case 127: return { 2,  1, 0}; // Creative AI+ : cost 3->2
    case 128: return { 2,  1, 0}; // Echo Form+ : cost 3->2
    case 129: return { 2,  1, 0}; // Buffer+ : cost 2->2 (same, but adds 1 more charge — handled in execute)
    case 130: return { 1,  1, 0}; // Machine Learning+ : same

    default:
        return { base.cost, base.value, base.value2 };
    }
}

// Check if a card can be upgraded (not already upgraded, not a status/curse)
inline bool can_upgrade(int card_id, bool already_upgraded)
{
    if(already_upgraded) return false;
    const card_def& card = get_card(card_id);
    if(card.type == card_type::STATUS || card.type == card_type::CURSE) return false;
    return true;
}

} // namespace gs

#endif // GS_CARD_UPGRADES_H
