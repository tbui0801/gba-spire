#ifndef GS_COMBAT_SCENE_H
#define GS_COMBAT_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "gs_combat_state.h"
#include "gs_status_bar.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"
#include "bn_array.h"

namespace gs
{

class combat_scene : public scene
{
public:
    combat_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    combat_state _combat;

    // Character sprites
    bn::optional<bn::sprite_ptr> _player_sprite;
    bn::array<bn::optional<bn::sprite_ptr>, MAX_ENEMIES> _enemy_sprites;

    // UI icon sprites
    bn::vector<bn::sprite_ptr, 12> _icon_sprites;

    // Card sprites in hand
    bn::vector<bn::sprite_ptr, 10> _card_sprites;  // MAX_HAND_SIZE

    // Intent icons per enemy
    bn::array<bn::optional<bn::sprite_ptr>, MAX_ENEMIES> _intent_sprites;

    // Background
    status_bar _status_bar;
    bn::optional<bn::regular_bg_ptr> _bg;

    // Text sprites
    bn::vector<bn::sprite_ptr, 160> _ui_sprites;
    bn::vector<bn::sprite_ptr, 48> _hand_sprites;
    bn::vector<bn::sprite_ptr, 24> _info_sprites;

    // Damage number sprites
    bn::vector<bn::sprite_ptr, 8> _dmg_sprites;
    int _dmg_float_timer;

    int _result_timer;
    int _shake_timer;
    int _shake_enemy_idx;

    // Pile viewer overlay
    bool _viewing_pile;
    bool _viewing_draw;
    int _pile_scroll;
    bn::vector<bn::sprite_ptr, 64> _pile_sprites;

    // Potion mode
    bool _using_potion;
    int _potion_cursor;
    bool _potion_targeting;     // true when picking an enemy for a targeted potion
    int _potion_target_slot;    // which potion slot is being targeted
    bn::vector<bn::sprite_ptr, 32> _potion_sprites;

    // Relic viewer overlay
    bool _viewing_relics = false;
    int _relic_scroll = 0;
    bn::vector<bn::sprite_ptr, 64> _relic_sprites;

    // Pick card overlay
    bn::vector<bn::sprite_ptr, 64> _pick_sprites;
    bn::vector<bn::sprite_ptr, 16> _pick_card_sprites;  // up to 10 hand cards + extras

    void create_character_sprites();
    void create_enemy_sprites();
    void refresh_ui();
    void refresh_hand();
    void refresh_card_info();
    void refresh_intent_icons();
    void refresh_icon_sprites();
    void shake_enemy();
    void show_damage_number(int amount, int enemy_idx);
    void show_player_damage(int amount);
    void update_damage_float();
    void open_pile_viewer(bool draw_pile);
    void refresh_pile_viewer();
    void close_pile_viewer();
    void open_potion_menu();
    void refresh_potion_menu();
    void close_potion_menu();
    void refresh_pick_display();

    void open_relic_viewer();
    void refresh_relic_viewer();
    void close_relic_viewer();

    void build_card_description(int card_id, bool upgraded, bn::string<40>& out);

    scene_type handle_player_input();
    scene_type handle_target_select();
    scene_type handle_pick_card();
    scene_type handle_animation();
    scene_type handle_enemy_turn();
    scene_type handle_result();

    bool needs_target_select(int card_id) const;
    void play_card_with_effects();
};

} // namespace gs

#endif
