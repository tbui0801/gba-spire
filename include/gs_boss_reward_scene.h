#ifndef GS_BOSS_REWARD_SCENE_H
#define GS_BOSS_REWARD_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"
#include "bn_vector.h"
#include "bn_sprite_ptr.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"

namespace gs
{

class boss_reward_scene : public scene
{
public:
    boss_reward_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    void refresh_display();

    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::optional<bn::regular_bg_ptr> _bg;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    int _cursor = 0;
    bool _chosen = false;
    int _result_timer = 0;
};

} // namespace gs

#endif
