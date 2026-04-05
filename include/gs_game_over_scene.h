#ifndef GS_GAME_OVER_SCENE_H
#define GS_GAME_OVER_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"

namespace gs
{

class game_over_scene : public scene
{
public:
    game_over_scene(game_state& state, bn::sprite_text_generator& text_gen, bool victory);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    bool _victory;
};

} // namespace gs

#endif // GS_GAME_OVER_SCENE_H
