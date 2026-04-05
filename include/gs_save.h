#ifndef GS_SAVE_H
#define GS_SAVE_H

#include "bn_sram.h"
#include "gs_game_state.h"

namespace gs
{

// ============================================================
// Save data — plain-old-data struct for SRAM
// Must be trivially copyable (no bn::vector, no pointers)
// ============================================================

constexpr unsigned int SAVE_MAGIC   = 0x53505252;  // "SPRR"
constexpr unsigned int SAVE_VERSION = 8;  // deck size 40->64

// Flat map node for saving
struct save_map_node
{
    unsigned char type;          // map_node_type as int
    unsigned char visited;
    unsigned char exists;
    unsigned char num_encounters;
    unsigned char encounters[3]; // enemy_type as int
    unsigned char num_children;
    signed char children[3];     // column indices, -1 = unused
};

struct save_data
{
    // Header
    unsigned int magic;
    unsigned int version;

    // Player
    int current_act;        // 1, 2, or 3
    int ascension;          // 0-20
    int max_ascension[3];   // highest beaten per character
    int hp;
    int max_hp;
    int gold;
    int floor;
    int character;          // character_class as int
    int poison_per_turn;
    int attacks_played;
    int cards_played;
    int lightning_channeled;
    int base_strength;
    int combats_won;

    // Relics
    int relic_count;
    int relics[15];         // MAX_RELICS

    // Potions
    int potions[3];         // MAX_POTIONS

    // Deck
    int deck_count;
    int deck[64];           // MAX_DECK_SIZE
    unsigned char deck_upgraded[64]; // 1 = upgraded, 0 = not

    // Map
    int map_current_row;
    int map_current_col;
    save_map_node map_nodes[15][7];  // MAP_ROWS x MAP_COLS

    // RNG
    unsigned int rng_state;

    // ============================================================
    // Pack game_state into save_data
    // ============================================================
    void pack(const game_state& gs)
    {
        magic = SAVE_MAGIC;
        version = SAVE_VERSION;

        // Player
        current_act = gs.current_act;
        ascension = gs.ascension;
        for(int i = 0; i < 3; ++i) max_ascension[i] = gs.max_ascension[i];
        hp = gs.player.hp;
        max_hp = gs.player.max_hp;
        gold = gs.player.gold;
        floor = gs.player.floor;
        character = static_cast<int>(gs.player.character);
        poison_per_turn = gs.player.poison_per_turn;
        attacks_played = gs.player.attacks_played;
        cards_played = gs.player.cards_played;
        lightning_channeled = gs.player.lightning_channeled;
        base_strength = gs.player.base_strength;
        combats_won = gs.combats_won;

        // Relics
        relic_count = gs.player.relics.size();
        for(int i = 0; i < 15; ++i)
            relics[i] = (i < gs.player.relics.size()) ? gs.player.relics[i] : -1;

        // Potions
        for(int i = 0; i < 3; ++i)
            potions[i] = gs.player.potions[i];

        // Deck
        deck_count = gs.player.deck.size();
        for(int i = 0; i < 64; ++i)
        {
            deck[i] = (i < gs.player.deck.size()) ? gs.player.deck[i] : -1;
            deck_upgraded[i] = (i < gs.player.deck_upgraded.size() && gs.player.deck_upgraded[i]) ? 1 : 0;
        }

        // Map
        map_current_row = gs.map.current_row;
        map_current_col = gs.map.current_col;
        for(int r = 0; r < 15; ++r)
        {
            for(int c = 0; c < 7; ++c)
            {
                const map_node& src = gs.map.nodes[r][c];
                save_map_node& dst = map_nodes[r][c];
                dst.type = static_cast<unsigned char>(src.type);
                dst.visited = src.visited ? 1 : 0;
                dst.exists = src.exists ? 1 : 0;
                dst.num_encounters = static_cast<unsigned char>(src.num_encounters);
                for(int e = 0; e < 3; ++e)
                    dst.encounters[e] = static_cast<unsigned char>(src.encounters[e]);
                dst.num_children = static_cast<unsigned char>(src.num_children);
                for(int e = 0; e < 3; ++e)
                    dst.children[e] = static_cast<signed char>(src.children[e]);
            }
        }

        // RNG state is set directly in save_game()
    }

    // ============================================================
    // Unpack save_data into game_state
    // ============================================================
    bool unpack(game_state& gs) const
    {
        if(magic != SAVE_MAGIC || version != SAVE_VERSION)
            return false;

        // Player
        gs.current_act = current_act;
        gs.ascension = ascension;
        for(int i = 0; i < 3; ++i) gs.max_ascension[i] = max_ascension[i];
        gs.player.hp = hp;
        gs.player.max_hp = max_hp;
        gs.player.gold = gold;
        gs.player.floor = floor;
        gs.player.character = static_cast<character_class>(character);
        gs.player.poison_per_turn = poison_per_turn;
        gs.player.attacks_played = attacks_played;
        gs.player.cards_played = cards_played;
        gs.player.lightning_channeled = lightning_channeled;
        gs.player.base_strength = base_strength;
        gs.combats_won = combats_won;

        // Relics
        gs.player.relics.clear();
        for(int i = 0; i < relic_count && i < 15; ++i)
        {
            if(relics[i] >= 0)
                gs.player.relics.push_back(relics[i]);
        }

        // Potions
        for(int i = 0; i < 3; ++i)
            gs.player.potions[i] = potions[i];

        // Deck
        gs.player.deck.clear();
        gs.player.deck_upgraded.clear();
        for(int i = 0; i < deck_count && i < 64; ++i)
        {
            if(deck[i] >= 0)
            {
                gs.player.deck.push_back(deck[i]);
                gs.player.deck_upgraded.push_back(deck_upgraded[i] != 0);
            }
        }

        // Map
        gs.map.current_row = map_current_row;
        gs.map.current_col = map_current_col;
        for(int r = 0; r < 15; ++r)
        {
            for(int c = 0; c < 7; ++c)
            {
                const save_map_node& src = map_nodes[r][c];
                map_node& dst = gs.map.nodes[r][c];
                dst.type = static_cast<map_node_type>(src.type);
                dst.visited = (src.visited != 0);
                dst.exists = (src.exists != 0);
                dst.accessible = false;
                dst.num_encounters = src.num_encounters;
                for(int e = 0; e < 3; ++e)
                    dst.encounters[e] = static_cast<enemy_type>(src.encounters[e]);
                dst.num_children = src.num_children;
                for(int e = 0; e < 3; ++e)
                    dst.children[e] = static_cast<int>(src.children[e]);
            }
        }
        gs.map.update_accessibility();

        // RNG
        gs.random.seed(rng_state);

        return true;
    }
};

// ============================================================
// Save / Load / Check functions
// ============================================================

inline bool has_save()
{
    save_data data;
    bn::sram::read(data);
    // Must have correct magic AND a real version (not 0 = persistent-only stub)
    return data.magic == SAVE_MAGIC && data.version == SAVE_VERSION;
}

inline void save_game(game_state& gs)
{
    save_data data;
    data.pack(gs);
    data.rng_state = gs.random.state();
    bn::sram::write(data);
}

inline bool load_game(game_state& gs)
{
    save_data data;
    bn::sram::read(data);
    return data.unpack(gs);
}

inline void clear_save()
{
    // Preserve max_ascension across runs
    // Read existing save first
    save_data existing;
    bn::sram::read(existing);

    int preserved_max[3] = {0, 0, 0};
    if(existing.magic == SAVE_MAGIC)
    {
        for(int i = 0; i < 3; ++i)
            preserved_max[i] = existing.max_ascension[i];
    }

    // Clear everything
    bn::sram::clear(sizeof(save_data));

    // Write back just the max_ascension data with a special marker
    save_data stub;
    stub.magic = SAVE_MAGIC;
    stub.version = 0; // version 0 = "no active run, just persistent data"
    for(int i = 0; i < 3; ++i)
        stub.max_ascension[i] = preserved_max[i];
    bn::sram::write(stub);
}

// Load just the persistent data (max_ascension) without loading a full game
inline void load_persistent(game_state& gs)
{
    save_data data;
    bn::sram::read(data);
    if(data.magic == SAVE_MAGIC)
    {
        for(int i = 0; i < 3; ++i)
            gs.max_ascension[i] = data.max_ascension[i];
    }
}

} // namespace gs

#endif // GS_SAVE_H
