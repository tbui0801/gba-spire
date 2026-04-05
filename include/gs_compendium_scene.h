#ifndef GS_COMPENDIUM_SCENE_H
#define GS_COMPENDIUM_SCENE_H

#include "gs_scene.h"
#include "gs_card.h"
#include "gs_card_sprites.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_optional.h"

namespace gs
{

class compendium_scene : public scene
{
public:
    compendium_scene(bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    bn::sprite_text_generator& _text_gen;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    bn::optional<bn::sprite_ptr> _card_sprite;
    int _selected;

    void refresh_display();
};

} // namespace gs

#endif
