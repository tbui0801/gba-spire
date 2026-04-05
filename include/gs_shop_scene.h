#ifndef GS_SHOP_SCENE_H
#define GS_SHOP_SCENE_H

#include "gs_scene.h"
#include "gs_game_state.h"
#include "gs_card_upgrades.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"
#include "bn_string.h"

namespace gs
{

// Shop tabs
enum class shop_tab
{
    CARDS,
    RELICS,
    POTIONS,
    SERVICES
};

// A shop item (card, relic, potion, or service)
struct shop_item
{
    int id;         // card_id, relic_id, potion_id, or service index
    int price;
    bool sold;      // already purchased
};

class shop_scene : public scene
{
public:
    shop_scene(game_state& state, bn::sprite_text_generator& text_gen);
    scene_type update() override;

private:
    game_state& _state;
    bn::sprite_text_generator& _text_gen;
    bn::vector<bn::sprite_ptr, 128> _text_sprites;

    shop_tab _tab;
    int _cursor;

    // Shop inventory (generated once on entry)
    bn::vector<shop_item, 5> _cards;     // 5 cards for sale
    bn::vector<shop_item, 3> _relics;    // 3 relics for sale
    bn::vector<shop_item, 2> _potions;   // 2 potions for sale
    int _remove_price;
    bool _remove_used;

    void generate_inventory();
    int card_price(int card_id) const;
    int relic_price(int relic_id) const;

    void refresh_display();
    void refresh_cards();
    void refresh_relics();
    void refresh_potions();
    void refresh_services();

    int current_list_size() const;
};

} // namespace gs

#endif // GS_SHOP_SCENE_H
