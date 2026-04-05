#include "gs_compendium_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "bn_bg_palettes.h"

namespace gs
{

compendium_scene::compendium_scene(bn::sprite_text_generator& text_gen) :
    _text_gen(text_gen),
    _selected(0)
{
    bn::bg_palettes::set_fade_intensity(0);
    refresh_display();
}

scene_type compendium_scene::update()
{
    bool needs_refresh = false;

    if(bn::keypad::up_pressed())
    {
        if(_selected > 0)
        {
            _selected--;
            needs_refresh = true;
        }
    }
    else if(bn::keypad::down_pressed())
    {
        if(_selected < CARD_COUNT - 1)
        {
            _selected++;
            needs_refresh = true;
        }
    }

    // Page up/down with L/R
    if(bn::keypad::l_pressed())
    {
        _selected -= 5;
        if(_selected < 0) _selected = 0;
        needs_refresh = true;
    }
    else if(bn::keypad::r_pressed())
    {
        _selected += 5;
        if(_selected >= CARD_COUNT) _selected = CARD_COUNT - 1;
        needs_refresh = true;
    }

    if(bn::keypad::b_pressed() || bn::keypad::start_pressed())
    {
        return scene_type::TITLE;
    }

    if(needs_refresh)
    {
        refresh_display();
    }

    return scene_type::GAME_OVER; // reuse as compendium scene type
}

void compendium_scene::refresh_display()
{
    _text_sprites.clear();
    _card_sprite.reset();

    _text_gen.set_center_alignment();
    _text_gen.generate(0, -76, "== Card Compendium ==", _text_sprites);

    const card_def& card = get_card(_selected);

    // Card sprite (large, centered)
    _card_sprite = create_card_sprite(_selected, 0, -36);
    _card_sprite->set_scale(2);

    // Card number
    {
        bn::string<16> num;
        bn::ostringstream ns(num);
        ns << (_selected + 1) << " / " << CARD_COUNT;
        _text_gen.generate(0, -14, num, _text_sprites);
    }

    // Card name
    {
        bn::string<24> name;
        bn::ostringstream ns(name);
        ns << card.name;
        _text_gen.generate(0, 2, name, _text_sprites);
    }

    // Type and rarity
    {
        bn::string<24> info;
        bn::ostringstream is(info);

        switch(card.type)
        {
        case card_type::ATTACK: is << "Attack"; break;
        case card_type::SKILL:  is << "Skill"; break;
        case card_type::POWER:  is << "Power"; break;
        default: is << "???"; break;
        }

        is << " | ";

        switch(card.rarity)
        {
        case card_rarity::BASIC:     is << "Basic"; break;
        case card_rarity::COMMON:    is << "Common"; break;
        case card_rarity::UNCOMMON:  is << "Uncommon"; break;
        case card_rarity::RARE:      is << "Rare"; break;
        default: is << "???"; break;
        }

        _text_gen.generate(0, 16, info, _text_sprites);
    }

    // Cost
    {
        bn::string<16> cost;
        bn::ostringstream cs(cost);
        cs << "Cost: ";
        if(card.cost == -1)
            cs << "X";
        else
            cs << card.cost;
        _text_gen.generate(0, 30, cost, _text_sprites);
    }

    // Description
    {
        // Split description into lines if needed
        bn::string<32> line1;
        bn::string<32> line2;
        int desc_len = 0;
        while(card.description[desc_len] != '\0') desc_len++;

        if(desc_len <= 28)
        {
            for(int c = 0; c < desc_len; ++c)
            {
                line1.push_back(card.description[c]);
            }
            _text_gen.generate(0, 46, line1, _text_sprites);
        }
        else
        {
            // Find a good split point
            int split = 28;
            while(split > 0 && card.description[split] != ' ') split--;
            if(split == 0) split = 28;

            for(int c = 0; c < split; ++c)
            {
                line1.push_back(card.description[c]);
            }
            _text_gen.generate(0, 42, line1, _text_sprites);

            int start = split;
            if(card.description[start] == ' ') start++;
            for(int c = start; c < desc_len && line2.size() < 30; ++c)
            {
                line2.push_back(card.description[c]);
            }
            _text_gen.generate(0, 54, line2, _text_sprites);
        }
    }

    // Navigation hints
    _text_gen.generate(0, 72, "U/D:browse L/R:page B:back", _text_sprites);
}

} // namespace gs
