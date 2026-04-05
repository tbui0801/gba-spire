#ifndef GS_REST_SCENE_H
#define GS_REST_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_string.h"

namespace gs
{

enum class rest_mode
{
    MENU,
    SMITH_SELECT,
    TOKE_SELECT,    // Peace Pipe: remove a card
    DONE
};

enum class rest_option
{
    REST,
    SMITH,
    TOKE,       // Peace Pipe: remove a card
    DIG,        // Shovel: dig for a relic
    LIFT,       // Girya: gain strength (up to 3)
};

class rest_scene : public scene
{
public:
    rest_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    int _cursor;
    rest_mode _mode;
    int _smith_scroll;
    bn::string<48> _result_msg;

    // Dynamic menu options
    bn::vector<rest_option, 5> _options;
    int _girya_count = 0;  // Girya: max 3 lifts

    void build_options();
    void refresh_display();
    void refresh_menu();
    void refresh_smith();
    void refresh_toke();
    void refresh_done();

    int upgradeable_count() const;
};

} // namespace gs

#endif
