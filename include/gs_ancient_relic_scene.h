#ifndef GS_ANCIENT_RELIC_SCENE_H
#define GS_ANCIENT_RELIC_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"
#include "bn_vector.h"
#include "bn_sprite_ptr.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"
#include "bn_string.h"
#include "bn_sstream.h"

namespace gs
{

// Neow's Blessing: choose from 4 options at the start of a run
// Matches real Slay the Spire Neow choices
enum class neow_type
{
    GAIN_100_GOLD,      // +100 gold
    GAIN_MAX_HP,        // +8 max HP
    GET_RANDOM_COMMON,  // obtain a random common relic
    GET_3_POTIONS,      // obtain 3 random potions
    UPGRADE_CARD,       // upgrade a random card
    GET_RANDOM_RARE,    // obtain a random rare relic (lose 10% max HP)
    REMOVE_CARD,        // remove a card from deck
    NEOWS_LAMENT,       // first 3 combats enemies have 1 HP
    GET_RARE_CARD,      // choose a rare card to add
};

struct neow_choice
{
    neow_type type;
    const char* description;
};

class ancient_relic_scene : public scene
{
public:
    ancient_relic_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    void generate_choices();
    void apply_choice(int index);
    void refresh_display();
    void refresh_result();

    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::optional<bn::regular_bg_ptr> _bg;
    bn::vector<bn::sprite_ptr, 256> _text_sprites;
    neow_choice _choices[4];
    int _cursor = 0;
    bool _chosen = false;
    int _result_timer = 0;
    bn::string<48> _result_msg;
};

} // namespace gs

#endif
