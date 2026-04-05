#include "gs_map_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_display.h"
#include "bn_string.h"
#include "bn_bg_palettes.h"

#include "bn_sprite_items_player_ironclad.h"
#include "bn_sprite_items_player_silent.h"
#include "bn_sprite_items_player_defect.h"

#include "bn_sprite_items_node_monster.h"
#include "bn_sprite_items_node_rest.h"
#include "bn_sprite_items_node_elite.h"
#include "bn_sprite_items_node_boss.h"
#include "bn_sprite_items_icon_heart.h"
#include "bn_regular_bg_items_bg_map.h"
#include "bn_bg_palettes.h"
#include "gs_save.h"
#include "gs_potion.h"
#include "gs_card.h"
#include "gs_card_upgrades.h"
#include "gs_relic.h"

namespace gs
{

// GBA screen: 240x160, coordinates from -120..119 x, -80..79 y
// Map is FLIPPED: boss at top, floor 1 at bottom (you climb up)
// 7 columns spread across x, rows scroll vertically

int map_scene::node_screen_x(int col) const
{
    return -90 + col * 30;
}

// Y position for a row — FLIPPED so higher rows are higher on screen
int map_scene::node_screen_y(int row) const
{
    int flipped_row = (MAP_ROWS - 1) - row;
    int visible_pos = flipped_row - _scroll_row;
    return -52 + visible_pos * 20;
}

void map_scene::ensure_cursor_visible()
{
    int next_row = _state.map.current_row + 1;
    if(next_row < 0 || next_row >= MAP_ROWS) return;

    int flipped = (MAP_ROWS - 1) - next_row;

    // Ensure the target row is within the visible range [_scroll_row .. _scroll_row+5]
    if(flipped < _scroll_row)
        _scroll_row = flipped;
    else if(flipped > _scroll_row + 5)
        _scroll_row = flipped - 5;

    // Also try to keep current player row visible
    if(_state.map.current_row >= 0)
    {
        int flipped_cur = (MAP_ROWS - 1) - _state.map.current_row;
        if(flipped_cur > _scroll_row + 5)
            _scroll_row = flipped_cur - 5;
    }

    if(_scroll_row < 0) _scroll_row = 0;
    if(_scroll_row > MAP_ROWS - 6) _scroll_row = MAP_ROWS - 6;
}

map_scene::map_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _cursor_idx(0),
    _scroll_row(0),
    _cursor_blink(0)
{
    _bg = bn::regular_bg_items::bg_map.create_bg(0, 0);

    // Scroll so the next row to visit is visible
    int next_row = _state.map.current_row + 1;
    int flipped_next = (MAP_ROWS - 1) - next_row;
    _scroll_row = flipped_next - 3;  // center it roughly
    if(_scroll_row < 0) _scroll_row = 0;
    if(_scroll_row > MAP_ROWS - 6) _scroll_row = MAP_ROWS - 6;

    // Auto-save when entering the map
    save_game(_state);

    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::bg_palettes::set_fade_intensity(0);

    rebuild_accessible();
    refresh_display();
}

void map_scene::rebuild_accessible()
{
    _accessible.clear();
    int next_row = _state.map.current_row + 1;
    if(next_row >= MAP_ROWS) return;

    for(int c = 0; c < MAP_COLS; ++c)
    {
        if(_state.map.nodes[next_row][c].exists && _state.map.nodes[next_row][c].accessible)
            _accessible.push_back(c);
    }

    if(_cursor_idx >= static_cast<int>(_accessible.size()))
        _cursor_idx = _accessible.size() > 0 ? static_cast<int>(_accessible.size()) - 1 : 0;
}

scene_type map_scene::update()
{
    // Potion menu modal on map
    if(_using_potion)
    {
        if(bn::keypad::b_pressed())
        {
            close_potion_menu();
        }
        else if(bn::keypad::up_pressed() && _potion_cursor > 0)
        {
            _potion_cursor--;
            refresh_potion_menu();
        }
        else if(bn::keypad::down_pressed() && _potion_cursor < MAX_POTIONS - 1)
        {
            _potion_cursor++;
            refresh_potion_menu();
        }
        else if(bn::keypad::a_pressed())
        {
            int pid = _state.player.potions[_potion_cursor];
            if(pid != NO_POTION && potion_usable_on_map(pid))
            {
                const potion_def& pot = get_potion(pid);
                if(pot.effect == potion_effect::HEAL_HP)
                {
                    _state.player.hp += pot.value;
                    if(_state.player.hp > _state.player.max_hp)
                        _state.player.hp = _state.player.max_hp;
                }
                _state.player.potions[_potion_cursor] = NO_POTION;
                close_potion_menu();
                refresh_display();
            }
        }
        return scene_type::MAP;
    }

    // Deck viewer modal
    if(_viewing_deck)
    {
        if(bn::keypad::b_pressed() || bn::keypad::l_pressed() || bn::keypad::r_pressed())
        {
            close_deck_viewer();
        }
        else if(bn::keypad::up_pressed() && _deck_scroll > 0)
        {
            _deck_scroll--;
            refresh_deck_viewer();
        }
        else if(bn::keypad::down_pressed())
        {
            int max_scroll = static_cast<int>(_state.player.deck.size()) - 7;
            if(max_scroll < 0) max_scroll = 0;
            if(_deck_scroll < max_scroll)
            {
                _deck_scroll++;
                refresh_deck_viewer();
            }
        }
        return scene_type::MAP;
    }

    // Relic viewer modal
    if(_viewing_relics)
    {
        if(bn::keypad::b_pressed() || bn::keypad::start_pressed())
        {
            close_relic_viewer();
        }
        else if(bn::keypad::up_pressed() && _relic_scroll > 0)
        {
            _relic_scroll--;
            refresh_relic_viewer();
        }
        else if(bn::keypad::down_pressed())
        {
            int max_scroll = static_cast<int>(_state.player.relics.size()) - 5;
            if(max_scroll < 0) max_scroll = 0;
            if(_relic_scroll < max_scroll)
            {
                _relic_scroll++;
                refresh_relic_viewer();
            }
        }
        return scene_type::MAP;
    }

    bool needs_full_refresh = false;

    // Left/Right: cycle through accessible nodes
    if(bn::keypad::left_pressed())
    {
        if(_cursor_idx > 0)
        {
            _cursor_idx--;
            ensure_cursor_visible();
            needs_full_refresh = true;
        }
    }
    else if(bn::keypad::right_pressed())
    {
        if(_cursor_idx < static_cast<int>(_accessible.size()) - 1)
        {
            _cursor_idx++;
            ensure_cursor_visible();
            needs_full_refresh = true;
        }
    }

    // Up/Down: freely scroll the map view to explore paths
    // No restrictions — you can look at the whole map
    if(bn::keypad::up_pressed())
    {
        if(_scroll_row > 0)
        {
            _scroll_row--;
            needs_full_refresh = true;
        }
    }
    else if(bn::keypad::down_pressed())
    {
        if(_scroll_row < MAP_ROWS - 6)
        {
            _scroll_row++;
            needs_full_refresh = true;
        }
    }

    // A: enter selected node
    if(bn::keypad::a_pressed())
    {
        int next_row = _state.map.current_row + 1;
        if(next_row < MAP_ROWS && !_accessible.empty() && _cursor_idx < static_cast<int>(_accessible.size()))
        {
            int target_col = _accessible[_cursor_idx];
            map_node& node = _state.map.nodes[next_row][target_col];

            if(node.accessible && node.exists)
            {
                _state.map.move_to(next_row, target_col);
                _state.player.floor = next_row;

                switch(node.type)
                {
                case map_node_type::MONSTER:
                case map_node_type::ELITE:
                case map_node_type::BOSS:
                    return scene_type::COMBAT;
                case map_node_type::REST:
                    return scene_type::REST;
                case map_node_type::EVENT:
                    return scene_type::EVENT;
                case map_node_type::TREASURE:
                    return scene_type::TREASURE;
                case map_node_type::SHOP:
                    return scene_type::SHOP;
                default:
                    break;
                }
            }
        }
    }

    // L or R: open deck viewer
    if(bn::keypad::l_pressed() || bn::keypad::r_pressed())
    {
        if(!_state.player.deck.empty())
            open_deck_viewer();
    }

    // START: open relic viewer
    if(bn::keypad::start_pressed())
    {
        if(!_state.player.relics.empty())
            open_relic_viewer();
    }

    // SELECT: open potion menu on map
    if(bn::keypad::select_pressed())
    {
        // Only open if player has at least one map-usable potion
        bool has_map_potion = false;
        for(int i = 0; i < MAX_POTIONS; ++i)
        {
            if(_state.player.potions[i] != NO_POTION && potion_usable_on_map(_state.player.potions[i]))
            {
                has_map_potion = true;
                break;
            }
        }
        // Open menu even if no usable potions — show what you have
        bool has_any_potion = false;
        for(int i = 0; i < MAX_POTIONS; ++i)
            if(_state.player.potions[i] != NO_POTION) { has_any_potion = true; break; }

        if(has_any_potion)
            open_potion_menu();
    }

    // Blink counter — always ticking
    _cursor_blink++;
    if(_cursor_blink >= 60) _cursor_blink = 0;

    if(needs_full_refresh)
        refresh_display();

    // Always update cursor brackets (handles blink + ensures visibility)
    refresh_cursor();

    return scene_type::MAP;
}

// ============================================================
// refresh_cursor — lightweight, called every frame
// Only updates the bracket sprites around the selected node
// ============================================================
void map_scene::refresh_cursor()
{
    _cursor_sprites.clear();

    int next_row = _state.map.current_row + 1;
    if(next_row >= MAP_ROWS || _accessible.empty() || _cursor_idx >= static_cast<int>(_accessible.size()))
        return;

    // Show brackets most of the time (55 out of 60 frames)
    if(_cursor_blink >= 55)
        return;

    int target_col = _accessible[_cursor_idx];
    int x = node_screen_x(target_col);
    int y = node_screen_y(next_row);

    // Only draw if on screen
    if(y < -70 || y > 70) return;

    _text_gen.set_center_alignment();
    _text_gen.generate(x - 10, y, "[", _cursor_sprites);
    _text_gen.generate(x + 10, y, "]", _cursor_sprites);
}

// ============================================================
// hide_map / show_map — used when overlays open/close
// ============================================================
void map_scene::hide_map_sprites()
{
    for(auto& s : _text_sprites) s.set_visible(false);
    for(auto& s : _node_sprites) s.set_visible(false);
    for(auto& s : _line_sprites) s.set_visible(false);
    for(auto& s : _cursor_sprites) s.set_visible(false);
    if(_player_sprite.has_value()) _player_sprite->set_visible(false);
    _status_bar.clear();
}

void map_scene::show_map_sprites()
{
    for(auto& s : _text_sprites) s.set_visible(true);
    for(auto& s : _node_sprites) s.set_visible(true);
    for(auto& s : _line_sprites) s.set_visible(true);
    for(auto& s : _cursor_sprites) s.set_visible(true);
    if(_player_sprite.has_value()) _player_sprite->set_visible(true);
    _status_bar.refresh(_state, _text_gen);
}

// ============================================================
// refresh_display — full redraw of nodes, lines, text
// Does NOT draw cursor brackets (that's refresh_cursor's job)
// ============================================================
void map_scene::refresh_display()
{
    _text_sprites.clear();
    _node_sprites.clear();
    _line_sprites.clear();
    _player_sprite.reset();

    // NOTE: we do NOT call ensure_cursor_visible() here anymore.
    // It's called explicitly on Left/Right presses and on scene init.
    // This lets Up/Down freely scroll without snapping back.

    // Refresh persistent status bar (HP, gold, relic icons)
    _status_bar.refresh(_state, _text_gen);

    _text_gen.set_center_alignment();

    // Floor indicator below status bar
    {
        bn::string<16> floor_str;
        bn::ostringstream fs(floor_str);
        fs << "Floor " << (_state.map.current_row + 2);
        _text_gen.generate(0, -64, floor_str, _text_sprites);
    }

    int next_row = _state.map.current_row + 1;

    // ============================================================
    // Draw path lines FIRST (behind nodes)
    // ============================================================
    for(int r = 0; r < MAP_ROWS - 1; ++r)
    {
        for(int c = 0; c < MAP_COLS; ++c)
        {
            const map_node& node = _state.map.nodes[r][c];
            if(!node.exists) continue;

            int y1 = node_screen_y(r);
            if(y1 < -80 || y1 > 75) continue;

            int x1 = node_screen_x(c);

            for(int ci = 0; ci < node.num_children; ++ci)
            {
                int child_col = node.children[ci];
                if(child_col < 0 || child_col >= MAP_COLS) continue;
                if(!_state.map.nodes[r + 1][child_col].exists) continue;

                int x2 = node_screen_x(child_col);
                int y2 = node_screen_y(r + 1);

                if(y2 < -80 || y2 > 75) continue;

                int mx = (x1 + x2) / 2;
                int my = (y1 + y2) / 2;

                const char* line_char;
                if(child_col == c)
                    line_char = "|";
                else if(child_col > c)
                    line_char = "/";
                else
                    line_char = "\\";

                if(!_line_sprites.full())
                    _text_gen.generate(mx, my, line_char, _line_sprites);
            }
        }
    }

    // ============================================================
    // Draw nodes
    // ============================================================
    for(int r = 0; r < MAP_ROWS; ++r)
    {
        int y = node_screen_y(r);
        if(y < -65 || y > 65) continue;

        for(int c = 0; c < MAP_COLS; ++c)
        {
            const map_node& node = _state.map.nodes[r][c];
            if(!node.exists) continue;

            int x = node_screen_x(c);

            bool is_current = (r == _state.map.current_row && c == _state.map.current_col);

            if(is_current)
            {
                switch(_state.player.character)
                {
                case character_class::SILENT:
                    _player_sprite = bn::sprite_items::player_silent.create_sprite(x, y);
                    break;
                case character_class::DEFECT:
                    _player_sprite = bn::sprite_items::player_defect.create_sprite(x, y);
                    break;
                default:
                    _player_sprite = bn::sprite_items::player_ironclad.create_sprite(x, y);
                    break;
                }
                _player_sprite->set_scale(0.5);
            }
            else if(node.visited)
            {
                _text_gen.set_center_alignment();
                if(!_text_sprites.full())
                    _text_gen.generate(x, y, ".", _text_sprites);
            }
            else
            {
                if(!_node_sprites.full())
                {
                    switch(node.type)
                    {
                    case map_node_type::MONSTER:
                        _node_sprites.push_back(
                            bn::sprite_items::node_monster.create_sprite(x, y));
                        break;
                    case map_node_type::ELITE:
                        _node_sprites.push_back(
                            bn::sprite_items::node_elite.create_sprite(x, y));
                        break;
                    case map_node_type::BOSS:
                        _node_sprites.push_back(
                            bn::sprite_items::node_boss.create_sprite(x, y));
                        break;
                    case map_node_type::REST:
                        _node_sprites.push_back(
                            bn::sprite_items::node_rest.create_sprite(x, y));
                        break;
                    case map_node_type::SHOP:
                        _text_gen.set_center_alignment();
                        if(!_text_sprites.full())
                            _text_gen.generate(x, y, "$", _text_sprites);
                        break;
                    case map_node_type::EVENT:
                        _text_gen.set_center_alignment();
                        if(!_text_sprites.full())
                            _text_gen.generate(x, y, "?", _text_sprites);
                        break;
                    case map_node_type::TREASURE:
                        _text_gen.set_center_alignment();
                        if(!_text_sprites.full())
                            _text_gen.generate(x, y, "T", _text_sprites);
                        break;
                    default:
                        break;
                    }
                }
            }
        }
    }

    // ============================================================
    // Bottom info
    // ============================================================
    _text_gen.set_center_alignment();

    if(next_row < MAP_ROWS && !_accessible.empty() && _cursor_idx < static_cast<int>(_accessible.size()))
    {
        int target_col = _accessible[_cursor_idx];
        const map_node& selected = _state.map.nodes[next_row][target_col];
        bn::string<32> info;
        bn::ostringstream is(info);
        is << "A:" << node_type_name(selected.type);
        _text_gen.generate(0, 64, info, _text_sprites);
    }
    else if(next_row >= MAP_ROWS)
    {
        _text_gen.generate(0, 64, "End of map!", _text_sprites);
    }
    else
    {
        _text_gen.generate(0, 64, "No path available", _text_sprites);
    }

    // Button hints
    _text_gen.generate(0, 76, "L:Deck  START:Relics  SEL:Pots", _text_sprites);
}

const char* map_scene::node_type_name(map_node_type type)
{
    switch(type)
    {
    case map_node_type::MONSTER:    return "Monster";
    case map_node_type::ELITE:      return "Elite";
    case map_node_type::REST:       return "Rest Site";
    case map_node_type::SHOP:       return "Shop";
    case map_node_type::EVENT:      return "Event";
    case map_node_type::TREASURE:   return "Treasure";
    case map_node_type::BOSS:       return "BOSS";
    default:                        return "???";
    }
}

void map_scene::open_deck_viewer()
{
    _viewing_deck = true;
    _deck_scroll = 0;
    hide_map_sprites();
    refresh_deck_viewer();
}

void map_scene::refresh_deck_viewer()
{
    _deck_sprites.clear();
    _text_gen.set_center_alignment();

    bn::string<32> title;
    bn::ostringstream ts(title);
    ts << "== Deck (" << _state.player.deck.size() << " cards) ==";
    _text_gen.generate(0, -74, title, _deck_sprites);

    _text_gen.set_left_alignment();

    int visible = 7;
    int start = _deck_scroll;
    int total = _state.player.deck.size();

    for(int i = 0; i < visible && (start + i) < total; ++i)
    {
        int idx = start + i;
        int card_id = _state.player.deck[idx];
        const card_def& card = get_card(card_id);
        bool upg = (idx < static_cast<int>(_state.player.deck_upgraded.size()))
                   ? _state.player.deck_upgraded[idx] : false;
        int y = -52 + i * 18;

        bn::string<40> line;
        bn::ostringstream ls(line);
        ls << (idx + 1) << ".";

        // Card type indicator
        switch(card.type)
        {
        case card_type::ATTACK: ls << "A "; break;
        case card_type::SKILL:  ls << "S "; break;
        case card_type::POWER:  ls << "P "; break;
        default:                ls << "  "; break;
        }

        ls << card.name;
        if(upg) ls << "+";
        ls << " [" << (upg ? get_upgrade(card_id).cost : card.cost) << "]";

        _text_gen.generate(-112, y, line, _deck_sprites);
    }

    _text_gen.set_center_alignment();
    if(total > visible)
    {
        bn::string<24> scroll_info;
        bn::ostringstream si(scroll_info);
        si << "Up/Down scroll (" << (start + 1) << "-" << (start + visible > total ? total : start + visible) << "/" << total << ")";
        _text_gen.generate(0, 60, scroll_info, _deck_sprites);
    }

    _text_gen.generate(0, 74, "B/L/R: close", _deck_sprites);
}

void map_scene::close_deck_viewer()
{
    _viewing_deck = false;
    _deck_sprites.clear();
    show_map_sprites();
}

void map_scene::open_relic_viewer()
{
    _viewing_relics = true;
    _relic_scroll = 0;
    hide_map_sprites();
    refresh_relic_viewer();
}

void map_scene::refresh_relic_viewer()
{
    _relic_sprites.clear();
    _text_gen.set_center_alignment();

    bn::string<32> title;
    bn::ostringstream ts(title);
    ts << "== Relics (" << _state.player.relics.size() << "/" << MAX_RELICS << ") ==";
    _text_gen.generate(0, -74, title, _relic_sprites);

    _text_gen.set_left_alignment();

    int visible = 5;
    int start = _relic_scroll;
    int total = _state.player.relics.size();

    for(int i = 0; i < visible && (start + i) < total; ++i)
    {
        int relic_id = _state.player.relics[start + i];
        const relic_def& relic = get_relic(relic_id);
        int y = -48 + i * 26;

        bn::string<36> name_line;
        bn::ostringstream ns(name_line);
        ns << (start + i + 1) << ". " << relic.name;
        _text_gen.generate(-112, y, name_line, _relic_sprites);

        bn::string<36> desc;
        for(int c = 0; c < 34 && relic.description[c] != '\0'; ++c)
            desc.push_back(relic.description[c]);
        _text_gen.generate(-100, y + 12, desc, _relic_sprites);
    }

    _text_gen.set_center_alignment();
    if(total > visible)
        _text_gen.generate(0, 60, "Up/Down to scroll", _relic_sprites);

    _text_gen.generate(0, 74, "B/START: close", _relic_sprites);
}

void map_scene::close_relic_viewer()
{
    _viewing_relics = false;
    _relic_sprites.clear();
    show_map_sprites();
}

void map_scene::open_potion_menu()
{
    _using_potion = true;
    _potion_cursor = 0;
    hide_map_sprites();
    refresh_potion_menu();
}

void map_scene::refresh_potion_menu()
{
    _potion_sprites.clear();
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -74, "== Potions (A:use B:back) ==", _potion_sprites);

    _text_gen.set_left_alignment();
    for(int i = 0; i < MAX_POTIONS; ++i)
    {
        bn::string<36> line;
        bn::ostringstream ls(line);

        if(_potion_cursor == i) ls << "> "; else ls << "  ";

        int pid = _state.player.potions[i];
        if(pid == NO_POTION)
        {
            ls << "(empty)";
        }
        else
        {
            const potion_def& pot = get_potion(pid);
            ls << pot.name;
            if(!potion_usable_on_map(pid))
                ls << " [combat]";
        }

        _text_gen.generate(-90, -40 + i * 24, line, _potion_sprites);

        // Show description if selected
        if(_potion_cursor == i && pid != NO_POTION)
        {
            const potion_def& pot = get_potion(pid);
            bn::string<36> desc;
            for(int c = 0; c < 34 && pot.description[c] != '\0'; ++c)
                desc.push_back(pot.description[c]);
            _text_gen.generate(-80, -40 + i * 24 + 14, desc, _potion_sprites);
        }
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 72, "Only healing potions on map", _potion_sprites);
}

void map_scene::close_potion_menu()
{
    _using_potion = false;
    _potion_sprites.clear();
    show_map_sprites();
}

} // namespace gs
