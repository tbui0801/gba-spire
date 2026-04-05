#ifndef GS_EVENT_SCENE_H
#define GS_EVENT_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"

namespace gs
{

// ============================================================
// Event definitions — Slay the Spire inspired
// ============================================================

constexpr int MAX_EVENT_OPTIONS = 3;

struct event_option
{
    const char* text;       // what the player sees "> Pray (+10 max HP)"
    // Effects (0 = no effect)
    int heal;               // positive = heal, negative = lose HP
    int max_hp_change;      // +/- max HP
    int gold_change;        // +/- gold
    bool full_heal;         // heal to max
    bool remove_card;       // remove a random non-basic card
    bool add_random_card;   // add a random card for your class
    int add_cards;          // how many random cards to add
    bool gain_relic;        // gain a random relic
    bool gain_potion;       // gain a random potion
    bool upgrade_card;      // upgrade a random card
    int add_curse;          // 1 = add a curse/status card (card ID for curse)
};

struct event_def
{
    const char* title;
    const char* line1;      // flavor text line 1
    const char* line2;      // flavor text line 2 (can be "")
    int num_options;
    event_option options[MAX_EVENT_OPTIONS];
    int min_act;            // minimum act (1-3, 0 = any)
    int max_act;            // maximum act (1-3, 0 = any)
};

// ============================================================
// Event database
// ============================================================

constexpr int EVENT_COUNT = 16;

constexpr event_def event_database[EVENT_COUNT] = {
    // === ACT 1-3 EVENTS (universal) ===

    // 0: Big Fish (StS)
    { "~ Big Fish ~",
      "A giant fish offers a deal.",
      "",
      3,
      {
        { "Eat (heal to full)",         0, 0, 0, true,  false, false, 0, false, false, false, 0 },
        { "Banana (+2 max HP)",         0, 2, 0, false, false, false, 0, false, false, false, 0 },
        { "Donut (-5HP, gain relic)",  -5, 0, 0, false, false, false, 0, true,  false, false, 0 },
      },
      0, 0 },

    // 1: Golden Idol (StS)
    { "~ Golden Idol ~",
      "A golden idol gleams on a",
      "pedestal. A trap awaits...",
      2,
      {
        { "Take it (+200g, -15HP)",     -15, 0, 200, false, false, false, 0, false, false, false, 0 },
        { "Leave it",                     0, 0,   0, false, false, false, 0, false, false, false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      0, 0 },

    // 2: The Cleric (StS)
    { "~ The Cleric ~",
      "A holy woman offers her",
      "services for a price.",
      3,
      {
        { "Heal (-35g, full heal)",      0, 0, -35, true,  false, false, 0, false, false, false, 0 },
        { "Purify (-50g, remove card)",  0, 0, -50, false, true,  false, 0, false, false, false, 0 },
        { "Leave",                       0, 0,   0, false, false, false, 0, false, false, false, 0 },
      },
      0, 0 },

    // 3: Bonfire Spirits (StS-inspired)
    { "~ Bonfire Spirits ~",
      "Spirits dance around a fire.",
      "They offer warmth and power.",
      3,
      {
        { "Rest (heal 30%)",            0, 0, 0, false, false, false, 0, false, false, false, 0 }, // special: 30% heal
        { "Toss a card (remove + relic)", 0, 0, 0, false, true, false, 0, true, false, false, 0 },
        { "Leave",                       0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      0, 0 },

    // 4: Living Wall (StS)
    { "~ Living Wall ~",
      "A wall of flesh blocks your",
      "path. It speaks to you.",
      3,
      {
        { "Forget (remove a card)",      0, 0, 0, false, true,  false, 0, false, false, false, 0 },
        { "Change (upgrade a card)",     0, 0, 0, false, false, false, 0, false, false, true,  0 },
        { "Grow (+7 max HP)",            0, 7, 0, false, false, false, 0, false, false, false, 0 },
      },
      0, 0 },

    // === ACT 1 EVENTS ===

    // 5: Mushrooms (StS - Shroom)
    { "~ Mushroom Patch ~",
      "Colorful mushrooms grow in",
      "a damp corner of the spire.",
      2,
      {
        { "Eat them (+3 max HP)",        0, 3, 0, false, false, false, 0, false, false, false, 0 },
        { "Stomp them (+20 gold)",       0, 0, 20, false, false, false, 0, false, false, false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      1, 1 },

    // 6: Scrap Ooze (StS-inspired)
    { "~ Scrap Ooze ~",
      "A pile of slime guards a",
      "shiny object within.",
      2,
      {
        { "Reach in (-8HP, relic)",     -8, 0, 0, false, false, false, 0, true,  false, false, 0 },
        { "Walk away",                   0, 0, 0, false, false, false, 0, false, false, false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      1, 1 },

    // 7: Old Beggar
    { "~ Old Beggar ~",
      "A frail old man asks for",
      "gold. His eyes hold wisdom.",
      2,
      {
        { "Give gold (-75g, relic)",     0, 0, -75, false, false, false, 0, true,  false, false, 0 },
        { "Refuse",                      0, 0,   0, false, false, false, 0, false, false, false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      1, 2 },

    // === ACT 2 EVENTS ===

    // 8: The Library (StS)
    { "~ The Library ~",
      "Dusty tomes line the walls.",
      "Knowledge has a price.",
      3,
      {
        { "Read (heal 20, +1 card)",    20, 0, 0, false, false, true,  1, false, false, false, 0 },
        { "Sleep (full heal)",           0, 0, 0, true,  false, false, 0, false, false, false, 0 },
        { "Steal a book (+2 cards)",     0, 0, 0, false, false, true,  2, false, false, false, 0 },
      },
      2, 3 },

    // 9: Forgotten Altar (StS-inspired)
    { "~ Forgotten Altar ~",
      "Blood stains an ancient",
      "altar. Power radiates here.",
      3,
      {
        { "Sacrifice (-15HP, +2 cards)",-15, 0, 0, false, false, true,  2, false, false, false, 0 },
        { "Pray (+5 max HP)",            0, 5, 0, false, false, false, 0, false, false, false, 0 },
        { "Desecrate (+100g)",           0, 0, 100, false, false, false, 0, false, false, false, 0 },
      },
      2, 3 },

    // 10: Vampires (StS)
    { "~ Vampires ~",
      "Pale figures emerge from",
      "the shadows, offering a gift.",
      2,
      {
        { "Accept (-8HP, +potion)",     -8, 0, 0, false, false, false, 0, false, true,  false, 0 },
        { "Refuse (+5 max HP)",          0, 5, 0, false, false, false, 0, false, false, false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      2, 3 },

    // 11: The Colosseum (StS-inspired)
    { "~ The Colosseum ~",
      "A crowd cheers as you enter",
      "the arena. Fight or flee?",
      2,
      {
        { "Fight (-20HP, +relic +75g)", -20, 0, 75, false, false, false, 0, true,  false, false, 0 },
        { "Flee (nothing happens)",      0, 0,  0, false, false, false, 0, false, false, false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      2, 3 },

    // === ACT 3 EVENTS ===

    // 12: Mysterious Sphere (StS-inspired)
    { "~ Mysterious Sphere ~",
      "A floating sphere pulses",
      "with arcane energy.",
      3,
      {
        { "Touch it (-10HP, +relic)",   -10, 0, 0, false, false, false, 0, true,  false, false, 0 },
        { "Smash it (+150g)",            0, 0, 150, false, false, false, 0, false, false, false, 0 },
        { "Study it (upgrade 1 card)",   0, 0, 0, false, false, false, 0, false, false, true,  0 },
      },
      3, 3 },

    // 13: Tomb of the Fallen
    { "~ Tomb of the Fallen ~",
      "A warrior's tomb. Their",
      "spirit offers a final gift.",
      3,
      {
        { "Take weapon (+2 cards)",      0, 0, 0, false, false, true,  2, false, false, false, 0 },
        { "Take armor (+10 max HP)",     0, 10, 0, false, false, false, 0, false, false, false, 0 },
        { "Pay respects (full heal)",    0, 0, 0, true,  false, false, 0, false, false, false, 0 },
      },
      3, 3 },

    // 14: Winding Halls (StS-inspired)
    { "~ Winding Halls ~",
      "Twisting corridors lead to",
      "a room with three doors.",
      3,
      {
        { "Left door (relic, -12HP)",   -12, 0, 0, false, false, false, 0, true,  false, false, 0 },
        { "Right door (+200g)",          0, 0, 200, false, false, false, 0, false, false, false, 0 },
        { "Center door (remove 2 cards)",0, 0, 0, false, true,  false, 0, false, false, false, 0 }, // special: remove 2
      },
      3, 3 },

    // 15: Fountain of Youth
    { "~ Fountain of Youth ~",
      "Shimmering water promises",
      "renewal. But at what cost?",
      2,
      {
        { "Drink (+15 max HP, heal)",    0, 15, 0, true,  false, false, 0, false, false, false, 0 },
        { "Fill flask (+potion)",        0,  0, 0, false, false, false, 0, false, true,  false, 0 },
        { "", 0, 0, 0, false, false, false, 0, false, false, false, 0 },
      },
      0, 0 },
};

class event_scene : public scene
{
public:
    event_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::optional<bn::regular_bg_ptr> _bg;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    int _event_idx;         // index into event_database
    int _cursor;
    bool _resolved;
    int _result_timer;

    // Outcome text lines
    bn::vector<bn::sprite_ptr, 16> _result_sprites;

    void pick_event();
    void apply_option(const event_option& opt);
    void refresh_display();
    void show_result(const event_option& opt);
};

} // namespace gs

#endif
