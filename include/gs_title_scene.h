#ifndef GS_TITLE_SCENE_H
#define GS_TITLE_SCENE_H

#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"

#include "gs_scene.h"
#include "gs_game_state.h"
#include "bn_sprite_text_generator.h"

namespace gs
{

class title_scene : public scene
{
public:
    title_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;
    bn::optional<bn::regular_bg_ptr> _bg;
    int _blink_timer;
    bool _blink_visible;
    int _fade_timer;
    bool _fading_out;
    int _menu_cursor;
    bool _menu_active;
    bool _char_select;
    int _char_cursor;
    bool _asc_select;       // ascension selection screen
    int _asc_cursor;        // selected ascension level
    bool _has_save;         // whether a save file exists
    bool _continue_mode;    // true = loading save, false = new game
    int _menu_items;        // 2 or 3 depending on save

    void refresh_menu();
    void refresh_char_select();
    void refresh_asc_select();
};

} // namespace gs

#endif
