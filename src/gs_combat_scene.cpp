#include "gs_combat_scene.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_display.h"
#include "bn_string.h"
#include "bn_bg_palettes.h"
#include "bn_fixed.h"

#include "bn_sprite_items_player_ironclad.h"
#include "bn_sprite_items_player_silent.h"
#include "bn_sprite_items_player_defect.h"
#include "bn_sprite_items_enemy_jawworm.h"
#include "bn_sprite_items_enemy_cultist.h"
#include "bn_sprite_items_enemy_louse.h"
#include "bn_sprite_items_enemy_boss.h"
#include "gs_card_sprites.h"
#include "gs_card_upgrades.h"
#include "bn_sprite_items_icon_heart.h"
#include "bn_sprite_items_icon_shield.h"
#include "bn_sprite_items_icon_energy.h"
#include "bn_sprite_items_intent_attack.h"
#include "bn_sprite_items_intent_defend.h"
#include "bn_sprite_items_intent_buff.h"
#include "bn_regular_bg_items_bg_combat.h"

namespace gs
{

// Enemy X positions based on count
static int enemy_x(int idx, int total)
{
    if(total == 1) return 60;
    if(total == 2) return 40 + idx * 40;
    return 24 + idx * 36; // 3 enemies
}

static const int ENEMY_Y = 10;

combat_scene::combat_scene(game_state& state, bn::sprite_text_generator& text_gen) :
    _state(state),
    _text_gen(text_gen),
    _dmg_float_timer(0),
    _result_timer(0),
    _shake_timer(0),
    _shake_enemy_idx(0),
    _viewing_pile(false),
    _viewing_draw(true),
    _pile_scroll(0),
    _using_potion(false),
    _potion_cursor(0),
    _potion_targeting(false),
    _potion_target_slot(-1),
    _viewing_relics(false),
    _relic_scroll(0)
{
    _bg = bn::regular_bg_items::bg_combat.create_bg(0, 0);

    map_node* node = _state.map.current_node();
    bool is_elite = node && (node->type == map_node_type::ELITE);
    bool is_boss = node && (node->type == map_node_type::BOSS);

    if(node && node->num_encounters > 1)
    {
        _combat.init_multi(_state.player, _state.random,
            node->encounters.data(), node->num_encounters);
    }
    else
    {
        enemy_type enc = enemy_type::JAW_WORM;
        if(node) enc = node->encounters[0];
        _combat.init(_state.player, _state.random, enc);
    }

    _combat.apply_ascension(_state.ascension, is_elite, is_boss);

    // Neow's Lament: first 3 combats, enemies have 1 HP
    if(_state.player.has_relic(54) && _state.combats_won < 3)
    {
        for(int i = 0; i < _combat.num_enemies; ++i)
            if(_combat.enemies[i].alive)
            {
                _combat.enemies[i].hp = 1;
                _combat.enemies[i].max_hp = 1;
            }
    }

    // Pantograph: heal 25 HP at boss start
    if(is_boss && _state.player.has_relic(36))
    {
        _state.player.hp += 25;
        if(_state.player.hp > _state.player.max_hp)
            _state.player.hp = _state.player.max_hp;
    }

    // Mark of Pain: add 2 Wounds to draw pile
    if(_state.player.has_relic(67))
    {
        _combat.deck.add_to_draw(WOUND_CARD, false);
        _combat.deck.add_to_draw(WOUND_CARD, false);
    }

    _combat.start_player_turn();
    create_character_sprites();
    create_enemy_sprites();
    refresh_intent_icons();
    refresh_icon_sprites();
    refresh_ui();
    refresh_hand();
    refresh_card_info();
}

void combat_scene::create_character_sprites()
{
    switch(_state.player.character)
    {
    case character_class::SILENT:
        _player_sprite = bn::sprite_items::player_silent.create_sprite(-80, ENEMY_Y);
        break;
    case character_class::DEFECT:
        _player_sprite = bn::sprite_items::player_defect.create_sprite(-80, ENEMY_Y);
        break;
    default:
        _player_sprite = bn::sprite_items::player_ironclad.create_sprite(-80, ENEMY_Y);
        break;
    }
}

void combat_scene::create_enemy_sprites()
{
    for(int i = 0; i < MAX_ENEMIES; ++i)
    {
        _enemy_sprites[i].reset();
        _intent_sprites[i].reset();
    }

    for(int i = 0; i < _combat.num_enemies; ++i)
    {
        if(!_combat.enemies[i].alive) continue;

        int x = enemy_x(i, _combat.num_enemies);

        // Map enemy types to available sprites
        // We have 4 sprite sets: jawworm, cultist, louse, boss
        switch(_combat.enemies[i].type)
        {
        // Cultist-like (humanoid enemies)
        case enemy_type::CULTIST:
        case enemy_type::CHOSEN:
        case enemy_type::SLAVERS:
        case enemy_type::NEMESIS:
        case enemy_type::REPTOMANCER:
            _enemy_sprites[i] = bn::sprite_items::enemy_cultist.create_sprite(x, ENEMY_Y);
            break;

        // Louse-like (small/beast enemies)
        case enemy_type::LOUSE_RED:
        case enemy_type::LOUSE_GREEN:
        case enemy_type::SMALL_SLIME:
        case enemy_type::FUNGI_BEAST:
        case enemy_type::BYRD:
        case enemy_type::SENTRY:
        case enemy_type::ORB_WALKER:
            _enemy_sprites[i] = bn::sprite_items::enemy_louse.create_sprite(x, ENEMY_Y);
            break;

        // Boss-like (large enemies)
        case enemy_type::SLIME_BOSS:
        case enemy_type::THE_GUARDIAN:
        case enemy_type::HEXAGHOST:
        case enemy_type::CHAMP:
        case enemy_type::COLLECTOR:
        case enemy_type::AUTOMATON:
        case enemy_type::AWAKENED_ONE:
        case enemy_type::TIME_EATER:
        case enemy_type::DONU:
        case enemy_type::DECA:
        case enemy_type::GIANT_HEAD:
        case enemy_type::WRITHING_MASS:
        case enemy_type::BOOK_OF_STABBING:
        case enemy_type::BOOK_OF_STABBING_ELITE:
        case enemy_type::GREMLIN_LEADER:
            _enemy_sprites[i] = bn::sprite_items::enemy_boss.create_sprite(x, ENEMY_Y - 6);
            break;

        // Jaw Worm-like (medium enemies, default)
        default:
            _enemy_sprites[i] = bn::sprite_items::enemy_jawworm.create_sprite(x, ENEMY_Y);
            break;
        }
    }
}

void combat_scene::refresh_intent_icons()
{
    for(int i = 0; i < MAX_ENEMIES; ++i)
        _intent_sprites[i].reset();

    // Runic Dome: can't see enemy intent
    if(_state.player.has_relic(64))
        return;

    for(int i = 0; i < _combat.num_enemies; ++i)
    {
        if(!_combat.enemies[i].alive) continue;
        int x = enemy_x(i, _combat.num_enemies);
        int y = ENEMY_Y - 22;

        switch(_combat.enemies[i].intent)
        {
        case enemy_intent::ATTACK:
        case enemy_intent::ATTACK_DEFEND:
        case enemy_intent::ATTACK_DEBUFF:
            _intent_sprites[i] = bn::sprite_items::intent_attack.create_sprite(x, y);
            break;
        case enemy_intent::DEFEND:
            _intent_sprites[i] = bn::sprite_items::intent_defend.create_sprite(x, y);
            break;
        case enemy_intent::BUFF:
            _intent_sprites[i] = bn::sprite_items::intent_buff.create_sprite(x, y);
            break;
        case enemy_intent::DEBUFF:
            _intent_sprites[i] = bn::sprite_items::intent_buff.create_sprite(x, y);
            break;
        default:
            break;
        }
    }
}

void combat_scene::refresh_icon_sprites()
{
    _icon_sprites.clear();
    _icon_sprites.push_back(bn::sprite_items::icon_heart.create_sprite(-112, -6));
    if(_combat.player_status.block > 0)
        _icon_sprites.push_back(bn::sprite_items::icon_shield.create_sprite(-112, 6));
    _icon_sprites.push_back(bn::sprite_items::icon_energy.create_sprite(-50, -6));
}

void combat_scene::shake_enemy()
{
    if(_shake_timer > 0)
    {
        int idx = _shake_enemy_idx;
        if(idx < MAX_ENEMIES && _enemy_sprites[idx].has_value())
        {
            int base_x = enemy_x(idx, _combat.num_enemies);
            int offset = (_shake_timer % 4 < 2) ? 2 : -2;
            _enemy_sprites[idx]->set_x(base_x + offset);
            _shake_timer--;
            if(_shake_timer == 0)
                _enemy_sprites[idx]->set_x(base_x);
        }
        else
        {
            _shake_timer = 0;
        }
    }
}

void combat_scene::show_damage_number(int amount, int enemy_idx)
{
    _dmg_sprites.clear();
    _text_gen.set_center_alignment();
    bn::string<8> s;
    bn::ostringstream os(s);
    os << amount;
    int x = enemy_x(enemy_idx, _combat.num_enemies);
    _text_gen.generate(x, ENEMY_Y - 8, s, _dmg_sprites);
    _dmg_float_timer = 25;
}

void combat_scene::show_player_damage(int amount)
{
    _dmg_sprites.clear();
    _text_gen.set_center_alignment();
    bn::string<8> s;
    bn::ostringstream os(s);
    os << amount;
    _text_gen.generate(-80, ENEMY_Y - 8, s, _dmg_sprites);
    _dmg_float_timer = 25;
}

void combat_scene::update_damage_float()
{
    if(_dmg_float_timer > 0)
    {
        _dmg_float_timer--;
        for(auto& spr : _dmg_sprites)
            spr.set_y(spr.y() - 1);
        if(_dmg_float_timer == 0)
            _dmg_sprites.clear();
    }
}

void combat_scene::open_pile_viewer(bool draw_pile)
{
    _viewing_pile = true;
    _viewing_draw = draw_pile;
    _pile_scroll = 0;
    refresh_pile_viewer();
}

void combat_scene::refresh_pile_viewer()
{
    _pile_sprites.clear();
    _text_gen.set_center_alignment();

    const char* title = _viewing_draw ? "== Draw Pile ==" : "== Discard Pile ==";
    _text_gen.generate(0, -74, title, _pile_sprites);

    const auto& pile = _viewing_draw ? _combat.deck.draw_pile() : _combat.deck.discard_pile();

    int visible = 8;
    int start = _pile_scroll;
    if(start > static_cast<int>(pile.size()) - visible)
        start = pile.size() > static_cast<unsigned>(visible) ? pile.size() - visible : 0;
    _pile_scroll = start;

    const auto& pile_upg = _viewing_draw ? _combat.deck.draw_pile_upgraded() : _combat.deck.discard_pile_upgraded();

    _text_gen.set_left_alignment();
    for(int i = 0; i < visible && (start + i) < static_cast<int>(pile.size()); ++i)
    {
        int idx = start + i;
        const card_def& card = get_card(pile[idx]);
        bool upg = (idx < static_cast<int>(pile_upg.size())) ? pile_upg[idx] : false;
        int display_cost = upg ? get_upgrade(card.id).cost : card.cost;
        bn::string<32> line;
        bn::ostringstream ls(line);
        ls << (idx + 1) << ". " << card.name;
        if(upg) ls << "+";
        ls << " [" << display_cost << "]";
        _text_gen.generate(-100, -54 + i * 16, line, _pile_sprites);
    }

    _text_gen.set_center_alignment();
    bn::string<20> count;
    bn::ostringstream cs(count);
    cs << pile.size() << " cards total";
    _text_gen.generate(0, 74, count, _pile_sprites);
}

void combat_scene::close_pile_viewer()
{
    _viewing_pile = false;
    _pile_sprites.clear();
}

void combat_scene::open_potion_menu()
{
    _using_potion = true;
    _potion_cursor = 0;
    refresh_potion_menu();
}

void combat_scene::refresh_potion_menu()
{
    _potion_sprites.clear();
    _text_gen.set_center_alignment();
    _text_gen.generate(0, -74, "== Potions (A:use B:back) ==", _potion_sprites);

    _text_gen.set_left_alignment();
    for(int i = 0; i < MAX_POTIONS; ++i)
    {
        bn::string<32> line;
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
        }

        _text_gen.generate(-90, -40 + i * 24, line, _potion_sprites);

        // Show description if selected
        if(_potion_cursor == i && pid != NO_POTION)
        {
            const potion_def& pot = get_potion(pid);
            bn::string<32> desc;
            for(int c = 0; c < 30 && pot.description[c] != '\0'; ++c)
                desc.push_back(pot.description[c]);
            _text_gen.generate(-80, -40 + i * 24 + 14, desc, _potion_sprites);
        }
    }
}

void combat_scene::close_potion_menu()
{
    _using_potion = false;
    _potion_sprites.clear();
}

void combat_scene::open_relic_viewer()
{
    _viewing_relics = true;
    _relic_scroll = 0;
    refresh_relic_viewer();
}

void combat_scene::refresh_relic_viewer()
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

void combat_scene::close_relic_viewer()
{
    _viewing_relics = false;
    _relic_sprites.clear();
}

void combat_scene::refresh_hand()
{
    _hand_sprites.clear();
    _card_sprites.clear();

    const auto& hand = _combat.deck.hand();
    if(hand.empty()) return;

    int hand_size = hand.size();
    int spacing = (hand_size <= 7) ? 28 : (220 / hand_size);  // shrink spacing for large hands
    int total_width = hand_size * spacing;
    int start_x = -total_width / 2 + spacing / 2;

    _text_gen.set_center_alignment();

    for(int i = 0; i < hand_size; ++i)
    {
        const card_def& card = get_card(hand[i]);
        bool upg = _combat.deck.is_hand_upgraded(i);
        int display_cost = upg ? get_upgrade(card.id).cost : card.cost;
        int x = start_x + i * spacing;
        int y = 52;
        if(i == _combat.selected_card_index) y = 44;

        _card_sprites.push_back(create_card_sprite(hand[i], x, y));

        bn::string<4> cost_str;
        bn::ostringstream cs(cost_str);
        cs << display_cost;
        _text_gen.generate(x - 8, y - 10, cost_str, _hand_sprites);
    }

    int sel_x = start_x + _combat.selected_card_index * spacing;
    _text_gen.generate(sel_x, 66, "^", _hand_sprites);
}

void combat_scene::refresh_card_info()
{
    _info_sprites.clear();
    const auto& hand = _combat.deck.hand();
    if(hand.empty()) return;
    if(_combat.selected_card_index >= hand.size()) return;

    int sel = _combat.selected_card_index;
    const card_def& card = get_card(hand[sel]);
    bool upg = _combat.deck.is_hand_upgraded(sel);
    int display_cost = upg ? get_upgrade(card.id).cost : card.cost;
    _text_gen.set_center_alignment();

    // Dynamic description with real calculated values at the very bottom
    if(_combat.phase == combat_phase::TARGET_SELECT)
    {
        _text_gen.generate(0, 74, "<  Select target  >", _info_sprites);
    }
    else
    {
        bn::string<40> desc;
        build_card_description(card.id, upg, desc);
        _text_gen.generate(0, 74, desc, _info_sprites);
    }
}

void combat_scene::build_card_description(int card_id, bool upgraded, bn::string<40>& out)
{
    bn::ostringstream os(out);

    const card_def& card = get_card(card_id);
    int v = card.value;
    int v2 = card.value2;
    if(upgraded)
    {
        upgrade_values uv = get_upgrade(card_id);
        v = uv.value;
        v2 = uv.value2;
    }

    int str = _combat.player_status.strength;
    int dex = _combat.player_status.dexterity;
    int weak = _combat.player_status.weak;

    // Calculate damage (attack value + strength, reduced by weak)
    int dmg = v + str;
    if(weak > 0 && card.type == card_type::ATTACK) dmg = dmg * 3 / 4;
    if(dmg < 0) dmg = 0;

    // Calculate block (value + dexterity)
    int blk = v + dex;
    if(blk < 0) blk = 0;

    switch(card_id)
    {
    // === IRONCLAD ===
    case 0: os << "Deal " << dmg << " damage."; break; // Strike
    case 1: os << "Gain " << blk << " Block."; break; // Defend
    case 2: os << "Deal " << dmg << " dmg. " << v2 << " Vuln."; break; // Bash
    case 3: os << "Deal " << dmg << " dmg to ALL."; break; // Cleave
    case 4: { int b2 = v2 + dex; if(b2<0)b2=0; os << b2 << " Block. " << dmg << " dmg."; break; } // Iron Wave
    case 5: os << dmg << " dmg. Draw " << v2 << "."; break; // Pommel Strike
    case 6: os << "Deal " << dmg << " dmg x" << v2 << "."; break; // Twin Strike
    case 7: os << dmg << " dmg. Copy to discard."; break; // Anger
    case 8: os << "Deal dmg = Block (" << _combat.player_status.block << ")."; break; // Body Slam
    case 9: os << dmg << " dmg. Only if all ATK."; break; // Clash
    case 10: os << dmg << " dmg x" << v2 << " random."; break; // Sword Boomerang
    case 11: os << "Deal " << dmg << " damage."; break; // Headbutt
    case 12: os << dmg << " dmg. Shuffle Wound."; break; // Wild Strike
    case 13: os << dmg << " to ALL. Vuln " << v2 << " ALL."; break; // Thunderclap
    case 14: os << "Gain " << blk << " Block."; break; // Armaments
    case 15: os << blk << " Block. Draw " << v2 << "."; break; // Shrug It Off
    case 16: os << blk << " Block. Exhaust 1."; break; // True Grit
    case 17: os << "+" << v << " Str this turn."; break; // Flex
    case 18: os << "Draw " << v << ". Exhaust."; break; // Warcry
    case 19: os << "Play top of draw pile."; break; // Havoc
    case 20: os << "Deal " << dmg << " damage."; break; // Carnage
    case 21: os << dmg << " dmg. " << v2 << " Weak+Vuln."; break; // Uppercut
    case 22: os << "Lose " << v2 << " HP. " << dmg << " dmg."; break; // Hemo Strike
    case 23: os << dmg << " dmg. If kill: +2 NRG."; break; // Reaper variant / Rampage
    case 24: os << "Gain " << blk << " Block."; break; // Flame Barrier base
    case 25: os << dmg << " dmg to ALL."; break; // Whirlwind
    case 26: os << "Gain " << blk << " Block."; break; // Ghostly Armor
    case 27: os << dmg << " dmg. Heal " << v << " HP."; break; // Reaper
    case 28: os << "Gain " << v << " Str."; break; // Inflame
    case 29: os << "+" << v << " Str per turn."; break; // Demon Form
    case 30: os << "Gain " << v << " Block/turn."; break; // Metallicize
    case 31: os << "Exhaust. " << dmg << " dmg to ALL."; break; // Immolate
    case 32: os << "Deal " << dmg << " damage."; break; // Bludgeon
    case 33: os << "Gain " << blk << " Block."; break; // Impervious
    case 34: os << "Gain " << blk << " Block."; break; // Barricade/Entrench
    case 35: os << "Gain " << v << " Str."; break; // Spot Weakness
    case 36: os << dmg << " dmg. " << v2 << " Vuln."; break; // Dropkick
    case 37: os << "Deal " << dmg << " damage."; break; // Fiend Fire
    case 38: os << "Gain " << blk << " Block."; break; // Power Through
    case 39: os << blk << " Block per card in hand."; break; // Sentinel
    case 40: os << "Gain " << v << " Block/turn."; break; // Combust
    case 41: os << dmg << " dmg. Exhaust all non-ATK."; break; // Second Wind
    case 42: os << "Exhaust. " << dmg << " dmg to ALL."; break; // Offering
    case 43: os << "Lose 6HP. +2NRG. Draw " << v2 << "."; break; // Offering
    case 44: os << "Retain Block this turn."; break; // Flame Barrier

    // === SILENT ===
    case 45: os << dmg << " dmg. " << v2 << " Weak."; break; // Neutralize
    case 46: os << blk << " Block. Discard 1."; break; // Survivor
    case 47: os << "Deal " << dmg << " damage."; break; // Shiv
    case 48: os << dmg << " dmg x" << v2 << "."; break; // Dagger Spray
    case 49: os << dmg << " dmg. " << v2 << " Poison."; break; // Poisoned Stab
    case 50: os << dmg << " dmg. Draw " << v2 << "."; break; // Quick Slash
    case 51: os << dmg << " dmg. +1 NRG next turn."; break; // Flying Knee
    case 52: os << dmg << " dmg. " << v2 << " Weak."; break; // Sucker Punch
    case 53: os << "Deal " << dmg << " damage."; break; // Slice
    case 54: os << dmg << " dmg. Draw 1 Disc 1."; break; // Dagger Throw
    case 55: os << dmg << " dmg. Draw " << v2 << " next."; break; // Predator
    case 56: os << "Add " << v << " Shivs to hand."; break; // Blade Dance
    case 57: os << "Gain " << blk << " Block."; break; // Deflect
    case 58: { int b2=v2+dex; if(b2<0)b2=0; os << blk << " Block. Next: " << b2 << "."; break; } // Dodge and Roll
    case 59: os << blk << " Block. Draw " << v2 << "."; break; // Backflip
    case 60: os << "Draw " << v << ". Discard " << v2 << "."; break; // Prepared
    case 61: os << "Next turn: +" << v << " NRG."; break; // Outmaneuver
    case 62: os << blk << " Block. Add " << v2 << " Shiv."; break; // Cloak and Dagger
    case 63: os << "Apply " << v << " Poison."; break; // Deadly Poison
    case 64: os << blk << " Block. " << v2 << " Weak."; break; // Leg Sweep
    case 65: os << dmg << " dmg. " << (v2+dex) << " Block."; break; // Dash
    case 66: os << dmg << " dmg X times."; break; // Skewer
    case 67: os << dmg << " dmg x" << v2 << "."; break; // Riddle with Holes
    case 68: os << dmg << " dmg. " << v2 << " Poison."; break; // Bane
    case 69: os << "Exhaust. " << dmg << " dmg."; break; // Glass Knife
    case 70: os << "+" << v << " Poison/turn to ALL."; break; // Noxious Fumes
    case 71: os << "Apply " << v << " Poison."; break; // Crippling Cloud
    case 72: os << "Draw " << v << ". Disc " << v << "."; break; // Acrobatics
    case 73: os << "Gain " << blk << " Block."; break; // Blur
    case 74: os << "Add " << v << " Shivs to hand."; break; // Infinite Blades
    case 75: os << "+" << v << " Dex."; break; // Footwork
    case 76: os << "Deal " << dmg << " damage."; break; // Grand Finale
    case 77: os << "Gain " << blk << " Block."; break; // After Image
    case 78: os << dmg << " dmg. 2x if Poisoned."; break; // Catalyst
    case 79: os << "Exhaust. " << dmg << " dmg to ALL."; break; // Die Die Die
    case 80: os << "Exhaust. " << dmg << " to ALL."; break; // Malaise
    case 81: os << "Deal " << dmg << " damage."; break; // Phantasmal Killer
    case 82: os << "Gain " << v << " Thorns."; break; // Caltrops
    case 83: os << "Draw " << v << ". Disc " << v << "."; break; // Calculated Gamble
    case 84: os << "Gain " << blk << " Block."; break; // Escape Plan
    case 85: os << "Deal " << dmg << " damage."; break; // Choke
    case 86: os << "Deal " << dmg << " damage."; break; // Eviscerate
    case 87: os << "Gain " << blk << " Block."; break; // Piercing Wail

    // === DEFECT ===
    case 88: os << "Channel 1 Lightning."; break; // Zap
    case 89: os << "Evoke your first orb."; break; // Dualcast
    case 90: os << "Deal " << dmg << " damage."; break; // Ball Lightning
    case 91: os << dmg << " dmg. Channel 1 Frost."; break; // Cold Snap
    case 92: os << "Gain " << blk << " Block."; break; // Charge Battery
    case 93: os << "Channel 1 Frost."; break; // Coolheaded
    case 94: os << "Deal " << dmg << " damage."; break; // Beam Cell
    case 95: os << dmg << " dmg. Channel " << v2 << " Frost."; break; // Blizzard
    case 96: os << "Deal " << dmg << " damage."; break; // Compile Driver
    case 97: os << "Gain " << blk << " Block."; break; // Hologram
    case 98: os << "Gain " << blk << " Block."; break; // Leap
    case 99: os << "Gain " << blk << " Block."; break; // Reinforced Body
    case 100: os << "Gain " << v << " Focus."; break; // Defragment
    case 101: os << "Channel " << v << " Lightning."; break; // Electrodynamics
    case 102: os << "Channel 1 Dark orb."; break; // Doom and Gloom
    case 103: os << "Channel " << v << " Plasma."; break; // Fusion
    case 104: os << dmg << " dmg. Channel Lightning."; break; // Rip and Tear
    case 105: os << "Deal " << dmg << " damage."; break; // Sunder
    case 106: os << "+" << v << " Focus."; break; // Biased Cognition
    case 107: os << "Gain " << blk << " Block."; break; // Auto-Shields
    case 108: os << "Gain " << blk << " Block."; break; // Glacier
    case 109: os << "Gain " << v << " Focus."; break; // Consume
    case 110: os << "Evoke all orbs."; break; // Multi-Cast
    case 111: os << "Channel " << v << " Lightning."; break; // Tempest
    case 112: os << dmg << " dmg per Lightning."; break; // Thunder Strike
    case 113: os << "+" << v << " orb slots."; break; // Capacitor
    case 114: os << "Deal " << dmg << " damage."; break; // Claw
    case 115: os << "Gain " << blk << " Block."; break; // Boot Sequence
    case 116: os << "Gain " << blk << " Block."; break; // Genetic Algorithm
    case 117: os << "Deal " << dmg << " damage."; break; // Go for the Eyes
    case 118: os << "Channel " << v << " Frost."; break; // White Noise
    case 119: os << "Gain " << v << " Block/turn."; break; // Loop
    case 120: os << "+" << v << " Focus. -" << v2 << " slots."; break; // Consume
    case 121: os << "Gain " << blk << " Block."; break; // Equilibrium
    case 122: os << "Deal " << dmg << " damage."; break; // FTL
    case 123: os << "Deal " << dmg << " damage."; break; // Hyperbeam
    case 124: os << "Gain " << v << " Block/turn."; break; // Machine Learning
    case 125: os << "Next atk plays twice."; break; // Echo Form
    case 126: os << "Negate next HP loss."; break; // Buffer
    case 127: os << "Channel " << v << " Lightning."; break; // Static Discharge
    case 128: os << "Gain " << blk << " Block."; break; // Force Field
    case 129: os << "Disc all. Draw that many."; break; // Reboot
    case 130: os << "Gain " << blk << " Block."; break; // Self Repair

    default: os << card.description; break;
    }
}

void combat_scene::refresh_ui()
{
    _ui_sprites.clear();
    _text_gen.set_left_alignment();

    // Enemy info (compact for multi-enemy)
    for(int i = 0; i < _combat.num_enemies; ++i)
    {
        if(!_combat.enemies[i].alive)
        {
            if(_enemy_sprites[i].has_value())
                _enemy_sprites[i].reset();
            if(_intent_sprites[i].has_value())
                _intent_sprites[i].reset();
            continue;
        }

        const enemy_state& e = _combat.enemies[i];
        int x = enemy_x(i, _combat.num_enemies) - 16;
        int base_y = -72;

        // Target indicator
        if(i == _combat.target_enemy && _combat.num_enemies > 1)
        {
            _text_gen.set_center_alignment();
            bool selecting = (_combat.phase == combat_phase::TARGET_SELECT);
            const char* arrow = selecting ? ">>v<<" : "v";
            _text_gen.generate(enemy_x(i, _combat.num_enemies), ENEMY_Y + 20, arrow, _ui_sprites);
        }

        _text_gen.set_left_alignment();

        // Name
        const enemy_def& edef = enemy_defs[static_cast<int>(e.type)];
        if(_combat.num_enemies == 1)
        {
            _text_gen.generate(x, base_y, edef.name, _ui_sprites);
        }
        else
        {
            // Abbreviated name for multi-enemy (first 8 chars)
            bn::string<12> short_name;
            bn::ostringstream sn(short_name);
            for(int c = 0; edef.name[c] && c < 8; ++c) sn << edef.name[c];
            _text_gen.generate(x, base_y, short_name, _ui_sprites);
        }

        // HP
        bn::string<16> hp;
        bn::ostringstream hs(hp);
        hs << e.hp << "/" << e.max_hp;
        _text_gen.generate(x, base_y + 12, hp, _ui_sprites);

        // Enemy status effects (poison, vulnerable, weak, strength)
        {
            bn::string<20> est;
            bn::ostringstream es(est);
            if(e.poison > 0) es << "P:" << e.poison << " ";
            if(e.vulnerable > 0) es << "V:" << e.vulnerable << " ";
            if(e.weak > 0) es << "W:" << e.weak << " ";
            if(e.strength > 0) es << "S:" << e.strength;
            if(!est.empty())
                _text_gen.generate(x, base_y + 24, est, _ui_sprites);
        }

        // Intent damage (show multi-hit as NxM)
        if(e.intent == enemy_intent::ATTACK || e.intent == enemy_intent::ATTACK_DEFEND
           || e.intent == enemy_intent::ATTACK_DEBUFF)
        {
            bn::string<12> idmg;
            bn::ostringstream is(idmg);
            if(e.intent_hits > 1)
                is << e.intent_damage << "x" << e.intent_hits;
            else
                is << e.intent_damage;
            _text_gen.generate(enemy_x(i, _combat.num_enemies) + 10, ENEMY_Y - 22, idmg, _ui_sprites);
        }
    }

    // Refresh persistent status bar (HP, gold, relic icons at top)
    _status_bar.refresh(_state, _text_gen);

    // Combat-specific player info (energy, block, status effects)
    _text_gen.set_left_alignment();
    {
        bn::string<16> nrg;
        bn::ostringstream ns(nrg);
        ns << "E:" << _combat.energy << "/" << _combat.max_energy;
        _text_gen.generate(-112, -6, nrg, _ui_sprites);
    }
    if(_combat.player_status.block > 0)
    {
        bn::string<12> blk;
        bn::ostringstream bs(blk);
        bs << "Blk:" << _combat.player_status.block;
        _text_gen.generate(-50, -6, blk, _ui_sprites);
    }

    // Status effects
    {
        bn::string<32> st;
        bn::ostringstream ss(st);
        if(_combat.player_status.strength > 0) ss << "S:" << _combat.player_status.strength << " ";
        if(_combat.player_status.dexterity > 0) ss << "D:" << _combat.player_status.dexterity << " ";
        if(_combat.player_status.vulnerable > 0) ss << "V:" << _combat.player_status.vulnerable << " ";
        if(_combat.player_status.weak > 0) ss << "W:" << _combat.player_status.weak;
        if(_combat.focus != 0) ss << "F:" << _combat.focus << " ";
        if(!st.empty())
            _text_gen.generate(-112, 18, st, _ui_sprites);
    }

    // Defect: Orb display
    if(_state.player.character == character_class::DEFECT && _combat.orb_count > 0)
    {
        bn::string<32> orb_str;
        bn::ostringstream os(orb_str);
        os << "Orbs:";
        for(int i = 0; i < _combat.orb_count; ++i)
        {
            switch(_combat.orbs[i].type)
            {
            case orb_type::LIGHTNING: os << "L"; break;
            case orb_type::FROST:    os << "F"; break;
            case orb_type::DARK:     os << "D" << _combat.orbs[i].dark_damage; break;
            case orb_type::PLASMA:   os << "P"; break;
            default: break;
            }
            if(i < _combat.orb_count - 1) os << " ";
        }
        _text_gen.generate(-112, 38, orb_str, _ui_sprites);
    }

    // Pile counts + button hints — top left
    {
        bn::string<32> piles;
        bn::ostringstream ps(piles);
        ps << "Draw:" << _combat.deck.draw_pile_size()
           << " Disc:" << _combat.deck.discard_pile_size();
        _text_gen.generate(-112, -50, piles, _ui_sprites);
    }
    _text_gen.generate(-112, -38, "B:End L/R:Piles SEL:Pot", _ui_sprites);

    refresh_icon_sprites();
}

scene_type combat_scene::update()
{
    shake_enemy();
    update_damage_float();

    // Pile viewer modal
    if(_viewing_pile)
    {
        if(bn::keypad::b_pressed())
            close_pile_viewer();
        else if(bn::keypad::up_pressed() && _pile_scroll > 0)
        {
            _pile_scroll--;
            refresh_pile_viewer();
        }
        else if(bn::keypad::down_pressed())
        {
            _pile_scroll++;
            refresh_pile_viewer();
        }
        return scene_type::COMBAT;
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
        return scene_type::COMBAT;
    }

    // Potion menu modal
    if(_using_potion)
    {
        // Sub-mode: targeting an enemy for a targeted potion
        if(_potion_targeting)
        {
            if(bn::keypad::left_pressed())
            {
                for(int i = 1; i <= _combat.num_enemies; ++i)
                {
                    int idx = (_combat.target_enemy - i + _combat.num_enemies) % _combat.num_enemies;
                    if(_combat.enemies[idx].alive) { _combat.target_enemy = idx; break; }
                }
                refresh_ui();
            }
            else if(bn::keypad::right_pressed())
            {
                _combat.next_target();
                refresh_ui();
            }
            else if(bn::keypad::a_pressed())
            {
                // Use the potion on the selected target
                if(_combat.use_potion(_potion_target_slot))
                {
                    _potion_targeting = false;
                    close_potion_menu();
                    refresh_ui();
                    refresh_hand();
                    for(int i = 0; i < _combat.num_enemies; ++i)
                    {
                        if(!_combat.enemies[i].alive && _enemy_sprites[i].has_value())
                        {
                            _enemy_sprites[i].reset();
                            _intent_sprites[i].reset();
                        }
                    }
                }
            }
            else if(bn::keypad::b_pressed())
            {
                // Cancel targeting, go back to potion menu
                _potion_targeting = false;
                refresh_potion_menu();
                refresh_ui();
            }
            return scene_type::COMBAT;
        }

        // Normal potion menu navigation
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
            if(pid != NO_POTION)
            {
                // If this potion needs targeting and there are multiple enemies
                if(potion_needs_target(pid) && _combat.alive_enemy_count() > 1)
                {
                    _potion_targeting = true;
                    _potion_target_slot = _potion_cursor;
                    _combat.validate_target();
                    _potion_sprites.clear();
                    _text_gen.set_center_alignment();
                    const potion_def& pot = get_potion(pid);
                    bn::string<36> prompt;
                    bn::ostringstream ps(prompt);
                    ps << pot.name << ": pick target";
                    _text_gen.generate(0, -74, prompt, _potion_sprites);
                    _text_gen.generate(0, -58, "</>:target  A:use  B:back", _potion_sprites);
                    refresh_ui();
                }
                else
                {
                    // Use immediately (no targeting needed or only 1 enemy)
                    if(_combat.use_potion(_potion_cursor))
                    {
                        close_potion_menu();
                        refresh_ui();
                        refresh_hand();
                        for(int i = 0; i < _combat.num_enemies; ++i)
                        {
                            if(!_combat.enemies[i].alive && _enemy_sprites[i].has_value())
                            {
                                _enemy_sprites[i].reset();
                                _intent_sprites[i].reset();
                            }
                        }
                    }
                }
            }
        }
        return scene_type::COMBAT;
    }

    switch(_combat.phase)
    {
    case combat_phase::PLAYER_INPUT:
        return handle_player_input();

    case combat_phase::TARGET_SELECT:
        return handle_target_select();

    case combat_phase::PICK_CARD:
        return handle_pick_card();

    case combat_phase::CARD_ANIMATING:
    case combat_phase::ENEMY_ANIMATING:
        return handle_animation();

    case combat_phase::PLAYER_START:
        _combat.start_player_turn();
        refresh_intent_icons();
        refresh_ui();
        refresh_hand();
        refresh_card_info();
        return scene_type::COMBAT;

    case combat_phase::PLAYER_END:
        _combat.end_player_turn();
        refresh_ui();
        refresh_hand();
        return scene_type::COMBAT;

    case combat_phase::ENEMY_TURN:
        return handle_enemy_turn();

    case combat_phase::COMBAT_WON:
    case combat_phase::COMBAT_LOST:
        return handle_result();

    default:
        return scene_type::COMBAT;
    }
}

scene_type combat_scene::handle_player_input()
{
    bool needs_refresh = false;

    // Left/Right: navigate hand
    if(bn::keypad::left_pressed())
    {
        if(_combat.selected_card_index > 0)
        {
            _combat.selected_card_index--;
            refresh_hand();
            refresh_card_info();
        }
    }
    else if(bn::keypad::right_pressed())
    {
        int hs = _combat.deck.hand().size();
        if(_combat.selected_card_index < hs - 1)
        {
            _combat.selected_card_index++;
            refresh_hand();
            refresh_card_info();
        }
    }

    // A: play card (or enter target select if needed)
    if(bn::keypad::a_pressed())
    {
        const auto& hand = _combat.deck.hand();
        if(!hand.empty() && _combat.selected_card_index < hand.size())
        {
            int card_id = hand[_combat.selected_card_index];

            if(needs_target_select(card_id))
            {
                // Enter target selection mode
                _combat.validate_target();
                _combat.phase = combat_phase::TARGET_SELECT;
                refresh_ui();
                return scene_type::COMBAT;
            }
            else
            {
                // Play immediately (AOE, self-buff, or only 1 enemy alive)
                _combat.validate_target();
                play_card_with_effects();
                needs_refresh = true;
            }
        }
    }

    // L = draw pile, R = discard pile
    if(bn::keypad::l_pressed())
    {
        open_pile_viewer(true);
        return scene_type::COMBAT;
    }
    if(bn::keypad::r_pressed())
    {
        open_pile_viewer(false);
        return scene_type::COMBAT;
    }

    // SELECT: open potion menu
    if(bn::keypad::select_pressed())
    {
        open_potion_menu();
        return scene_type::COMBAT;
    }

    // START: open relic viewer
    if(bn::keypad::start_pressed())
    {
        if(!_state.player.relics.empty())
        {
            open_relic_viewer();
            return scene_type::COMBAT;
        }
    }

    // B: end turn
    if(bn::keypad::b_pressed())
    {
        _combat.phase = combat_phase::PLAYER_END;
        return scene_type::COMBAT;
    }

    if(needs_refresh)
    {
        refresh_intent_icons();
        refresh_ui();
        refresh_hand();
        refresh_card_info();
    }

    return scene_type::COMBAT;
}

bool combat_scene::needs_target_select(int card_id) const
{
    // Only need target selection if: single-target card AND multiple alive enemies
    if(_combat.alive_enemy_count() <= 1) return false;
    card_target tgt = get_card_target(card_id);
    return tgt == card_target::ENEMY;
}

void combat_scene::play_card_with_effects()
{
    // Record HP of all enemies before playing
    int old_hp[MAX_ENEMIES];
    for(int i = 0; i < _combat.num_enemies; ++i)
        old_hp[i] = _combat.enemies[i].hp;

    if(_combat.play_selected_card())
    {
        // Show damage numbers for ALL enemies that took damage
        for(int i = 0; i < _combat.num_enemies; ++i)
        {
            int dmg = old_hp[i] - _combat.enemies[i].hp;
            if(dmg > 0)
            {
                show_damage_number(dmg, i);
                if(i == _combat.target_enemy)
                {
                    _shake_timer = 12;
                    _shake_enemy_idx = i;
                }
            }
        }

        // Remove dead enemy sprites
        for(int i = 0; i < _combat.num_enemies; ++i)
        {
            if(!_combat.enemies[i].alive && _enemy_sprites[i].has_value())
            {
                _enemy_sprites[i].reset();
                _intent_sprites[i].reset();
            }
        }
    }
}

scene_type combat_scene::handle_target_select()
{
    // Left/Right: switch between alive enemies
    if(bn::keypad::left_pressed())
    {
        // Find previous alive enemy
        for(int i = 1; i <= _combat.num_enemies; ++i)
        {
            int idx = (_combat.target_enemy - i + _combat.num_enemies) % _combat.num_enemies;
            if(_combat.enemies[idx].alive) { _combat.target_enemy = idx; break; }
        }
        refresh_ui();
    }
    else if(bn::keypad::right_pressed())
    {
        _combat.next_target();
        refresh_ui();
    }

    // A: confirm target and play the card
    if(bn::keypad::a_pressed())
    {
        _combat.phase = combat_phase::PLAYER_INPUT; // temporarily, play_selected_card will set it
        play_card_with_effects();
        refresh_intent_icons();
        refresh_ui();
        refresh_hand();
        refresh_card_info();
        return scene_type::COMBAT;
    }

    // B: cancel target selection, go back to hand
    if(bn::keypad::b_pressed())
    {
        _combat.phase = combat_phase::PLAYER_INPUT;
        refresh_ui();
        return scene_type::COMBAT;
    }

    return scene_type::COMBAT;
}

scene_type combat_scene::handle_pick_card()
{
    const auto& hand = _combat.deck.hand();
    if(hand.empty())
    {
        _pick_sprites.clear();
        _combat.phase = combat_phase::PLAYER_INPUT;
        refresh_hand();
        refresh_card_info();
        refresh_ui();
        return scene_type::COMBAT;
    }

    // First frame: show the pick overlay with card sprites
    if(_pick_sprites.empty())
    {
        refresh_pick_display();
    }

    // Left/Right to navigate through hand cards
    if(bn::keypad::left_pressed() && _combat.pick_cursor > 0)
    {
        _combat.pick_cursor--;
        refresh_pick_display();
    }
    else if(bn::keypad::right_pressed() && _combat.pick_cursor < static_cast<int>(hand.size()) - 1)
    {
        _combat.pick_cursor++;
        refresh_pick_display();
    }

    // A to confirm selection
    if(bn::keypad::a_pressed())
    {
        _pick_sprites.clear();
        _pick_card_sprites.clear();
        _combat.complete_pick(_combat.pick_cursor);
        refresh_hand();
        refresh_card_info();
        refresh_ui();
        return scene_type::COMBAT;
    }

    return scene_type::COMBAT;
}

void combat_scene::refresh_pick_display()
{
    _pick_sprites.clear();
    _pick_card_sprites.clear();

    const auto& hand = _combat.deck.hand();
    int hand_size = hand.size();

    // Hide the normal hand sprites during pick mode
    _hand_sprites.clear();
    _card_sprites.clear();

    // Prompt at top
    _text_gen.set_center_alignment();
    const char* action_text = (_combat.pending_pick_action == pick_action::EXHAUST)
        ? "Pick a card to EXHAUST" : "Pick a card to DISCARD";
    _text_gen.generate(0, -72, action_text, _pick_sprites);

    // Draw card sprites in hand layout — selected card raised up
    int pick_spacing = (hand_size <= 7) ? 28 : (220 / hand_size);
    int total_width = hand_size * pick_spacing;
    int start_x = -total_width / 2 + pick_spacing / 2;

    for(int i = 0; i < hand_size; ++i)
    {
        int x = start_x + i * pick_spacing;
        int y = 44;

        // Raise the selected card
        if(i == _combat.pick_cursor) y = 28;

        _pick_card_sprites.push_back(create_card_sprite(hand[i], x, y));
    }

    // Show cursor arrow under selected card
    int sel_x = start_x + _combat.pick_cursor * pick_spacing;
    _text_gen.generate(sel_x, 60, "^", _pick_sprites);

    // Show selected card name and description at bottom
    const card_def& card = get_card(hand[_combat.pick_cursor]);
    bool upg = _combat.deck.is_hand_upgraded(_combat.pick_cursor);

    bn::string<40> name_str;
    bn::ostringstream ns(name_str);
    ns << card.name;
    if(upg) ns << "+";
    ns << " [" << (upg ? get_upgrade(card.id).cost : card.cost) << "]";
    _text_gen.generate(0, 68, name_str, _pick_sprites);

    // Description
    bn::string<48> desc;
    for(int c = 0; c < 44 && card.description[c] != '\0'; ++c)
        desc.push_back(card.description[c]);
    _text_gen.generate(0, 76, desc, _pick_sprites);
}

scene_type combat_scene::handle_animation()
{
    _combat.anim_timer--;
    if(_combat.anim_timer <= 0)
    {
        if(_combat.phase == combat_phase::CARD_ANIMATING)
        {
            _combat.phase = combat_phase::PLAYER_INPUT;
            refresh_ui();
            refresh_hand();
            refresh_card_info();
        }
        else if(_combat.phase == combat_phase::ENEMY_ANIMATING)
        {
            _combat.phase = combat_phase::PLAYER_START;
        }
    }
    return scene_type::COMBAT;
}

scene_type combat_scene::handle_enemy_turn()
{
    int old_hp = _state.player.hp;
    _combat.execute_enemy_turn();

    int dmg = old_hp - _state.player.hp;
    if(dmg > 0)
        show_player_damage(dmg);

    refresh_ui();
    return scene_type::COMBAT;
}

scene_type combat_scene::handle_result()
{
    _result_timer++;

    if(_result_timer == 1)
    {
        _hand_sprites.clear();
        _info_sprites.clear();
        _card_sprites.clear();
        for(auto& is : _intent_sprites) is.reset();

        _text_gen.set_center_alignment();

        if(_combat.phase == combat_phase::COMBAT_WON)
        {
            _state.combats_won++;
            for(auto& es : _enemy_sprites) es.reset();

            map_node* node = _state.map.current_node();
            if(node && node->type == map_node_type::BOSS)
                _text_gen.generate(0, 40, "BOSS SLAIN!", _info_sprites);
            else
                _text_gen.generate(0, 40, "VICTORY!", _info_sprites);

            _text_gen.generate(0, 56, "Press A", _info_sprites);

            // Drop a potion sometimes
            if(_state.random.next_int(100) < 40)
            {
                for(int i = 0; i < MAX_POTIONS; ++i)
                {
                    if(_state.player.potions[i] == NO_POTION)
                    {
                        _state.player.potions[i] = _state.random.next_int(POTION_COUNT);
                        break;
                    }
                }
            }

            // Elite: also drop a relic
            if(node && node->type == map_node_type::ELITE)
            {
                // Elites always drop a relic (uncommon or rare)
                if(!_state.player.relics.full())
                {
                    relic_rarity target = (_state.random.next_int(3) == 0)
                        ? relic_rarity::RARE : relic_rarity::UNCOMMON;
                    int pool[16];
                    int pool_count = get_relics_by_rarity(target, pool, 16);
                    for(int att = 0; att < 30; ++att)
                    {
                        int id = pool[_state.random.next_int(pool_count)];
                        if(!_state.player.has_relic(id))
                        {
                            _state.player.acquire_relic(id);
                            break;
                        }
                    }
                }
                // Black Star: elites drop a second relic
                if(_state.player.has_relic(55) && !_state.player.relics.full())  // Black Star
                {
                    int pool[16];
                    int pool_count = get_relics_by_rarity(relic_rarity::UNCOMMON, pool, 16);
                    for(int att = 0; att < 30; ++att)
                    {
                        int id = pool[_state.random.next_int(pool_count)];
                        if(!_state.player.has_relic(id))
                        {
                            _state.player.acquire_relic(id);
                            break;
                        }
                    }
                }
            }
        }
        else
        {
            _text_gen.generate(0, 40, "DEFEATED...", _info_sprites);
            _text_gen.generate(0, 56, "Press A", _info_sprites);
        }
    }

    if(bn::keypad::a_pressed() && _result_timer > 30)
    {
        if(_combat.phase == combat_phase::COMBAT_WON)
        {
            map_node* node = _state.map.current_node();
            if(node && node->type == map_node_type::BOSS)
            {
                if(_state.current_act >= 3)
                    return scene_type::VICTORY;  // beat act 3 boss = game won

                // Beat act 1 or 2 boss: pick a relic, then next act
                _state.generate_boss_relics();
                return scene_type::BOSS_REWARD;
            }

            // Pass whether this was an elite fight — elites give
            // bonus gold and higher potion drop chance
            bool is_elite = (node && node->type == map_node_type::ELITE);
            _state.generate_rewards(is_elite);
            return scene_type::REWARD;
        }
        else
        {
            return scene_type::GAME_OVER;
        }
    }

    return scene_type::COMBAT;
}

} // namespace gs
