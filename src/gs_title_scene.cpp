#include "gs_title_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_display.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_ptr.h"
#include "bn_string_view.h"
#include "bn_string.h"
#include "bn_blending.h"
#include "bn_regular_bg_items_bg_title.h"
#include "gs_save.h"

namespace gs
{

title_scene::title_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _blink_timer(0),
    _blink_visible(true),
    _fade_timer(30),
    _fading_out(false),
    _menu_cursor(0),
    _menu_active(false),
    _char_select(false),
    _char_cursor(0),
    _asc_select(false),
    _asc_cursor(0),
    _has_save(has_save()),
    _continue_mode(false),
    _menu_items(_has_save ? 3 : 2)
{
    _bg = bn::regular_bg_items::bg_title.create_bg(0, 0);

    // Load persistent data (max ascension levels)
    load_persistent(_state);

    _text_gen.set_center_alignment();
    _text_gen.generate(0, -50, "GBA SPIRE", _text_sprites);
    _text_gen.generate(0, -32, "~ Slay the Spire ~", _text_sprites);
    _text_gen.generate(0, 40, "Press START", _text_sprites);

    bn::bg_palettes::set_fade_color(bn::color(0, 0, 0));
    bn::bg_palettes::set_fade_intensity(1);
}

void title_scene::refresh_menu()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -50, "GBA SPIRE", _text_sprites);
    _text_gen.generate(0, -32, "~ Slay the Spire ~", _text_sprites);

    _text_gen.set_left_alignment();

    int y = 0;

    // Continue option (only if save exists)
    if(_has_save)
    {
        bn::string<20> opt;
        bn::ostringstream os(opt);
        if(_menu_cursor == 0) os << "> "; else os << "  ";
        os << "Continue";
        _text_gen.generate(-40, y, opt, _text_sprites);
        y += 16;
    }

    // New Game
    {
        int idx = _has_save ? 1 : 0;
        bn::string<20> opt;
        bn::ostringstream os(opt);
        if(_menu_cursor == idx) os << "> "; else os << "  ";
        os << "New Game";
        _text_gen.generate(-40, y, opt, _text_sprites);
        y += 16;
    }

    // Compendium
    {
        int idx = _has_save ? 2 : 1;
        bn::string<20> opt;
        bn::ostringstream os(opt);
        if(_menu_cursor == idx) os << "> "; else os << "  ";
        os << "Compendium";
        _text_gen.generate(-40, y, opt, _text_sprites);
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 60, "A: select", _text_sprites);
}

void title_scene::refresh_char_select()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -60, "Choose Your Character", _text_sprites);

    _text_gen.set_left_alignment();

    {
        bn::string<32> opt;
        bn::ostringstream os(opt);
        if(_char_cursor == 0) os << "> "; else os << "  ";
        os << "Ironclad (80 HP)";
        _text_gen.generate(-60, -30, opt, _text_sprites);
    }
    {
        _text_gen.set_left_alignment();
        _text_gen.generate(-36, -18, "Strength & Block", _text_sprites);
    }

    {
        bn::string<32> opt;
        bn::ostringstream os(opt);
        if(_char_cursor == 1) os << "> "; else os << "  ";
        os << "Silent (70 HP)";
        _text_gen.generate(-60, 0, opt, _text_sprites);
    }
    {
        _text_gen.set_left_alignment();
        _text_gen.generate(-36, 12, "Poison & Shivs", _text_sprites);
    }

    {
        bn::string<32> opt;
        bn::ostringstream os(opt);
        if(_char_cursor == 2) os << "> "; else os << "  ";
        os << "Defect (75 HP)";
        _text_gen.generate(-60, 30, opt, _text_sprites);
    }
    {
        _text_gen.set_left_alignment();
        _text_gen.generate(-36, 42, "Orbs & Focus", _text_sprites);
    }

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 66, "A: select  B: back", _text_sprites);
}

void title_scene::refresh_asc_select()
{
    _text_sprites.clear();
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -72, "Ascension Level", _text_sprites);

    // Character name
    const char* char_name = "Ironclad";
    if(_char_cursor == 1) char_name = "Silent";
    else if(_char_cursor == 2) char_name = "Defect";

    int char_idx = static_cast<int>(_char_cursor);
    int max_asc = _state.max_ascension[char_idx];
    if(max_asc > 20) max_asc = 20;

    {
        bn::string<32> info;
        bn::ostringstream is(info);
        is << char_name << " (max unlocked: " << max_asc << ")";
        _text_gen.generate(0, -54, info, _text_sprites);
    }

    // Big ascension number
    {
        bn::string<8> num;
        bn::ostringstream ns(num);
        ns << _asc_cursor;
        _text_gen.generate(0, -20, num, _text_sprites);
    }

    _text_gen.generate(0, -4, "<  Left/Right  >", _text_sprites);

    // Description of the selected ascension level
    _text_gen.set_center_alignment();

    const char* desc = "Normal difficulty.";
    switch(_asc_cursor)
    {
        case 1:  desc = "Elites more common"; break;
        case 2:  desc = "Enemies deal +1 damage"; break;
        case 3:  desc = "Even more elites on map"; break;
        case 4:  desc = "Tougher normal enemies"; break;
        case 5:  desc = "Rest heals 25% (not 30%)"; break;
        case 6:  desc = "Start with -10 gold"; break;
        case 7:  desc = "Normal enemies +25% HP"; break;
        case 8:  desc = "Elites +40% HP"; break;
        case 9:  desc = "Bosses +50% HP"; break;
        case 10: desc = "Start with -4 max HP"; break;
        case 11: desc = "Less gold from combat"; break;
        case 12: desc = "Upgraded cards less common"; break;
        case 13: desc = "Worse event outcomes"; break;
        case 14: desc = "Start with -5 more max HP"; break;
        case 15: desc = "Rest costs gold"; break;
        case 16: desc = "Enemies hit even harder"; break;
        case 17: desc = "Enemies deal +3 damage"; break;
        case 18: desc = "Rest heals only 15%"; break;
        case 19: desc = "Bosses have new abilities"; break;
        case 20: desc = "Ultimate challenge!"; break;
        default: break;
    }
    _text_gen.generate(0, 20, desc, _text_sprites);

    _text_gen.set_center_alignment();
    _text_gen.generate(0, 72, "A: start  B: back", _text_sprites);
}

scene_type title_scene::update()
{

    // Ascension select screen
    if(_asc_select)
    {
        int char_idx = static_cast<int>(_char_cursor);
        int max_asc = _state.max_ascension[char_idx];
        if(max_asc > 20) max_asc = 20;

        if(bn::keypad::left_pressed() && _asc_cursor > 0)
        {
            _asc_cursor--;
            refresh_asc_select();
        }
        else if(bn::keypad::right_pressed() && _asc_cursor < max_asc)
        {
            _asc_cursor++;
            refresh_asc_select();
        }

        if(bn::keypad::a_pressed())
        {
            // Start the game!
            clear_save();
            character_class ch = character_class::IRONCLAD;
            if(_char_cursor == 1) ch = character_class::SILENT;
            else if(_char_cursor == 2) ch = character_class::DEFECT;
            _state.new_game(ch, _asc_cursor);
            return scene_type::ANCIENT_RELIC;
        }

        if(bn::keypad::b_pressed())
        {
            _asc_select = false;
            _char_select = true;
            refresh_char_select();
        }

        return scene_type::TITLE;
    }

    // Character select screen
    if(_char_select)
    {
        if(bn::keypad::up_pressed() && _char_cursor > 0)
        {
            _char_cursor--;
            refresh_char_select();
        }
        else if(bn::keypad::down_pressed() && _char_cursor < 2)
        {
            _char_cursor++;
            refresh_char_select();
        }

        if(bn::keypad::a_pressed())
        {
            // Go to ascension select
            _char_select = false;
            _asc_select = true;
            _asc_cursor = 0;
            refresh_asc_select();
        }

        if(bn::keypad::b_pressed())
        {
            _char_select = false;
            refresh_menu();
        }

        return scene_type::TITLE;
    }

    // Before menu: press START
    if(!_menu_active)
    {
        _blink_timer++;
        if(_blink_timer >= 30)
        {
            _blink_timer = 0;
            _blink_visible = !_blink_visible;
            int start_idx = _text_sprites.size() > 3 ? _text_sprites.size() - 3 : 0;
            for(int i = start_idx; i < _text_sprites.size(); ++i)
            {
                _text_sprites[i].set_visible(_blink_visible);
            }
        }

        if(bn::keypad::start_pressed() || bn::keypad::a_pressed())
        {
            _menu_active = true;
            refresh_menu();
        }

        return scene_type::TITLE;
    }

    // Menu navigation
    if(bn::keypad::up_pressed() && _menu_cursor > 0)
    {
        _menu_cursor--;
        refresh_menu();
    }
    else if(bn::keypad::down_pressed() && _menu_cursor < _menu_items - 1)
    {
        _menu_cursor++;
        refresh_menu();
    }

    if(bn::keypad::a_pressed() || bn::keypad::start_pressed())
    {
        int continue_idx = 0;                       // only valid if _has_save
        int new_game_idx = _has_save ? 1 : 0;
        int compendium_idx = _has_save ? 2 : 1;

        if(_has_save && _menu_cursor == continue_idx)
        {
            // Continue saved game
            load_game(_state);
            return scene_type::MAP;
        }
        else if(_menu_cursor == new_game_idx)
        {
            // New game — go to character select
            _char_select = true;
            refresh_char_select();
        }
        else if(_menu_cursor == compendium_idx)
        {
            return scene_type::GAME_OVER; // compendium
        }
    }

    return scene_type::TITLE;
}

} // namespace gs
