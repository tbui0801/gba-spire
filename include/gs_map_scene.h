#ifndef GS_MAP_SCENE_H
#define GS_MAP_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "gs_status_bar.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"

namespace gs
{

class map_scene : public scene
{
public:
    map_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;

    // Text sprites for labels, info, node text (".", "$", "?")
    bn::vector<bn::sprite_ptr, 128> _text_sprites;

    // Node icon sprites
    bn::vector<bn::sprite_ptr, 28> _node_sprites;

    // Line sprites (drawn between nodes)
    bn::vector<bn::sprite_ptr, 56> _line_sprites;

    // Cursor bracket sprites — separate so they can be updated every frame
    bn::vector<bn::sprite_ptr, 4> _cursor_sprites;

    // Status bar (persistent top bar with HP, gold, relics)
    status_bar _status_bar;

    // Background
    bn::optional<bn::regular_bg_ptr> _bg;

    // Player position marker
    bn::optional<bn::sprite_ptr> _player_sprite;

    // Cursor: which accessible node is selected
    int _cursor_idx;                        // index into accessible nodes list
    bn::vector<int, MAP_COLS> _accessible;  // column indices of accessible nodes

    int _scroll_row;
    int _cursor_blink;

    void refresh_display();       // full redraw (nodes, lines, text)
    void refresh_cursor();        // cursor brackets only (called every frame)
    void ensure_cursor_visible(); // clamp scroll so cursor target is on screen
    void hide_map_sprites();      // hide map for overlays
    void show_map_sprites();      // restore map after overlays
    void rebuild_accessible();
    int node_screen_x(int col) const;
    int node_screen_y(int row) const;
    const char* node_type_name(map_node_type type);

    // Map potion menu
    bool _using_potion = false;
    int _potion_cursor = 0;
    bn::vector<bn::sprite_ptr, 32> _potion_sprites;
    void open_potion_menu();
    void refresh_potion_menu();
    void close_potion_menu();

    // Deck viewer overlay
    bool _viewing_deck = false;
    int _deck_scroll = 0;
    bn::vector<bn::sprite_ptr, 64> _deck_sprites;
    void open_deck_viewer();
    void refresh_deck_viewer();
    void close_deck_viewer();

    // Relic viewer overlay
    bool _viewing_relics = false;
    int _relic_scroll = 0;
    bn::vector<bn::sprite_ptr, 64> _relic_sprites;
    void open_relic_viewer();
    void refresh_relic_viewer();
    void close_relic_viewer();
};

} // namespace gs

#endif
