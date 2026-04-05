#ifndef GS_REWARD_SCENE_H
#define GS_REWARD_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"

namespace gs
{

enum class reward_option;
struct option_info;

enum class reward_mode { MENU, CARD_SELECT };

class reward_scene : public scene
{
public:
    reward_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    bn::vector<bn::sprite_ptr, 8> _card_select_sprites;  // card sprites in selection screen
    int _cursor;
    bool _gold_taken;
    bool _potion_taken;
    bool _card_taken;

    // Card selection sub-screen
    reward_mode _mode;
    int _card_cursor;

    int total_options() const;
    option_info get_option(int index) const;
    void refresh_display();
    void refresh_card_select();
};

} // namespace gs

#endif // GS_REWARD_SCENE_H
