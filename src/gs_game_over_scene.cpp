#include "gs_game_over_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "gs_save.h"

namespace gs
{

game_over_scene::game_over_scene(game_state& state, bn::sprite_text_generator& text_gen, bool victory) :
    _state(state),
    _text_gen(text_gen),
    _victory(victory)
{
    _text_gen.set_center_alignment();

    if(_victory)
    {
        _text_gen.generate(0, -40, "*** VICTORY ***", _text_sprites);
        _text_gen.generate(0, -16, "The Spire is conquered!", _text_sprites);

        // Unlock next ascension level for this character
        int char_idx = static_cast<int>(_state.player.character);
        if(char_idx >= 0 && char_idx < 3)
        {
            if(_state.ascension >= _state.max_ascension[char_idx] &&
               _state.max_ascension[char_idx] < 20)
            {
                _state.max_ascension[char_idx] = _state.ascension + 1;
            }
        }

        // Show ascension info
        if(_state.ascension > 0)
        {
            bn::string<32> asc_str;
            bn::ostringstream as(asc_str);
            as << "Ascension " << _state.ascension << " cleared!";
            _text_gen.generate(0, -4, asc_str, _text_sprites);
        }
    }
    else
    {
        _text_gen.generate(0, -40, "GAME OVER", _text_sprites);
        _text_gen.generate(0, -16, "The Spire claims another.", _text_sprites);
    }

    // Stats
    {
        bn::string<32> floor_str;
        bn::ostringstream fs(floor_str);
        fs << "Reached Floor: " << (_state.player.floor + 1);
        _text_gen.generate(0, 10, floor_str, _text_sprites);
    }

    {
        bn::string<32> deck_str;
        bn::ostringstream ds(deck_str);
        ds << "Deck Size: " << _state.player.deck.size();
        _text_gen.generate(0, 26, deck_str, _text_sprites);
    }

    {
        bn::string<32> gold_str;
        bn::ostringstream gs(gold_str);
        gs << "Gold: " << _state.player.gold;
        _text_gen.generate(0, 42, gold_str, _text_sprites);
    }

    _text_gen.generate(0, 66, "Press START for new game", _text_sprites);

    // Save max_ascension to state before clearing
    // (clear_save preserves max_ascension automatically)
    clear_save();
}

scene_type game_over_scene::update()
{
    if(bn::keypad::start_pressed())
    {
        return scene_type::TITLE;
    }

    return scene_type::GAME_OVER;
}

} // namespace gs
